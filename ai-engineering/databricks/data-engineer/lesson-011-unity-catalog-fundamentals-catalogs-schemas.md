Lesson 11 — Unity Catalog Fundamentals: Catalogs, Schemas, Tables & Volumes
Phase 02 — Databricks Platform Foundations

Databricks Data Engineering Master Roadmap v2.0
1. Learning objectives and engineering context
In Lesson 10, we studied the execution infrastructure of Databricks: classic compute, serverless compute, SQL warehouses, Spark drivers, workers, Photon and resource consumption.

In Lesson 11, we move from how data is processed to how data is organized, discovered, secured, governed and accessed.

Unity Catalog is a foundational component of the Databricks Data Intelligence Platform. It connects compute resources, identities, metadata, permissions, lineage and persistent data assets.

By the end of this lesson, you will understand:
- Unity Catalog architecture and its relationship with Databricks accounts, metastores and workspaces.
- Catalogs, schemas, tables, views, volumes and three-level namespaces.
- Managed versus external data objects and their storage lifecycles.
- Metadata resolution, object ownership, privileges and authorization.
- Storage credentials, external locations and cloud identity integration.
- Workspace bindings and governance boundaries.
- Unity Catalog versus Hive Metastore, DBFS and legacy mounts.
- Comparisons with SQL Server databases, schemas, roles and permissions.
- Enterprise banking data governance and Bronze, Silver and Gold organization.
- Practical Unity Catalog implementation using Databricks Free Edition.
We will carry forward the existing M01 banking fixtures and Lesson 09 parameterized reconciliation notebook, preserving their financial correctness requirements.
2. Fundamental concepts and mental models
2.1 Where Unity Catalog fits into Databricks
A lakehouse platform must solve several independent engineering problems.
Component	Responsibility
Cloud object storage	Persist physical files
Delta Lake	Transactional table storage
Apache Spark	Distributed data processing
Photon	Accelerated query execution
Databricks compute	Execution resources
Lakeflow Jobs	Workload orchestration
Unity Catalog	Metadata, discovery, authorization and governance
SQL warehouses	SQL execution endpoints
Unity Catalog does not replace Spark, Delta Lake or cloud storage. It provides a governance layer through which authorized workloads discover and access data assets.
Data engineers

Data analysts

Automated jobs


Notebooks

SQL warehouses

Job compute


Unity Catalog
Metadata and namespaces

Identity and authorization

Lineage and discovery

Storage access governance



Persistent cloud storage
Delta tables · Parquet files · JSON · CSV · documents
Logical architecture. Unity Catalog is not a proxy through which every physical data byte must pass.
2.2 What is a data catalog?
A data catalog is a system that maintains information about data assets.

Consider a banking transaction table:
banking.silver.transactions


Its catalog metadata might describe:
Metadata attribute	Example
Catalog	banking
Schema	silver
Table	transactions
Object identifier	System-generated unique identifier
Table format	Delta
Columns	Transaction ID, amount, currency
Data types	STRING, DECIMAL, TIMESTAMP
Owner	Banking data engineering group
Storage location	Governed cloud storage path
Privileges	SELECT, MODIFY and other grants
Description	Validated banking transactions
Lineage	Upstream and downstream dependencies
The metadata describes the data. It is not necessarily the physical data itself.
2.3 Metadata plane versus data plane
Metadata and governance

Object names

Schemas and types

Ownership

Privileges

Storage references

Lineage metadata


Physical data

Parquet files

Delta transaction logs

JSON source files

CSV extracts

Binary documents

Checkpoint files



For a Delta table, there are actually multiple layers of metadata.
Unity Catalog metadata
    ├── Table identity
    ├── Ownership and privileges
    └── Storage reference
              │
              ▼
Delta transaction log
    ├── Table protocol
    ├── Table schema
    ├── Transaction history
    ├── Active data files
    └── File-level statistics
              │
              ▼
Physical Parquet data files


Unity Catalog metadata and Delta transaction metadata serve different purposes. Unity Catalog governs access to the table, while the Delta transaction log establishes its transactional state.
2.4 Governance invariants
For our enterprise banking platform, a valid data-access operation should satisfy the following conceptual conditions:
\[
Allowed =
IdentityValid
\land WorkspaceAllowed
\land ComputeAllowed
\land PrivilegesSatisfied
\land StorageAccessValid
\]

For financial processing, we introduce an additional correctness condition:
\[
SuccessfulWorkload =
Allowed
\land DataCorrect
\land OutputReconciled
\]

Authorization alone does not establish that the financial results are correct. Likewise, correct financial results do not justify unauthorized access.

Both are mandatory engineering requirements.
3. Problem statement — Enterprise data governance
3.1 The problem with an ungoverned data lake
Imagine a bank storing transaction data directly in Azure Data Lake Storage.
banking-data/
├── transactions/
├── customers/
├── accounts/
├── exchange-rates/
├── risk/
├── regulatory-reports/
└── reconciliation/


Without centralized governance, individual applications might access these directories using storage account keys, SAS tokens, service credentials or independently configured cloud identities.

This creates several engineering problems.
Problem	Banking consequence
Inconsistent access control	Unauthorized customer data access
Unknown data ownership	Unclear operational responsibility
Hardcoded storage paths	Fragile pipelines
Shared credentials	Excessive access and weak attribution
Missing lineage	Difficult regulatory investigations
Duplicate table definitions	Conflicting financial reports
Uncontrolled file deletion	Data loss
Inconsistent metadata	Incorrect interpretation of financial data
Untracked schema changes	Broken downstream pipelines
A data lake containing files is not automatically a governed lakehouse.
3.2 Direct storage access versus governed access
Direct storage access
Application
Storage credential
Cloud files
Governance depends heavily on separately managed cloud permissions.

Unity Catalog access
Authorized identity
Governed data object
Authorized storage access
Object-level privileges and centralized governance.


An important security principle is that Unity Catalog cannot protect data from identities that independently possess unrestricted access to the underlying cloud storage.

Enterprise governance must therefore coordinate Unity Catalog permissions with cloud IAM, networking and storage policies.
3.3 Banking access requirements
Consider these organizational roles.
Role	Required access
Ingestion service	Write incoming source data
Data engineer	Transform Bronze and Silver data
Finance analyst	Read approved Gold reports
Risk analyst	Read authorized risk datasets
Compliance officer	Read regulatory reporting data
Platform administrator	Manage infrastructure and governance
Auditor	Inspect access and change evidence
Giving every role unrestricted access to all customer records would violate least-privilege principles.

Our proposed governance model separates:
- Human identities from workload identities.
- Development from production.
- Raw data from validated data.
- Sensitive customer attributes from general reporting.
- Data ownership from routine data consumption.
- Administrative operations from financial processing.
4. Unity Catalog architecture and internal mechanisms
4.1 Account, metastore and workspace relationships
The Unity Catalog metastore is the top-level governance container for Unity Catalog data and AI objects.

A Databricks account can contain multiple workspaces. In a typical enterprise deployment, a regional metastore is shared by multiple workspaces in that region.
Databricks account
Account identities · groups · administration
Illustrative Southeast Asia deploymentUnity Catalog metastore
Regional governance boundary
Development workspace


Testing workspace


Production workspace



Catalogs registered in the metastorebanking_dev


banking_test


banking_prod




Workspace assignments establish metastore connectivity. Catalog bindings and privileges provide additional access boundaries.
Important relationships
Relationship	Typical architecture
Account to workspaces	One-to-many
Account to metastores	One-to-many across supported regions
Metastore to workspaces	One-to-many
Workspace to metastore	At most one assigned Unity Catalog metastore
Metastore to catalogs	One-to-many
Catalog to schemas	One-to-many
Schema to tables and volumes	One-to-many
A workspace is not itself a metastore. A catalog is not itself a workspace.

Multiple workspaces connected to the same metastore can discover and access shared objects, subject to their permissions and workspace bindings.
4.2 Regional architecture
A proposed multinational banking deployment might look like this:
Databricks Account
│
├── Southeast Asia metastore
│   ├── Singapore development workspace
│   ├── Singapore production workspace
│   └── Regional banking catalogs
│
└── West Europe metastore
    ├── European development workspace
    ├── European production workspace
    └── Regional banking catalogs


Separate metastores do not automatically replicate metadata, permissions or data between regions.

Cross-region data sharing, replication and disaster recovery require explicit architectural decisions.

For banking systems, consider data residency, recovery objectives, approved transfer mechanisms and regulatory obligations independently of the catalog hierarchy.
4.3 Workspace-catalog bindings
Suppose all three workspaces are connected to the same metastore.

Without restrictive bindings, a principal with the required privileges may access a catalog from multiple assigned workspaces.

An enterprise administrator can isolate catalogs by binding them to selected workspaces.
Proposed banking workspace binding matrix
	Dev	Test	Prod
banking_dev			
banking_test			
banking_prod			
Illustrative isolated bindings, not the default configuration or an actually deployed policy.
A catalog binding does not automatically grant access to its tables.

It establishes an additional workspace-level restriction.

Conceptually:
\[
CanRead =
WorkspaceBinding
\land USE\_CATALOG
\land USE\_SCHEMA
\land SELECT
\]

Even a user with SELECT can be denied access if the catalog is unavailable from the current workspace.

Read-only catalog bindings can also restrict write operations from particular workspaces.
4.4 Unity Catalog object hierarchy
Metastore
Catalog: banking_dev
bronze
Raw transactions

Landing volume



silver
Transactions

Accounts



gold
Daily reconciliation

Reporting views





The metastore also contains governance objects that do not fit directly into the catalog-schema-table hierarchy.
Metastore
│
├── Catalogs
│   └── Schemas
│       ├── Tables
│       ├── Views
│       ├── Volumes
│       ├── Functions
│       └── Other supported objects
│
├── Storage credentials
├── External locations
├── Connections
├── Shares
├── Recipients
└── Other governance securables


These additional objects support cloud access, federation, sharing and other platform capabilities.
4.5 Three-level namespace
The standard Unity Catalog namespace is:
catalog.schema.object


For example:
SELECT *
FROM banking_dev.silver.transactions;


banking_dev
Catalog

silver
Schema

transactions
Table


Logical object identifier independent of the physical storage URI.
The metastore name is not normally part of the SQL three-level identifier.
4.6 Internal metadata resolution
Consider:
SELECT transaction_id, amount
FROM banking_dev.silver.transactions
WHERE currency = 'SGD';


Conceptually, the execution engine must perform several operations.

This is a conceptual dependency sequence. Actual authorization, analysis, metadata retrieval and planning may be interleaved or cached by the platform.

Unity Catalog's complete proprietary metadata service implementation is not publicly exposed. We should not invent its internal database engine, indexing structures, replication algorithms or consistency protocols.
4.7 Metadata lookup versus physical file scanning
Suppose a Delta table contains 100 million rows.

Resolving the table name does not require scanning those 100 million rows.

The following are separate operations:
\[
T_{query} =
T_{metadata}
+T_{planning}
+T_{execution}
+T_{result}
\]

For a very small query, metadata resolution and planning may represent a substantial portion of latency.

For a large analytical query, physical scanning, joins, shuffling and aggregation may dominate.

This distinction connects directly to our Lesson 10 compute-performance investigation methodology.
5. Detailed technical explanation
5.1 Catalogs
A catalog is the highest ordinary data-object namespace within a Unity Catalog metastore.

It provides a useful boundary for:
- Business domains.
- Deployment environments.
- Data ownership.
- Workspace isolation.
- Managed storage configuration.
- Privilege administration.
Environment-oriented organization
banking_dev
banking_test
banking_prod


Domain-oriented organization
payments
customer
treasury
risk
finance


Combined organization
payments_prod
customer_prod
treasury_prod
risk_prod
finance_prod


There is no single universally correct catalog naming strategy.

For our learning capstone, an environment-oriented catalog with Bronze, Silver and Gold schemas is sufficiently clear.

For a large enterprise, separate domain catalogs may provide stronger ownership and isolation boundaries.
SQL operations
SHOW CATALOGS;


CREATE CATALOG IF NOT EXISTS banking_dev
COMMENT 'Synthetic banking lakehouse development';


DESCRIBE CATALOG EXTENDED banking_dev;


USE CATALOG banking_dev;


Creating a catalog requires appropriate privileges and a usable managed storage configuration if managed objects will be created inside it.

In Free Edition, we can instead use the existing writable workspace catalog.
5.2 Schemas
A schema is a namespace inside a catalog.

It is sometimes called a database in Spark terminology.
CREATE SCHEMA IF NOT EXISTS banking_dev.bronze;
CREATE SCHEMA IF NOT EXISTS banking_dev.silver;
CREATE SCHEMA IF NOT EXISTS banking_dev.gold;


Schemas provide organization and privilege inheritance boundaries.
SHOW SCHEMAS IN banking_dev;


DESCRIBE SCHEMA EXTENDED banking_dev.silver;


USE SCHEMA banking_dev.silver;


Schema versus table schema
These two meanings must be distinguished.
Term	Meaning
Unity Catalog schema	Namespace containing tables, views and other objects
Table schema	Column definitions and data types
PySpark StructType	Programmatic representation of a dataset schema
Schema evolution	Changes to a dataset's structural definition
For example:
banking_dev.silver


is a namespace.

Whereas:
transaction_id STRING
amount DECIMAL(18,4)
currency STRING
posted_at TIMESTAMP


is a table schema.
5.3 Name resolution and session context
Databricks supports fully qualified, partially qualified and unqualified identifiers.
Identifier	Resolution
banking_dev.silver.transactions	Explicit catalog and schema
silver.transactions	Current catalog
transactions	Current catalog and schema, subject to temporary-object resolution
Inspect the current context:
SELECT
    CURRENT_USER() AS execution_identity,
    CURRENT_CATALOG() AS active_catalog,
    CURRENT_SCHEMA() AS active_schema;


Set it explicitly:
USE CATALOG banking_dev;
USE SCHEMA silver;


Now:
SELECT * FROM transactions;


can resolve to:
SELECT * FROM banking_dev.silver.transactions;


assuming no applicable temporary object shadows the name.
Production risk
Consider two tables:
banking_dev.silver.transactions
banking_prod.silver.transactions


A notebook containing:
DELETE FROM transactions
WHERE business_date = DATE '2026-12-25';


could affect the wrong environment if its session context is incorrect.

For production pipelines, prefer explicitly qualified names or validated environment parameters.
5.4 Tables
A table is a registered tabular data asset.

It has:
- A logical name.
- A set of columns.
- Data types.
- A storage format.
- An ownership model.
- An authorization model.
- A physical storage relationship.
Example managed Delta table
CREATE TABLE IF NOT EXISTS banking_dev.silver.transactions
(
    transaction_id STRING NOT NULL,
    account_id STRING NOT NULL,
    business_date DATE NOT NULL,
    currency STRING NOT NULL,
    amount DECIMAL(18,4) NOT NULL,
    direction STRING NOT NULL,
    posted_at TIMESTAMP NOT NULL
)
USING DELTA
COMMENT 'Validated synthetic banking transactions';


Unity Catalog manages the registered object.

Delta Lake manages transactional state and the underlying table format.
Important distinction
Not every Unity Catalog table is a Delta table.

Unity Catalog also supports other table formats and specialized table types. For our banking engineering curriculum, managed Delta tables will be the primary implementation.
5.5 Managed tables
A managed table is one for which Unity Catalog controls the storage placement and lifecycle, in addition to governance.
CREATE TABLE banking_dev.silver.managed_example
(
    transaction_id STRING,
    amount DECIMAL(18,4)
)
USING DELTA;


Notice that no LOCATION clause is provided.

Unity Catalog determines the managed storage location.
banking_dev.silver.managed_example
Unity Catalog managed storage resolution
Schema → catalog → metastore fallback
 System-generated table directory

 _delta_log/

 part-....parquet

 part-....parquet



Applications should access the table through its registered name rather than hardcoding the internal storage directory.
5.6 External tables
An external table is registered in Unity Catalog but uses an explicitly designated storage location.

Azure enterprise example:
CREATE TABLE banking_dev.bronze.external_transactions
(
    transaction_id STRING,
    account_id STRING,
    amount STRING,
    currency STRING
)
USING JSON
LOCATION
'abfss://landing@bankstorage.dfs.core.windows.net/transactions/';


The path must be authorized through a suitable Unity Catalog external location.

This example assumes that the required Azure resources and permissions already exist. It is not a runnable Free Edition configuration.
Registering an existing Delta table
CREATE TABLE banking_dev.silver.external_accounts
USING DELTA
LOCATION
'abfss://curated@bankstorage.dfs.core.windows.net/accounts/';


When registering an existing valid Delta table, the existing Delta transaction metadata supplies the table's structure.

Do not create conflicting registrations or overlapping storage layouts.
5.7 Managed versus external table lifecycle
Managed table
Registered metadata
Managed data files
After DROP TABLE
Metadata removed; data subject to managed recovery and deletion lifecycle



External table
Registered metadata
Externally managed files
After DROP TABLE
Metadata removed; underlying files remain




Characteristic	Managed table	External table
Unity Catalog governance	Yes	Yes
Storage location selected by	Unity Catalog	Authorized creator
File lifecycle managed by	Platform	External owner
Data remains after dropping registration	Subject to managed recovery and deletion	Yes
Delta format	Supported	Supported
Existing externally maintained datasets	Usually require migration	Can be registered
Recommended for new lakehouse tables	Generally yes	When external lifecycle is needed
Current documentation describes a default seven-day recovery period for dropped managed tables before permanent deletion. Do not treat that recovery window as a backup or regulatory retention policy. 

Microsoft Learn

5.8 Managed storage hierarchy
Managed storage can be configured at three levels:
Metastore managed storage
│
└── Catalog managed storage
    │
    └── Schema managed storage


When a new managed table or volume is created, the most specific configured location takes precedence.
\[
Location(o)=
\begin{cases}
L_s & \text{schema storage configured}\\
L_c & \text{otherwise catalog storage configured}\\
L_m & \text{otherwise metastore storage configured}
\end{cases}
\]

If no usable managed location exists, managed-object creation can fail.
Interactive managed storage resolution
Choose which levels have configured managed storage.[x] Metastore — regional managed root
[x] Catalog — banking development root
[ ] Schema — silver-specific root
Schema
Not configured
Catalog
Selected
Metastore
Configured
Resolution result
New managed object uses catalog-level storage.
This simulator models storage precedence, not actual cloud provisioning.
Managed storage is normally best configured at catalog level for clear isolation between business domains or environments. 

Microsoft Learn

Changing a managed storage root should not be assumed to relocate existing objects automatically.
5.9 Volumes
A Unity Catalog volume is a governed object for accessing files rather than querying them as a registered relational table.

A volume can contain:
- JSON files.
- CSV files.
- Parquet files.
- Images.
- Documents.
- Configuration files.
- Machine-learning artifacts.
- Supported application checkpoints.
A volume is not a relational table.
banking_dev.bronze.m01_fixtures


represents a volume.

Its file-access path is:
/Volumes/banking_dev/bronze/m01_fixtures/


Volume path decomposition
/Volumes

Unity Catalog volume filesystem namespace

/banking_dev

Catalog

/bronze

Schema

/m01_fixtures

Volume

/transactions.jsonl

File inside the volume


This is a logical governed file path, not a conventional local disk mount with unrestricted filesystem semantics.
5.10 Managed volumes
CREATE VOLUME IF NOT EXISTS
banking_dev.bronze.m01_fixtures
COMMENT 'Original M01 synthetic banking source fixtures';


Unity Catalog determines the underlying managed storage directory.

Files can be uploaded through Catalog Explorer or supported file APIs.
Python access
from pathlib import Path

path = Path(
    "/Volumes/banking_dev/bronze/"
    "m01_fixtures/transactions.jsonl"
)

print(path.exists())


Databricks utilities
dbutils.fs.ls(
    "/Volumes/banking_dev/bronze/m01_fixtures/"
)


Spark access
df = spark.read.json(
    "/Volumes/banking_dev/bronze/"
    "m01_fixtures/transactions.jsonl"
)


SQL access
SELECT *
FROM read_files(
    '/Volumes/banking_dev/bronze/m01_fixtures/transactions.jsonl',
    format => 'json'
);


Each interface is subject to its compute compatibility and Unity Catalog permissions.
5.11 External volumes
An external volume governs files in an existing authorized cloud storage path.
CREATE EXTERNAL VOLUME banking_dev.bronze.payment_landing
LOCATION
'abfss://landing@bankstorage.dfs.core.windows.net/payments/';


Applications can then access:
/Volumes/banking_dev/bronze/payment_landing/


The external volume provides a stable governed namespace even though the files physically reside in a separately managed cloud directory.
Managed versus external volumes
Characteristic	Managed volume	External volume
Storage placement	Unity Catalog	Explicit location
File lifecycle	Managed	External
Governed file access	Yes	Yes
Suitable for uploaded learning fixtures	Yes	Yes, with configured storage
Suitable for existing external landing zone	Usually not necessary	Yes
Dropping volume	Underlying files subject to managed deletion	Underlying files remain
Unity Catalog governs both types, but their physical lifecycle responsibilities differ. 

Microsoft Learn

5.12 Tables versus volumes
Table
Structured relational accessCurrency	Amount
SGD	100.00
USD	250.00
SELECT · MODIFY


Volume
Governed file access transactions.jsonl

 accounts.csv

 manifest.json

READ VOLUME · WRITE VOLUME



Our M01 files belong in a volume.

Our future validated transaction records belong in managed Delta tables.

The ingestion pipeline connects these two representations.

Avoid placing the physical files of registered tables inside volume directories. Unity Catalog enforces restrictions on overlapping managed, table and volume storage paths.
5.13 Views
A view is a registered logical query definition.
CREATE VIEW banking_dev.gold.sgd_transactions AS
SELECT
    transaction_id,
    business_date,
    amount
FROM banking_dev.silver.transactions
WHERE currency = 'SGD';


A conventional view does not independently persist the complete query result.

When queried, the engine evaluates its definition against the referenced data.

Materialized views are a different object type with managed result maintenance.
Banking security use case
A finance analyst might need:
business_date
currency
transaction_count
net_amount


but not:
customer_name
customer_identifier
account_number


A governed view can expose the required reporting projection without granting unrestricted access to all underlying columns.

However, a view does not protect data if the same analyst independently possesses broad access to the underlying tables.
5.14 Unity Catalog ownership
Every ordinary securable object has an owner.

An owner has administrative authority over the object, including applicable privilege management and lifecycle operations.

Example:
ALTER TABLE banking_dev.silver.transactions
OWNER TO `banking-data-engineering`;


This assumes that the named account-level group exists and the executing identity can transfer ownership.
Ownership versus data consumption
Role	Responsibility
Owner	Object administration
Reader	Authorized data consumption
Writer	Authorized data modification
MANAGE privilege holder	Delegated privilege administration
Metastore administrator	Metastore-level governance administration
Owning a parent object gives administrative authority over its hierarchy, but should not be confused with automatically receiving every data-access privilege on every child.

Similarly, MANAGE is not itself a SELECT grant.

For production, prefer durable ownership groups over individual employee accounts.
5.15 Unity Catalog privilege model
Unity Catalog uses privileges assigned to principals.

A principal may be:
- A user.
- An account-level group.
- A service principal.
A privilege is an authorized operation on a securable object.

A grant can be represented as:
\[
Grant=(Principal,Object,Privilege)
\]

For example:
\[
Grant=(finance\_readers, daily\_reconciliation, SELECT)
\]

Common privileges
Object	Important privileges
Metastore	CREATE CATALOG, CREATE STORAGE CREDENTIAL, CREATE EXTERNAL LOCATION
Catalog	USE CATALOG, CREATE SCHEMA, applicable inherited privileges
Schema	USE SCHEMA, CREATE TABLE, CREATE VOLUME
Table	SELECT, MODIFY
View	SELECT
Volume	READ VOLUME, WRITE VOLUME
External location	READ FILES, WRITE FILES, CREATE EXTERNAL TABLE, CREATE EXTERNAL VOLUME
Storage credential	CREATE EXTERNAL LOCATION
Supported securables	MANAGE, ALL PRIVILEGES where applicable
This is a selected foundational privilege list, not the exhaustive privilege reference for every Unity Catalog feature.
5.16 Privilege inheritance
Unity Catalog's modern privilege model supports inheritance from catalogs and schemas to applicable descendant objects.

For example:
GRANT SELECT
ON SCHEMA banking_dev.gold
TO `finance-readers`;


This can authorize access to applicable existing and future tables and views in the Gold schema, provided the principal also has the necessary usage privileges.
GRANT USE CATALOG
ON CATALOG banking_dev
TO `finance-readers`;

GRANT USE SCHEMA
ON SCHEMA banking_dev.gold
TO `finance-readers`;


banking_dev — USE CATALOG
gold — USE SCHEMA + SELECT
SELECT inherited by applicable descendants
daily_reconciliation


monthly_summary


future_report




Effective privilege model
For an ordinary privilege \(p\) that supports inheritance:
\[
Effective(p,u,o)=
Direct(p,u,o)
\lor GroupGrant(p,u,o)
\lor Inherited(p,u,o)
\]

This is a simplified grant-based model. Ownership, administrative capabilities, workspace bindings, fine-grained policies and other applicable controls must also be considered.

A REVOKE on a child object does not create a SQL Server-style explicit DENY that overrides a grant inherited from its parent.

To remove inherited access, modify the source grant or restructure the privilege boundary.
5.17 Required privileges for reading a table
For an ordinary direct table query:
SELECT *
FROM banking_dev.silver.transactions;


the reader normally needs:
USE CATALOG on banking_dev
USE SCHEMA on banking_dev.silver
SELECT on banking_dev.silver.transactions


Unity Catalog authorization simulator
Ordinary direct table access, assuming valid identity, compatible compute and functioning storage.[x] Catalog available from current workspace
[x] USE CATALOG
[x] USE SCHEMA
[ ] Effective SELECT privilege
Access denied

Missing requirement: SELECT
The privilege checks are conjunctive across the required object hierarchy.

A user with table-level SELECT alone is not necessarily able to query the table.
5.18 Volume authorization
To read an ordinary file in a volume, the principal normally requires:
USE CATALOG
USE SCHEMA
READ VOLUME


To write files, the principal needs the applicable WRITE VOLUME privilege in addition to the required parent usage privileges. Operations that read or list existing files also need READ VOLUME.

Example:
GRANT USE CATALOG
ON CATALOG banking_dev
TO `banking-ingestion`;

GRANT USE SCHEMA
ON SCHEMA banking_dev.bronze
TO `banking-ingestion`;

GRANT READ VOLUME, WRITE VOLUME
ON VOLUME banking_dev.bronze.m01_fixtures
TO `banking-ingestion`;


Table privileges and volume privileges are different.

SELECT on a table does not grant unrestricted access to files in a neighboring volume.
5.19 Storage credentials
A storage credential is a Unity Catalog securable representing a cloud authentication mechanism.

In Azure, it commonly references a managed identity associated with an Azure Databricks access connector.
Unity Catalog storage credential
banking_storage_credential
Azure Databricks access connector
Azure managed identity
Azure authorization
RBAC · applicable ACLs · network policies
Azure Data Lake Storage Gen2


A storage credential is not the same thing as a Databricks user password, personal access token or notebook secret.

It represents the cloud-side mechanism through which governed storage access can be authorized.

Using managed identities avoids embedding long-lived storage account secrets in notebooks. 

Microsoft Learn

5.20 External locations
An external location combines two components:
\[
ExternalLocation=(StorageURI,StorageCredential)
\]

Example:
Name:
banking_landing_location

Storage URI:
abfss://landing@bankstorage.dfs.core.windows.net/payments/

Credential:
banking_storage_credential


SQL example, assuming the credential already exists:
CREATE EXTERNAL LOCATION banking_landing_location
URL
'abfss://landing@bankstorage.dfs.core.windows.net/payments/'
WITH (STORAGE CREDENTIAL banking_storage_credential);


The location provides a governed storage-path boundary.

Multiple external locations may reference the same credential, although production designs should limit each cloud identity to the resources it actually needs.
Storage credential
Landing location
payments/External volume


Curated location
accounts/External table




The cloud credential authorizes storage access; the external location constrains and governs the associated path within Unity Catalog. 

Microsoft Learn

5.21 Storage path authorization
Consider:
External location:
abfss://landing@bankstorage.dfs.core.windows.net/payments/


Conceptually, this location covers descendant paths such as:
payments/2026/12/25/
payments/2026/12/26/
payments/archive/


It does not automatically cover unrelated paths such as:
customers/
treasury/
payments_backup/


The actual path-validation implementation is platform-managed.

A correct security design must reason about normalized path boundaries rather than naive string-prefix matching.

For example, payments_backup begins with the characters payments, but it is not a child directory of payments/.
5.22 Privileges for external object creation
Creating an external table typically requires:
USE CATALOG
USE SCHEMA
CREATE TABLE on the target schema
CREATE EXTERNAL TABLE on the external location


Creating an external volume typically requires:
USE CATALOG
USE SCHEMA
CREATE VOLUME on the target schema
CREATE EXTERNAL VOLUME on the external location


A consumer reading a registered table does not ordinarily need direct READ FILES access to its external location.

This separation allows the platform team to manage physical storage while data consumers operate through governed table names.
5.23 Identity and authorization flow
Consider a finance analyst querying a Gold table.

This diagram describes the logical authorization and credential-vending model, not a verified network trace.

Unity Catalog can facilitate authorized storage access without forcing every data block through the metadata service. 

Microsoft Learn

Three distinct identities
Identity	Purpose
Human user	Interactive workspace access
Job run-as identity	Automated workload authorization
Cloud storage identity	Physical cloud storage access
These identities must not be treated as interchangeable.

For production jobs, an appropriately scoped service principal is generally preferable to relying on a departing employee's personal identity.
5.24 Unity Catalog lineage
Lineage records relationships between supported upstream and downstream data assets.

Consider our future banking pipeline.
M01 source volume

bronze.transactions_raw
silver.transactions
gold.daily_reconciliation
Finance reporting dashboard
Proposed logical lineage. Actual captured lineage depends on supported operations, interfaces and platform capabilities.
Lineage helps answer:
- Which source produced this report?
- Which downstream tables depend on a changed column?
- Which notebook or job populated a table?
- Which business reports could be affected by a failed ingestion?
- Where might sensitive data have propagated?
Lineage is not equivalent to a complete financial audit trail.

Our M01 source hashes, batch identifiers, reconciliation controls and business rules remain necessary.
Additional governance considerations
Current Unity Catalog capabilities extend beyond ordinary grants to include attribute-based access control (ABAC), metadata discovery privileges and policy-based restrictions.

Our simplified authorization models focus on the foundational grant-based behavior. They are not complete evaluators of every current policy type.

Also note that ordinary metastore-level grants do not automatically inherit data access to every catalog. Certain metadata privileges have special inheritance behavior. 

Databricks on Google Cloud

6. Practical implementation — Establish our governed banking namespace
6.1 Reuse the actual M01 and Lesson 09 artifacts
I recovered the original archives from our previous lessons:
banking-m01.zip
Original banking fixtures, manifest, pipeline and regression tests

lesson09-banking-notebook.zip
Original parameterized notebook, Python reconciliation implementation and test evidence

The original Lesson 09 notebook already supports configurable Unity Catalog storage through these widgets:
dbutils.widgets.text("catalog", "workspace")
dbutils.widgets.text("schema", "lesson09")
dbutils.widgets.text("volume", "m01_fixtures")


Its storage path is constructed from validated parameters:
@property
def root(self):
    return f"/Volumes/{self.catalog}/{self.schema}/{self.volume}"


This means we can relocate the fixture into our new governed banking hierarchy without modifying the notebook's business logic.

That is a practical demonstration of namespace abstraction and storage-compute separation.
6.2 Actual verification results
I reran the existing Lesson 09 regression suite during this lesson.
Regression tests11/11
Actually executed and passed

Golden source fixture24,342 bytes
Original M01 file

Source identityIdentical
M01 and Lesson 09 source files

Expected reconciliation4 groups
100 original transactions


Actual SHA-256:
9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c


The M01 source file and the copy inside the Lesson 09 archive are byte-for-byte identical.

No replacement dataset was generated.
6.3 Proposed enterprise and Free Edition namespaces
We will use separate logical layouts for the learning environment and the eventual enterprise architecture.
Layer	Free Edition laboratory	Enterprise target
Catalog	workspace	banking_dev
Bronze schema	banking_bronze	bronze
Silver schema	banking_silver	silver
Gold schema	banking_gold	gold
Governance schema	banking_control	control
Fixture volume	m01_fixtures	m01_fixtures
The Free Edition layout avoids requiring a custom managed storage root.

The name workspace is our existing Lesson 09 default. Confirm that this catalog exists and is writable in your workspace before running the examples.
Proposed Free Edition hierarchy
workspace
│
├── lesson09
│   └── m01_fixtures
│       └── Original Lesson 09 volume — preserve
│
├── banking_bronze
│   ├── m01_fixtures                 [VOLUME]
│   └── transactions_raw             [TABLE]
│
├── banking_silver
│   └── transactions                 [TABLE]
│
├── banking_gold
│   └── daily_reconciliation         [TABLE]
│
└── banking_control
    └── reconciliation_runs          [TABLE]


We will preserve the original Lesson 09 objects rather than rename or delete them.

The new hierarchy establishes the foundation for future pipeline lessons.
6.4 Step 1 — Inspect the current workspace
Open a SQL notebook or the Databricks SQL editor.
SELECT
    CURRENT_USER() AS current_identity,
    CURRENT_CATALOG() AS current_catalog,
    CURRENT_SCHEMA() AS current_schema;


SHOW CATALOGS;


SHOW SCHEMAS IN workspace;


If workspace is unavailable, identify an existing writable Unity Catalog catalog and substitute its name consistently throughout the laboratory.
6.5 Step 2 — Create the banking schemas
CREATE SCHEMA IF NOT EXISTS workspace.banking_bronze
COMMENT 'Synthetic banking source and raw ingestion';

CREATE SCHEMA IF NOT EXISTS workspace.banking_silver
COMMENT 'Validated and standardized banking records';

CREATE SCHEMA IF NOT EXISTS workspace.banking_gold
COMMENT 'Reconciled banking business outputs';

CREATE SCHEMA IF NOT EXISTS workspace.banking_control
COMMENT 'Pipeline controls and reconciliation evidence';


Inspect the results:
SHOW SCHEMAS IN workspace;


DESCRIBE SCHEMA EXTENDED workspace.banking_bronze;


These are proposed SQL operations for your workspace. They have not been executed against a live Databricks metastore from this conversation.
6.6 Step 3 — Create the governed source volume
CREATE VOLUME IF NOT EXISTS
workspace.banking_bronze.m01_fixtures
COMMENT 'Original immutable-by-convention M01 learning fixtures';


Inspect:
SHOW VOLUMES IN workspace.banking_bronze;


DESCRIBE VOLUME
workspace.banking_bronze.m01_fixtures;


The expected volume path is:
/Volumes/workspace/banking_bronze/m01_fixtures/


The description says immutable-by-convention because creating a volume does not automatically enforce write-once retention.

Real immutability requires appropriate storage policies, restricted write permissions and operational controls.
6.7 Step 4 — Upload the original M01 fixtures
Extract banking-m01.zip locally.

Use Catalog Explorer to upload the original baseline fixtures/source/transactions.jsonl into the root of the new volume.

Recommended file layout:
m01_fixtures/
│
├── transactions.jsonl
├── manifest.json
│
├── reference/
│   ├── accounts.csv
│   ├── customers.csv
│   ├── products.csv
│   ├── branches.csv
│   └── exchange_rates.jsonl
│
├── normal/
│   └── transactions.jsonl
│
└── batches/
    ├── arrival_date=2026-12-25/
    ├── arrival_date=2026-12-26/
    └── arrival_date=2026-12-27/


The baseline file must remain at the volume root because the original Lesson 09 notebook expects that location.

Do not replace it with the 20,000-row normal dataset or one of the incremental batches.
6.8 Step 5 — Verify the uploaded source
Run this Python notebook cell.
from pathlib import Path
from hashlib import sha256

ROOT = Path(
    "/Volumes/workspace/banking_bronze/m01_fixtures"
)

source = ROOT / "transactions.jsonl"

EXPECTED_SHA256 = (
    "9be95ceaa1eba598a3c572ad1416f2c831"
    "16a08e115311f2afafcea4012b1f5c"
)

payload = source.read_bytes()

actual_sha256 = sha256(payload).hexdigest()

assert actual_sha256 == EXPECTED_SHA256
assert len(payload.splitlines()) == 100

print({
    "path": str(source),
    "bytes": len(payload),
    "rows": len(payload.splitlines()),
    "sha256": actual_sha256,
    "status": "PASS"
})


Expected:
bytes: 24342
rows: 100
status: PASS


The expected values are based on actual local inspection of the original archive.

The volume-based execution remains to be performed in your workspace.
6.9 Step 6 — Reuse the original Lesson 09 notebook
Open the original lesson09_banking_reconcile.py notebook.

Change its widget values to:
Parameter	Value
catalog	workspace
schema	banking_bronze
volume	m01_fixtures
start_date	2026-12-25
end_date	2026-12-26
currency	ALL
The original notebook will resolve:
/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl


rather than:
/Volumes/workspace/lesson09/m01_fixtures/transactions.jsonl


No financial transformation changes are required.
Expected reconciliation result
Business date	Currency	Count	Net amount
2026-12-25	SGD	25	115.0000
2026-12-25	USD	25	'-140.0000
2026-12-26	SGD	25	365.0000
2026-12-26	USD	25	'-390.0000
The result must match the original M01 control totals exactly.

This establishes a useful invariant:
\[
Reconcile(Source,OldNamespace)
=
Reconcile(Source,NewNamespace)
\]

provided the source bytes and business parameters remain unchanged.
6.10 Step 7 — Create the Bronze table
The Bronze layer will preserve source attributes with minimal transformation.
CREATE TABLE IF NOT EXISTS
workspace.banking_bronze.transactions_raw
(
    transaction_id STRING,
    account_id STRING,
    amount STRING,
    currency STRING,
    direction STRING,
    event_at STRING,
    posted_at STRING,
    operation STRING,
    source_version BIGINT,
    status STRING
)
USING DELTA
COMMENT 'Raw transaction attributes from the M01 fixture';


Why is amount a string here?

Because the Bronze layer is intended to retain the original source representation before controlled validation and conversion.

Our Silver layer will use explicit decimal types.

This Bronze table preserves source fields, but it is not a byte-exact archive of the original JSONL. The volume remains the authoritative source fixture for hash verification.
6.11 Step 8 — Create the Silver table
CREATE TABLE IF NOT EXISTS
workspace.banking_silver.transactions
(
    transaction_id STRING NOT NULL,
    account_id STRING NOT NULL,
    business_date DATE NOT NULL,
    currency STRING NOT NULL,
    amount DECIMAL(18,4) NOT NULL,
    direction STRING NOT NULL,
    signed_amount DECIMAL(18,4) NOT NULL,
    event_at TIMESTAMP,
    posted_at TIMESTAMP NOT NULL,
    source_version BIGINT NOT NULL,
    status STRING NOT NULL
)
USING DELTA
COMMENT 'Validated banking transactions';


Silver will eventually enforce:
- Transaction identity validation.
- Duplicate handling.
- Monetary precision.
- Timezone normalization.
- Supported transaction directions.
- Transaction status semantics.
- Source-version ordering.
For this lesson, we establish the governed table definition. Full CDC, validation and replay-safe ingestion are deferred to their dedicated engineering lessons.
6.12 Step 9 — Create the Gold table
CREATE TABLE IF NOT EXISTS
workspace.banking_gold.daily_reconciliation
(
    business_date DATE NOT NULL,
    currency STRING NOT NULL,
    transaction_count BIGINT NOT NULL,
    net_amount DECIMAL(28,4) NOT NULL
)
USING DELTA
COMMENT 'Daily currency-specific financial reconciliation';


The Gold table represents the business reporting grain:
\[
Grain=(BusinessDate,Currency)
\]

There should be at most one current reconciliation row per date and currency under our proposed snapshot semantics.

A table definition alone does not enforce that business invariant. The future pipeline must validate and maintain it.
6.13 Step 10 — Create the control table
CREATE TABLE IF NOT EXISTS
workspace.banking_control.reconciliation_runs
(
    run_id STRING NOT NULL,
    source_sha256 STRING NOT NULL,
    start_date DATE NOT NULL,
    end_date DATE NOT NULL,
    currency_filter STRING NOT NULL,
    input_row_count BIGINT,
    output_group_count BIGINT,
    run_status STRING NOT NULL,
    completed_at TIMESTAMP
)
USING DELTA
COMMENT 'Financial reconciliation execution evidence';


This is a proposed foundational control table.

It is not yet an immutable regulatory audit log or a complete operational state machine.

Future lessons will introduce idempotent run identifiers, failure handling, transaction boundaries and durable execution evidence.
6.14 Step 11 — Inspect registered metadata
SHOW TABLES IN workspace.banking_bronze;
SHOW TABLES IN workspace.banking_silver;
SHOW TABLES IN workspace.banking_gold;
SHOW TABLES IN workspace.banking_control;


Inspect one table:
DESCRIBE TABLE EXTENDED
workspace.banking_silver.transactions;


Inspect its Delta details:
DESCRIBE DETAIL
workspace.banking_silver.transactions;


Inspect transaction history:
DESCRIBE HISTORY
workspace.banking_silver.transactions;


These commands answer different questions.
Command	Information
SHOW TABLES	Registered table names
DESCRIBE TABLE	Columns and data types
DESCRIBE TABLE EXTENDED	Additional registered metadata
DESCRIBE DETAIL	Delta table details and physical statistics
DESCRIBE HISTORY	Delta transaction history
SHOW GRANTS	Privilege information
Do not confuse Delta transaction history with the complete history of every Unity Catalog permission change.
7. Execution flows, metadata investigation and engineering mathematics
7.1 Table creation sequence
This is a conceptual sequence of responsibilities, not a guarantee of the exact internal transaction ordering.
7.2 Querying a registered table
df = spark.table(
    "workspace.banking_silver.transactions"
)


Conceptually:
spark.table(name)
       │
       ▼
Resolve registered table
       │
       ▼
Authorize access
       │
       ▼
Construct logical relation
       │
       ▼
Action triggers execution
       │
       ▼
Read required Delta snapshot


Spark DataFrames are generally lazily evaluated.

However, some metadata operations and validation may occur before an action, depending on the API and execution environment.
7.3 Querying files in a volume
df = spark.read.json(
    "/Volumes/workspace/banking_bronze/"
    "m01_fixtures/transactions.jsonl"
)


Conceptually:
Resolve volume namespace
       │
       ▼
Validate volume access
       │
       ▼
Resolve underlying file location
       │
       ▼
Interpret JSON data
       │
       ▼
Construct DataFrame


Unlike a registered Delta table, a collection of JSON files does not inherently provide a transactional table snapshot.

This is one reason we will ingest the source files into Delta tables.
7.4 Metadata discovery through INFORMATION_SCHEMA
Unity Catalog provides relational metadata views.

Example:
SELECT
    table_catalog,
    table_schema,
    table_name,
    table_type,
    data_source_format
FROM workspace.information_schema.tables
WHERE table_schema IN
(
    'banking_bronze',
    'banking_silver',
    'banking_gold',
    'banking_control'
)
ORDER BY
    table_schema,
    table_name;


Inspect columns:
SELECT
    table_catalog,
    table_schema,
    table_name,
    column_name,
    ordinal_position,
    data_type,
    is_nullable
FROM workspace.information_schema.columns
WHERE table_schema = 'banking_silver'
  AND table_name = 'transactions'
ORDER BY ordinal_position;


Inspect volumes:
SELECT *
FROM workspace.information_schema.volumes
WHERE volume_schema = 'banking_bronze';


Information schema results are affected by metadata visibility and authorization.

An object missing from a user's metadata query does not necessarily mean it does not exist.
7.5 Privilege inheritance and administration complexity
Suppose a bank has:
- 12 departments.
- 50 analysts per department.
- 200 reporting tables.
A naive user-by-table grant model could require:
\[
12\times50\times200=120,000
\]

individual grant relationships if every analyst needs access to all 200 tables.

Using departmental groups and schema-level inheritance, the corresponding data-access grant count could be reduced to:
\[
12\times1=12
\]

plus group memberships and required usage privileges.
035,00070,000105,000140,000Individual table grantsDepartment groups













This is an illustrative administration-complexity calculation.

It does not mean schema-level access is always appropriate. Broad inheritance can expose future objects that were not originally intended for those users.

The privilege boundary must align with the data classification boundary.
7.6 Access-control blast radius
Assume a Gold schema contains 40 tables and a Silver schema contains 160 tables.

Granting a finance group SELECT at catalog level could expose up to:
\[
40+160=200
\]

tables, assuming the necessary usage privileges are also available.

Granting only at Gold schema level limits the intended data-access scope to:
\[
40
\]

The reduction in this simplified accessible-object count is:
\[
1-\frac{40}{200}=80\%
\]

The calculation demonstrates why privilege placement matters.

It is not a measure of actual security risk, since the sensitivity of each table also matters.
7.7 Governance dependency graph
We can model our proposed object dependencies as a directed graph.
\[
G=(V,E)
\]

Where:
- \(V\) represents data assets.
- \(E\) represents dependencies from source to consumer.
For our initial pipeline:
Source volume
    → Bronze table
    → Silver table
    → Gold table
    → Finance dashboard


If a Bronze schema change occurs, the potentially affected downstream objects are the reachable vertices.

A graph traversal can identify this dependency set in:
\[
O(|V|+|E|)
\]

for a conventional adjacency-list graph.

This is a useful engineering model for lineage impact analysis, not a claim about the internal implementation of Unity Catalog lineage services.
Standalone Python illustration
from collections import deque

dependencies = {
    "m01_fixtures": ["transactions_raw"],
    "transactions_raw": ["transactions"],
    "transactions": ["daily_reconciliation"],
    "daily_reconciliation": ["finance_dashboard"],
    "finance_dashboard": []
}

def downstream_assets(source):
    visited = {source}
    queue = deque([source])
    affected = []

    while queue:
        current = queue.popleft()

        for child in dependencies.get(current, []):
            if child not in visited:
                visited.add(child)
                affected.append(child)
                queue.append(child)

    return affected

print(downstream_assets("transactions_raw"))


Expected:
[
    'transactions',
    'daily_reconciliation',
    'finance_dashboard'
]


The dependency graph is our proposed architecture. It is not retrieved live lineage metadata.
8. Comparisons — Unity Catalog, Hive Metastore, DBFS and SQL Server
8.1 Unity Catalog versus Hive Metastore
Before Unity Catalog, Databricks commonly used a workspace-local Hive Metastore.

Hive Metastore originated in the Apache Hive ecosystem and provides metadata services for databases, tables, partitions and storage descriptors.
Traditional Hive Metastore architecture
Workspace A
Spark compute
Hive Metastore


Workspace B
Spark compute
Hive Metastore



Shared or separate cloud storage
Illustrative legacy workspace-local metastore configuration.
Unity Catalog architecture
Workspace A

Workspace B


Shared Unity Catalog metastore
Central governance and metadata
Governed cloud storage

8.2 Comprehensive comparison
Characteristic	Legacy Hive Metastore	Unity Catalog
Typical governance scope	Workspace	Account and regional metastore
Traditional namespace	Database.table	Catalog.schema.table
Cross-workspace governance	Requires additional architecture	Native shared governance
Account-level identity integration	Limited legacy model	Integrated
Fine-grained privileges	Legacy table access controls	Centralized privilege model
Privilege inheritance	Legacy behavior	Modern hierarchical model
Governed volumes	No	Yes
Storage credentials	Not equivalent	Native securables
External locations	Not equivalent	Native securables
Workspace-catalog bindings	No	Yes
Centralized lineage	Limited legacy capabilities	Supported
Managed Delta tables	Supported	Supported
External tables	Supported	Supported
Recommended for new projects	No	Yes
Hive Metastore is a metadata system, not inherently an insecure technology. The distinction concerns the governance capabilities and deployment model provided by the Databricks integrations.
8.3 The hive_metastore namespace
In compatible Databricks workspaces, legacy tables may be exposed through:
SELECT *
FROM hive_metastore.default.transactions;


This provides a three-part compatibility namespace for legacy assets.

However, the presence of three identifier components does not make the underlying object a native Unity Catalog table.

Compare:
-- Legacy object
hive_metastore.default.transactions


-- Unity Catalog object
banking_dev.silver.transactions


Their governance, storage and lifecycle characteristics may differ.

Free Edition does not support legacy Databricks features, so this section is primarily architectural knowledge.
8.4 Hive Metastore migration strategy
A proposed enterprise migration should proceed through controlled stages.

Possible migration mechanisms include supported SYNC operations, cloning, migration tooling or controlled data copying.

The correct mechanism depends on the existing table type, storage location, format and supported migration capabilities.

For banking workloads, migration acceptance must include exact financial controls, not merely successful table registration.
8.5 What is DBFS?
DBFS stands for Databricks File System.

Historically, Databricks provided filesystem-style abstractions over cloud object storage.

Examples:
dbfs:/FileStore/
dbfs:/mnt/
dbfs:/user/hive/warehouse/


These paths are frequently encountered in older Databricks tutorials.

It is important to distinguish the DBFS filesystem abstraction from two deprecated legacy features:
- DBFS root.
- DBFS mounts.
Modern Databricks engineering should prefer Unity Catalog tables and volumes for governed data access.
8.6 Legacy DBFS mounts
Historically, engineers could mount external cloud storage and access it through a convenient path.
dbfs:/mnt/banking/


Conceptually:
Notebook
    │
    ▼
DBFS mount
    │
    ▼
Cloud storage credentials
    │
    ▼
Cloud storage directory


This model often depended on separately managed credentials and mount-level access arrangements.

A mount path does not automatically establish Unity Catalog object-level governance.

We will not create new legacy mounts in our banking capstone.
8.7 Modern volume-based access
The modern alternative for file-oriented workloads is:
/Volumes/workspace/banking_bronze/m01_fixtures/


Legacy approach
Notebook
DBFS mount
Cloud files


Governed approach
Notebook
Unity Catalog volume
Governed cloud files



Migration examples
Legacy path	Proposed modern equivalent
dbfs:/FileStore/transactions.json	/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl
dbfs:/mnt/banking/raw/	Governed external landing volume
dbfs:/mnt/banking/checkpoints/	Dedicated governed checkpoint location
hive_metastore.default.transactions	banking_dev.silver.transactions
These are proposed migration mappings, not automatic aliases.

Migrating a path requires moving or registering the appropriate data and configuring authorization.
8.8 SQL Server versus Unity Catalog
Your database engineering background provides a useful foundation for understanding Unity Catalog, particularly database namespaces, metadata catalogs and hierarchical authorization.

However, the architectures are not identical.
SQL Server namespace
SQL Server instance
│
└── Database
    └── Schema
        └── Table


Example:
BankingDB.dbo.Transactions


Databricks namespace
Unity Catalog metastore
│
└── Catalog
    └── Schema
        └── Table


Example:
banking_prod.silver.transactions


SQL Server
SQL Server instance
BankingDB
dbo
Transactions


Databricks
Unity Catalog metastore
banking_prod
silver
transactions



This is a namespace analogy, not a physical architecture equivalence.
8.9 Detailed SQL Server comparison
Concept	SQL Server	Unity Catalog / Databricks
Highest ordinary data namespace	Database	Catalog
Logical object grouping	Schema	Schema
Registered relational object	Table	Table
Logical query object	View	View
Physical storage	Database files and associated storage	Cloud object storage
Transaction metadata	Database transaction log	Delta transaction log for Delta tables
Central metadata	System catalogs	Unity Catalog
File-oriented governed object	No direct equivalent	Volume
Identity	Login, database user, external identity	Account user, group, service principal
Authorization grouping	Database roles	Account-level groups
Object administration	Ownership and permissions	Ownership and MANAGE
Explicit negative permissions	SQL Server DENY	Different Unity Catalog policy semantics
External storage integration	External data sources and credentials	Storage credentials and external locations
Compute	Database engine instance/service	Independent compute endpoints
Cross-workspace governance	No direct equivalent	Shared metastore
8.10 SQL Server permissions versus Unity Catalog grants
SQL Server example:
GRANT SELECT
ON SCHEMA::Finance
TO FinanceReaders;


Unity Catalog equivalent in purpose:
GRANT USE CATALOG
ON CATALOG banking_prod
TO `finance-readers`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.gold
TO `finance-readers`;

GRANT SELECT
ON SCHEMA banking_prod.gold
TO `finance-readers`;


Both examples simplify access management through a namespace-level grant.

However, their permission-resolution algorithms differ.

In particular, do not assume that SQL Server's DENY, ownership chaining or CONTROL permission semantics translate directly into Unity Catalog.
8.11 SQL Server system catalogs versus Unity Catalog metadata
SQL Server:
SELECT
    s.name AS schema_name,
    t.name AS table_name
FROM sys.tables AS t
JOIN sys.schemas AS s
    ON t.schema_id = s.schema_id;


Databricks:
SELECT
    table_catalog,
    table_schema,
    table_name
FROM workspace.information_schema.tables
WHERE table_schema = 'banking_silver';


Both query metadata rather than scanning all underlying business records.

The visibility of metadata is subject to the respective platform's authorization model.
8.12 SQL Server external tables versus Unity Catalog external tables
SQL Server supports external data integration through features such as PolyBase and external data sources, depending on version and deployment.

The conceptual correspondence is:
SQL Server external data source
        +
Database scoped credential
        +
External table


versus:
Unity Catalog storage credential
        +
External location
        +
External table


The architectures differ in credential handling, supported formats, query execution and governance.

The important common principle is separating logical relational access from the underlying external storage location.
9. Enterprise banking governance architecture
9.1 Proposed production catalog strategy
For our eventual enterprise banking capstone, we will begin with environment isolation.
Metastore
│
├── banking_dev
│   ├── bronze
│   ├── silver
│   ├── gold
│   └── control
│
├── banking_test
│   ├── bronze
│   ├── silver
│   ├── gold
│   └── control
│
└── banking_prod
    ├── bronze
    ├── silver
    ├── gold
    ├── control
    └── restricted


The restricted schema represents a proposed boundary for sensitive data assets.

For a larger organization, we may eventually separate customer, payment, risk and treasury domains into independent catalogs.
9.2 Enterprise data-flow architecture
Core banking

Payment systems

Reference data


External landing volume
Incoming files · source hashes · batch identifiers
Bronze — raw ingestion
Source records · ingestion metadata · original representations
Silver — validated banking data
Deduplication · CDC · monetary types · business dates
Gold — financial products
Reconciliation · reporting · approved business aggregates
Finance

Risk

Compliance


Control and governance
Unity Catalog · execution evidence · access auditing · lineage · reconciliation controls

Bronze, Silver and Gold are architectural conventions. Unity Catalog does not automatically enforce medallion-layer semantics merely because schemas have those names.
9.3 Data classification model
Classification	Banking examples	Proposed access
Public	Public exchange-rate reference	Approved broad access
Internal	Operational aggregate metrics	Authorized employees
Confidential	Transaction-level financial data	Restricted business groups
Highly restricted	Customer identifiers, sensitive account details	Explicit need-to-know
Security-sensitive	Credentials and security configuration	Specialized administrators
Data classification should influence:
- Catalog and schema boundaries.
- Group membership.
- Data masking.
- Row filtering.
- Retention.
- Export restrictions.
- Workspace bindings.
- Monitoring and auditing.
Unity Catalog is a technical governance mechanism. It does not independently establish compliance with Singapore PDPA, MAS requirements or other applicable regulations.
9.4 Proposed role-based access matrix
Role	Landing	Bronze	Silver	Gold	Control
Ingestion job	RW	RW	—	—	W
Silver job	—	R	RW	—	W
Gold job	—	—	R	RW	W
Finance analyst	—	—	—	R	—
Auditor	—	—	—	R	R
Data steward	—	R	R	R	R
R = read; W = intended write; RW = read and write; — = no intended access. Actual SQL privileges must be mapped to supported operation semantics.
For example, Unity Catalog MODIFY is broader than an append-only permission. A proposed write-only or append-only role cannot necessarily be implemented using a single ordinary table grant.

Additional application and operational controls may be necessary.
9.5 Example production grants
Assume these account-level principals already exist:
banking-ingestion
banking-silver-jobs
banking-gold-jobs
banking-finance-readers
banking-auditors


Silver transformation identity
GRANT USE CATALOG
ON CATALOG banking_prod
TO `banking-silver-jobs`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.bronze
TO `banking-silver-jobs`;

GRANT SELECT
ON TABLE banking_prod.bronze.transactions_raw
TO `banking-silver-jobs`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.silver
TO `banking-silver-jobs`;

GRANT SELECT, MODIFY
ON TABLE banking_prod.silver.transactions
TO `banking-silver-jobs`;


Gold reconciliation identity
GRANT USE CATALOG
ON CATALOG banking_prod
TO `banking-gold-jobs`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.silver
TO `banking-gold-jobs`;

GRANT SELECT
ON TABLE banking_prod.silver.transactions
TO `banking-gold-jobs`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.gold
TO `banking-gold-jobs`;

GRANT SELECT, MODIFY
ON TABLE banking_prod.gold.daily_reconciliation
TO `banking-gold-jobs`;


Finance reader
GRANT USE CATALOG
ON CATALOG banking_prod
TO `banking-finance-readers`;

GRANT USE SCHEMA
ON SCHEMA banking_prod.gold
TO `banking-finance-readers`;

GRANT SELECT
ON TABLE banking_prod.gold.daily_reconciliation
TO `banking-finance-readers`;


These examples deliberately use table-level data grants to minimize access scope.

They are proposed production configurations and have not been applied.
9.6 Separation of duties
Consider three responsibilities:
Data producer
    └── Creates and transforms data

Data steward
    └── Classifies data and manages governance

Data consumer
    └── Reads approved data products


For a sensitive production environment, avoid allowing one ordinary workload identity to:
- Modify financial records.
- Approve its own access.
- Modify the associated audit evidence.
- Grant itself unrestricted storage access.
- Delete the underlying source files.
Administrative break-glass procedures should be separately controlled and audited.
9.7 Row filtering and column masking
Unity Catalog supports additional fine-grained security mechanisms.

For example, a regional analyst may only need transactions associated with an authorized region.

Conceptually:
\[
VisibleRows(u)=
\{r\in Transactions\mid AuthorizedRegion(u,r)\}
\]

A column-masking policy might expose:
Account identifier: ********1234


instead of the complete account identifier.
Illustrative source recordAccount	Region	Amount
ACCT00001234	SG	500.00
ACCT00005678	EU	700.00
Region filtering + account masking
Illustrative authorized resultAccount	Region	Amount
********1234	SG	500.00
We will investigate the implementation, performance implications and security semantics of these policies in the dedicated governance and security lessons.
9.8 Financial correctness and access governance
A financial reconciliation should never aggregate different currencies into an economically meaningless total.

Our original M01 baseline contains:
Currency	Transactions	Net amount
SGD	50	480.0000 SGD
USD	50	'-530.0000 USD
The calculation:
\[
480-530=-50
\]

is arithmetically valid but is not a meaningful consolidated monetary amount because the operands represent different currencies.

The Gold schema therefore preserves currency as part of the reporting grain.

Unity Catalog organizes and secures this data model, while the reconciliation pipeline enforces its financial semantics.
9.9 Audit and lineage evidence
A proposed production investigation should correlate several independent evidence sources.
Evidence	Question answered
Unity Catalog grants	Who is authorized?
Audit events	Who performed an operation?
Query history	Which query executed?
Job history	Which workflow attempt ran?
Delta history	Which table transaction committed?
Data lineage	Which assets depend on the data?
Source SHA-256	Which source bytes were processed?
Reconciliation controls	Were financial results correct?
Git commit	Which code version executed?
No single evidence source answers all these questions.

A defensible banking audit architecture combines them using durable execution identifiers and controlled retention.
10. Hands-on laboratories and actual execution evidence
10.1 Free Edition capabilities and restrictions
Databricks Free Edition provides a suitable environment for foundational Unity Catalog exercises, but it is not a full enterprise governance deployment.

Current documented limitations include one workspace and one metastore, no account console or account-level API access, restricted administrative capabilities and no custom workspace storage locations. 

Databricks on AWS

Laboratory	Free Edition
Inspect existing catalogs	Supported
Create schemas in writable catalog	Supported, subject to permissions
Create managed Delta tables	Supported
Create managed volumes	Supported
Upload synthetic fixtures	Supported
Read volume files with PySpark	Supported
Query managed tables using SQL	Supported
Inspect object metadata	Supported
Reuse Lesson 09 notebook	Supported
Multi-workspace metastore assignment	Enterprise-only
Azure access connector configuration	Enterprise exercise
Custom cloud storage governance	Not required for our Free Edition labs
Enterprise identity provisioning	Restricted
Legacy DBFS mounts	Unsupported legacy feature
Use synthetic M01 data only. Free Edition is not intended for production banking workloads.
Laboratory 1 — Explore Unity Catalog
Open Catalog in the Databricks workspace sidebar.

Inspect:
Catalog Explorer
    └── Existing writable catalog
        ├── Schemas
        ├── Tables
        └── Volumes






10









The screenshots are interface references. Your workspace may use a different UI version.

Run:
SHOW CATALOGS;


SELECT
    CURRENT_USER(),
    CURRENT_CATALOG(),
    CURRENT_SCHEMA();


Record the catalog that you will use for the remaining exercises.
Laboratory 2 — Establish the governed banking hierarchy
Execute the schema, volume and table definitions from Section 6.

Expected new objects:
Object type	Count
Schemas	4
Managed volumes	1
Managed Delta tables	4
This count excludes any previously existing objects and system schemas.

Inspect each object through Catalog Explorer.

The four managed tables should initially be empty if this is their first creation.

Do not assume that CREATE IF NOT EXISTS validates the schema of an already existing table. Inspect existing definitions before reusing them.
Laboratory 3 — Upload and verify the original M01 source
For convenience, I have retained the original archive:

Download original M01 banking fixtures

Upload the baseline source file into:
/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl


Then execute:
from pathlib import Path
from hashlib import sha256

root = Path(
    "/Volumes/workspace/banking_bronze/m01_fixtures"
)

data = (root / "transactions.jsonl").read_bytes()

print("Bytes:", len(data))
print("Rows:", len(data.splitlines()))
print("SHA-256:", sha256(data).hexdigest())


Expected:
Bytes: 24342
Rows: 100
SHA-256:
9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c


The source file is verified against the original artifact rather than regenerated.
Laboratory 4 — Execute Lesson 09 against the new namespace
Download original Lesson 09 banking notebook

Open the original notebook and change only its widget values.
Lesson 09 parameter configuration
catalog	workspace
schema	banking_bronze
volume	m01_fixtures
start_date	2026-12-25
end_date	2026-12-26
currency	ALL
 Copy parameter configuration
Run all notebook cells.

Expected:
Status: PASS
Transactions: 100
Reconciliation groups: 4


Actual local namespace portability test
I executed the original Lesson 09 Python reconciliation implementation using both the old and new namespace parameters.
from banking_reconcile import Params, reconcile
from pathlib import Path

payload = Path(
    "fixtures/source/transactions.jsonl"
).read_bytes()

old = Params(
    "2026-12-25",
    "2026-12-26",
    "ALL",
    "workspace",
    "lesson09",
    "m01_fixtures"
)

new = Params(
    "2026-12-25",
    "2026-12-26",
    "ALL",
    "workspace",
    "banking_bronze",
    "m01_fixtures"
)

assert old.root != new.root

assert reconcile(payload, old) == reconcile(payload, new)

print("PASS: namespace-independent reconciliation")


Actual verified results:
Parameter configuration	Result
Original Lesson 09 namespace	PASS
New Bronze namespace	PASS
Equality of reconciliation results	PASS
This proves that the local reconciliation logic is independent of the namespace parameters when supplied identical source bytes.

It does not prove that the new cloud volume exists or that its Unity Catalog permissions are correctly configured. Those require the live laboratory.
Laboratory 5 — Inspect table and volume differences
Run:
DESCRIBE TABLE EXTENDED
workspace.banking_bronze.transactions_raw;


Then:
DESCRIBE VOLUME
workspace.banking_bronze.m01_fixtures;


Compare the returned metadata.

Next, query the volume file directly:
SELECT COUNT(*) AS source_rows
FROM read_files(
    '/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl',
    format => 'json'
);


Expected:
100


Query the newly created Bronze table:
SELECT COUNT(*) AS bronze_rows
FROM workspace.banking_bronze.transactions_raw;


Expected for a newly created, unpopulated table:
0


The difference is intentional.

Uploading files into a volume does not automatically insert records into a neighboring table.
Laboratory 6 — Populate isolated managed demonstration tables
We have established the future banking hierarchy, but we also need practical experience writing managed tables.

To avoid prematurely populating our future production-style Bronze, Silver and Gold tables, use a separate laboratory schema.
Create the laboratory schema
CREATE SCHEMA IF NOT EXISTS workspace.banking_lab11;


Create a managed demonstration table
CREATE TABLE IF NOT EXISTS
workspace.banking_lab11.transactions_demo
USING DELTA
AS
SELECT
    transaction_id,
    account_id,
    CAST(amount AS STRING) AS amount,
    currency,
    direction,
    posted_at
FROM read_files(
    '/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl',
    format => 'json',
    schema => 'transaction_id STRING,
               account_id STRING,
               amount STRING,
               currency STRING,
               direction STRING,
               event_at STRING,
               posted_at STRING,
               operation STRING,
               source_version BIGINT,
               status STRING'
);


Verify:
SELECT
    COUNT(*) AS total_rows,
    COUNT(DISTINCT transaction_id) AS distinct_transactions
FROM workspace.banking_lab11.transactions_demo;


Expected for a fresh laboratory table:
Metric	Expected
Total rows	100
Distinct transaction IDs	100
Inspect physical and logical metadata
DESCRIBE DETAIL
workspace.banking_lab11.transactions_demo;


Observe the available fields, including:
format
id
name
location
numFiles
sizeInBytes
partitionColumns
properties


The table identifier and storage location are different metadata attributes.

Do not directly manipulate files at the managed storage location.
Laboratory 7 — Create a governed reconciliation view
Establish the session timezone:
SET TIME ZONE 'UTC';


Create a view:
CREATE OR REPLACE VIEW
workspace.banking_lab11.reconciliation_demo
AS
SELECT
    TO_DATE(
        FROM_UTC_TIMESTAMP(
            TO_TIMESTAMP(posted_at),
            'Asia/Singapore'
        )
    ) AS business_date,

    currency,

    COUNT(*) AS transaction_count,

    SUM(
        CASE
            WHEN direction = 'CREDIT'
                THEN CAST(amount AS DECIMAL(18,4))

            WHEN direction = 'DEBIT'
                THEN -CAST(amount AS DECIMAL(18,4))
        END
    ) AS net_amount

FROM workspace.banking_lab11.transactions_demo

GROUP BY
    TO_DATE(
        FROM_UTC_TIMESTAMP(
            TO_TIMESTAMP(posted_at),
            'Asia/Singapore'
        )
    ),
    currency;


Query the view with the session timezone explicitly set to UTC:
SELECT *
FROM workspace.banking_lab11.reconciliation_demo
ORDER BY business_date, currency;


Expected:
Date	Currency	Count	Net amount
2026-12-25	SGD	25	115.0000
2026-12-25	USD	25	'-140.0000
2026-12-26	SGD	25	365.0000
2026-12-26	USD	25	'-390.0000
This view is deliberately restricted to the verified baseline fixture.

It is not yet a production-quality validation pipeline for arbitrary transaction inputs.
Inspect lineage
Open the view in Catalog Explorer and inspect its available lineage information.

The expected logical dependency is:
transactions_demo
reconciliation_demo

Actual captured lineage must be inspected after executing the relevant workload.
Laboratory 8 — Inspect privileges
Run:
SHOW GRANTS
ON CATALOG workspace;


SHOW GRANTS
ON SCHEMA workspace.banking_bronze;


SHOW GRANTS
ON VOLUME workspace.banking_bronze.m01_fixtures;


SHOW GRANTS
ON TABLE workspace.banking_lab11.transactions_demo;


Inspect:
- Principal.
- Privilege type.
- Object type.
- Object name.
- Available inherited permissions.
- Object owner.
The information visible to you depends on your authorization.

If your Free Edition workspace does not provide a suitable separate test identity, do not attempt to prove access denial using only your administrator account.

An administrator's successful query is not evidence that a restricted user can execute the same query.
Laboratory 9 — Managed table lifecycle
Create a disposable table containing synthetic values only.
CREATE TABLE workspace.banking_lab11.lifecycle_demo
USING DELTA
AS
SELECT
    1 AS id,
    'synthetic' AS description;


Inspect:
DESCRIBE DETAIL
workspace.banking_lab11.lifecycle_demo;


Query:
SELECT *
FROM workspace.banking_lab11.lifecycle_demo;


After confirming that this is the disposable demonstration table:
DROP TABLE workspace.banking_lab11.lifecycle_demo;


Inspect the remaining registered tables:
SHOW TABLES IN workspace.banking_lab11;


Where supported and within the applicable recovery period, investigate:
UNDROP TABLE workspace.banking_lab11.lifecycle_demo;


The experiment demonstrates registered-object lifecycle behavior.

It does not demonstrate immediate physical deletion of every underlying file.

Never run this experiment against the original M01 volume or future banking production tables.
Laboratory 10 — Enterprise-only external location architecture
This laboratory is a proposed Azure enterprise exercise, not a Free Edition requirement.
1

Provision authorized ADLS Gen2 storage

2

Create Azure Databricks access connector

3

Assign scoped cloud storage permissions

4

Register Unity Catalog storage credential

5

Create external location

6

Create external landing volume

7

Grant access to workload identity

8

Validate authorized and unauthorized access


The target volume could be:
CREATE EXTERNAL VOLUME
banking_dev.bronze.payment_landing
LOCATION
'abfss://landing@bankstorage.dfs.core.windows.net/payments/';


Validate both positive and negative authorization cases using appropriately configured identities.

No Azure storage account, managed identity or external location has been provisioned as part of this lesson.
10.2 Actual execution evidence
Original M01 archive recovered
Existing synthetic banking fixtures preserved

Original Lesson 09 notebook inspected
Existing parameterized volume path verified

11 regression tests passed
Actual local execution — 0.015 seconds

Source fixture identity verified
24,342 bytes and identical SHA-256

Namespace portability verified locally
Original and new parameters produced identical financial results

Unity Catalog object creation
SQL supplied; live workspace execution pending

Cloud authorization and lineage
Requires actual workspace and test identities


The original M01 and Lesson 09 artifacts remain unchanged.

I have not fabricated catalog identifiers, physical storage locations, live permission-test results or captured lineage records.
11. Troubleshooting, anti-patterns and production best practices
11.1 Unity Catalog troubleshooting matrix
Symptom	Possible cause	Investigation
Catalog not found	Wrong name, workspace binding or visibility	SHOW CATALOGS
Schema not found	Wrong catalog or schema	SHOW SCHEMAS
Table not found	Wrong namespace or inaccessible object	Fully qualified name and metadata
Permission denied	Missing parent usage or object privilege	SHOW GRANTS
Volume file not found	Incorrect path or missing upload	DESCRIBE VOLUME, file listing
Cannot create table	Missing CREATE TABLE or managed storage	Schema permissions and storage
Cannot create volume	Missing CREATE VOLUME or managed storage	Schema permissions and storage
External location failure	Invalid credential, cloud IAM or network	Credential validation
Storage path overlap	Conflicting registered paths	Inspect external locations and objects
Unsupported operation	Compute or access-mode limitation	Runtime and serverless compatibility
Wrong reconciliation totals	Wrong fixture, timezone or financial conversion	Hash and M01 controls
Metadata differs from external files	External metadata modification	Supported metadata synchronization
Missing lineage	Unsupported operation or visibility restriction	Execution interface and lineage settings
11.2 Permission troubleshooting decision tree
Do not solve a permission error by automatically granting ALL PRIVILEGES or exposing unrestricted cloud credentials.

Identify the missing authorization boundary.
11.3 Anti-pattern — Hardcoded cloud paths
Poor design:
df = spark.read.format("delta").load(
    "abfss://curated@bankstorage.dfs.core.windows.net/transactions"
)


Preferred for a registered table:
df = spark.table(
    "banking_prod.silver.transactions"
)


For governed non-tabular files:
df = spark.read.json(
    "/Volumes/banking_prod/bronze/payment_landing/"
)


This separates business logic from physical storage placement.
11.4 Anti-pattern — Excessive catalog-level grants
GRANT ALL PRIVILEGES
ON CATALOG banking_prod
TO `finance-readers`;


This is inappropriate for a group that only requires a reconciliation report.

Prefer the minimum parent usage privileges and the necessary table or view SELECT.

Also note that ALL PRIVILEGES does not necessarily include every specialized administrative or external-access privilege.
11.5 Anti-pattern — Personal ownership of production objects
Poor ownership model:
Owner: individual.employee


Preferred:
Owner: banking-data-engineering-owners


Group-based ownership provides continuity when employees change roles or leave the organization.

Ownership groups must themselves be tightly controlled.
11.6 Anti-pattern — Mixing environments in one unrestricted schema
banking.transactions_dev
banking.transactions_test
banking.transactions_prod


Naming suffixes alone do not create a security boundary.

Separate catalogs or schemas, appropriate grants, workspace bindings and cloud storage isolation provide stronger controls.
11.7 Anti-pattern — Direct cloud access to managed storage
Granting users independent storage access to Unity Catalog managed table files can undermine:
- Object-level authorization.
- Audit attribution.
- Storage lifecycle management.
- Data consistency.
- Fine-grained security policies.
Managed storage should be accessed through supported governed interfaces.
11.8 Anti-pattern — Treating volumes as transactional tables
Writing multiple JSON files into a volume does not automatically provide:
- Atomic multi-file commits.
- Snapshot isolation.
- Transactional deduplication.
- Delta transaction history.
- Table constraints.
Use volumes for file-oriented data and managed Delta tables for transactional tabular processing.
11.9 Anti-pattern — Confusing governance with correctness
A correctly authorized pipeline can still:
- Duplicate transactions.
- Misinterpret debit and credit directions.
- Use floating-point monetary arithmetic.
- Assign the wrong business date.
- Apply stale exchange rates.
- Produce incorrect regulatory reports.
Unity Catalog does not automatically prevent these business-logic errors.

Our M01 controls remain mandatory.
11.10 Anti-pattern — Uncontrolled schema deletion
Avoid routine use of:
DROP SCHEMA banking_prod.silver CASCADE;


Cascading deletion can affect many dependent objects and managed storage lifecycles.

Production deletion requires dependency analysis, explicit approval, recovery planning and retention validation.
11.11 Production governance readiness checklist
Enterprise Unity Catalog readiness
0/16

[ ] Catalog strategy aligned with environment and business domain
[ ] Workspace bindings reviewed
[ ] Managed storage isolation configured
[ ] Cloud storage identities use least privilege
[ ] Direct storage bypass paths restricted
[ ] Account-level groups and service principals defined
[ ] Production ownership assigned to controlled groups
[ ] Parent usage privileges and object grants validated
[ ] Sensitive data classification completed
[ ] Fine-grained policies reviewed where required
[ ] Source retention and deletion policies established
[ ] Financial reconciliation controls verified
[ ] Lineage and audit evidence available
[ ] Runtime and compute access compatibility verified
[ ] Disaster recovery and metadata recovery procedures documented
[ ] Access recertification and change approval process established
Production readiness checklist, not evidence that our Free Edition environment satisfies enterprise banking controls.
12. Key takeaways, official references and next lesson
12.1 Essential engineering principles
Concept	Essential understanding
Unity Catalog	Centralized metadata and governance
Metastore	Top-level regional governance container
Workspace	Development and execution environment
Workspace binding	Additional restriction on where assets can be accessed
Catalog	Highest ordinary data namespace
Schema	Logical object grouping and privilege boundary
Table	Registered tabular data asset
Managed table	Platform-managed storage placement and lifecycle
External table	Governed metadata with externally managed storage
Volume	Governed file-oriented storage object
Managed volume	Platform-managed file storage lifecycle
External volume	Governed existing external file location
Storage credential	Cloud authentication mechanism
External location	Governed storage URI and credential relationship
Ownership	Object administration responsibility
Privilege inheritance	Applicable grants propagate through object hierarchy
Lineage	Supported upstream and downstream dependency evidence
DBFS mounts	Legacy storage access mechanism
Medallion architecture	Logical data-processing and quality layers
The most important mental model from this lesson is:
Unity Catalog
Who can access which registered data?
Delta Lake
Which transactional table state is valid?
Spark and Photon
How should the computation execute?
Cloud object storage
Where are the physical data files persisted?
Four complementary responsibilities within the lakehouse architecture.
12.2 Certification relevance
Lesson 11 develops the foundations relevant to Databricks Data Engineer Associate topics involving:
Topic	Coverage
Unity Catalog object hierarchy	Detailed
Three-level namespaces	Detailed
Managed and external tables	Detailed
Volumes	Detailed
Data access privileges	Detailed
Storage integration	Detailed
Data discovery and governance	Detailed
Table creation and inspection	Practical
Legacy versus modern storage access	Detailed
Our additional treatment of cloud identities, privilege blast radius, lineage dependency graphs, banking isolation and separation of duties extends beyond basic certification preparation.

As agreed in our roadmap, engineering fundamentals remain the priority.
12.3 Official references
Unity Catalog architecture
Official reference	Focus
Unity Catalog overview	Architecture and governance
Manage Unity Catalog metastores	Regional metastores and configuration
Unity Catalog securable objects	Object hierarchy
Workspace-catalog binding	Workspace isolation
Unity Catalog best practices	Enterprise design
Tables, volumes and storage
Official reference	Focus
Managed versus external assets	Storage lifecycle
Managed storage locations	Storage hierarchy
Connect to cloud object storage	Credentials and locations
Connect Azure Data Lake Storage	Azure integration
External locations SQL reference	External location configuration
Unity Catalog volumes	Governed file storage
Delta Lake documentation	Transactional table storage
Security and governance
Official reference	Focus
Unity Catalog permissions model	Privilege inheritance and ownership
Manage Unity Catalog privileges	GRANT, REVOKE and SHOW GRANTS
Data lineage	Dependency tracking
DBFS documentation	Legacy filesystem considerations
Free Edition limitations	Learning environment constraints
Data Engineer Associate certification	Certification objectives
12.4 Lesson 11 completion checklist
Lesson 11 progress
15/20

[x] Unity Catalog architecture and metastore relationships
[x] Workspace assignments and catalog bindings
[x] Catalogs, schemas and three-level namespaces
[x] Managed and external tables
[x] Managed and external volumes
[x] Metadata and physical storage separation
[x] Ownership, privileges and inheritance
[x] Storage credentials and external locations
[x] Identity and authorization flows
[x] Hive Metastore, DBFS and legacy mounts
[x] SQL Server architecture comparisons
[x] Enterprise banking governance design
[x] Recover and verify original M01 artifacts
[x] Rerun original Lesson 09 regression suite
[x] Verify namespace portability locally
[ ] Create governed banking schemas in Databricks
[ ] Create and populate M01 source volume
[ ] Run Lesson 09 against new governed volume
[ ] Create managed tables and demonstration view
[ ] Inspect actual privileges and lineage

12.5 Banking capstone implementation status
Component	Status
Original M01 fixtures	Verified
Original Lesson 09 notebook	Preserved
Existing regression tests	11/11 passed
Namespace portability	Locally verified
Free Edition banking hierarchy	Designed
Bronze table definitions	SQL supplied
Silver table definitions	SQL supplied
Gold table definitions	SQL supplied
Control table definition	SQL supplied
Actual Unity Catalog deployment	Pending
Enterprise cloud storage integration	Proposed
Full medallion pipelines	Future lessons
The design decisions made in this lesson were to use the existing workspace catalog for Free Edition, introduce dedicated banking schemas, preserve the original Lesson 09 volume, and isolate experimental writes in banking_lab11.

These choices avoid modifying our existing banking artifacts and prepare a clean foundation for subsequent ingestion and transformation lessons.

The principal execution limitation remains the absence of an accessible live Databricks workspace in this conversation. All cloud SQL, authorization and lineage experiments must therefore be completed in your environment.
Next lesson
Lesson 12 — Databricks Platform Foundations Integration & Milestone M02
Phase 02 learning progressionLesson 07 — Databricks platform fundamentals
Theory covered

Lesson 08 — Platform architecture
Theory covered

Lesson 09 — Workspace, notebooks and development
Theory covered

Lesson 10 — Compute, runtime and cost models
Theory covered

Lesson 11 — Unity Catalog fundamentals
Theory covered

12

Lesson 12 — Platform integration and M02
Next lesson


The next lesson will consolidate the platform foundations into a reproducible banking development environment and prepare Milestone M02 — Databricks Platform Foundations.

We will connect workspace organization, notebooks, compute selection, governed storage, parameterized execution, financial controls, metadata inspection and operational evidence.
Reusable Lesson 12 prompt
Start Lesson 12 — Databricks Platform Foundations Integration & Milestone M02.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard.

Teach me in full technical detail, consolidating Lessons 07–11, including Databricks platform architecture, workspace organization, notebook development, Git integration, parameterized execution, classic and serverless compute selection, SQL warehouses, Databricks Runtime, Unity Catalog governance, managed tables, volumes, identity and authorization, storage-compute separation, execution diagnostics and cost-aware engineering.

Reuse our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 10 compute experiments and Lesson 11 governed banking hierarchy. Implement a reproducible end-to-end banking platform foundations laboratory, including source integrity verification, exact financial reconciliation, metadata inspection, execution evidence, regression testing, enterprise architecture diagrams and practical Free Edition laboratories.

Complete Milestone M02 — Databricks Platform Foundations. Distinguish actual implementation and execution results from conceptual architecture and pending cloud experiments. No knowledge assessment.
 Copy Lesson 12 prompt
