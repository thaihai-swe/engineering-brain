Lesson 09 — Workspace, Notebooks, Git Folders & Databricks Utilities
Databricks Data Engineering Master Roadmap v2.0
Phase 02
Lesson 09 / 80

Databricks Platform Foundations
Roadmap position

11.25%

Previous milestoneM01 — Banking Data Engineering Fundamentals

Upcoming milestoneM02 — Databricks Platform Foundations

Recommended learning time8–12 hours

Learning approachEngineering fundamentals + hands-on implementation



In Lesson 08, we studied where Databricks executes workloads, how the control and compute planes interact, and how compute accesses governed cloud storage.

In Lesson 09, we move one level closer to the daily work of a data engineer:
- How engineers organize code inside a Databricks workspace.
- How notebook cells actually execute.
- How Python, SQL and Spark maintain state.
- How notebooks are parameterized and orchestrated.
- How data and code are stored differently.
- How Git, dependencies and execution environments make pipelines reproducible.
The central engineering principle of this lesson is:
A notebook should be treated as an executable software artifact, not merely an interactive document containing a collection of commands.

We will continue using the banking fixtures from M01 and build a reproducible, parameterized banking reconciliation notebook.
1. Learning objectives, prerequisites and certification mapping
1.1 Learning objectives
By the end of this lesson, you will understand the following engineering areas.
Area	Learning objective
Workspace	Understand object hierarchy, ownership and organization
Notebooks	Understand cells, execution contexts and notebook state
SparkSession	Understand the interface between user code and Spark
Language magics	Execute Python, SQL, Markdown and shell commands
Parameters	Build configurable and reusable notebooks
Databricks utilities	Work with files, widgets, secrets and notebook workflows
Storage	Differentiate workspace files, volumes and distributed storage
Dependencies	Manage reproducible Python environments
Git	Manage branches, commits, code reviews and deployments
Production engineering	Replace hidden interactive state with explicit execution contracts
Banking implementation	Reconcile transactions using the existing M01 fixtures
1.2 Prerequisites
This lesson builds directly on:
Previous lesson	Knowledge reused
Lesson 01	Modern data engineering ecosystem
Lesson 02	Batch and streaming data processing
Lesson 03	Lakehouse architecture
Lesson 04	Cloud object storage
Lesson 05	Data file formats
Lesson 06	Incremental processing, reconciliation and idempotency
Lesson 07	Databricks platform components
Lesson 08	Control plane, compute plane, storage and identity
We also assume foundational knowledge of Python, SQL and Git commands.
1.3 Certification mapping
Following our master roadmap, Lesson 09 contributes principally to domains D1 and D5.
Roadmap domain	Relevant concepts
D1 — Databricks platform	Workspace, notebooks, utilities and platform capabilities
D5 — Productionizing data pipelines	Parameterization, reproducibility, Git integration and notebook execution
Some concepts, particularly notebook state management and dependency isolation, go beyond the minimum Associate certification requirements. They are essential for developing reliable production pipelines.

As usual, the certification is a secondary objective. Understanding how the platform behaves is our primary objective.
2. Fundamental concepts: The Databricks development environment
2.1 What is a Databricks workspace?
A Databricks workspace is a collaborative environment in which users develop, configure, execute and manage data workloads.

It is not simply:
- A database server.
- A Spark cluster.
- An object storage container.
- A Git repository.
- A notebook editor.
Instead, it integrates these capabilities into a managed development and operational environment.
Databricks Workspace
Development, collaboration and workload management
Development
Notebooks · Python · SQL · Git

Orchestration
Jobs · Tasks · Schedules

Compute
Serverless · Classic · SQL warehouses

Governance
Unity Catalog · Permissions · Lineage


Persistent data and storage
Delta tables · ADLS · S3 · GCS · Unity Catalog volumes

An important distinction from Lesson 08 is that the workspace provides the interface and manages objects, while the selected compute environment performs the actual data processing.
2.2 Workspace objects
Object	Responsibility
Folder	Organize workspace assets
Notebook	Interactive executable document
Workspace file	Source code, configuration or supporting file
Git folder	Workspace working copy linked to a Git repository
SQL query	Saved SQL statement
Dashboard	Data visualization and reporting
Job	Definition of an executable workflow
Pipeline	Managed data processing definition
Compute resource	Execution capacity
Secret scope	Controlled access to secret values
Not all resources are members of the ordinary workspace file hierarchy. Jobs, compute resources, secret scopes and Unity Catalog objects have their own management interfaces, APIs and permission models.
2.3 Enterprise workspace hierarchy
A banking organization might organize its development workspace as follows.
Workspace
│
├── Users
│   ├── engineer-a@bank.example
│   │   ├── experiments
│   │   └── learning
│   └── engineer-b@bank.example
│
├── Shared
│   ├── engineering-standards
│   ├── operational-runbooks
│   └── training
│
└── Git folders
    ├── payments-engineering
    │   ├── notebooks
    │   ├── src
    │   ├── tests
    │   └── deployment
    │
    ├── customer-data-platform
    ├── financial-reconciliation
    └── regulatory-reporting


This is a proposed organizational convention rather than a compulsory Databricks hierarchy. Git folders can themselves reside in permitted workspace locations.

A corresponding Unity Catalog structure is different:
Unity Catalog
│
├── banking_dev
│   ├── bronze
│   ├── silver
│   ├── gold
│   └── landing
│       └── source_files (volume)
│
├── banking_test
│   ├── bronze
│   ├── silver
│   └── gold
│
└── banking_prod
    ├── bronze
    ├── silver
    ├── gold
    └── audit


Two independent namespaces
Workspace namespace	Unity Catalog namespace
Organizes code and workspace assets	Organizes governed data assets
/Workspace/Shared/banking	banking_dev.silver.transactions
Notebooks, Python files, Git folders	Tables, views, volumes and functions
Workspace object permissions	Unity Catalog privileges
Used for development	Used for persistent data access
A notebook residing in a production-named workspace folder does not automatically acquire permission to production tables.

Similarly, permission to query a table does not automatically grant permission to modify the notebook that queries it.

These are separate authorization boundaries.
2.4 What is a notebook?
A notebook is a document containing executable commands and supporting content.
Banking Reconciliation Notebook
│
├── Cell 01: Documentation
├── Cell 02: Parameters
├── Cell 03: Imports
├── Cell 04: Source data validation
├── Cell 05: DataFrame transformations
├── Cell 06: SQL reconciliation
└── Cell 07: Final execution report


A notebook typically consists of:
- Source code.
- Cell boundaries.
- Language information.
- Documentation.
- Optional outputs and visualizations, depending on format and export options.
- Execution settings and associated metadata.
However, a notebook file is not a serialized copy of all objects in its running Python process.

Saving a notebook does not necessarily save its Python variables, Spark caches, temporary views or live execution state.
2.5 Notebook versus script
Capability	Notebook	Python script
Interactive cell execution	Yes	Normally no
Inline visualizations	Yes	Requires additional tooling
Markdown documentation	Native support	Usually comments or separate documents
Arbitrary execution order	Possible	Normally sequential
Hidden session state	Easy to introduce	Usually less likely
Automated unit testing	Possible	Straightforward
Reusable business logic	Possible	Preferable
Production entry point	Supported	Supported
A good engineering architecture uses notebooks for exploration, orchestration and presentation, and reusable Python modules for complex business logic.
3. Why notebooks, source control and reproducibility matter
3.1 The hidden-state problem
Consider the following three notebook cells.

Cell 1:
minimum_amount = 1000


Cell 2:
transactions = spark.table("banking_dev.silver.transactions")


Cell 3:
large_transactions = transactions.filter(
    transactions.amount >= minimum_amount
)

display(large_transactions)


If we execute the cells sequentially, everything may work correctly.

However, imagine that an engineer subsequently changes Cell 1:
minimum_amount = 5000


But does not execute Cell 1 again.

The source code now says 5000, while the running Python session still contains 1000.
Notebook source5,000
Changed code, not executed


Live Python variable1,000
Previously executed value



Result: The notebook continues selecting transactions of 1,000 or greater, despite the visible code suggesting a threshold of 5,000.


This is particularly dangerous in banking systems, where thresholds influence financial reconciliation, fraud monitoring and regulatory reporting.

A successful notebook execution is therefore not sufficient evidence that a notebook is correct or reproducible.
3.2 Important execution properties
Property	Meaning
Repeatability	Running the same operation repeatedly produces consistent results
Reproducibility	Another engineer or environment can reconstruct the result from recorded inputs and code
Determinism	Identical inputs and execution conditions produce logically identical outputs
Idempotency	Repeated execution does not introduce unintended additional effects
Auditability	Inputs, parameters, code versions and output evidence can be identified
Portability	The workload does not depend unnecessarily on one user's session or workspace
A notebook can be deterministic but not idempotent.

For example:
result.write.mode("append").saveAsTable(
    "banking_dev.gold.daily_summary"
)


If result always contains the same 100 records, the transformation may be deterministic. But running the notebook twice could append 200 records in total.

We will study transactional solutions using Delta Lake later in the roadmap. For this lesson, our reconciliation notebook deliberately performs no persistent data writes.
3.3 Notebook maturity levels
01

Exploratory notebook
Interactive commands, manual inspection and rapid experimentation

02

Structured notebook
Documented sections, known inputs and consistent cell ordering

03

Parameterized notebook
Explicit dates, environments and other configurable inputs

04

Version-controlled notebook
Git commits, reusable modules and automated regression tests

05

Production workflow
Controlled identity, scheduling, audit records and approved deployment


Our banking implementation in Lesson 09 will target Level 4.

Lakeflow Jobs, production deployment and operational monitoring will be developed further in subsequent lessons.
4. Notebook execution architecture and internals
4.1 Logical architecture
When a user presses Run Cell, several components participate in executing the command.
Browser / Notebook editor
Source cell and execution request
Command submission
Databricks workspace services
Authentication, authorization, session and command coordination
Compute-side execution contextPython execution
Variables, functions, imports

SQL execution
Statements, session configuration


SparkSession / Spark service
Logical planning and distributed execution

Executor 1
Tasks

Executor 2
Tasks

Executor 3
Tasks


Governed persistent storage
Unity Catalog authorization and cloud object storage

This is a logical execution model, not a reverse-engineered diagram of Databricks proprietary notebook services. Service names, protocols, process boundaries and placement can vary by compute mode.
4.2 Classic Spark execution
In the conventional PySpark architecture, Python code communicates with the JVM-side Spark application through Py4J.
Notebook Python process
         │
         │ PySpark / Py4J
         ▼
Spark driver JVM
         │
         ├── SparkSession
         ├── Catalyst optimizer
         ├── DAG scheduler
         └── Task scheduler
                  │
        ┌─────────┴─────────┐
        ▼                   ▼
   Executor JVM        Executor JVM
        │                   │
   Python workers      Python workers
   (if needed)         (if needed)


The Python process is responsible for executing ordinary Python instructions. Spark distributed execution is initiated when the code invokes relevant Spark operations.

For example:
x = 100
y = 200
print(x + y)


This operation does not require thousands of CPU cores or distributed execution.

It runs within the Python execution environment.

By contrast:
spark.range(1_000_000).groupBy().sum("id").show()


This involves Spark query planning and processing, potentially across executors.

Not all Databricks classic compute configurations expose the conventional Py4J interface. Current standard-access compute configurations may use Spark Connect, as discussed next.
4.3 Spark Connect execution architecture
Databricks serverless compute uses Spark Connect rather than exposing the traditional Spark driver directly to Python code. Some standard compute configurations use it as well. 

Databricks on AWS+1

Client-side notebook environment

Python interpreter

PySpark DataFrame API

Unresolved logical plan

gRPC / Spark Connect protocol
Remote Spark server

Plan analysis and optimization

Physical planning and scheduling

Distributed task execution

Executors and persistent storage


The central difference is that the client builds a representation of the intended computation. Spark Connect communicates this representation to the remote Spark server.

This affects:
- When some query errors appear.
- How names and temporary objects are resolved.
- Which Spark internals can be accessed.
- Where Python functions execute.
- How DataFrames interact with the remote engine.
Serverless compute does not expose the general RDD and SparkContext APIs used in conventional Spark applications. Therefore, prefer the DataFrame and SQL APIs for Free Edition exercises.
Free Edition compatible
df = spark.range(100)

df.selectExpr("id", "id * 2 AS doubled").show()


Not portable to serverless
rdd = spark.sparkContext.parallelize([1, 2, 3])


We will study Spark's underlying RDD design later, while distinguishing conceptual internals from APIs available on Databricks serverless compute.
4.4 What is SparkSession?
SparkSession is the principal entry point for Spark SQL and DataFrame operations.

Inside an appropriately configured Databricks notebook, the variable spark is normally available automatically.
spark


You do not generally need to create a new Spark application manually.

The SparkSession interface provides access to:
# Read data
spark.read

# Execute SQL
spark.sql("SELECT 1 AS value")

# Create a distributed DataFrame
spark.range(100)

# Access catalog operations
spark.catalog

# Access supported session configuration
spark.conf

# Access streaming input APIs where supported
spark.readStream


A SparkSession should not be confused with:
- A Python variable namespace.
- A Databricks workspace.
- A complete physical compute cluster.
- A SQL Server database connection.
- A permanent application-level storage mechanism.
A session provides a logical context within which Spark operations are interpreted.
4.5 SparkSession internal responsibilities
SparkSession
│
├── Configuration
│   ├── Session timezone
│   ├── SQL behavior
│   └── Supported optimization settings
│
├── Catalog interface
│   ├── Current catalog
│   ├── Current schema
│   └── Temporary views
│
├── SQL interface
│   ├── Parsing
│   ├── Analysis
│   └── Query planning
│
└── DataFrame interface
    ├── Read
    ├── Transform
    ├── Aggregate
    └── Write


Some of these implementation responsibilities reside on the remote server rather than inside the client-side SparkSession object when using Spark Connect.
4.6 Lazy evaluation
Consider this code.
from pyspark.sql import functions as F

df = spark.range(1_000_000)

filtered = df.filter(F.col("id") >= 900_000)

result = filtered.agg(
    F.count("*").alias("row_count"),
    F.sum("id").alias("total")
)


The transformations describe the computation. They do not necessarily execute a complete distributed query immediately.
result.show()


An action requests the query result.
spark.range()

filter()

agg()


Constructing a logical computationAction: show()

Analyze → Optimize → Execute → Return results


Metadata retrieval and query analysis may occur at different times, depending on the API and execution mode.
Worked calculation
The range contains integers from 0 through 999,999.

The filter selects:
\[
900,000 \leq id \leq 999,999
\]

Number of selected rows:
\[
n=999,999-900,000+1=100,000
\]

Sum of an arithmetic sequence:
\[
S=\frac{n(a_1+a_n)}{2}
\]

\[
S=\frac{100,000(900,000+999,999)}{2}
\]

\[
S=94,999,950,000
\]

Expected output:
row_count	total
100,000	94,999,950,000
This is a mathematically derived expected Spark result, not a measured execution in our current local environment.
4.7 Driver-side versus distributed operations
Operation	Typical execution
x = 100	Python client/process
json.loads(text)	Python client/process
"open(""file.txt"").read()"	Local execution environment or supported filesystem mount
df.filter(...)	Constructs a Spark transformation
df.groupBy(...).sum(...)	Constructs distributed aggregation
df.count()	Spark action returning a scalar
df.collect()	Distributed execution followed by client-side collection
df.toPandas()	Distributed execution followed by local pandas materialization
Why collecting data is dangerous
Suppose a transaction dataset contains 50 million rows, with an average logical row size of 200 bytes.
\[
50,000,000 \times 200 = 10,000,000,000\text{ bytes}
\]

That is approximately 10 GB of logical data before accounting for Python objects, deserialization, Arrow buffers and other overhead.

Executing:
rows = transactions.collect()


could overwhelm the client process.

Instead:
transactions.groupBy("currency").count().show()


If there are five currencies, Spark may process all 50 million rows while returning only five aggregate records.

The correct engineering principle is to minimize the amount of data moved from distributed execution into local Python memory.
5. Detailed platform and engineering concepts
5.1 Notebook cells and language magics
A Databricks notebook has a default language. Individual cells can override that language using magic commands.
Magic command	Purpose
%python	Python code
%sql	SQL statements
%md	Markdown documentation
%scala	Scala, where supported
%r	R, where supported
%sh	Shell commands
%fs	Databricks filesystem utilities
%pip	Python dependency installation
%run	Inline execution of another notebook
Language and utility availability depends on the selected compute and runtime. Databricks documents that a cell magic must appear at the beginning of the cell; language interpreter state is not generally shared across languages. 

Databricks on AWS

Markdown cell
%md
# Banking Transactions

Purpose: Reconcile posted transactions by business date.

Source: M01 synthetic baseline fixture.

Timezone: Asia/Singapore.


Python cell
%python

currency = "SGD"

print(currency)


SQL cell
%sql

SELECT
    'SGD' AS currency,
    CAST(125.50 AS DECIMAL(18,4)) AS amount;


Shell cell
%sh

pwd
python --version
ls -la


The shell command executes in the notebook's available local execution environment, not automatically once per Spark executor.
Filesystem cell
%fs ls /Volumes/workspace/lesson09/m01_fixtures/


This is a convenient shorthand for invoking the filesystem utility.
5.2 Notebook state and variable lifetime
There are multiple kinds of state in a notebook environment.
Notebook document state
Source code, cell ordering, documentation and saved metadata

Python interpreter state
Variables, functions, imports and instantiated objects

Spark session state
Temporary views, configuration and resolution context

Persistent data state
Committed Delta tables, volume files and external storage


Python interpreter state
Cell 1:
balance = 100


Cell 2:
balance += 50

print(balance)


Executing Cell 2 repeatedly produces different results.
Cell 2 execution	balance
First	150
Second	200
Third	250
Fourth	300
080160240320Run 1Run 2Run 3Run 4













This result depends on previous session state.

A reproducible alternative would be:
def calculate_balance(opening_balance, movement):
    return opening_balance + movement

balance = calculate_balance(
    opening_balance=100,
    movement=50
)

print(balance)


Every call with identical inputs returns 150.
State lifetime comparison
State	Survives rerunning a cell?	Expected in a genuinely fresh session?
Python variable	Usually	No
Imported module	Usually	No
Python-side object	Usually	No
Spark temporary view	If session remains	No
Session-specific SQL setting	If session remains	Must be initialized again
Notebook source code	Yes	Yes
Git-committed code	Yes	Yes
Committed Delta table	Yes	Yes
Unity Catalog volume file	Yes	Yes
Notebook-scoped installed package	Within applicable session	Must be restored through environment/dependency configuration
Restarting the Python interpreter alone should not be assumed to reset every remote SQL or Spark execution context. For a reliable clean-run test, establish a fresh notebook session and explicitly initialize all required settings.
5.3 Python variables versus SQL objects
A Python DataFrame variable cannot simply be addressed as a SQL table.
payments = spark.createDataFrame(
    [
        ("SGD", 100),
        ("SGD", 200),
        ("USD", 300)
    ],
    ["currency", "amount"]
)


This defines a Python variable referencing a Spark DataFrame.

It does not automatically create a persistent table named payments.

To make the data available to SQL in a compatible notebook session:
payments.createOrReplaceTempView("payments_temp")


Then:
%sql

SELECT
    currency,
    SUM(amount) AS total_amount
FROM payments_temp
GROUP BY currency
ORDER BY currency;


Expected result:
currency	total_amount
SGD	300
USD	300
Python
payments variable
SQL
SELECT ...

Spark session catalog
Temporary view: payments_temp

Notice that it is the registered temporary relation—not the Python variable—that connects the Python and SQL execution models.
5.4 Temporary views versus persistent tables
Object	Persistence	Scope	Typical use
DataFrame variable	Temporary	Python process	Transformations
Temporary view	Temporary	Spark session	SQL interoperability
Global temporary view	Application-scoped where supported	Spark application	Specialized sharing
Persistent view	Persistent definition	Catalog/schema	Reusable SQL logic
Managed Delta table	Persistent	Catalog/schema	Governed datasets
External table	Persistent registration and external data	Catalog/schema	Externally managed storage
Do not rely on global temporary views for portable serverless workflows. Use governed persistent objects when different job tasks need to exchange substantial datasets.

Another subtlety is that registering a temporary view does not necessarily materialize the result. Subsequent queries may recompute the underlying plan or resolve objects at execution time.
5.5 Notebook parameterization
A production notebook should avoid embedding environment-specific and business-specific values throughout its code.
Poor implementation
df = spark.table("banking_prod.silver.transactions")

df = df.filter(
    "business_date = '2026-12-26' AND currency = 'SGD'"
)


Problems:
- Production environment hardcoded.
- Date hardcoded.
- Currency hardcoded.
- Reusing it for another date requires modifying source code.
- Automated jobs cannot easily provide alternative inputs.
Parameterized implementation
dbutils.widgets.text(
    "business_date",
    "2026-12-26"
)

dbutils.widgets.dropdown(
    "currency",
    "ALL",
    ["ALL", "SGD", "USD"]
)


Retrieve values:
business_date = dbutils.widgets.get("business_date")
currency = dbutils.widgets.get("currency")


Validate the business date:
from datetime import date

parsed_date = date.fromisoformat(business_date)

if parsed_date.isoformat() != business_date:
    raise ValueError("Expected YYYY-MM-DD")


Use typed DataFrame expressions:
from pyspark.sql import functions as F

df = spark.table("banking_dev.silver.transactions")

df = df.filter(
    F.col("business_date") == F.lit(parsed_date)
)

if currency != "ALL":
    df = df.filter(F.col("currency") == F.lit(currency))


The transformation now has an explicit input contract.
5.6 Databricks widgets
Widgets expose configurable inputs to notebook users and job executions.

There are four principal widget types.
Interactive widget demonstration
This illustrates Databricks-style parameter behavior; it is not connected to a live Databricks workspace.Text widget — business_date
Dropdown — currencyALLCombobox-style selection — data layer
Multiselect — input formats[ ] CSV
[x] JSON
[x] Parquet
[ ] Avro
Parameters received by notebook code{
  "business_date": "2026-12-26",
  "currency": "ALL",
  "layer": "silver",
  "formats": "JSON,Parquet"
}

 Copy parameters
Widget API examples
dbutils.widgets.text(
    "business_date",
    "2026-12-26",
    "Business Date"
)

dbutils.widgets.dropdown(
    "currency",
    "SGD",
    ["SGD", "USD", "ALL"],
    "Currency"
)

dbutils.widgets.combobox(
    "layer",
    "silver",
    ["bronze", "silver", "gold"],
    "Data Layer"
)

dbutils.widgets.multiselect(
    "formats",
    "JSON",
    ["CSV", "JSON", "Parquet", "Avro"],
    "Input Formats"
)


Retrieve values:
currency = dbutils.widgets.get("currency")


For supported runtimes, retrieve all widget inputs:
parameters = dbutils.widgets.getAll()


Remove a widget:
dbutils.widgets.remove("formats")


Remove all widgets:
dbutils.widgets.removeAll()


When removing and recreating widgets, perform these operations in separate cells.
The essential widget rule
Widget inputs are strings.

Even numeric-looking values must be converted and validated.
dbutils.widgets.text("max_rows", "1000")

max_rows = int(dbutils.widgets.get("max_rows"))

if not 1 <= max_rows <= 10_000:
    raise ValueError("max_rows outside allowed range")


Widgets provide an input mechanism, not a security boundary. They do not grant permission to access a table, path or secret.
5.7 SQL parameter markers and SQL injection prevention
Avoid constructing SQL expressions using untrusted string interpolation.
Unsafe
currency = dbutils.widgets.get("currency")

query = f"""
SELECT *
FROM banking_dev.silver.transactions
WHERE currency = '{currency}'
"""

spark.sql(query)


Values become part of the SQL statement's syntax.
Preferred: named parameter markers
currency = dbutils.widgets.get("currency")

spark.sql(
    """
    SELECT *
    FROM banking_dev.silver.transactions
    WHERE currency = :currency
    """,
    args={"currency": currency}
)


The statement and its input value are passed separately.

In compatible Databricks SQL notebook cells:
%sql

SELECT *
FROM banking_dev.silver.transactions
WHERE currency = :currency;


Databricks supports widget parameter markers from Runtime 15.2 onward. Older runtime versions use different widget substitution syntax. 

Databricks on Google Cloud

Dynamic table names
A table name is an SQL identifier, not an ordinary literal value.

On compatible runtimes:
table_name = "banking_dev.silver.transactions"

spark.sql(
    """
    SELECT COUNT(*) AS total
    FROM IDENTIFIER(:table_name)
    """,
    args={"table_name": table_name}
)


Also validate or allow-list permitted table names.

Parameterization protects statement construction; authorization must still be enforced through Unity Catalog and the executing identity.
SQL Server comparison
This is conceptually similar to parameterized SQL in SQL Server:
DECLARE @Currency varchar(3) = 'SGD';

EXEC sys.sp_executesql
    N'SELECT *
      FROM dbo.Transactions
      WHERE Currency = @Currency',
    N'@Currency varchar(3)',
    @Currency = @Currency;


Both systems support separating a literal input from executable SQL syntax.
5.8 Notebook workflows
Databricks provides several mechanisms for splitting workloads into reusable components.
Method A: %run
%run ./common_utilities


Suppose common_utilities defines:
def normalize_currency(value):
    return value.strip().upper()


After inline execution, the calling notebook can use:
normalize_currency(" sgd ")


Expected result:
SGD


Conceptually:
Calling notebook
       │
       ├── %run common_utilities
       │       ├── Define functions
       │       ├── Define variables
       │       └── Execute top-level commands
       │
       └── Continue in calling context


Advantages:
- Convenient for shared educational notebooks.
- Simple reuse of small utilities.
- Definitions become available to the caller.
Disadvantages:
- The entire child notebook executes.
- Side effects can occur unexpectedly.
- Names may overwrite caller variables.
- Hidden dependencies are easy to introduce.
- Unit testing is less straightforward.
%run must occupy a cell by itself.
Method B: dbutils.notebook.run
result = dbutils.notebook.run(
    "./reconcile_transactions",
    300,
    {
        "business_date": "2026-12-26",
        "currency": "SGD"
    }
)


Child notebook:
import json

report = {
    "status": "PASS",
    "row_count": 25
}

dbutils.notebook.exit(json.dumps(report))


Parent notebook:
import json

report = json.loads(result)

print(report["status"])


Unlike %run, this starts a separate ephemeral notebook job. Arguments and the returned exit value use strings. 

Databricks on AWS

Do not treat the return string as a mechanism for moving a full transaction dataset between notebooks. Use it for small status information, identifiers or control metadata.
Method C: Python modules
banking_utils.py:
from decimal import Decimal

def signed_amount(amount, direction):
    value = Decimal(amount)

    if direction == "CREDIT":
        return value

    if direction == "DEBIT":
        return -value

    raise ValueError("Invalid transaction direction")


Notebook:
from banking_utils import signed_amount

signed_amount("100.25", "DEBIT")


This is generally the better approach for reusable, testable business logic.
Method D: Lakeflow Jobs
Load source transactions

Validate schema


Validate accounts



Transform and reconcile

Publish verified results

Conceptual directed acyclic task graph
Lakeflow Jobs manages task dependencies, scheduling, retries, execution history and other orchestration capabilities.
Decision matrix
Requirement	Preferred approach
Share a simple teaching notebook	%run
Reuse a pure Python function	Python module
Invoke another notebook dynamically	dbutils.notebook.run
Manage scheduled production tasks	Lakeflow Jobs
Exchange a small execution status	Return string or task value
Exchange millions of records	Governed persistent table or storage
5.9 Databricks Utilities — dbutils
dbutils provides notebook-accessible utility functions.
dbutils.help()


Inspect an individual utility:
dbutils.fs.help()


Utility	Responsibility
dbutils.fs	Filesystem operations
dbutils.widgets	Notebook input parameters
dbutils.secrets	Secret access
dbutils.notebook	Notebook invocation and exit
dbutils.jobs	Job-related functionality
dbutils.library	Selected Python environment operations
Not every command is available across every compute environment, SDK or runtime.
5.10 dbutils.fs filesystem operations
List files
root = "/Volumes/workspace/lesson09/m01_fixtures"

files = dbutils.fs.ls(root)

for file in files:
    print(
        file.name,
        file.size
    )


The returned metadata can include name, path, size and modification time.
Read the beginning of a text file
content = dbutils.fs.head(
    f"{root}/transactions.jsonl",
    1024
)

print(content)


head() is appropriate for inspecting bounded text, not reading an entire large dataset into memory.
Create a directory
dbutils.fs.mkdirs(f"{root}/scratch")


Write a small text file
dbutils.fs.put(
    f"{root}/scratch/status.txt",
    "PASS",
    overwrite=True
)


Copy a file
dbutils.fs.cp(
    f"{root}/transactions.jsonl",
    f"{root}/scratch/sample-copy.jsonl"
)


Remove only the known practice file
dbutils.fs.rm(
    f"{root}/scratch/sample-copy.jsonl"
)


File reading decision matrix
Requirement	Preferred API
List directory contents	dbutils.fs.ls()
Inspect a few bytes of text	dbutils.fs.head()
Read small controlled Python configuration	open() or pathlib
Read large JSON/Parquet/CSV datasets	spark.read
Query a governed table	spark.table() or SQL
Manipulate structured lakehouse data	Delta Lake operations
dbutils.fs is a convenience interface. It is not a substitute for Spark's distributed data-processing engine.

For object storage, file copy and move operations should not be assumed to have the same transactional semantics as a local filesystem rename. A copy is not automatically a committed Delta transaction.
5.11 Workspace files versus Unity Catalog volumes
This distinction is one of the most important concepts in Lesson 09.
Workspace files
Code and supporting development artifacts- Python modules
- Notebooks
- YAML configuration
- Unit tests
- README files
- Deployment definitions
  
  /Workspace/...


UC volumes
Governed non-tabular file storage- Source CSV files
- JSON deliveries
- Parquet files
- Documents
- Images
- File-based artifacts
  
  /Volumes/...



The official Databricks recommendations distinguish workspace-oriented files from governed volume storage. Workspace files can support development artifacts and code imports, while volumes provide appropriate governed storage for data files. 

Databricks on AWS+1

Storage comparison
Characteristic	Workspace files	UC volumes
Primary purpose	Development assets	Governed file-based data
Namespace	/Workspace/...	/Volumes/catalog/schema/volume/...
Permission system	Workspace permissions	Unity Catalog privileges
Git integration	Yes, within Git folders	Not a Git working tree
Distributed dataset storage	Not recommended	Appropriate
Python source modules	Appropriate	Possible artifact storage, but not the preferred development location
Workspace sharing	Within workspace	Across authorized workspaces where supported
Executor writes	Restricted	Supported through appropriate APIs and permissions
Unity Catalog volume structure
/Volumes
    /banking_dev
        /landing
            /source_files
                /payments
                /customers
                /accounts


The first three namespace components are:
catalog / schema / volume


For example:
path = (
    "/Volumes/banking_dev/landing/"
    "source_files/payments/"
)

df = spark.read.json(path)


To access files, the executing principal needs appropriate parent namespace privileges and volume permissions, such as:
GRANT USE CATALOG
ON CATALOG banking_dev
TO `banking-engineers`;

GRANT USE SCHEMA
ON SCHEMA banking_dev.landing
TO `banking-engineers`;

GRANT READ VOLUME
ON VOLUME banking_dev.landing.source_files
TO `banking-engineers`;


These examples assume the referenced objects and principals exist and that the administrator executing the grants is authorized.
Path selection
Path	Description
/Workspace/Users/...	Workspace assets
/Volumes/catalog/schema/volume/...	UC-governed files
abfss://...	Azure Data Lake Storage Gen2 URI
s3://...	Amazon S3 URI
gs://...	Google Cloud Storage URI
file:/tmp/...	Local ephemeral filesystem
dbfs:/...	Databricks filesystem namespace, including legacy use cases
For new implementations, prefer Unity Catalog volumes and governed tables over legacy DBFS root or mount patterns.
Managed versus external volumes
Managed volume	External volume
Storage location managed through Unity Catalog	Points to an authorized external storage location
Simplifies storage organization	Useful when existing cloud files need governance
Suitable for learning laboratories	Common in enterprise landing zones
We will use a managed volume in Free Edition because it avoids requiring our own Azure subscription, ADLS access connector and external location provisioning for this exercise.
5.12 Databricks secrets
The purpose of secret management is to avoid hardcoding passwords, API keys and similar credentials in source code.
Incorrect implementation
# Do not store real passwords like this.
database_password = "example-password"


A Git commit may preserve this value long after it is deleted from the latest source code.
Secret scope access
password = dbutils.secrets.get(
    scope="banking-dev",
    key="source-database-password"
)


Conceptually:
Banking notebook
Requests scope and key
Secret management service
Identity and permission checks
Authorized
Return secret value to runtime
Unauthorized
Reject request


An Azure Databricks enterprise workspace may also use Azure Key Vault-backed secret scopes, subject to the relevant configuration and supported access model.

Databricks also documents Unity Catalog secrets on supported configurations.
Secret redaction
Databricks attempts to redact recognized secret values from notebook output. However, redaction is not a comprehensive data-loss prevention or authorization mechanism. 

Databricks on AWS

Authorized code that retrieves a credential can potentially transmit or expose it.

Therefore:
- Never print credentials.
- Never put passwords into notebook widgets.
- Never place secret values in Git.
- Never include secret-bearing connection strings in logs.
- Restrict notebook editing and job execution permissions.
- Prefer workload identities, managed identities or governed service credentials when appropriate.
Our M01 reconciliation notebook uses no passwords, access keys or secret scopes.
5.13 Python dependency management
Consider three engineers running the same notebook.
Engineer	Library version
Engineer A	pandas 2.1
Engineer B	pandas 2.2
Production job	pandas 2.3
If behavior changes between versions, the same Python code may produce different results.
Notebook-scoped dependencies
On supported compute:
%pip install "requests==2.32.5"


This is an illustrative version pin, not a required dependency for our banking notebook.

A requirements file:
requests==2.32.5


Install from an accessible file:
%pip install -r /Workspace/Shared/banking/requirements.txt


Notebook-scoped package changes may need to be restored when a new session starts. Runtime-specific behavior and the serverless environment configuration determine how dependencies are installed and retained. 

Databricks on AWS

If required on applicable compute after installation:
dbutils.library.restartPython()


Restarting Python discards its existing variables and imported modules. Place dependency setup before business logic.
Serverless notebook environments
Serverless notebooks also provide environment configuration for dependencies and base environment versions.

A reproducible execution environment should record:
- Python version.
- Base serverless environment or Databricks Runtime.
- Direct dependency versions.
- Transitive dependency lock, where feasible.
- Reusable application package version.
- Relevant Spark and SQL configuration.
Dependency architecture
Project
│
├── pyproject.toml
├── dependency lock file
├── src/
├── tests/
└── notebooks/
         │
         ▼
Configured execution environment
         │
         ├── Base runtime
         ├── Direct dependencies
         ├── Transitive dependencies
         └── Project package


Installing an unversioned dependency on every run is not ideal for constructing reproducible production environments.

For our implementation, the local reconciliation logic uses only Python's standard library. The Databricks notebook additionally uses the PySpark APIs supplied by the platform. This intentionally minimizes dependency complexity.
5.14 Databricks Git folders
Databricks Git folders, previously called Repos, provide integration between workspace assets and remote Git repositories.

They support common development operations such as cloning, branch switching, committing, pulling, pushing and viewing changes. 

Databricks on AWS

The model is:
Remote Git repository
GitHub / Azure DevOps / GitLab / supported provider
Clone, pull and push
Databricks Git folder

notebooks/

src/

tests/

README.md

configuration/

Notebook or job execution


Git's internal object model
Git stores content using several object types.
Git object	Purpose
Blob	Stores file content
Tree	Represents directory entries and references
Commit	References a project tree, parents and commit metadata
Annotated tag	Named reference with additional metadata
Branch	Movable reference to a commit
HEAD	Indicates the currently checked-out branch or commit
A commit represents a snapshot of tracked source content.

A branch is not an independent full copy of the repository. It is a reference that moves as new commits are created.
Branching example
Illustrative feature branch with two changes, later integrated into main.
Traditional Git operations:
git clone <repository-url>

git switch -c feature/reconciliation

git status

git add notebooks/

git commit -m "Add banking reconciliation notebook"

git push -u origin feature/reconciliation


A standard Databricks Git folder may not support direct local Git CLI commands. Use its Git interface unless the particular Git folder explicitly provides Git CLI access.
Commit versus push versus deploy
These are three different operations.
Operation	Effect
Commit	Records a source snapshot in Git
Push	Transfers commits to the remote repository
Deploy	Changes the intended execution environment or job configuration
Committing a notebook does not automatically deploy it into production.
Source notebook formats
Databricks supports source-format notebooks, for example:
# Databricks notebook source

# MAGIC %md
# MAGIC # Banking Reconciliation

# COMMAND ----------

from decimal import Decimal

amount = Decimal("100.2500")

# COMMAND ----------

# MAGIC %sql
# MAGIC SELECT 1 AS status


The special comments represent notebook cells and magic commands.

This is useful for code review because changes appear as readable textual Git diffs.

Jupyter .ipynb notebooks store structured JSON, potentially including outputs and other metadata. They can also be version-controlled, although diffs may be noisier depending on tooling and export settings.

Our implementation uses Databricks source format.
What should be committed?
Artifact	Commit to Git?
Notebook source	Yes
Python source modules	Yes
Unit tests	Yes
Requirements and lock files	Yes
Deployment configurations	Yes
Small synthetic test fixtures	Yes, when appropriate
Production transaction data	No
Customer PII	No
Passwords and tokens	No
Large generated output datasets	Generally no
5.15 Reproducibility as an execution contract
A reliable execution can be represented conceptually by:
\[
R=f(C,D,P,E,S)
\]

Where:
- \(C\): code version.
- \(D\): input data version.
- \(P\): explicit parameters.
- \(E\): execution environment.
- \(S\): relevant initialized state.
- \(R\): resulting output.
For a conventional production pipeline, the execution identity and its security policies are additional important conditions.

Recording only the Git commit and business date is insufficient if the source table changes before the pipeline is rerun.
Worked example
Two executions use:
Property	Run A	Run B
Git commit	Same	Same
Business date	2026-12-26	2026-12-26
Dataset	100 rows	101 rows
Data version	7	8
Expected result	Original	Changed
Run B is not a reproduction of Run A because its input data changed.

In Delta Lake, a pinned table version can help control this dimension:
df = (
    spark.read
    .option("versionAsOf", 7)
    .table("banking_dev.silver.transactions")
)


This assumes the requested version exists and its underlying files have not become unavailable through retention and cleanup.

For our small M01 source fixture, we use a SHA-256 hash to identify and verify the exact source bytes instead.
6. Practical implementation — Parameterized M01 banking notebook
6.1 Reusing the actual completed M01 milestone
I recovered the original banking-m01.zip artifact from our previous milestone rather than regenerating synthetic transactions.

The recovered archive contains:
- The golden baseline transactions.
- Customer, account, product and branch fixtures.
- Exchange rates.
- A 20,000-row normal transaction dataset.
- Four CDC delivery batches.
- Validation expectations and reconciliation controls.
- The earlier Python pipeline and regression evidence.
For Lesson 09, we specifically use the 100-row golden baseline fixture.

We are not processing the CDC deliveries again, nor are we replacing the M01 pipeline implementation.

The exact source file verified in this lesson is:
fixtures/source/transactions.jsonl


SHA-256:
9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c


This allows us to demonstrate repeatability against a fixed dataset.
6.2 Download the implemented laboratory
lesson09-banking-notebook.zip
Databricks source notebook, original M01 baseline fixture, Python implementation, regression tests and Git history

11 local tests passed
Clean clone tested

Saved to your Library. The Databricks cloud execution remains to be performed in your Free Edition workspace.
6.3 Repository structure
lesson09/
│
├── README.md
├── .gitignore
│
├── lesson09_banking_reconcile.py
├── banking_reconcile.py
├── build_notebook.py
├── run_local.py
├── test_reconcile.py
│
├── fixtures/
│   ├── manifest.json
│   └── source/
│       └── transactions.jsonl
│
└── evidence/
    ├── practice.bundle
    ├── lesson09-tests.txt
    ├── lesson09-run1.json
    ├── lesson09-run2.json
    ├── lesson09-filter.json
    ├── lesson09-git.txt
    ├── lesson09-clone.json
    └── lesson09-clone-tests.txt


The original manifest is included unchanged. It references the other original M01 files, which are not all duplicated into this lesson package.

The baseline transaction file is the only M01 dataset required by this notebook.
6.4 Banking source schema
An actual record from the recovered fixture:
{
  "account_id": "A001",
  "amount": "1.0000",
  "currency": "SGD",
  "direction": "CREDIT",
  "event_at": "2026-12-25T01:00:00+00:00",
  "operation": "INSERT",
  "posted_at": "2026-12-25T01:00:00+00:00",
  "source_version": 1,
  "status": "POSTED",
  "transaction_id": "L02-T001"
}


Business semantics
Field	Purpose
transaction_id	Transaction identity
account_id	Associated account
amount	Exact monetary value as a string
currency	Currency denomination
direction	CREDIT or DEBIT
event_at	Original event timestamp
posted_at	Posting timestamp
status	Transaction business status
operation	Source operation type
source_version	Version used in source change processing
We preserve the direction-based signing convention from M01:
\[
signedAmount=
\begin{cases}
+amount & CREDIT\\
-amount & DEBIT
\end{cases}
\]

We are reconciling transaction movements, not calculating account balances or proving double-entry ledger balancing.
6.5 Notebook parameter contract
Parameter	Default	Validation
catalog	workspace	Restricted identifier syntax
schema	lesson09	Restricted identifier syntax
volume	m01_fixtures	Restricted identifier syntax
start_date	2026-12-25	Valid ISO date
end_date	2026-12-26	Valid ISO date
currency	ALL	ALL, SGD or USD
The configured catalog must be changed if your Free Edition workspace uses a different writable catalog.
6.6 Implementation architecture
Notebook widget parameters
Dates · Currency · Volume location
Validate parameters and source SHA-256

Python reference implementation
Exact scaled integers, timezone conversion, duplicate checks

Spark implementation
Explicit schema, decimal expressions, distributed aggregation


Compare both results with original M01 controls

PASS
Display reconciled result

FAIL
Raise error; prevent silent success



The complete generated notebook is self-contained, so a separate Python module import is not required when testing it in Databricks.

For maintainability, build_notebook.py regenerates the embedded business logic from the reusable banking_reconcile.py module.
6.7 Cell 1 — Create widgets
dbutils.widgets.text("catalog", "workspace")
dbutils.widgets.text("schema", "lesson09")
dbutils.widgets.text("volume", "m01_fixtures")

dbutils.widgets.text("start_date", "2026-12-25")
dbutils.widgets.text("end_date", "2026-12-26")

dbutils.widgets.dropdown(
    "currency",
    "ALL",
    ["ALL", "SGD", "USD"]
)


Separating parameter initialization from processing allows the notebook to operate interactively or receive configured job inputs.
6.8 Cell 2 — Validate parameters
A simplified representation of the implemented validation class:
from dataclasses import dataclass
from datetime import date
import re

@dataclass(frozen=True)
class Params:
    start: str
    end: str
    currency: str
    catalog: str = "workspace"
    schema: str = "lesson09"
    volume: str = "m01_fixtures"

    def __post_init__(self):
        for value in (self.start, self.end):
            if date.fromisoformat(value).isoformat() != value:
                raise ValueError("Use YYYY-MM-DD")

        if self.start > self.end:
            raise ValueError("Reversed date range")

        if self.currency not in {"ALL", "SGD", "USD"}:
            raise ValueError("Unsupported currency")

        for value in (self.catalog, self.schema, self.volume):
            if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", value):
                raise ValueError("Invalid storage identifier")

    @property
    def root(self):
        return (
            f"/Volumes/{self.catalog}/"
            f"{self.schema}/{self.volume}"
        )


Why use frozen=True?

It prevents ordinary reassignment of configuration fields after the parameter object has been initialized.

This reduces accidental mutations during execution.
6.9 Cell 3 — Verify the source data
from pathlib import Path
from hashlib import sha256

path = (
    p.root + "/transactions.jsonl"
)

data = Path(path).read_bytes()

actual_hash = sha256(data).hexdigest()

if actual_hash != FIXTURE_SHA:
    raise ValueError("M01 baseline SHA-256 mismatch")


This operates on the explicitly bounded 100-row fixture.

For large production datasets, reading the complete dataset into a Python process to calculate a hash is inappropriate. Use controlled file manifests, distributed checksums, immutable input versions or table snapshot identifiers as applicable.

There is also a small but important limitation: the Python hash validation and Spark data read are separate operations. Production systems must prevent the source from changing between them.
6.10 Cell 4 — Read with an explicit Spark schema
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

schema = StructType(
    [
        StructField("transaction_id", StringType(), True),
        StructField("account_id", StringType(), True),
        StructField("amount", StringType(), True),
        StructField("currency", StringType(), True),
        StructField("direction", StringType(), True),
        StructField("posted_at", StringType(), True),
        StructField("event_at", StringType(), True),
        StructField("operation", StringType(), True),
        StructField("status", StringType(), True),
        StructField("source_version", LongType(), True)
    ]
)

raw = (
    spark.read
    .schema(schema)
    .option("mode", "FAILFAST")
    .json(path)
)


An explicit schema avoids relying on automatic inference to establish the required field types.

Note, however, that an explicit Spark schema alone is not equivalent to complete business validation. Missing fields, unexpected conditions, duplicate business keys and invalid transaction relationships require their own checks.
6.11 Cell 5 — Convert timestamps into Singapore business dates
The M01 fixture timestamps represent UTC instants.

For banking reconciliation in Singapore, we group records by Singapore posting date.
from pyspark.sql import functions as F

spark.conf.set("spark.sql.session.timeZone", "UTC")

transformed = raw.withColumn(
    "business_date",
    F.to_date(
        F.from_utc_timestamp(
            F.to_timestamp("posted_at"),
            "Asia/Singapore"
        )
    )
)


The UTC session configuration is explicit to avoid dependence on settings left behind by a previous interactive execution.
Boundary example
UTC posting time16:30
25 December 2026

+8h
Singapore posting time00:30
26 December 2026


Correct banking business date: 2026-12-26

Grouping directly by the UTC calendar date would assign such a transaction to the wrong Singapore business date.
6.12 Cell 6 — Exact financial arithmetic
Avoid using floating-point types for exact monetary reconciliation.
transformed = transformed.withColumn(
    "signed_amount",
    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount").cast("decimal(18,4)")
    ).otherwise(
        -F.col("amount").cast("decimal(18,4)")
    )
)


The full implementation validates the bounded source data independently before this Spark transformation.

For arbitrary production input, the direction values should also be validated or quarantined directly in the distributed pipeline before applying the signing rule.
Local Python arithmetic
The reference implementation converts monetary values into integers scaled by 10,000.

For example:
\[
123.4567 \times 10,000=1,234,567
\]

This enables exact integer aggregation.

Consider:
from decimal import Decimal

credit = Decimal("100.1234")
debit = Decimal("20.0001")

net = credit - debit

print(net)


Result:
80.1233


Scaled integer equivalent:
\[
1,001,234-200,001=801,233
\]

\[
801,233/10,000=80.1233
\]

Both approaches produce exact financial arithmetic within their supported ranges.
6.13 Cell 7 — Reconcile
full = (
    transformed
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("count"),
        F.sum("signed_amount").alias("net_amount")
    )
)


Conceptual physical execution:
JSON Scan
    │
    ▼
Projection / Timestamp conversion / Decimal cast
    │
    ▼
Partial aggregate by date and currency
    │
    ▼
Exchange (grouping keys)
    │
    ▼
Final aggregate
    │
    ▼
Reconciliation result


The exact physical plan depends on Spark's optimizer and runtime decisions. This diagram is a conceptual aggregation plan, not a captured Databricks query profile.

To inspect the actual plan in your workspace:
full.explain("formatted")


6.14 Cell 8 — Filter according to validated parameters
filtered = full.filter(
    F.col("business_date").between(
        F.lit(p.start).cast("date"),
        F.lit(p.end).cast("date")
    )
)

if p.currency != "ALL":
    filtered = filtered.filter(
        F.col("currency") == p.currency
    )

filtered = filtered.orderBy(
    "business_date",
    "currency"
)


In our baseline exercise, validating the complete fixture before selecting a reporting subset ensures that unexpected corruption outside the selected date range is not silently ignored.

For large production workloads, there may be more efficient architectural choices, including independently validated source partitions and predicate pushdown before aggregation.
6.15 Cell 9 — Compare results and fail fast
actual = {
    f"{r.business_date}|{r.currency}": (
        r["count"],
        int(r.net_amount * 10000)
    )
    for r in filtered.collect()
}

if actual != expected:
    raise RuntimeError(
        "Filtered Spark result differs "
        "from independently reconciled baseline"
    )


In this case, collecting is safe for the deliberately bounded fixture: the full result contains only four date-and-currency groups.

The original M01 controls are embedded as independent expected values.
6.16 Cell 10 — SQL interoperability
filtered.createOrReplaceTempView(
    "lesson09_reconciliation"
)


The final notebook cell uses SQL:
%sql

SELECT
    business_date,
    currency,
    count,
    net_amount
FROM lesson09_reconciliation
ORDER BY
    business_date,
    currency;


This demonstrates a realistic pattern:
1. Python handles parameter validation and supporting logic.
2. Spark DataFrames handle data processing.
3. SQL provides a convenient presentation and query layer.
4. The temporary view remains session-scoped.
7. Execution diagrams and internal data flows
7.1 Parameter propagation
Governed VolumeSparkSessionParameter ValidatorWidget InputsNotebookEngineer or JobGoverned VolumeSparkSessionParameter ValidatorWidget InputsNotebookEngineer or Job#chatgpt-mermaid-_r_5st_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_5st_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_5st_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_5st_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_5st_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-_r_5st_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_5st_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_5st_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_5st_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_5st_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_5st_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_5st_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_5st_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_5st_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_5st_ p{margin:0;}#chatgpt-mermaid-_r_5st_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-_r_5st_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_5st_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-_r_5st_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-_r_5st_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_5st_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_5st_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_5st_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-_r_5st_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-_r_5st_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-_r_5st_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_5st_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-_r_5st_ .labelText,#chatgpt-mermaid-_r_5st_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_5st_ .loopText,#chatgpt-mermaid-_r_5st_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_5st_ .sectionTitle,#chatgpt-mermaid-_r_5st_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-_r_5st_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-_r_5st_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-_r_5st_ .noteText,#chatgpt-mermaid-_r_5st_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-_r_5st_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_5st_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_5st_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-_r_5st_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-_r_5st_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-_r_5st_ .actor-man circle,#chatgpt-mermaid-_r_5st_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-_r_5st_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_5st_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_5st_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_5st_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_5st_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_5st_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_5st_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_5st_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_5st_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_5st_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_5st_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Run notebookRetrieve parametersDate, currency, volumeValidate valuesValidated configurationRead and verify fixtureSource bytesSubmit DataFrame operationsRead transaction recordsTransaction dataAggregate resultsCompare with M01 controlsPASS or execution failure





This illustrates the logical responsibility and data flow between the notebook, validation logic, storage and Spark service.
7.2 DataFrame execution flow
For the following transformation:
df.groupBy(
    "business_date",
    "currency"
).agg(
    F.sum("signed_amount")
)


A distributed engine can perform partial aggregation before exchanging data.
Partition 1
Source records

Partition 2
Source records

Partition 3
Source records


Partial aggregate
Local sum and count

Partial aggregate
Local sum and count

Partial aggregate
Local sum and count


Shuffle exchange
Redistribute matching grouping keys
Final aggregate
SGD groups

Final aggregate
USD groups



The final partitions are not literally guaranteed to be assigned by currency as shown here. Spark partitions according to the physical exchange strategy and grouping keys.
Worked shuffle calculation
Suppose a banking transaction workload contains:
- 100 million transactions.
- 200 input partitions.
- 10 currencies.
- 30 business dates.
Maximum distinct grouping combinations:
\[
G=10\times30=300
\]

Average input rows per partition:
\[
100,000,000/200=500,000
\]

If each input partition contains every grouping combination, and partial aggregation produces one record per group, the maximum number of partial aggregate records is:
\[
200\times300=60,000
\]

Compared with shuffling the original records:
\[
100,000,000/60,000\approx1,666.7
\]

This hypothetical model illustrates how partial aggregation can dramatically reduce the number of records transferred during a shuffle. Actual byte reduction depends on record representation, group distribution, execution plans, partitioning and memory behavior.

We will examine these details in much greater depth during the Spark engineering phases.
7.3 Clean-session reproducibility
Execution A
Fresh Python processSource fixture A

Code commit C

Parameters P
PASS


Execution B
Independent fresh processSource fixture A

Code commit C

Parameters P
PASS



Identical output
Verified for both local executions and a clean Git clone.

Unlike merely pressing Run Cell twice, these local experiments began with independently initialized Python processes.
8. SQL Server, SSMS and SSIS comparisons
Given your existing SQL Server database engineering background, the following analogies will help connect Databricks concepts with familiar enterprise technologies.
8.1 Platform comparison
Concept	SQL Server ecosystem	Databricks ecosystem
Development interface	SSMS / Visual Studio	Databricks workspace
SQL execution context	SQL connection/session	Spark or SQL session
Executable document	SQL script / notebook tooling	Databricks notebook
Data structure	SQL table	Delta table / DataFrame
Database namespace	Database and schema	Catalog and schema
Local temporary relation	#TempTable	Temporary view, with different materialization semantics
Scheduled execution	SQL Server Agent	Lakeflow Jobs
ETL development	SSIS packages	Notebooks, Spark, Lakeflow
External files	File system or external storage	Unity Catalog volumes
Source control	Azure DevOps / Git	Databricks Git folders and remote Git
Secrets	Credentials, environment configuration, Key Vault	Secret scopes, governed credentials and identities
Execution diagnostics	Showplan, DMVs, Extended Events	Spark plans, query profiles, job history
These are functional analogies rather than exact architectural equivalences.
8.2 SQL Server session state versus notebook state
SQL Server:
DECLARE @MinimumAmount decimal(18,4) = 1000.0000;

SELECT *
FROM dbo.Transactions
WHERE Amount >= @MinimumAmount;


The T-SQL variable is scoped to its batch or other applicable execution scope.

A local temporary table:
CREATE TABLE #DailyReconciliation
(
    Currency varchar(3),
    NetAmount decimal(18,4)
);


Normally survives across batches within the owning SQL connection, subject to scope rules.

Databricks:
minimum_amount = 1000


The variable resides in the Python interpreter until reassigned or the relevant state is discarded.
df.createOrReplaceTempView(
    "daily_reconciliation"
)


The temporary view belongs to the Spark session.
State comparison
State	SQL Server	Databricks
Scalar variable	SQL batch/local scope	Python interpreter or SQL context
Temporary relation	tempdb temporary table	Session-registered temporary view
Persistent relation	Database table	Governed lakehouse table
Client disconnect	May destroy session state	Fresh notebook session discards transient state
Query configuration	Session SET options	Supported Spark SQL session configuration
Important distinction: temporary tables versus temporary views
A SQL Server temporary table generally contains materialized data stored in tempdb.

A Spark temporary view generally registers a logical relation and does not necessarily materialize its underlying dataset.

You should therefore not conclude that the performance or storage behavior of a Spark temporary view is identical to a SQL Server temporary table.
8.3 SQL Server execution plan comparison
Consider the SQL Server query:
SELECT
    Currency,
    COUNT_BIG(*) AS TransactionCount,
    SUM(
        CASE
            WHEN Direction = 'CREDIT' THEN Amount
            WHEN Direction = 'DEBIT' THEN -Amount
        END
    ) AS NetAmount
FROM dbo.Transactions
GROUP BY Currency;


Possible SQL Server execution plan:
Table / Index Scan
        │
Compute Scalar
        │
Hash Match (Aggregate)
        │
SELECT


A parallel implementation might introduce exchange operators and local/global aggregate stages.

A corresponding Spark SQL query:
SELECT
    currency,
    COUNT(*) AS transaction_count,
    SUM(
        CASE
            WHEN direction = 'CREDIT' THEN amount
            WHEN direction = 'DEBIT' THEN -amount
        END
    ) AS net_amount
FROM banking_dev.silver.transactions
GROUP BY currency;


Possible Spark physical plan:
Scan
  │
Project
  │
Partial HashAggregate
  │
Shuffle Exchange
  │
Final HashAggregate


The conceptual similarities are substantial:
- Scan operators read input.
- Projection operators calculate values.
- Aggregation operators maintain grouping state.
- Exchange mechanisms redistribute work.
The important difference lies in execution architecture.

SQL Server typically coordinates query execution within a database engine instance, whereas Spark commonly distributes execution across a computational cluster or managed distributed service.
8.4 SSIS versus notebook workflows
A conventional SSIS banking ETL package:
Execute SQL Task: Initialize batch
        │
Data Flow Task: Extract transactions
        │
Data Flow Task: Transform
        │
Data Flow Task: Load warehouse
        │
Execute SQL Task: Reconcile
        │
Execute SQL Task: Mark success


A Databricks implementation:
Lakeflow Job: Daily Banking Pipeline
        │
Task 1: Initialize parameters
        │
Task 2: Ingest transactions
        │
Task 3: Transform into Silver
        │
Task 4: Build Gold summaries
        │
Task 5: Reconcile
        │
Task 6: Publish audit status


SSIS feature	Databricks counterpart
Package	Job or workload definition
Control Flow	Lakeflow Jobs task graph
Data Flow	Spark DataFrame operations
Package parameter	Job/notebook parameter
Connection manager	Governed connection, credential or client configuration
Derived Column	withColumn() or SQL projection
Lookup transformation	Spark join
Conditional Split	Filter and routing logic
Aggregate transformation	groupBy().agg()
Precedence constraint	Task dependency
Script Task	Python code
SSISDB deployment	Databricks deployment tooling and configured workspace resources
SSIS and Databricks differ considerably in execution internals. Databricks does not execute an SSIS data flow by directly reproducing its pipeline buffer model.

A migration should translate business behavior, data contracts, failure handling and reconciliation requirements—not merely replace each SSIS component with a visually similar notebook command.
9. Enterprise banking architecture and production standards
9.1 Proposed enterprise banking lifecycle
Central Git repository
Approved code, tests, deployment definitions


Development
Banking development workspace
Notebook exploration, synthetic data and individual feature branchesbanking_dev


Pull request · Automated tests · Code review
Test / UAT
Banking validation workspace
Integration tests, reconciliation and business acceptancebanking_test


Release approval · Controlled deployment
Production
Banking production workspace
Approved job definitions, workload identity and restricted data accessbanking_prod



This is our proposed enterprise architecture, not a deployed banking environment.

Environment boundaries must ultimately reflect the banking organization's network, security, regulatory and operational requirements.
9.2 Proposed project repository
banking-data-engineering/
│
├── notebooks/
│   ├── 01_ingest_transactions.py
│   ├── 02_validate_transactions.py
│   ├── 03_transform_transactions.py
│   └── 04_reconcile_transactions.py
│
├── src/
│   └── banking/
│       ├── schemas.py
│       ├── validation.py
│       ├── transformations.py
│       ├── reconciliation.py
│       └── configuration.py
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── regression/
│   └── fixtures/
│
├── resources/
│   └── jobs.yml
│
├── conf/
│   ├── dev.yml
│   ├── test.yml
│   └── prod.yml
│
├── databricks.yml
├── pyproject.toml
└── README.md


databricks.yml is commonly associated with Databricks deployment bundle configurations. We will cover Declarative Automation Bundles in later roadmap phases.
9.3 Banking separation of duties
Role	Responsibilities
Data engineer	Develop and test transformations
Data steward	Define data access, quality and classification
Release approver	Approve production changes
Platform engineer	Maintain platform and compute policies
Production workload identity	Execute approved workloads
Operations engineer	Monitor and respond to execution failures
Auditor	Review execution and change evidence
A production notebook should not run using a departing employee's personal credentials or depend on unrestricted access to that employee's home directory.
9.4 Production execution metadata
A production banking pipeline should capture information such as:
{
  "pipeline": "banking_daily_reconciliation",
  "environment": "prod",
  "business_date": "2026-12-26",
  "currency": "SGD",
  "git_commit": "<approved_commit>",
  "source_version": "<pinned_snapshot>",
  "execution_id": "<job_run_id>",
  "input_count": 2500000,
  "output_count": 25,
  "reconciliation_status": "PASS"
}


This is an example production audit record, not a record generated by our laboratory.

Additional metadata might include:
- Runtime or serverless environment version.
- Source file manifests.
- Reconciliation rule version.
- Rejected record counts.
- Dependency package versions.
- Executing principal.
- Run start and completion timestamps.
- Target Delta table versions.
9.5 Banking failure scenario: the stale notebook state incident
Suppose an engineer develops a notebook using:
target_catalog = "banking_dev"


Later, the notebook is changed to:
target_catalog = "banking_test"


Without reinitializing the original variable, a subsequent cell could accidentally write to the old development catalog.

A second possibility is even more dangerous: an interactive session retains a prior production target.
Preventive controls
1. Validate the environment at the beginning of each execution.
2. Resolve all parameters before performing transformations.
3. Restrict the executing principal to the intended environment.
4. Use catalog allow-lists.
5. Avoid relying on mutable global variables.
6. Start scheduled runs from independently initialized contexts.
7. Record the resolved target in audit metadata.
8. Require approval before production deployment.
The strongest control is authorization: even erroneous configuration should not permit a development identity to modify production banking data.
10. Practical laboratories and actual execution evidence
10.1 Laboratory environment
Databricks Free Edition is appropriate for these learning exercises, but only offers serverless compute with limited resources and usage quotas. Outbound connectivity and some platform functionality are restricted. 

Databricks on AWS+1

Use only our synthetic banking fixtures.

Do not import genuine banking transaction records, customer PII or internal organizational credentials into a personal learning workspace.
Laboratory 1 — Explore the workspace
Procedure
1. Open your Databricks Free Edition workspace.
2. Navigate to Workspace.
3. Create a folder called databricks-learning.
4. Create a subfolder called lesson09.
5. Create a Python notebook called workspace-experiments.
6. Attach serverless compute.
Proposed workspace structure:
databricks-learning/
└── lesson09/
    ├── workspace-experiments
    └── lesson09_banking_reconcile


Execute:
import sys
import os

print(sys.version)
print(os.getcwd())


Then:
spark.sql("""
    SELECT
        current_catalog() AS catalog,
        current_schema() AS schema
""").show()


This identifies the currently selected SQL namespace.

Do not assume every Free Edition workspace has the same default catalog.
Laboratory 2 — Investigate hidden notebook state
Cell 1:
counter = 0


Cell 2:
counter += 1

print(counter)


Execute Cell 2 three times.

Expected outputs:
1
2
3


Now start a genuinely new notebook session and execute only Cell 2.

Expected behavior:
NameError


Then execute Run All from the beginning.

Expected final value:
1


This demonstrates that notebook source code and live interpreter state are different.
Laboratory 3 — Cross-language SQL and Python
Python cell:
df = spark.createDataFrame(
    [
        ("SGD", 1000),
        ("SGD", 500),
        ("USD", 700)
    ],
    ["currency", "amount"]
)

df.createOrReplaceTempView(
    "currency_movements"
)


SQL cell:
%sql

SELECT
    currency,
    COUNT(*) AS record_count,
    SUM(amount) AS net_amount
FROM currency_movements
GROUP BY currency
ORDER BY currency;


Expected output:
currency	record_count	net_amount
SGD	2	1,500
USD	1	700
Then establish a new session without recreating the temporary view and attempt to query it. The temporary relation should no longer be available in the fresh context.
Laboratory 4 — Create a Unity Catalog volume
Navigate to Catalog Explorer and identify a writable catalog.

The following example assumes it is named workspace.
CREATE SCHEMA IF NOT EXISTS workspace.lesson09;


CREATE VOLUME IF NOT EXISTS
    workspace.lesson09.m01_fixtures;


If the catalog is different, substitute the catalog you can access.

The resulting path is:
/Volumes/workspace/lesson09/m01_fixtures/


Extract lesson09-banking-notebook.zip on your computer.

Upload this file directly into the volume root:
fixtures/source/transactions.jsonl


Verify:
root = "/Volumes/workspace/lesson09/m01_fixtures"

display(dbutils.fs.ls(root))


Databricks supports listing volume contents using the UI, SQL and dbutils.fs. 

Databricks on AWS

Then:
df = spark.read.json(
    f"{root}/transactions.jsonl"
)

print(df.count())


Expected result:
100


Laboratory 5 — Import and run the actual banking notebook
Use the supplied package:

lesson09-banking-notebook.zip

Import:
lesson09_banking_reconcile.py


as a Databricks source notebook.
First execution
Run the widget initialization cell, configure the actual catalog, schema and volume, then execute all cells.

Parameters:
Parameter	Value
start_date	2026-12-25
end_date	2026-12-26
currency	ALL
The expected Databricks result is the following, which has already been verified by actual local execution against M01.
Business date	Currency	Transactions	Net amount
2026-12-25	SGD	25	115.0000
2026-12-25	USD	25	'-140.0000
2026-12-26	SGD	25	365.0000
2026-12-26	USD	25	'-390.0000
SGD net movement480.0000
50 transactions

USD net movement-530.0000
50 transactions


SGD net movement
USD net movement


-400-2000200400Dec 25Dec 26













The currency amounts must remain separate. Adding SGD 480 and USD -530 to report a net movement of -50 would be financially misleading without an explicit foreign exchange conversion policy.
Laboratory 6 — Parameterized reconciliation
Use the following interactive preview to explore the actual locally verified M01 control values.
Banking reconciliation parameter simulator
Uses the actual verified M01 baseline aggregate results. Adjusting filters does not execute a live Spark job.Business dateAll baseline dates
25 December 2026
26 December 2026
27 December 2026 — no baseline records

CurrencyALLSGDUSD

Selected transactions25

Result groups1


Date	Currency	Count	Net amount
2026-12-26	SGD	25	365.0000
SGD net movement
365.0000


The parameter combination actually executed during our filtered local test was:
start_date = 2026-12-26
end_date   = 2026-12-26
currency   = SGD


Actual result:
{
  "currency": "SGD",
  "end": "2026-12-26",
  "groups": [
    {
      "count": 25,
      "currency": "SGD",
      "date": "2026-12-26",
      "net_amount": "365.0000"
    }
  ],
  "start": "2026-12-26",
  "status": "PASS"
}


The excerpt omits the fixture hash for readability; it is present in the actual saved execution report.
Laboratory 7 — Clean-session rerun
In your Free Edition workspace:
1. Record the current notebook parameters.
2. Execute Run All.
3. Save or copy the final JSON report.
4. Start a fresh notebook session, or use a fresh notebook copy if necessary.
5. Initialize the same parameters.
6. Execute Run All again.
7. Compare the result records and reconciliation status.
Success criteria
- Identical fixture SHA-256.
- Identical business parameters.
- Identical transaction counts.
- Identical per-currency monetary totals.
- Identical validation status.
- No dependency on previously created variables or temporary views.
Execution timestamps and physical query plans do not need to be byte-for-byte identical to establish logical result reproducibility.

This cloud laboratory remains to be executed. The equivalent reference implementation was executed successfully in fresh local Python processes.
Laboratory 8 — Local implementation and regression testing
Extract the package and enter the lesson09 directory.
python run_local.py


Run a parameterized selection:
python run_local.py \
  --start 2026-12-26 \
  --end 2026-12-26 \
  --currency SGD


Execute automated tests:
python -m unittest -v


Actual regression results
Tests executed11

Passed11

Failed0


Actual local Python regression testing
Regression test	Actual result
Full baseline reconciliation	PASS
SGD parameter filter	PASS
USD parameter filter	PASS
Empty date selection	PASS
Reversed date range rejection	PASS
Invalid calendar date rejection	PASS
Invalid storage identifier rejection	PASS
Unsupported currency rejection	PASS
Modified source fixture rejection	PASS
Separate currency net totals	PASS
Exact monetary report formatting	PASS
These are software regression tests of the implementation, not a knowledge assessment.

Actual terminal summary:
Ran 11 tests in 0.005s

OK


The recorded testing time is for this small Python fixture, not a Spark performance benchmark.
Laboratory 9 — Git source control
I created an actual local Git repository for the lesson implementation.

The recorded Git history is:
41422be (HEAD -> main, feature/reconciliation-docs)
Document currency reconciliation invariant

56baece
Add reproducible M01 banking reconciliation notebook


The implementation was committed, a feature branch was created, its documentation change was committed, and the change was integrated into main using a fast-forward merge.

An actual Git bundle is included inside the deliverable:
evidence/practice.bundle


You can reconstruct the repository without a remote server:
git clone evidence/practice.bundle banking-practice

cd banking-practice

git log --oneline --all --decorate

git status


Then:
python -m unittest -v

python run_local.py


Clean-clone demonstration — actual results
I performed this clone and reran all 11 tests in the reconstructed repository.

All tests passed.

The resulting JSON report was compared with the original execution using byte-level equality, and the outputs matched.
Original repository execution
PASS

Independent new Python process
PASS

Clean Git clone execution
PASS

Output equality comparison
Identical


Databricks Git folder exercise
To continue within your workspace:
1. Create a practice repository on a supported Git provider, if you have one available.
2. Push the synthetic fixture and reconstructed practice repository.
3. Configure your Git provider connection in Databricks.
4. Create a Git folder connected to that repository.
5. Create or select a development branch.
6. Change a non-sensitive part of the README or notebook.
7. Review the Git diff.
8. Commit the change.
9. Push it and inspect the remote commit.
10. Repeat the notebook execution using the committed code.
If Git provider integration is unavailable or restricted in your Free Edition workspace, the supplied local Git bundle provides an independent way to practice the source-control workflow.

No remote repository was created or pushed to in this lesson.
10.2 Actual versus proposed execution evidence
Activity	Execution status
Recovery of original M01 archive	Actual
Verification of original source fixture	Actual
Creation of Databricks source notebook	Actual
Local Python financial reconciliation	Actual
Parameterized local execution	Actual
11 automated regression tests	Actual
Two independent local executions	Actual
Git commits and branch workflow	Actual
Clean clone from Git bundle	Actual
Clean-clone regression tests	Actual
Databricks notebook Python syntax check	Actual
Spark distributed reconciliation	Not executed
Free Edition volume upload and Run All	Pending lab
Databricks remote Git folder integration	Pending lab
Fresh Databricks serverless session rerun	Pending lab
PySpark was not installed in the available local environment, and I did not have a live connected Databricks workspace in which to execute the notebook.

The local tests establish correctness of the bounded reference implementation and source reproducibility, but they do not establish the behavior, performance or compatibility of a live Databricks Spark execution.
11. Troubleshooting, failure modes and best practices
11.1 Common notebook failures
Symptom	Likely cause	Corrective action
NameError	Variable not initialized	Execute initialization cells
Unexpected old value	Hidden interpreter state	Start fresh and Run All
Table not found	Wrong catalog/schema or missing relation	Verify fully qualified identifier
Temporary view missing	New or different Spark session	Recreate the view
File not found	Incorrect volume path	Verify catalog, schema and volume
Permission denied	Missing privileges	Check executing identity and grants
ModuleNotFoundError	Missing dependency	Configure notebook environment
Unexpected package behavior	Dependency version mismatch	Pin and inspect versions
Unsupported Spark feature	Serverless/API restriction	Use supported DataFrame APIs
Driver/client memory failure	Excessive collect() or toPandas()	Aggregate before collecting
Incorrect monetary totals	Floating-point use, sign or currency error	Use decimal or scaled integer arithmetic
Incorrect business date	Timezone mismatch	Explicitly initialize timezone and conversion
SHA-256 mismatch	Source file differs from M01 fixture	Restore the exact source
Different results after rerun	Code, data, parameters or environment changed	Compare recorded execution contracts
11.2 Diagnostic commands
Inspect SQL session context
spark.sql("""
    SELECT
        current_catalog(),
        current_schema()
""").show()


Inspect session timezone
print(
    spark.conf.get("spark.sql.session.timeZone")
)


Inspect DataFrame schema
df.printSchema()


Inspect execution plan
df.explain("formatted")


Inspect input files
display(
    dbutils.fs.ls(
        "/Volumes/workspace/lesson09/m01_fixtures"
    )
)


Inspect Python version
import sys

print(sys.version)


Inspect installed library version
from importlib.metadata import version

print(version("pyspark"))


Inspect widgets
dbutils.widgets.getAll()


Use this last operation only for non-secret parameters. Passwords and tokens should never be placed in widgets.
11.3 Failure investigation sequence
1. Verify input parameters
Dates, environment, currency and paths
2. Verify execution identity
Workspace permissions and Unity Catalog privileges
3. Verify execution context
Compute mode, Spark session and Python state
4. Verify source data
File existence, schema, source version and checksum
5. Inspect transformation
SQL or DataFrame plan, casts and business rules
6. Verify output
Counts, monetary totals and reconciliation controls
7. Reproduce from clean state
Committed source, initialized environment and fixed inputs

Do not initially assume every problem is a Spark optimizer issue.

Many production failures originate from configuration, identity, file access, environment differences or business correctness errors before the query optimizer becomes relevant.
11.4 Notebook engineering standards
Prefer	Avoid
Explicit initialization	Existing interactive variables
Parameter contracts	Hardcoded business dates
Fully qualified tables	Ambiguous current schemas
Unity Catalog volumes	Uncontrolled data paths
Reusable Python modules	Duplicated business logic
Named SQL parameters	SQL string concatenation
Exact decimals	Floating-point money
Versioned environments	Unpinned dependencies
Synthetic test fixtures	Committing actual customer data
Git-committed source	Untracked production edits
Clean-session tests	Testing only incremental cells
Workload identities	Production dependence on personal credentials
Verified output	Assuming successful execution implies correctness
Governed persistent interfaces	Cross-notebook hidden state
12. Key takeaways, certification relevance, official references and progress
12.1 Essential concepts to retain
1. The workspace is not the compute engine. It organizes development and operational resources while the selected compute executes workloads.

2. Notebook source and execution state are separate. Saved code may not reflect the currently running variables.

3. SparkSession is the main Spark SQL and DataFrame interface. Its implementation and available internals vary across execution modes.

4. Serverless compute uses Spark Connect. Conventional SparkContext and RDD operations are not portable to this environment.

5. Python variables and SQL relations are different objects. Temporary views provide a bridge within an appropriate session.

6. Widgets define notebook parameters. Their string inputs require validation and conversion.

7. Parameter markers separate SQL values from SQL syntax.

8. Workspace files are primarily for code and development assets. Unity Catalog volumes are appropriate for governed file data.

9. Secret redaction is not an authorization mechanism.

10. Git records code history. It does not version the underlying transaction dataset automatically.

11. Reproducibility requires code, data, parameters, environment and state to be controlled.

12. Financial correctness must be independently verified, regardless of whether a notebook completes successfully.
12.2 Certification relevance — verified clarification
I checked the official Data Engineer Associate certification page and the official exam guide dated May 4, 2026. 

Databricks+1

Our roadmap uses D1–D7 as its internal certification domain identifiers.

One important clarification to the introductory mapping in this lesson: D5 in our master roadmap is specifically Implementing CI/CD, not the entire productionizing pipelines topic.
Official roadmap domain	Lesson 09 coverage	Relevance
D1 — Databricks Intelligence Platform	Workspace and platform organization	High
D5 — Implementing CI/CD	Git folders, branches, commits and source control	High
Working with Lakeflow Jobs	Notebook inputs and execution dependencies	Supporting
Development and ingestion	Notebook capabilities and development workflows	Supporting
Governance and security	Secret access, workspace ACLs and Unity Catalog	Supporting
The wider engineering coverage of this lesson exceeds the scope of individual certification objectives.

We retain our fundamentals-first approach rather than using the certification outline as the limit of what we learn.
12.3 Official references
Databricks notebooks and execution
Reference	Focus
Develop code in Databricks notebooks	Cells, languages and magic commands
Databricks widgets	Widget APIs and SQL parameter markers
Notebook workflows	Notebook invocation and modularization
Databricks Utilities reference	Filesystem, widgets, secrets and utility APIs
Spark Connect versus Spark Classic	Execution architecture differences
Storage, dependencies and Git
Reference	Focus
Workspace files	File types and limitations
Workspace file and volume recommendations	File placement and access
Explore storage and data files	Unity Catalog volume access
Git folders concepts	Repository integration and development workflows
Notebook-scoped Python libraries	Dependencies and Python environments
Workspace secret scopes	Secret permissions and redaction
Free Edition and serverless compute
Reference	Focus
Databricks Free Edition limitations	Learning environment constraints
Serverless compute for notebooks	Notebook compute and environment setup
Serverless compute limitations	Supported APIs and execution restrictions
Apache Spark documentation
- PySpark documentation
- Spark SQL, DataFrames and Datasets Guide
- Spark Connect overview
Official certification resources
- Databricks Certified Data Engineer Associate
- Official Data Engineer Associate Exam Guide — May 4, 2026
Cloud-specific documentation is used where the described notebook capabilities apply generally. Azure networking, identity and provisioning details should continue to be verified against Azure Databricks-specific documentation when implementing enterprise infrastructure.
12.4 Lesson 09 learning progress
Lesson 09 completion checklist
11/15

[x] Study workspace and object hierarchy
[x] Understand notebook execution and session state
[x] Understand Spark Classic and Spark Connect execution
[x] Study widgets and parameterized SQL
[x] Study dbutils filesystem, secrets and workflows
[x] Understand workspace files and volumes
[x] Study dependency management and Git
[x] Recover and reuse the original M01 fixture
[x] Create the parameterized banking notebook
[x] Execute local regression tests
[x] Verify reproducibility from a clean Git clone
[ ] Upload M01 baseline to a Free Edition volume
[ ] Execute and validate the Spark notebook
[ ] Rerun the notebook from a fresh Databricks session
[ ] Practice Databricks Git folder integration
The first 11 items have been covered or implemented in this lesson. Complete the remaining workspace laboratories as you work through the material.
12.5 Master roadmap progress
Phase 02 — Databricks Platform Foundations
07

Introduction to Databricks & the Data Intelligence Platform

Covered

08

Databricks Internal Architecture

Covered

09

Workspace, Notebooks, Git Folders & Databricks Utilities

Labs pending

10

Databricks Compute Types, Runtime, Serverless & Cost Models

Next

11

Upcoming platform lesson

Pending

12

Phase completion

Pending

Milestone M02
Databricks Platform Foundations — after Lesson 12
In progress


Our completed M01 remains intact. Lesson 09 adds a reproducible, source-controlled notebook layer over its original baseline fixture.
Delivered implementation
lesson09-banking-notebook.zip

The package includes the executable source notebook, reusable Python implementation, original baseline data, 11 passing regression tests, actual Git commits and independently verified clean-process and clean-clone results.

Design decisions made for this lesson:
- I used the golden 100-row M01 baseline rather than the CDC-updated dataset.
- I made the notebook read-only to avoid introducing unintended persistent writes.
- I generated a self-contained notebook to simplify Free Edition import.
- I performed actual local testing and Git operations, but did not claim live Spark, Free Edition or remote Git execution.
Next lesson
Lesson 10 — Databricks Compute Types, Runtime, Serverless & Cost Models
In the next lesson, we will move deeper into the execution infrastructure that powers everything we have implemented so far.

Planned coverage:
- Classic and serverless compute architecture.
- Interactive and job compute.
- SQL warehouses.
- Driver and worker sizing.
- CPU and memory allocation.
- Databricks Runtime and environment versions.
- Standard and dedicated access modes.
- Photon execution engine.
- Autoscaling and dynamic resource management.
- Compute provisioning and termination.
- Instance types, pools and spot capacity.
- DBU consumption and cloud infrastructure charges.
- Cost-performance calculations.
- Workload selection and decision matrices.
- Banking batch, streaming and analytical workload scenarios.
- Execution of our M01-based parameterized notebook across supported compute modes.
Reusable next-lesson prompt
Start Lesson 10 — Databricks Compute Types, Runtime, Serverless & Cost Models. Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Teach me in full technical detail, including classic and serverless compute, interactive and job compute, SQL warehouses, driver and worker architecture, CPU and memory sizing, Databricks Runtime, Spark Connect, access modes, Photon, autoscaling, instance pools, spot instances, DBU cost models, worked calculations, execution diagrams, SQL Server comparisons, enterprise banking workload sizing and practical Free Edition laboratories. Carry forward M01 and our actual Lesson 09 parameterized banking notebook. Distinguish actual execution results from conceptual architecture and illustrative cost calculations. No knowledge assessment.
 Copy Lesson 10 prompt
