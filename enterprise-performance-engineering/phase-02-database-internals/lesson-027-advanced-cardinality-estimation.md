# **Lesson 27 — Advanced Cardinality Estimation**

**Phase 02 — Advanced Database Internals Engineering | Lesson 27 of 104**

In Lesson 26, we implemented a cost-based query optimizer capable of generating access paths, enumerating join orders, comparing physical operators and retaining property-specific winners in a memo.

However, the quality of every decision depends on the quality of its cardinality estimates.

In this lesson, we will investigate how database engines predict the number of rows produced by operations without actually executing the entire query, why those predictions fail, and how modern statistical and machine learning techniques improve them.

Database engines

**SQL Server 2022/2025, PostgreSQL 18, MySQL 8.4**

Engineering project

**MiniDB v0.6 → v0.7**

Mathematical foundations

Probability, statistics, sampling, information theory

Implementation objective

Statistics catalog and cardinality estimation engine

## **Lesson structure**

| Section | Topic                                                   |
| ------- | ------------------------------------------------------- |
| 1       | Cardinality estimation fundamentals                     |
| 2       | Mathematical and probability foundations                |
| 3       | Statistics collection and sampling                      |
| 4       | Histograms, density, MCV and distinct-value estimation  |
| 5       | Correlated predicates and multidimensional statistics   |
| 6       | Advanced join cardinality estimation                    |
| 7       | Q-error, error propagation and optimizer sensitivity    |
| 8       | SQL Server, PostgreSQL and MySQL estimator internals    |
| 9       | Parameter sensitivity, adaptive and learned estimation  |
| 10      | Execution plan forensics and troubleshooting            |
| 11      | MiniDB v0.7 — statistics engine implementation          |
| 12      | Enterprise banking scenarios and practical laboratories |
| 13      | Optimization engineering and decision matrices          |
| 14      | Production readiness                                    |
| 15      | Anti-patterns and architectural decisions               |
| 16      | References, summary and next lesson                     |

No quizzes, examinations or knowledge assessments are included.

# **1. Cardinality estimation fundamentals**

## **1.1 What is cardinality estimation?**

Cardinality estimation is the process of predicting the number of records produced by a relational operation.

Consider:

```
SELECT *
FROM transactions
WHERE account_id = 10001
  AND status = 'COMPLETED';
```

Suppose the transaction table contains 100 million rows.

Before executing the query, the optimizer must estimate:

- How many transactions belong to account 10001?
- How many of those transactions are completed?
- How many storage pages must be accessed?
- Is an index lookup cheaper than a scan?
- How much memory will downstream operators require?

The optimizer cannot normally execute every possible alternative to determine the answer. Doing so would defeat the purpose of optimization.

Instead, it uses statistical summaries and mathematical models.

### **Cardinality estimation within the query optimizer**

Cardinality estimation is not an isolated optimization feature. It is a foundational dependency of the entire physical planning process.

## **1.2 Why cardinality estimation matters**

Consider a banking query joining accounts and transactions.

```
SELECT
    a.account_id,
    SUM(t.amount)
FROM accounts AS a
JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE a.branch_id = 101
GROUP BY a.account_id;
```

Two candidate plans are available.

| Property             | Plan A            | Plan B                  |
| -------------------- | ----------------- | ----------------------- |
| Join algorithm       | Index Nested Loop | Hash Join               |
| Account access       | Index Seek        | Scan or Seek            |
| Transaction access   | Repeated lookups  | Broad scan              |
| Startup cost         | Low               | Higher                  |
| Suitable cardinality | Small outer input | Larger inputs           |
| Memory requirement   | Usually lower     | Potentially substantial |

Assume:

\\[ C\_{\text{loop}}=100+4N \\]

\\[ C\_{\text{hash}}=50000+0.02N \\]

where \\(N\\) is the number of qualifying outer rows.

The optimizer's decision changes depending on its prediction of \\(N\\).

### **Interactive cardinality-driven plan selection**

Estimated outer rows**100**

Actual outer rows**100,000**

Optimizer's selected join

## **Nested Loop**

Q-error

## **1000.00×**

Selected plan at actual rows

# **400,100**

Best candidate at actual rows

# **52,000**

Nested Loop

400,100

Hash Join

52,000

Modeled plan regret: 7.69×. All costs are illustrative units, not measured execution times.

The key engineering insight is that a bad cardinality estimate can make a perfectly reasonable cost-based optimizer choose the wrong physical plan.

## **1.3 Different types of cardinality**

| Cardinality                  | Meaning                                   |
| ---------------------------- | ----------------------------------------- |
| Base cardinality             | Total rows in a relation                  |
| Filter cardinality           | Rows satisfying a predicate               |
| Join cardinality             | Rows produced by joining relations        |
| Group cardinality            | Number of distinct groups                 |
| Distinct cardinality         | Number of distinct projected combinations |
| Intermediate cardinality     | Rows produced by an internal operation    |
| Per-execution cardinality    | Rows returned during one invocation       |
| Cumulative cardinality       | Rows returned across repeated invocations |
| Partition cardinality        | Rows associated with a partition          |
| Window partition cardinality | Rows within a logical window partition    |

A plan operator returning ten rows per invocation but executing one million times produces ten million cumulative output rows.

Confusing per-execution and cumulative cardinality is a common execution plan analysis mistake.

## **1.4 Cardinality versus selectivity**

Let:

- \\(N\\) = input cardinality.
- \\(K\\) = qualifying output cardinality.
- \\(s\\) = selectivity.

Then:

\\[ s=\frac{K}{N} \\]

\\[ \widehat K=N\widehat s \\]

For a table containing 100 million rows, a predicate with estimated selectivity 0.001 produces:

\\[ \widehat K=100000000(0.001)=100000 \\]

Selectivity is a proportion; cardinality is a row count.

## **1.5 Cardinality estimation is an information problem**

Suppose two tables have identical statistics:

```
Rows: 1,000,000
Distinct account IDs: 100,000
Minimum account ID: 1
Maximum account ID: 100,000
```

Table A distributes transactions evenly across accounts.

Table B contains one account with 500,000 transactions and many accounts with only a few transactions.

The same basic metadata describes two radically different workloads.

Without additional frequency information, the optimizer cannot distinguish them.

This is why statistics must capture more than row counts and distinct-value counts.

# **2. Mathematical and probability foundations**

## **2.1 Representing predicates as random events**

For a randomly selected row from a relation, define:

\\[ A=\\{\text{country = SG}\\} \\]

\\[ B=\\{\text{currency = SGD}\\} \\]

The selectivity of a predicate corresponds to the probability that a randomly selected row satisfies it.

\\[ s(A)=P(A) \\]

For conjunctions:

\\[ s(A\land B)=P(A\cap B) \\]

For disjunctions:

\\[ s(A\lor B)=P(A\cup B) \\]

This allows the optimizer to use probability theory to estimate SQL results.

SQL NULL semantics must be handled separately because predicates may evaluate to TRUE, FALSE or UNKNOWN.

## **2.2 Independence assumption**

If two events are statistically independent:

\\[ P(A\cap B)=P(A)P(B) \\]

Suppose:

\\[ P(A)=0.2 \\]

\\[ P(B)=0.25 \\]

Then:

\\[ P(A\cap B)=0.05 \\]

For 100,000 records:

\\[ \widehat N=5000 \\]

However, country and currency are not necessarily independent.

## **2.3 Conditional probability**

The general relationship is:

\\[ P(A\cap B)=P(A)P(B\mid A) \\]

Suppose 90% of Singapore accounts use SGD.

\\[ P(B\mid A)=0.9 \\]

Therefore:

\\[ P(A\cap B)=0.2(0.9)=0.18 \\]

Actual qualifying rows:

\\[ N=100000(0.18)=18000 \\]

The independence estimate is 5,000 rows, whereas the correlated distribution produces 18,000 rows.

### **Independence versus conditional estimation**

Independence estimate

# **5,000**

Actual joint distribution

# **18,000**

## **2.4 Probability bounds — Fréchet inequalities**

Even without knowing the correlation, the intersection probability has mathematical bounds:

\\[ \max(0,P(A)+P(B)-1) \le P(A\cap B) \le \min(P(A),P(B)) \\]

For:

\\[ P(A)=0.2,\quad P(B)=0.25 \\]

we obtain:

\\[ 0\le P(A\cap B)\le0.2 \\]

Therefore, the actual result could contain anywhere between zero and 20,000 rows.

The independence prediction of 5,000 rows is just one possible value.

### **Possible intersection selectivity**

Predicate A selectivity**20%**

Predicate B selectivity**25%**

Minimum**0%**

Independent**5.00%**

Maximum**20%**

Green represents the feasible range. The orange point represents the independence assumption.

This demonstrates the uncertainty that remains when the statistics catalog contains only marginal distributions.

## **2.5 Inclusion-exclusion principle**

For two predicates:

\\[ P(A\cup B) =P(A)+P(B)-P(A\cap B) \\]

For three predicates:

\\[ \begin{aligned} P(A\cup B\cup C) ={}&P(A)+P(B)+P(C)\\\ &-P(A\cap B)-P(A\cap C)\\\ &-P(B\cap C)+P(A\cap B\cap C) \end{aligned} \\]

Consider:

```
WHERE status = 'FAILED'
   OR risk_level = 'HIGH'
```

Suppose:

- Failed transactions: 5%.
- High-risk transactions: 10%.
- Both conditions: 4%.

The combined selectivity is:

\\[ 0.05+0.10-0.04=0.11 \\]

Adding the two marginal probabilities without subtracting the overlap would overestimate the result.

## **2.6 NULL probability and three-valued logic**

Suppose a column contains:

| Value category | Rows    |
| -------------- | ------- |
| ACTIVE         | 600,000 |
| INACTIVE       | 300,000 |
| NULL           | 100,000 |

For:

```
WHERE status = 'ACTIVE'
```

the selectivity is 0.6.

For:

```
WHERE status <> 'ACTIVE'
```

the selectivity is 0.3, not 0.4.

For:

```
WHERE status IS NULL
```

the selectivity is 0.1.

This means:

\\[ s(\neg A)\ne1-s(A) \\]

in general when SQL UNKNOWN values are possible.

For ordinary comparison predicates:

\\[ P(TRUE)+P(FALSE)+P(UNKNOWN)=1 \\]

A correct cardinality estimator must respect these semantics.

## **2.7 Functional dependencies**

A functional dependency:

\\[ X\rightarrow Y \\]

means that a value of \\(X\\) determines a value of \\(Y\\) within the relation.

Examples:

```
account_id → account_type
transaction_id → transaction_date
branch_id → branch_country
```

Suppose:

```
WHERE branch_id = 101
  AND branch_country = 'SG'
```

If branch 101 is known to belong to Singapore, the second predicate does not further reduce the result.

Multiplying independent selectivities would underestimate the cardinality.

Statistical dependency models approximate such relationships when they are not directly available as enforced constraints.

# **3. Statistics collection and sampling**

## **3.1 What a statistics catalog stores**

A database statistics subsystem may maintain:

| Statistic                | Purpose                             |
| ------------------------ | ----------------------------------- |
| Row count                | Base relation cardinality           |
| Page count               | Storage cost estimation             |
| Average width            | Memory and transfer cost            |
| NULL fraction            | SQL predicate estimation            |
| NDV                      | Distinct-value estimation           |
| Minimum and maximum      | Range boundaries                    |
| Histogram                | Distribution approximation          |
| Most common values       | Heavy-hitter estimation             |
| Multi-column NDV         | Grouping and combination estimation |
| Dependencies             | Correlated predicate estimation     |
| Modification information | Statistics freshness                |

The precise statistics collected vary by engine.

## **3.2 Full scan versus sampled statistics**

A full scan examines every row.

A sampled statistics collection examines a subset and estimates population properties.

Suppose:

```
Table rows:       100,000,000
Average row size: 128 bytes
Sample rows:      100,000
```

Raw full-scan payload:

\\[ 100000000(128)=12.8\text{ GB} \\]

Raw sample payload:

\\[ 100000(128)=12.8\text{ MB} \\]

This is a thousand-fold difference in sampled record payload.

Actual physical I/O savings depend on the sampling method, storage layout and page accesses.

## **3.3 Sampling methods**

| Method                 | Mechanism                          | Important limitation         |
| ---------------------- | ---------------------------------- | ---------------------------- |
| Simple random sampling | Uniform random records             | Random access overhead       |
| Bernoulli sampling     | Include each row probabilistically | May still inspect many pages |
| Systematic sampling    | Select every \\(k\\)-th row        | Periodicity bias             |
| Page or block sampling | Select physical pages              | Clustering bias              |
| Reservoir sampling     | Fixed-size sample of a stream      | Must inspect the stream      |
| Stratified sampling    | Sample predefined groups           | Requires stratum knowledge   |

### **Row sampling versus page sampling**

Row-level random sample

Page-level sample

Page sampling can overrepresent or underrepresent values when similar records are physically clustered.

## **3.4 Sampling error**

For a simple random sample of \\(n\\) independent observations, the approximate standard error of a proportion estimate is:

\\[ SE(\widehat p)= \sqrt{\frac{\widehat p(1-\widehat p)}{n}} \\]

A normal-approximation 95% confidence interval is:

\\[ \widehat p\pm1.96SE(\widehat p) \\]

For a sample without replacement from a finite population, a finite population correction may be appropriate.

Suppose:

\\[ n=10000,\quad \widehat p=0.1 \\]

Then:

\\[ SE=\sqrt{\frac{0.1(0.9)}{10000}}=0.003 \\]

The approximate interval is:

\\[ 0.1\pm0.00588 \\]

or 9.412% to 10.588%.

For a population of 100 million rows, that translates into approximately 9.412 million to 10.588 million qualifying rows.

Even statistically reasonable sampling error can represent hundreds of thousands of records in a large database.

## **3.5 Rare-event sampling**

Rare values present a more difficult problem.

Suppose a particular fraud category appears in only one out of 100,000 transactions:

\\[ p=0.00001 \\]

The probability that an independent sample of size \\(n\\) misses the category completely is:

\\[ P(X=0)=(1-p)^n \\]

### **Rare-value detection simulator**

Population frequency**0.001%**

Sample size**10,000 rows**

Probability of missing value

# **90.48%**

Probability of detecting value

# **9.52%**

Expected sample occurrences**0.10**

Sample for 95% detection**299,572 rows**

Assumes independent sampling. Detecting a value once does not guarantee an accurate frequency estimate.

For a value with frequency 0.001%, approximately 299,572 independent observations are needed to achieve a 95% probability of seeing it at least once.

This matters in banking fraud detection, exception processing and operational incident queries, where rare categories may be the most important categories.

## **3.6 Reservoir sampling**

Reservoir sampling maintains a uniform sample of \\(k\\) records from a stream whose final size may be unknown.

Algorithm R:

```
import random


def reservoir_sample(rows, k, seed=42):
    if k <= 0:
        raise ValueError("k must be positive")

    rng = random.Random(seed)
    reservoir = []

    for i, row in enumerate(rows):
        if i < k:
            reservoir.append(row)
        else:
            j = rng.randrange(i + 1)

            if j < k:
                reservoir[j] = row

    return reservoir
```

Complexity:

\\[ T(N)=O(N) \\]

\\[ M(N)=O(k) \\]

The probability that any particular record remains in the final reservoir is:

\\[ P(\text{selected})=\frac{k}{N} \\]

Reservoir sampling is useful for a streaming statistics collector, although it does not eliminate the cost of reading the input stream.

## **3.7 Statistics freshness**

Suppose statistics were collected when a table contained 10 million records.

A large ingestion job adds another 20 million records, primarily with a new transaction date.

The statistics may now underestimate:

- Total row count.
- Newly introduced date ranges.
- Frequencies of recently introduced statuses.
- Distinct account IDs.
- Distribution skew.

Actual table rowsStatistics snapshot

7M14M21M28M35MDay 1Day 2Day 3Day 4Day 5Refresh

This is an illustrative statistics-snapshot model. Real engines can maintain some row-count metadata separately from distribution statistics.

Statistics can be fresh in terms of table size while still being stale in terms of value distribution.

# **4. Histograms, density, MCV and distinct-value estimation**

## **4.1 Uniform distribution estimator**

The simplest equality estimator assumes all distinct non-NULL values occur equally frequently.

Let:

- \\(N\\) = total rows.
- \\(V\\) = number of distinct non-NULL values.
- \\(f_0\\) = NULL fraction.

Then:

\\[ \widehat N(a=v)=\frac{N(1-f_0)}{V} \\]

Suppose:

```
Transactions:       100,000,000
Distinct accounts:    1,000,000
NULL fraction:                0
```

The predicted number of transactions per account is 100.

But consider this distribution:

| Account category             | Actual transactions per account |
| ---------------------------- | ------------------------------- |
| Dormant account              | 1                               |
| Ordinary retail account      | 50                              |
| Active retail account        | 1,000                           |
| Corporate settlement account | 500,000                         |
| Payment clearing account     | 5,000,000                       |

A single uniform estimate is inadequate for this workload.

## **4.2 Most common values — MCV**

An MCV structure stores frequent values and their estimated frequencies explicitly.

Example transaction status distribution:

02.5M5M7.5M10MCOMPLETEDPENDINGFAILEDREVERSEDOTHER

For 10 million transactions:

| Value                 | Frequency |
| --------------------- | --------- |
| COMPLETED             | 85%       |
| PENDING               | 10%       |
| FAILED                | 3%        |
| REVERSED              | 1.5%      |
| Other values combined | 0.5%      |

The estimator can directly use the recorded frequency for a value appearing in the MCV list.

\\[ \widehat N(\text{FAILED})=10000000(0.03)=300000 \\]

For a value outside the MCV list, a residual uniform estimator may be used.

Let:

- \\(m\\) = number of MCV entries.
- \\(F_m\\) = combined MCV frequency.
- \\(V\\) = estimated distinct non-NULL values.

Then:

\\[ s\_{\text{residual}}= \frac{1-f_0-F_m}{V-m} \\]

provided the denominator is positive.

This prevents heavy hitters from distorting the estimated frequencies of ordinary values.

## **4.3 Histograms**

A histogram compresses a value distribution into a limited number of buckets.

Common designs include:

| Histogram type | Bucket construction                               |
| -------------- | ------------------------------------------------- |
| Equi-width     | Equal value-domain widths                         |
| Equi-depth     | Approximately equal row populations               |
| Singleton      | One distinct value per bucket                     |
| Frequency      | Explicit value frequencies                        |
| Hybrid         | Combines boundaries and frequency information     |
| V-optimal      | Chooses boundaries to minimize an error objective |

Consider transaction amounts:

### **Equi-width versus equi-depth histograms**

Illustrative skewed distribution of 100,000 transaction amounts.Equi-width buckets cover equal value intervals. Equi-depth buckets contain approximately equal populations, so dense regions receive narrower buckets. The two examples are schematic.

## **4.4 Equi-width histogram mathematics**

Suppose the numeric domain is \\([0,1000]\\) and we create five buckets.

Bucket width:

\\[ w=\frac{1000-0}{5}=200 \\]

| Bucket | Interval    | Rows   |
| ------ | ----------- | ------ |
| 1      | [0, 200)    | 55,000 |
| 2      | [200, 400)  | 25,000 |
| 3      | [400, 600)  | 10,000 |
| 4      | [600, 800)  | 7,000  |
| 5      | [800, 1000] | 3,000  |

Estimate:

```
WHERE amount < 300
```

The first bucket contributes all 55,000 rows.

Assuming a uniform distribution inside the second bucket:

\\[ 25000\frac{300-200}{400-200}=12500 \\]

Total:

\\[ \widehat N=55000+12500=67500 \\]

### **Histogram range estimator**

Predicate: amount below**300**

Estimated qualifying rows

# **67,500**

Estimated selectivity

# **67.50%**

Green regions represent estimated qualifying mass. Interpolation assumes uniform density inside each bucket.

## **4.5 Equi-depth histogram mathematics**

For \\(N\\) rows and \\(B\\) buckets, the target population is:

\\[ H=\frac{N}{B} \\]

With 100,000 rows and five buckets:

\\[ H=20000 \\]

Boundaries are chosen near the 20th, 40th, 60th and 80th percentiles.

An illustrative histogram:

| Bucket | Value interval | Rows   |
| ------ | -------------- | ------ |
| 1      | 0–70           | 20,000 |
| 2      | 70–140         | 20,000 |
| 3      | 140–240        | 20,000 |
| 4      | 240–400        | 20,000 |
| 5      | 400–1000       | 20,000 |

Estimate the rows below 100:

\\[ 20000+ 20000\frac{100-70}{140-70} \\]

\\[ \widehat N\approx28571 \\]

Equi-depth histograms allocate greater resolution to dense parts of the distribution.

Heavy repeated values complicate bucket construction because a single value may contain more rows than the desired bucket population.

## **4.6 Cumulative distribution functions**

The cumulative distribution function is:

\\[ F(x)=P(X\le x) \\]

Range selectivity can be calculated from CDF differences.

For a continuous variable:

\\[ P(a\<X\le b)=F(b)-F(a) \\]

For discrete values and inclusive lower bounds:

\\[ P(a\le X\le b)=F(b)-F(a^-) \\]

where \\(F(a^-)\\) excludes the probability mass at \\(a\\).

0%25%50%75%100%02505007501000

A histogram is effectively a compressed approximation of the underlying probability distribution or its CDF.

## **4.7 Distinct-value estimation**

The number of distinct values is commonly abbreviated NDV.

```
SELECT COUNT(DISTINCT account_id)
FROM transactions;
```

NDV is needed for:

- Equality selectivity.
- Join selectivity.
- GROUP BY cardinality.
- DISTINCT cardinality.
- Hash-table sizing.
- Index access estimates.

Exact NDV computation using a hash set requires memory proportional to the number of distinct values.

\\[ M=O(V) \\]

For billions of distinct identifiers, maintaining exact sets may be impractical.

## **4.8 HyperLogLog**

HyperLogLog is a probabilistic distinct-counting algorithm.

It does not store every distinct value.

Instead:

1. Hash each value.
2. Use part of the hash to select a register.
3. Measure the position of the first set bit in the remaining hash.
4. Retain the maximum observed rank in each register.
5. Combine registers using a corrected harmonic estimator.

### **HyperLogLog register update**

Example 16-bit hash for illustration

0

1

0

1

0

0

0

0

1

1

0

1

0

1

1

0

Register selector: 0101Register 5

Remaining leading zeros: 4Rank 5

Only the maximum rank is retained for each register. Repeated occurrences of the same hashed value do not increase the register indefinitely.

The raw estimator has the form:

\\[ \widehat V= \alpha_m \frac{m^2}{\sum\_{j=1}^{m}2^{-M_j}} \\]

where \\(m\\) is the register count and \\(M_j\\) is the stored rank.

Approximate relative standard error:

\\[ RSE\approx\frac{1.04}{\sqrt m} \\]

### **HyperLogLog memory–accuracy trade-off**

Precision bits**14**

Registers

# **16,384**

Approximate RSE

# **0.813%**

Packed 6-bit register payload**12.00 KiB**

One byte per register**16.00 KiB**

Excludes metadata and runtime overhead. RSE is an approximate statistical error, not a guaranteed maximum error.

HyperLogLog is mergeable: corresponding registers can be combined using their maximum values, assuming compatible hash functions and precision.

However, HyperLogLog over a sample estimates the distinct count of the sample. It does not automatically estimate the distinct count of the entire unsampled population.

## **4.9 Other statistical sketches**

| Sketch           | Primary purpose                            |
| ---------------- | ------------------------------------------ |
| HyperLogLog      | Distinct count                             |
| Count-Min Sketch | Approximate value frequency                |
| Space-Saving     | Heavy-hitter discovery                     |
| KLL sketch       | Approximate quantiles                      |
| t-digest         | Quantile estimation, particularly tails    |
| MinHash          | Set similarity                             |
| Bloom filter     | Probabilistic membership                   |
| Theta sketch     | Approximate set cardinality and operations |

These structures are useful when designing distributed or streaming statistics systems.

They solve different statistical problems and should not be treated as interchangeable.

# **5. Correlated predicates and multidimensional statistics**

## **5.1 Positive and negative dependency**

For numeric variables, Pearson correlation measures linear association.

\\[ \rho\_{X,Y}= \frac{\operatorname{Cov}(X,Y)} {\sigma_X\sigma_Y} \\]

A positive correlation indicates that larger values of one variable tend to accompany larger values of another.

A negative correlation indicates an inverse linear relationship.

\text{Learn more}

For cardinality estimation, Pearson correlation alone is insufficient.

Two variables may have:

- Strong nonlinear dependency.
- Categorical dependency.
- Conditional dependency.
- Perfect functional dependency.
- Zero linear correlation but substantial statistical dependence.

Country and currency, for example, are categorical attributes. A contingency table is more appropriate than a Pearson coefficient.

## **5.2 Joint distribution table**

Consider our established banking distribution:

| Country | SGD    | USD    | Total   |
| ------- | ------ | ------ | ------- |
| SG      | 18,000 | 2,000  | 20,000  |
| US      | 7,000  | 73,000 | 80,000  |
| Total   | 25,000 | 75,000 | 100,000 |

### **Joint distribution heatmap**

Joint frequencies preserve information lost when country and currency are summarized independently.

With the joint table, the estimator can directly predict:

```
WHERE country = 'SG'
  AND currency = 'SGD'
```

as 18,000 rows.

## **5.3 Mutual information**

Mutual information measures how much knowledge of one variable reduces uncertainty about another.

\\[ I(X;Y)= \sum\_{x,y} P(x,y)\log_2 \frac{P(x,y)}{P(x)P(y)} \\]

If the variables are independent:

\\[ I(X;Y)=0 \\]

For dependent variables, mutual information is positive.

This provides a possible strategy for selecting column combinations worth collecting multivariate statistics for.

Instead of collecting statistics for every possible combination, an engine can prioritize:

- Frequently co-filtered columns.
- Columns with high observed dependency.
- Columns involved in important joins.
- Columns whose estimation errors cause expensive plan changes.

## **5.4 The dimensionality problem**

Suppose a table contains 50 columns.

The number of possible two-column statistics is:

\\[ \binom{50}{2}=1225 \\]

Three-column statistics:

\\[ \binom{50}{3}=19600 \\]

Five-column statistics:

\\[ \binom{50}{5}=2118760 \\]

Collecting all possible multivariate distributions is infeasible.

If ten attributes each have 100 possible values, a complete joint frequency table could contain:

\\[ 100^{10}=10^{20} \\]

cells.

This is the curse of dimensionality.

Practical solutions include:

- Sparse joint MCV lists.
- Functional dependency summaries.
- Multidimensional histograms.
- Workload-driven statistics selection.
- Bayesian networks.
- Autoregressive probability models.
- Sample-based estimators.

## **5.5 Multi-column NDV**

Consider:

```
SELECT
    country_code,
    currency_code,
    COUNT(*)
FROM accounts
GROUP BY
    country_code,
    currency_code;
```

If country has 100 distinct values and currency has 150 distinct values, independence may suggest up to:

\\[ 100(150)=15000 \\]

groups.

But the actual table might contain only 400 valid combinations.

A multi-column NDV statistic captures this information.

Group cardinality has an upper bound:

\\[ V(X,Y)\le \min(N,V(X)V(Y)) \\]

and, for the same nonempty population:

\\[ V(X,Y)\ge\max(V(X),V(Y)) \\]

when distinct combinations are defined consistently, including treatment of NULL.

An accurate group estimate directly improves Hash Aggregate memory sizing.

## **5.6 Exponential backoff**

When no joint distribution is available, some estimation models reduce the strength of the independence assumption.

An illustrative exponential backoff model sorts predicate selectivities from most selective to least selective:

\\[ s_1\le s_2\le\cdots\le s_k \\]

Then estimates:

\\[ s\_{\text{combined}}= s_1s_2^{1/2}s_3^{1/4}s_4^{1/8}\cdots \\]

For three predicates with selectivities 0.01, 0.1 and 0.2:

Independence:

\\[ 0.01(0.1)(0.2)=0.0002 \\]

Exponential backoff:

\\[ 0.01(0.1^{1/2})(0.2^{1/4}) \approx0.002115 \\]

For 10 million records:

| Model                    | Estimated rows       |
| ------------------------ | -------------------- |
| Independence             | 2,000                |
| Exponential backoff      | 21,147 approximately |
| Strongest predicate only | 100,000              |

Backoff can mitigate severe underestimation caused by positive dependencies, but it is still a heuristic.

It can overestimate negatively correlated predicates or impossible combinations.

The formula above is a teaching model, not a universal reproduction of every SQL Server CE version's internal calculation.

# **6. Advanced join cardinality estimation**

## **6.1 Exact equality join formula**

For ordinary SQL equality joins, excluding NULL keys:

\\[ |R\bowtie S|= \sum\_{k\ne NULL}f_R(k)f_S(k) \\]

where \\(f_R(k)\\) and \\(f_S(k)\\) are key frequencies.

Example:

| Account ID | Rows in R | Rows in S | Join output |
| ---------- | --------- | --------- | ----------- |
| 101        | 10        | 20        | 200         |
| 102        | 1         | 2         | 2           |
| 103        | 2         | 3         | 6           |
| 104        | 0         | 100       | 0           |
| **Total**  | **13**    | **125**   | **208**     |

A join does not simply combine one row from each side. Duplicate keys multiply.

### **Join multiplicity for one matching key**

This formula is also essential for detecting accidental financial double counting.

## **6.2 Uniform join estimator**

Assume:

- Uniform key frequencies.
- No NULL keys.
- Compatible key domains.
- The smaller distinct-key set is contained in the larger one.

Then:

\\[ \widehat J= \frac{N_RN_S}{\max(V_R,V_S)} \\]

Derivation:

\\[ \widehat J= \min(V_R,V_S) \frac{N_R}{V_R} \frac{N_S}{V_S} \\]

which simplifies to the preceding expression.

The containment assumption is essential. If the key domains are disjoint, the actual join cardinality is zero.

## **6.3 Domain overlap**

Consider two relations with 1,000 distinct keys each.

### **Key-domain overlap changes join cardinality**

**Full overlap**

**Partial overlap**

**No overlap**

If \\(D\\) distinct keys are shared:

\\[ \widehat J= D\frac{N_R}{V_R}\frac{N_S}{V_S} \\]

The conventional containment estimator substitutes:

\\[ D=\min(V_R,V_S) \\]

But this may be incorrect for filtered relations, historical partitions or independently generated identifiers.

## **6.4 Foreign-key and primary-key joins**

Suppose:

```
SELECT *
FROM transactions AS t
JOIN accounts AS a
    ON a.account_id = t.account_id;
```

If:

- `accounts.account_id` is unique.
- Every transaction has a non-NULL valid account ID.
- The parent table is not filtered.
- Referential integrity holds.

Then:

\\[ |T\bowtie A|=|T| \\]

This is stronger information than a statistical estimate.

If the parent is filtered:

```
WHERE a.country_code = 'SG'
```

then the join result depends on the transaction-weighted distribution of Singapore accounts.

Suppose Singapore contains 20% of all accounts but generates 60% of all transactions.

An estimator assuming uniform transaction activity across accounts predicts:

\\[ 0.2N_T \\]

Actual:

\\[ 0.6N_T \\]

This is cross-table correlation.

## **6.5 Heavy-hitter join estimation**

Consider two tables with one million rows each and 100,000 distinct join keys.

Each contains a hot key appearing 100,000 times.

The uniform estimator predicts:

\\[ \frac{10^6(10^6)}{10^5}=10^7 \\]

But the hot key alone produces:

\\[ 100000(100000)=10^{10} \\]

Ten billion rows from a single key.

03B6B9B12BUniform estimateHot key alone

The true cardinality is at least 1,000 times larger than the uniform estimate.

An MCV-aware join estimator can separate:

\\[ \widehat J= J\_{\text{MCV-MCV}} +J\_{\text{MCV-tail}} +J\_{\text{tail-MCV}} +J\_{\text{tail-tail}} \\]

For shared MCV keys:

\\[ J\_{\text{MCV-MCV}}= N_RN_S \sum\_{k\in M_R\cap M_S} p_R(k)p_S(k) \\]

Residual components require assumptions about unmatched heavy hitters and tail-domain overlap.

## **6.6 Semi-join cardinality**

For:

```
SELECT *
FROM accounts AS a
WHERE EXISTS (
    SELECT 1
    FROM transactions AS t
    WHERE t.account_id = a.account_id
);
```

the number of matching transactions does not multiply the account row.

Exact cardinality:

\\[ |R\ltimes S|= \sum\_{k:f_S(k)>0}f_R(k) \\]

The upper bound is:

\\[ |R\ltimes S|\le|R| \\]

This differs fundamentally from ordinary inner-join estimation.

## **6.7 Anti-join cardinality**

For an ordinary equality-based `NOT EXISTS` anti-join:

\\[ |R\triangleright S| = |R|-|R\ltimes S| \\]

NULL join keys in the outer relation are unmatched by ordinary equality and therefore can survive the anti-join.

`NOT IN` has different NULL behavior and cannot always use the same estimation or transformation rules.

## **6.8 Left outer join cardinality**

A left outer join preserves unmatched left records.

\\[ |R\mathbin{\leftouterjoin}S| = |R\bowtie S|+ |R\triangleright S| \\]

Therefore:

\\[ |R\mathbin{\leftouterjoin}S|\ge|R| \\]

A simplistic estimator using only:

\\[ \max(|R|,\widehat J) \\]

may satisfy the lower bound but still be inaccurate.

For example, if one left row has 100 matches and 99 left rows have no matches, the outer join returns 199 rows, not 100.

## **6.9 Inequality and range joins**

Consider:

```
SELECT *
FROM transactions AS t
JOIN exchange_rates AS r
    ON t.transaction_time >= r.valid_from
   AND t.transaction_time < r.valid_to;
```

The equality NDV formula is not applicable.

For a simpler inequality join \\(X\<Y\\):

\\[ P(X\<Y)= \int F_X(y^-)\\,dF_Y(y) \\]

Estimated output:

\\[ \widehat J=N_XN_YP(X\<Y) \\]

Temporal interval joins additionally require knowledge of:

- Interval lengths.
- Overlapping intervals.
- Gaps.
- Time-zone normalization.
- Correlation with currency or account type.

For financial systems, a non-overlap invariant on exchange-rate validity intervals may provide more useful information than a generic selectivity heuristic.

# **7. Q-error, error propagation and optimizer sensitivity**

## **7.1 Measuring cardinality estimation quality**

A commonly used metric in database research is Q-error.

\\[ Q(E,A)= \max\left(\frac EA,\frac AE\right) \\]

where:

- \\(E\\) is estimated cardinality.
- \\(A\\) is actual cardinality.

For positive cardinalities, Q-error is symmetric.

| Estimated | Actual    | Q-error |
| --------- | --------- | ------- |
| 1,000     | 1,000     | 1       |
| 1,000     | 10,000    | 10      |
| 10,000    | 1,000     | 10      |
| 100       | 1,000,000 | 10,000  |

For zero cardinalities, one practical convention is:

\\[ Q(E,A)= \max\left( \frac{\max(1,E)}{\max(1,A)}, \frac{\max(1,A)}{\max(1,E)} \right) \\]

This avoids division by zero but loses some distinction between zero and one-row estimates. Track zero-result prediction errors separately when they matter.

## **7.2 Signed logarithmic error**

Q-error does not indicate whether the estimate is too high or too low.

A signed logarithmic metric is:

\\[ L=\log_2\frac{\max(1,E)}{\max(1,A)} \\]

| Signed error | Interpretation                     |
| ------------ | ---------------------------------- |
| -10          | Approximately 1,024× underestimate |
| -3           | 8× underestimate                   |
| -1           | 2× underestimate                   |
| 0            | Exact                              |
| +1           | 2× overestimate                    |
| +3           | 8× overestimate                    |
| +10          | Approximately 1,024× overestimate  |

This is particularly useful for monitoring systematic estimator bias.

## **7.3 Error propagation across joins**

Consider a left-deep join chain:

```
Customers
    → Accounts
        → Transactions
            → Ledger entries
                → Settlement records
```

Suppose the estimator underestimates the first relation by a factor of two, and every subsequent join selectivity introduces another factor-of-two underestimate.

Under a simplified multiplicative model:

\\[ \frac{A_k}{E_k}=2^k \\]

0×20×40×60×80×Base filterJoin 1Join 2Join 3Join 4Join 5

More generally:

\\[ \widehat J=\widehat N_R\widehat N_S\widehat s \\]

\\[ J=N_RN_Ss \\]

Thus:

\\[ \frac{\widehat J}{J} = \frac{\widehat N_R}{N_R} \frac{\widehat N_S}{N_S} \frac{\widehat s}{s} \\]

Errors from both inputs and the join selectivity can compound.

They can also partially cancel. Error propagation is not guaranteed to increase monotonically at every operator.

## **7.4 Error amplification through memory grants**

Suppose a Hash Join build input is estimated to contain 100,000 records.

Estimated retained memory per record:

```
Row payload:       64 bytes
Hash metadata:     32 bytes
Allocation cost:   32 bytes
Total:            128 bytes
```

Estimated memory:

\\[ 100000(128)=12.8\text{ MB} \\]

Actual build cardinality: 5 million rows.

Actual modeled requirement:

\\[ 5000000(128)=640\text{ MB} \\]

### **Cardinality error becomes memory pressure**

Estimated hash-build requirement

**12.8 MB**

Actual modeled hash-build requirement

**640 MB**

# **50× larger than estimated**

Illustrative memory accounting. Actual engine grants include additional operator-specific overhead and execution policies.

Possible consequences:

- Hash partitioning and disk spills.
- External sorting.
- Additional temporary storage I/O.
- Increased execution latency.
- Greater contention for shared workspace.
- Reduced workload throughput.

Overestimation is also harmful because oversized memory grants may reduce concurrency.

## **7.5 Plan regret versus Q-error**

A cardinality estimate can have a large Q-error without changing the selected plan.

Conversely, a relatively small error near a plan crossover can change the selected algorithm.

Define modeled plan regret:

\\[ R= \frac{C\_{\text{actual}}(P\_{\text{selected}})} {C\_{\text{actual}}(P\_{\text{best}})} \\]

In practice, the best possible plan is generally unknown. Experiments can instead compare against the best measured candidate.

| Metric             | What it measures                          |
| ------------------ | ----------------------------------------- |
| Q-error            | Cardinality prediction accuracy           |
| Signed log error   | Direction and magnitude of bias           |
| Plan regret        | Consequence of selecting an inferior plan |
| Spill frequency    | Memory-related execution consequence      |
| Latency percentile | User-visible performance                  |
| Throughput         | System-wide workload consequence          |

For production optimization, improving Q-error is useful only insofar as it improves planning decisions or operational outcomes.

## **7.6 Robust optimization**

A conventional optimizer selects a plan using point estimates.

A robust optimizer may consider uncertainty:

\\[ N\in[N\_{\min},N\_{\max}] \\]

Rather than minimizing cost at one estimate, it could minimize expected cost:

\\[ P^\*= \arg\min_P \mathbb E[C(P,N)] \\]

Or worst-case cost over a defined uncertainty set:

\\[ P^\*= \arg\min_P \max\_{N\in\mathcal U}C(P,N) \\]

This may favor a plan that is slightly slower under ideal conditions but less vulnerable to catastrophic estimation errors.

For high-criticality banking workloads, predictable tail latency may be more important than obtaining the fastest plan for the median parameter.

# **8. Production cardinality estimator internals**

## **8.1 SQL Server cardinality estimation architecture**

SQL Server integrates cardinality estimation into its query optimizer. Its statistical inputs include histograms, density vectors, row counts, constraints and available parameter information.

SQL Server's estimator implementation is proprietary. The architecture here represents documented behavior and conceptual relationships rather than a reconstruction of its internal source code.

## **8.2 SQL Server statistics object**

A SQL Server statistics object contains three major components:

| Component         | Information                                         |
| ----------------- | --------------------------------------------------- |
| Statistics header | Rows, sampled rows, update date, histogram steps    |
| Density vector    | Density information for leading column combinations |
| Histogram         | Distribution of the first statistics key column     |

Inspect an existing statistics object:

```
DBCC SHOW_STATISTICS (
    'dbo.transactions',
    'ix_transactions_account'
);
```

Or retrieve the components separately:

```
DBCC SHOW_STATISTICS (
    'dbo.transactions',
    'ix_transactions_account'
)
WITH STAT_HEADER;
```

```
DBCC SHOW_STATISTICS (
    'dbo.transactions',
    'ix_transactions_account'
)
WITH DENSITY_VECTOR;
```

```
DBCC SHOW_STATISTICS (
    'dbo.transactions',
    'ix_transactions_account'
)
WITH HISTOGRAM;
```

SQL Server histograms contain at most 200 steps.

## **8.3 SQL Server histogram internals**

A histogram step exposes five important values.

| Field                 | Meaning                                                                 |
| --------------------- | ----------------------------------------------------------------------- |
| `RANGE_HI_KEY`        | Upper boundary value                                                    |
| `RANGE_ROWS`          | Estimated rows between boundaries, excluding the current upper boundary |
| `EQ_ROWS`             | Estimated rows equal to the upper boundary                              |
| `DISTINCT_RANGE_ROWS` | Estimated distinct values inside the range                              |
| `AVG_RANGE_ROWS`      | Average frequency of distinct values inside the range                   |

Consider this illustrative histogram:

| RANGE_HI_KEY | RANGE_ROWS | EQ_ROWS | DISTINCT_RANGE_ROWS | AVG_RANGE_ROWS |
| ------------ | ---------- | ------- | ------------------- | -------------- |
| 100          | 0          | 500     | 0                   | 1              |
| 200          | 9,000      | 1,000   | 90                  | 100            |
| 300          | 18,000     | 5,000   | 90                  | 200            |
| 400          | 4,500      | 500     | 90                  | 50             |

### **Inside a SQL Server histogram step**

Blue areas represent range populations; green spikes represent equality frequencies at boundary values. Schematic, not a density-scaled plot.

For:

```
WHERE account_id = 300
```

the boundary frequency provides an estimate of 5,000 rows.

For:

```
WHERE account_id = 250
```

a simplified within-range estimate is:

\\[ \frac{18000}{90}=200 \\]

The histogram therefore distinguishes popular boundary values from ordinary values inside a range.

## **8.4 Density vectors**

Consider:

```
CREATE STATISTICS st_country_currency_status
ON dbo.accounts (
    country_code,
    currency_code,
    status
);
```

The statistics object can contain density information for leading combinations:

```
(country_code)

(country_code, currency_code)

(country_code, currency_code, status)
```

An illustrative density vector:

| Columns                   | All density | Approximate distinct combinations |
| ------------------------- | ----------- | --------------------------------- |
| Country                   | 0.01        | 100                               |
| Country, Currency         | 0.0025      | 400                               |
| Country, Currency, Status | 0.0005      | 2,000                             |

Density is approximately the reciprocal of distinct combinations:

\\[ D=\frac1V \\]

However, this does not mean that SQL Server stores a complete multivariate histogram or exact frequencies for every country-currency-status combination.

The histogram belongs to the leading statistics column.

## **8.5 SQL Server CE70 versus CE120+**

SQL Server introduced substantial cardinality estimation changes beginning with SQL Server 2014 and compatibility level 120.

| Assumption                      | Legacy CE70                            | CE120 and subsequent models               |
| ------------------------------- | -------------------------------------- | ----------------------------------------- |
| Multiple predicates             | Strong independence assumption         | Correlation-aware heuristics              |
| Equality join containment       | Simple containment                     | Base containment                          |
| Distribution handling           | Histogram-based uniformity assumptions | Updated estimation algorithms             |
| Parameter and feedback behavior | Legacy behavior                        | Additional version-dependent capabilities |

Microsoft documents the transition from independence to correlation assumptions and from simple containment to base containment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Simple containment**

Conceptually, local filtering is incorporated before estimating matching join populations.

### **Base containment**

Conceptually, matching relationships are estimated using base-table distributions, with filter selectivity incorporated into the broader estimation process.

The distinction matters when filters select different subsets of related tables.

Neither assumption guarantees accurate estimates for arbitrary correlated joins.

## **8.6 Compare cardinality estimation models**

Inspect the database compatibility level:

```
SELECT
    name,
    compatibility_level
FROM sys.databases
WHERE database_id = DB_ID();
```

Inspect the legacy CE database-scoped setting:

```
SELECT
    name,
    value
FROM sys.database_scoped_configurations
WHERE name = 'LEGACY_CARDINALITY_ESTIMATION';
```

For a controlled experiment:

```
SELECT
    a.account_id,
    t.amount
FROM dbo.accounts AS a
JOIN dbo.transactions AS t
    ON t.account_id = a.account_id
WHERE a.country_code = 'SG'
  AND a.currency_code = 'SGD'
OPTION (
    USE HINT(
        'FORCE_LEGACY_CARDINALITY_ESTIMATION'
    ),
    RECOMPILE
);
```

Compare with:

```
OPTION (RECOMPILE);
```

Check the `CardinalityEstimationModelVersion` property in the resulting execution plans.

Do not change the entire database compatibility level simply to resolve one query's cardinality issue. A compatibility-level change can affect many other optimizer and execution features.

## **8.7 SQL Server statistics diagnostics**

```
SELECT
    s.name AS statistics_name,
    s.auto_created,
    s.user_created,
    s.no_recompute,
    p.last_updated,
    p.rows,
    p.rows_sampled,
    p.steps,
    p.modification_counter,
    CAST(
        100.0 * p.rows_sampled
        / NULLIF(p.rows, 0)
        AS DECIMAL(10, 2)
    ) AS sample_percent
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS p
WHERE s.object_id =
    OBJECT_ID('dbo.transactions');
```

Inspect the histogram programmatically:

```
SELECT *
FROM sys.dm_db_stats_histogram(
    OBJECT_ID('dbo.transactions'),
    (
        SELECT stats_id
        FROM sys.stats
        WHERE object_id =
            OBJECT_ID('dbo.transactions')
          AND name =
            'ix_transactions_account'
    )
);
```

This is useful for building automated statistics and execution-plan correlation tooling.

## **8.8 Filtered statistics**

Suppose only 0.01% of transactions have status `FAILED`, but these transactions are operationally important.

```
CREATE STATISTICS st_failed_transaction_date
ON dbo.transactions (
    transaction_date
)
WHERE status = 'FAILED';
```

This statistics object describes the transaction-date distribution within the failed population.

A filtered statistic can be particularly useful when a small, operationally important subset has a very different distribution from the entire table.

The optimizer must be able to establish that the query's predicates are compatible with the statistics filter.

## **8.9 Ascending-key problem**

Transaction timestamps are frequently append-oriented.

```
Statistics histogram maximum:
2026-12-18

Current data maximum:
2026-12-20
```

A query for recent transactions may reference values beyond the histogram's known range.

```
WHERE transaction_date >= '2026-12-19'
```

The optimizer cannot directly obtain the frequency of these new values from the old histogram.

Modern CE models contain mechanisms for estimating out-of-range values, but substantial ingestion or rapidly changing distributions can still cause estimation problems.

Potential engineering responses include:

- Appropriate statistics refresh policies.
- Incremental statistics for suitable partitioned tables.
- Targeted statistics on frequently queried populations.
- Monitoring newly introduced value ranges.
- Evaluating parameter-sensitive plan behavior.

## **8.10 PostgreSQL cardinality estimation architecture**

PostgreSQL's open-source planner provides an excellent opportunity to study actual estimator implementations.

Its statistical subsystem separates:

```
Relation statistics
    pg_class

Single-column statistics
    pg_statistic / pg_stats

Extended statistics definitions
    pg_statistic_ext

Extended statistics data
    pg_statistic_ext_data
```

The planner uses catalog information and selectivity functions to estimate base restrictions and joins. Its documentation includes worked examples showing how these estimates are constructed.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org+1



## **8.11 PostgreSQL&#x20;**`pg_stats`

```
SELECT
    schemaname,
    tablename,
    attname,
    null_frac,
    avg_width,
    n_distinct,
    most_common_vals,
    most_common_freqs,
    histogram_bounds,
    correlation
FROM pg_stats
WHERE schemaname = 'public'
  AND tablename = 'transactions';
```

| Column              | Meaning                                                              |
| ------------------- | -------------------------------------------------------------------- |
| `null_frac`         | Fraction of NULL records                                             |
| `avg_width`         | Average stored value width                                           |
| `n_distinct`        | Distinct-count estimate or scaling factor                            |
| `most_common_vals`  | Frequent values                                                      |
| `most_common_freqs` | Frequencies of those values                                          |
| `histogram_bounds`  | Approximate distribution boundaries                                  |
| `correlation`       | Correlation between logical value ordering and physical row ordering |

The last property is important.

PostgreSQL's `pg_stats.correlation` is not the statistical dependency between two different columns. It helps the planner reason about physical locality, particularly the cost of index-based access.

## **8.12 Negative&#x20;**`n_distinct`

PostgreSQL can represent distinct cardinality as a negative scaling factor.

Suppose:

```
n_distinct = -0.25
```

For a table estimated to contain 10 million rows:

\\[ \widehat V=0.25(10000000)=2500000 \\]

A value of -1 generally represents a column whose distinct count scales approximately with the table's row count, as is typical of a unique identifier.

This representation helps avoid treating the distinct count as permanently fixed while the relation grows.

## **8.13 PostgreSQL equality estimation**

Suppose the catalog contains:

```
null_frac = 0.05

n_distinct = 1000

MCV frequencies:
    0.20
    0.10
    0.05
```

For an equality predicate matching the first MCV:

\\[ s=0.20 \\]

For an ordinary value outside the MCV list:

\\[ s\approx \frac{1-0.05-0.35}{1000-3} \\]

\\[ s\approx0.0006018 \\]

For a million-row relation, that corresponds to approximately 602 rows.

Actual PostgreSQL selectivity functions include additional handling for operator semantics, available statistics, uniqueness and special cases.

## **8.14 PostgreSQL extended statistics**

PostgreSQL supports three important categories of extended statistics:

| Type           | Purpose                                 |
| -------------- | --------------------------------------- |
| `dependencies` | Approximate functional dependencies     |
| `ndistinct`    | Distinct combinations across attributes |
| `mcv`          | Frequently occurring combinations       |

Create an extended statistics object:

```
CREATE STATISTICS st_account_distribution
(
    dependencies,
    ndistinct,
    mcv
)
ON
    country_code,
    currency_code,
    status
FROM accounts;

ANALYZE accounts;
```

Inspect:

```
SELECT
    statistics_name,
    attnames,
    kinds,
    n_distinct,
    dependencies,
    most_common_vals,
    most_common_freqs,
    most_common_base_freqs
FROM pg_stats_ext
WHERE tablename = 'accounts';
```

The base frequencies help identify combinations whose observed frequencies differ from what independent marginal distributions would predict.

Extended statistics are valuable for suitable same-table predicates and grouping estimates. PostgreSQL 18 does not generally use these extended statistics directly to estimate cross-table join selectivity.

## **8.15 PostgreSQL source-code investigation**

Study the PostgreSQL 18 source tree.

| Source file                               | Engineering responsibility                 |
| ----------------------------------------- | ------------------------------------------ |
| `src/backend/commands/analyze.c`          | Statistics collection                      |
| `src/backend/utils/adt/selfuncs.c`        | Restriction and join selectivity functions |
| `src/backend/optimizer/path/clausesel.c`  | Combining clause selectivities             |
| `src/backend/optimizer/path/costsize.c`   | Relation sizing and physical costing       |
| `src/backend/statistics/dependencies.c`   | Functional dependency statistics           |
| `src/backend/statistics/mcv.c`            | Multivariate MCV statistics                |
| `src/backend/statistics/mvdistinct.c`     | Multivariate distinct estimation           |
| `src/backend/statistics/extended_stats.c` | Extended statistics coordination           |

Important functions to investigate:

```
eqsel
eqjoinsel
scalarltsel
scalarlesel
clauselist_selectivity
estimate_num_groups
set_baserel_size_estimates
```

Conceptual flow:

Start with the [PostgreSQL 18 optimizer source](https://github.com/postgres/postgres/tree/REL_18_STABLE/src/backend/optimizer?utm_source=chatgpt.com) and [selectivity implementation](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/utils/adt/selfuncs.c?utm_source=chatgpt.com).

## **8.16 PostgreSQL statistics target**

Inspect:

```
SHOW default_statistics_target;
```

Increase the target for a particularly important column:

```
ALTER TABLE transactions
ALTER COLUMN account_id
SET STATISTICS 1000;

ANALYZE transactions;
```

The statistics target influences collection effort and the amount of distribution detail retained.

Higher targets can improve estimates for skewed distributions, but increase:

- Statistics collection work.
- Catalog storage.
- Planning overhead.

A targeted adjustment is usually more appropriate than increasing statistics detail for every column indiscriminately.

Restore the default behavior:

```
ALTER TABLE transactions
ALTER COLUMN account_id
SET STATISTICS -1;
```

## **8.17 MySQL InnoDB cardinality estimation**

MySQL's statistics architecture includes both storage-engine statistics and server-level histogram information.

InnoDB normally persists optimizer statistics across server restarts. Index cardinality estimates can be derived from sampled index pages, with the sampling effort configurable.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **8.18 MySQL persistent index statistics**

```
SELECT
    database_name,
    table_name,
    last_update,
    n_rows,
    clustered_index_size,
    sum_of_other_index_sizes
FROM mysql.innodb_table_stats
WHERE database_name = DATABASE()
  AND table_name = 'transactions';
```

Inspect index statistics:

```
SELECT
    index_name,
    stat_name,
    stat_value,
    sample_size,
    stat_description
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name = 'transactions'
ORDER BY
    index_name,
    stat_name;
```

Typical index statistics include:

```
n_diff_pfx01
n_diff_pfx02
n_diff_pfx03
n_leaf_pages
size
```

The `n_diff_pfxNN` values represent estimated distinct combinations for index key prefixes.

For a composite index:

```
CREATE INDEX ix_country_currency
ON accounts (
    country_code,
    currency_code
);
```

the prefix statistics can provide information about distinct countries and distinct country-currency combinations.

This is not equivalent to maintaining exact joint frequencies for every combination.

## **8.19 MySQL histogram internals**

MySQL 8.4 supports singleton and equi-height column histograms. Singleton buckets represent individual values, while equi-height buckets summarize ranges with cumulative frequencies and distinct-value information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



Create a histogram:

```
ANALYZE TABLE transactions
UPDATE HISTOGRAM ON status
WITH 32 BUCKETS;
```

Inspect:

```
SELECT
    COLUMN_NAME,
    JSON_PRETTY(HISTOGRAM)
FROM INFORMATION_SCHEMA.COLUMN_STATISTICS
WHERE SCHEMA_NAME = DATABASE()
  AND TABLE_NAME = 'transactions';
```

An illustrative singleton histogram:

```
{
  "buckets": [
    ["COMPLETED", 0.85],
    ["FAILED", 0.88],
    ["PENDING", 0.98],
    ["REVERSED", 1.0]
  ],
  "null-values": 0,
  "histogram-type": "singleton",
  "sampling-rate": 1
}
```

Frequencies are derived from differences between cumulative values.

For `FAILED`:

\\[ 0.88-0.85=0.03 \\]

Drop the histogram when the experiment is complete:

```
ANALYZE TABLE transactions
DROP HISTOGRAM ON status;
```

## **8.20 MySQL index dives**

An index dive investigates index boundaries to estimate the number of records satisfying a range.

For:

```
WHERE account_id BETWEEN 1000 AND 2000
```

the optimizer may use storage-engine index information to estimate the size of the range.

For multiple equality ranges:

```
WHERE account_id IN (
    101, 102, 103, 104, 105
)
```

the optimizer must balance the cost of investigating individual ranges against using existing index statistics.

Inspect:

```
SHOW VARIABLES LIKE 'eq_range_index_dive_limit';
```

Use optimizer trace to examine which estimation methods are applied to a specific query.

## **8.21 MySQL source-code investigation**

Explore the [MySQL server source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com), selecting the appropriate 8.4 release branch or tag.

Relevant areas include:

| Source area                                  | Responsibility                                          |
| -------------------------------------------- | ------------------------------------------------------- |
| `storage/innobase/dict/dict0stats.cc`        | InnoDB statistics collection                            |
| `sql/histograms/`                            | Histogram implementations                               |
| `sql/range_optimizer/`                       | Range access analysis                                   |
| `sql/sql_optimizer.cc`                       | Server optimizer coordination                           |
| `sql/sql_planner.cc`                         | Conventional join planning                              |
| `sql/join_optimizer/estimate_selectivity.cc` | Selectivity logic in the hypergraph optimizer framework |

As discussed in Lesson 26, source availability does not imply that every optimizer framework is enabled or generally available in every MySQL deployment.

## **8.22 Cross-engine statistics comparison**

| Capability                        | SQL Server                                  | PostgreSQL 18                                                    | MySQL 8.4                                      |
| --------------------------------- | ------------------------------------------- | ---------------------------------------------------------------- | ---------------------------------------------- |
| Single-column histograms          | Yes                                         | Yes                                                              | Yes                                            |
| Explicit frequent-value summaries | Histogram boundary frequencies              | MCV lists                                                        | Singleton histograms                           |
| NULL fraction information         | Available through statistics representation | Explicit                                                         | Explicit in histograms                         |
| Composite distinct information    | Density vectors                             | Extended NDV                                                     | Index-prefix statistics                        |
| Multivariate MCV                  | No equivalent general-purpose object        | Yes                                                              | No equivalent general-purpose object           |
| Statistical dependencies          | CE heuristics and metadata                  | Extended dependencies                                            | More limited                                   |
| Filtered statistics               | Yes                                         | No direct equivalent; partial indexes can help related workloads | No direct equivalent                           |
| Adjustable sampling               | Yes                                         | Statistics target                                                | InnoDB sample pages and histogram controls     |
| Estimator source code             | Proprietary                                 | Open source                                                      | Open source                                    |
| Native CE feedback                | Supported configurations                    | No direct equivalent in core                                     | No direct equivalent in conventional optimizer |

The important difference is not merely how much statistical information each engine stores, but how it uses that information to estimate specific relational operations.

# **9. Parameter sensitivity, adaptive and learned estimation**

## **9.1 Parameter sensitivity**

Consider a stored procedure or prepared query:

```
SELECT *
FROM transactions
WHERE account_id = @account_id;
```

The same SQL statement may encounter radically different parameter populations.

| Parameter category | Qualifying rows |
| ------------------ | --------------- |
| Dormant account    | 1               |
| Retail account     | 100             |
| Corporate account  | 50,000          |
| Settlement account | 5,000,000       |

A plan optimized for one parameter may be inappropriate for another.

This problem combines:

- Data skew.
- Cardinality estimation.
- Plan reuse.
- Compilation cost.
- Physical algorithm crossover.

Indexed loop costScan/hash cost

05.5M11M16.5M22M1 row100 rows50K rows5M rows

These are modeled costs, not measured performance.

## **9.2 SQL Server Parameter Sensitive Plan optimization**

SQL Server 2022 introduced Parameter Sensitive Plan optimization for eligible parameterized queries.

Conceptually:

Instead of requiring one physical plan to serve every parameter distribution, the engine can maintain different variants for selected cardinality ranges.

Feature availability depends on compatibility level, configuration and query eligibility.

SQL Server 2025 also extends parameter-sensitive optimization capabilities, including Optional Parameter Plan Optimization for supported optional-predicate patterns.

## **9.3 PostgreSQL generic versus custom plans**

PostgreSQL prepared statements may use custom plans that consider parameter values or generic plans that do not depend on specific parameter values.

```
PREPARE account_transactions (BIGINT) AS
SELECT *
FROM transactions
WHERE account_id = $1;
```

Inspect a custom plan:

```
SET plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE account_transactions(101);
```

Inspect a generic plan:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE account_transactions(101);
```

Restore:

```
RESET plan_cache_mode;

DEALLOCATE account_transactions;
```

Custom planning may improve parameter-specific decisions at the expense of repeated planning work.

Generic planning reduces compilation overhead but may be less suitable for highly skewed distributions.

## **9.4 Cardinality Estimation feedback**

A feedback-driven optimizer can compare its previous estimates with actual execution evidence.

SQL Server CE feedback can adjust certain model assumptions concerning predicate correlation, join containment and row goals for eligible repeating queries. It is not an unrestricted mechanism that simply replaces every estimate with the previous actual row count.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This distinction is important because previous actual cardinalities may not represent future parameter values or future data distributions.

## **9.5 Simple adaptive correction model**

For a teaching estimator, define a correction factor:

\\[ r_t=\frac{\max(1,A_t)}{\max(1,E_t)} \\]

Maintain an exponentially weighted correction in log space:

\\[ z_t=(1-\alpha)z\_{t-1} +\alpha\ln(r_t) \\]

Then:

\\[ E\_{\text{corrected}}= E\_{\text{base}}\exp(z_t) \\]

Example:

```
from math import log, exp


class CardinalityFeedback:

    def __init__(self, alpha=0.2):
        self.alpha = alpha
        self.corrections = {}

    def observe(self, key, estimated, actual):

        error = log(
            max(1, actual)
            / max(1, estimated)
        )

        previous = self.corrections.get(
            key, 0.0
        )

        self.corrections[key] = (
            (1 - self.alpha) * previous
            + self.alpha * error
        )

    def predict(self, key, base_estimate):

        return base_estimate * exp(
            self.corrections.get(key, 0.0)
        )
```

This illustrative implementation is not SQL Server's feedback algorithm.

A production version would require:

- Query and predicate fingerprints.
- Parameter-range separation.
- Statistics version tracking.
- Correction bounds.
- Minimum observation thresholds.
- Feedback validation and rollback.
- Detection of changing distributions.

Otherwise, feedback can amplify instability rather than improve estimation.

## **9.6 Learned cardinality estimation**

Traditional estimators compress data using statistics and predefined mathematical assumptions.

Learned estimators use machine learning to approximate the data distribution or the relationship between query characteristics and actual cardinalities.

Two major categories:

| Approach     | Training input                             | Prediction target                      |
| ------------ | ------------------------------------------ | -------------------------------------- |
| Query-driven | Historical queries and observed row counts | Cardinality of a query representation  |
| Data-driven  | Samples or distributions of table data     | Probability mass satisfying predicates |

### **Query-driven architecture**

Possible features:

- Relation identifiers.
- Predicate columns.
- Comparison operators.
- Normalized literal values.
- Join relationships.
- Sample-based features.
- Statistics metadata.

## **9.7 Neural cardinality estimation loss functions**

A common prediction target is log cardinality:

\\[ y=\ln(\max(1,N)) \\]

The model predicts:

\\[ \widehat y=f\_\theta(x) \\]

Recover cardinality:

\\[ \widehat N=\exp(\widehat y) \\]

A log-space squared-error loss:

\\[ L(\theta)= \frac1m\sum\_{i=1}^{m} (\widehat y_i-y_i)^2 \\]

The relationship to Q-error is:

\\[ Q(E,A)=\exp(|\ln E-\ln A|) \\]

for positive cardinalities.

Log-space training is useful because cardinalities can span many orders of magnitude.

However, minimizing average prediction error is not necessarily equivalent to minimizing query execution cost.

## **9.8 Autoregressive distribution models**

A multidimensional joint probability can be decomposed using the chain rule:

\\[ P(X_1,\ldots,X_d)= \prod\_{i=1}^{d} P(X_i\mid X_1,\ldots,X\_{i-1}) \\]

Unlike an independence model, each variable may depend on preceding variables.

For:

```
Country
Currency
Account type
Risk category
```

the distribution becomes:

\\[ P(C)P(U\mid C)P(T\mid C,U)P(R\mid C,U,T) \\]

An autoregressive model attempts to learn these conditional distributions.

For range queries, it must estimate the probability mass across all values satisfying the predicates, often using progressive sampling or related approximate inference.

## **9.9 Bayesian networks**

A Bayesian network represents conditional dependencies through a directed acyclic graph.

The joint distribution factorizes as:

\\[ P(X_1,\ldots,X_n)= \prod_i P(X_i\mid Parents(X_i)) \\]

This can represent important dependencies without explicitly storing every possible joint combination.

The challenges are learning the dependency structure, estimating conditional distributions and performing sufficiently fast inference during query compilation.

## **9.10 Learned estimator research landscape**

| Research system | Main idea                                                |
| --------------- | -------------------------------------------------------- |
| MSCN            | Query-driven neural estimation of correlated joins       |
| Naru            | Deep autoregressive single-table distribution estimation |
| NeuroCard       | Learned joint distributions for multi-table estimation   |
| DeepDB          | Probabilistic models learned from data                   |
| FactorJoin      | Factorized probabilistic join estimation                 |
| LEO             | Learning from optimizer execution feedback               |

These are research approaches, not features that should be assumed to exist in standard SQL Server, PostgreSQL or MySQL installations.

## **9.11 Production risks of learned estimators**

| Risk                           | Engineering control                  |
| ------------------------------ | ------------------------------------ |
| Data drift                     | Statistics and model refresh         |
| Workload drift                 | Representative query monitoring      |
| Out-of-distribution predicates | Confidence checks and fallback       |
| High inference latency         | Strict planning-time budgets         |
| Training cost                  | Incremental or scheduled training    |
| Poor explainability            | Record model inputs and confidence   |
| Model-induced plan regression  | Shadow evaluation and rollback       |
| Sensitive training data        | Access control and data minimization |
| Unstable feedback              | Versioned and bounded corrections    |

For a banking database, a learned estimator must be evaluated against operational reliability, financial correctness and governance requirements—not just median Q-error.

# **10. Execution plan forensics and troubleshooting**

## **10.1 Find the first consequential estimation error**

Consider the following illustrative execution plan:

```
Hash Aggregate
  Estimated rows: 100
  Actual rows:    10,000

  Nested Loop
    Estimated rows: 1,000
    Actual rows:    1,000,000

    Nested Loop
      Estimated rows: 100
      Actual rows:    100,000

      Index Seek: Customers
        Estimated rows: 10
        Actual rows:    10,000

      Index Seek: Accounts

    Index Seek: Transactions
```

### **Cardinality error propagation through an execution tree**

The initial customer restriction is underestimated by 1,000×. Later operators inherit the error and perform substantially more work than anticipated.

The expensive Nested Loop may be the symptom.

The original cardinality error occurs at the customer access operator.

A good performance engineer follows the error back to its earliest consequential source.

## **10.2 SQL Server execution plan properties**

Inspect these properties together:

| Property                            | Diagnostic purpose                              |
| ----------------------------------- | ----------------------------------------------- |
| Estimated Number of Rows            | Optimizer output prediction                     |
| Actual Number of Rows               | Runtime output                                  |
| Estimated Number of Rows to be Read | Predicted access work before residual filtering |
| Actual Number of Rows Read          | Observed access work                            |
| Actual Number of Executions         | Repeated invocation count                       |
| Estimated Rebinds                   | Predicted parameter changes                     |
| Estimated Rewinds                   | Predicted reuse                                 |
| Compiled parameter value            | Parameter used during compilation               |
| Runtime parameter value             | Parameter used during execution                 |
| CE model version                    | Estimation model                                |
| Memory grant information            | Workspace consequences                          |

Consider:

```
Estimated rows to be read: 100,000
Estimated output rows:     100

Actual rows read:          100,000
Actual output rows:        50,000
```

The storage-access estimate is accurate.

The residual predicate estimate is wrong by:

\\[ Q=\frac{50000}{100}=500 \\]

This points toward predicate selectivity rather than the index access range itself.

## **10.3 Programmatically analyze SQL Server Showplan XML**

```
import xml.etree.ElementTree as ET


NS = {
    "sp": (
        "http://schemas.microsoft.com/"
        "sqlserver/2004/07/showplan"
    )
}


def qerror(estimated, actual):

    e = max(1.0, estimated)
    a = max(1.0, actual)

    return max(e / a, a / e)


def inspect_showplan(filename):

    root = ET.parse(filename).getroot()

    for node in root.findall(
        ".//sp:RelOp", NS
    ):

        estimated = float(
            node.get("EstimateRows", 0)
        )

        counters = node.findall(
            "./sp:RunTimeInformation/"
            "sp:RunTimeCountersPerThread",
            NS
        )

        if not counters:
            continue

        actual = sum(
            float(c.get("ActualRows", 0))
            for c in counters
        )

        executions = sum(
            float(c.get("ActualExecutions", 0))
            for c in counters
        )

        print({
            "node": node.get("NodeId"),
            "operator": node.get("PhysicalOp"),
            "estimated_per_invocation": estimated,
            "actual_cumulative": actual,
            "runtime_execution_counter_sum": executions
        })
```

This deliberately reports raw estimated and runtime quantities rather than calculating a potentially misleading Q-error automatically.

For repeatedly executed or parallel operators, you must establish the appropriate normalization before comparing them.

Summing execution counters across workers does not necessarily produce the logical number of operator invocations.

## **10.4 PostgreSQL execution plan normalization**

Consider:

```
Index Scan on transactions
    (cost=0.42..8.50 rows=10 width=32)
    (actual time=0.004..0.018 rows=100 loops=1000)
```

Estimated output per invocation:

\\[ E=10 \\]

Actual average output per invocation:

\\[ A=100 \\]

Q-error:

\\[ Q=10 \\]

Approximate cumulative output:

\\[ 100(1000)=100000 \\]

PostgreSQL's reported actual rows for repeatedly executed nodes are per-loop averages. Text-format rounding can introduce small differences.

Use JSON output for programmatic analysis:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    FORMAT JSON
)
SELECT *
FROM transactions
WHERE account_id = 101;
```

Python parser:

```
import json


def inspect_pg_plan(node, depth=0):

    estimated = node.get("Plan Rows", 0)

    actual = node.get("Actual Rows")

    loops = node.get("Actual Loops", 0)

    if actual is not None and loops > 0:

        print({
            "depth": depth,
            "operator": node["Node Type"],
            "estimated": estimated,
            "actual_per_loop": actual,
            "loops": loops,
            "approx_total_rows": actual * loops,
            "qerror": qerror(estimated, actual)
        })

    for child in node.get("Plans", []):

        inspect_pg_plan(child, depth + 1)


with open("postgres-plan.json") as file:

    document = json.load(file)

inspect_pg_plan(document[0]["Plan"])
```

An operator with zero actual loops was not executed. Do not classify it as a zero-row cardinality prediction error.

Parallel worker details require additional interpretation.

## **10.5 MySQL execution plan normalization**

Illustrative MySQL TREE output:

```
-> Nested loop inner join
    (cost=500 rows=100)
    (actual time=0.1..120 rows=10000 loops=1)

    -> Index lookup on accounts
        (cost=10 rows=10)
        (actual time=0.02..1 rows=100 loops=1)

    -> Index lookup on transactions
        (cost=5 rows=10)
        (actual time=0.01..0.8 rows=100 loops=100)
```

Investigate:

| Operator           | Estimated rows | Actual rows per loop | Q-error |
| ------------------ | -------------- | -------------------- | ------- |
| Account lookup     | 10             | 100                  | 10      |
| Transaction lookup | 10             | 100                  | 10      |
| Nested Loop        | 100            | 10,000               | 100     |

The join error reflects both outer cardinality and inner matching-frequency errors.

Approximate cumulative transaction lookup output:

\\[ 100(100)=10000 \\]

Correlate the plan with optimizer trace and index statistics to determine why each estimate was selected.

## **10.6 Cardinality troubleshooting workflow**

1. Capture an actual execution plan using representative parameters.
2. Normalize estimated and actual cardinalities to comparable units.
3. Identify the earliest consequential estimation error.
4. Inspect relevant statistics, histograms, NULL fractions and distinct counts.
5. Determine whether the issue is skew, correlation, sampling, stale statistics, containment or parameter sensitivity.
6. Apply the smallest appropriate corrective change.
7. Validate financial correctness, execution performance and workload-wide effects.

# **11. Engineering project — MiniDB v0.7 Statistics Engine**

## **11.1 Implementation deliverables**

**MiniDB v0.7 — Complete optimizer and statistics package**

Python 3.10+ · Standard library only · Includes previous optimizer

Download MiniDB v0.7 ZIP

**New statistics module**

statistics_v07.py

**Existing Lesson 26 optimizer**

optimizer_v06.py

Python compilation and optimizer integration tests passed.

I recovered the actual Lesson 26 optimizer source from your previous file and used it to implement and test the v0.7 extension.

The original v0.6 optimizer represents predicates using individual selectivities and multiplies them to estimate filtered rows. Its join estimator similarly combines base cardinalities with join-edge selectivities.&#x20;

optimizer_v06.py



Our v0.7 extension preserves the existing optimizer and introduces a statistics adapter that supplies improved estimates.

## **11.2 MiniDB evolution**

| Version  | Engineering capability                               |
| -------- | ---------------------------------------------------- |
| v0.1     | SQL parsing and binding                              |
| v0.2     | Persistent heap and page storage                     |
| v0.3     | Persistent B+ tree                                   |
| v0.4     | Buffer pool                                          |
| v0.5     | Physical execution engine                            |
| v0.6     | Cost-based query optimizer                           |
| **v0.7** | **Statistics collection and cardinality estimation** |
| v0.8     | Transaction manager — next lesson                    |

## **11.3 New architecture**

The new subsystem separates three important estimates:

1. Marginal selectivity for individual predicates.
2. Joint cardinality for all local predicates.
3. Join selectivity using conditional sampled key frequencies.

This separation is essential because the number of rows read through an index may differ from the number surviving all residual predicates.

## **11.4 Why not simply replace individual selectivities?**

Consider:

```
WHERE country = 'SG'
  AND currency = 'SGD'
```

The correct marginal estimates are:

\\[ s(\text{SG})=0.20 \\]

\\[ s(\text{SGD})=0.25 \\]

The joint estimate is:

\\[ s(\text{SG}\land\text{SGD})=0.18 \\]

Suppose we artificially change the currency predicate selectivity to 0.9 so that:

\\[ 0.20(0.90)=0.18 \\]

That would make the combined estimate correct, but corrupt the standalone currency index-access estimate.

The currency index actually matches 25% of the table, not 90%.

### **Access cardinality versus residual output cardinality**

Therefore, v0.7 retains marginal selectivity for access costing while providing a separate joint output cardinality.

## **11.5 Statistics data structures**

The new module defines:

```
@dataclass
class ColumnStats:

    n: int
    nulls: int
    ndv: int

    mcv: dict
    buckets: list

    tail: int
    tail_ndv: int
```

The histogram buckets store:

```
Lower value
Upper value
Population
Distinct values
```

Most common values are removed from the histogram population to avoid counting them twice.

The statistics collector groups the remaining values into approximately equal-population buckets without splitting occurrences of the same distinct value.

## **11.6 Statistics collection**

The table-level representation:

```
@dataclass
class TableStats:

    population: int
    rows: list
    columns: dict
```

Collect statistics:

```
stats = TableStats.analyze(
    rows=account_scan(),
    columns=[
        "a.account_id",
        "a.country",
        "a.currency",
        "a.status"
    ],
    k=10000,
    seed=42,
    mcv_size=16,
    bins=16
)
```

The implementation:

- Reads the input stream.
- Counts the total population.
- Retains a bounded reservoir sample.
- Builds column-level statistics.
- Retains sampled records for multivariate estimation.

The random seed makes the laboratory reproducible.

The collector still scans the input stream. Reservoir sampling reduces retained memory, not the total amount of source data read.

## **11.7 Equality estimation**

The implementation uses:

```
def eq(self, value):

    if value is None or not self.n:
        return 0.0

    if value in self.mcv:
        return self.mcv[value] / self.n

    for lo, hi, mass, distinct in self.buckets:

        if lo <= value <= hi:

            return (
                mass
                / distinct
                / self.n
            )

    return 0.0
```

The estimation hierarchy is:

```
NULL comparison?
    → Zero qualifying rows

Known MCV?
    → Explicit observed frequency

Inside a histogram bucket?
    → Average frequency within bucket

Outside recorded ranges?
    → Zero in this teaching implementation
```

The last behavior is intentionally simplified. An unseen value in a sample is not proof that the value is absent from the full population.

A production implementation would need an uncertainty-aware out-of-range and unseen-value fallback.

## **11.8 Range estimation**

The histogram estimator approximates cumulative frequency.

For a numeric bucket:

\\[ F\_{\text{bucket}}(x) \approx M\frac{x-L}{U-L} \\]

with adjustments for inclusive and exclusive boundaries.

The module separately adds qualifying MCV mass.

For:

```
WHERE amount BETWEEN 100 AND 500
```

the estimator calculates:

\\[ F(500)-F(100^-) \\]

This avoids estimating the two range predicates as independent events.

For categorical ranges that cannot use numeric interpolation, the module falls back to evaluating the predicate against the retained sample.

## **11.9 Joint predicate estimation**

Rather than assuming independence, v0.7 evaluates the complete predicate conjunction against the retained sample.

```
def matching(self, predicates):

    return [
        row
        for row in self.rows
        if all(
            p.matches(row)
            for p in predicates
        )
    ]


def joint(self, predicates):

    if not self.rows:
        return 0.0

    return (
        len(self.matching(predicates))
        / len(self.rows)
    )
```

For sample size \\(n\\), with \\(m\\) qualifying sample records:

\\[ \widehat s\_{\text{joint}}=\frac mn \\]

Estimated population cardinality:

\\[ \widehat N\_{\text{joint}}=N\frac mn \\]

This naturally captures:

- Positive correlation.
- Negative correlation.
- Functional dependencies.
- Impossible observed combinations.
- Repeated predicates.
- Complex same-column restrictions supported by the predicate implementation.

The primary weakness is rare-event sampling.

## **11.10 Extend the existing optimizer relation**

The new module introduces a subclass:

```
@dataclass
class EstimatedRelation(Relation):

    joint_rows: float = 0.0

    @property
    def filtered_rows(self):

        return self.joint_rows
```

This is a small but important architectural change.

The original optimizer continues to consume:

```
relation.filtered_rows
```

But instead of obtaining a product of independent predicate selectivities, it receives the estimated joint cardinality.

Existing physical plan generation, memoization, cost functions and execution compilation remain reusable.

## **11.11 Conditional join estimation**

For each relation, we first identify sample records satisfying its local predicates.

Then construct conditional key-frequency tables.

```
from collections import Counter


left_frequencies = Counter(
    row["a.account_id"]
    for row in filtered_left_sample
    if row["a.account_id"] is not None
)

right_frequencies = Counter(
    row["t.account_id"]
    for row in filtered_right_sample
    if row["t.account_id"] is not None
)
```

Estimate the conditional equality probability:

\\[ \widehat s_J= \frac{ \sum_k f\_{R_s}(k)f\_{S_s}(k) }{ |R_s||S_s| } \\]

The population join estimate becomes:

\\[ \widehat J= \widehat N_R\widehat N_S\widehat s_J \\]

The denominator includes all qualifying sampled rows, including NULL-key rows. NULL keys contribute no equality matches.

This is more expressive than using only:

\\[ \frac1{\max(V_R,V_S)} \\]

However, independently sampled high-cardinality key domains can have very little observed overlap even when the full populations overlap substantially.

The current implementation can underestimate such joins severely. Production estimators may need coordinated samples, key-frequency sketches, MCV models or constraint-aware fallbacks.

## **11.12 Integrate the statistics catalog**

```
from statistics_v07 import (
    TableStats,
    prepare
)

from optimizer_v06 import (
    Optimizer,
    explain
)


catalog = {}

for relation in relations:

    catalog[relation.alias] = (
        TableStats.analyze(
            rows=relation.scan(),
            columns=relation.ndv.keys(),
            k=10000
        )
    )


estimated_relations, estimated_edges = prepare(
    relations,
    edges,
    catalog
)

optimizer = Optimizer(
    estimated_relations,
    estimated_edges
)

plan = optimizer.optimize()

print(explain(plan))
```

The catalog must include every column referenced by a local predicate or join edge. The example assumes those columns are registered in the relation metadata.

The `prepare()` adapter:

- Updates relation population estimates.
- Supplies marginal predicate selectivities.
- Supplies joint filtered cardinalities.
- Computes conditional join-edge selectivities.
- Preserves existing scan and index factories.
- Preserves explicitly supplied join selectivities.

The original optimizer then performs its existing cost-based search.

## **11.13 Actual implementation results**

The Python module was executed during this session.

The synthetic dataset contains 10,000 account records:

| Country | Currency | Rows  |
| ------- | -------- | ----- |
| SG      | SGD      | 1,800 |
| SG      | USD      | 200   |
| US      | SGD      | 700   |
| US      | USD      | 7,300 |

Query:

```
SELECT *
FROM accounts
WHERE country = 'SG'
  AND currency = 'SGD';
```

Observed results:

MiniDB v0.6 estimate

# **500**

Independence model

MiniDB v0.7 estimate

# **1,800**

Full-population sample

Actual result

# **1,800**

Reference interpreter

05001K1.5K2Kv0.6 independencev0.7 joint estimateActual

Q-error improved from:

\\[ 3.6\rightarrow1.0 \\]

The exact result is expected because this particular experiment retains all 10,000 records.

It does not imply that sampled estimation is always exact.

## **11.14 Actual sampling experiment**

Using the same 10,000-row population and a deterministic sampling seed:

| Sample size | Estimated rows | Actual rows | Q-error |
| ----------- | -------------- | ----------- | ------- |
| 100         | 2,400          | 1,800       | 1.333   |
| 500         | 2,140          | 1,800       | 1.189   |
| 1,000       | 1,950          | 1,800       | 1.083   |
| 10,000      | 1,800          | 1,800       | 1.000   |

Observed estimateActual rows

1.8K2K2.2K2.5K1005001,00010,000

These are actual outputs from the Python laboratory, not invented benchmark numbers.

Increasing the sample size improved the estimate in this experiment. It does not guarantee monotonically improving estimates for every random sample.

## **11.15 Actual selected physical plan**

The v0.7 optimizer selected:

```
IndexSeek [a]
  rows=1800.00
  cost=122.00
  index=ix_country
```

The estimated output cardinality is 1,800 rows.

The marginal country predicate still correctly estimates 2,000 qualifying index entries.

This demonstrates the intended distinction between access work and final filter output.

The reported cost of 122 is a MiniDB teaching-model estimate, not elapsed execution time.

## **11.16 Join correctness validation**

A second test joined the filtered accounts with a small transaction fixture containing:

```
Account IDs:

0
0
1
9999
NULL
```

The filtered account population contains IDs 0 through 1799.

Therefore:

- Account 0 matches twice.
- Account 1 matches once.
- Account 9999 does not qualify.
- NULL does not match under ordinary equality.

Observed result:

```
Estimated join rows: 3.0
Actual join rows:    3
```

This validates the conditional join estimator for the full-sample test fixture.

## **11.17 Run the implementation**

Extract the ZIP package:

```
unzip minidb_v07.zip

python3 statistics_v07.py
```

Expected output:

```
independent 500.0 joint 1800.0 actual 1800
Q-errors 3.6 1.0

IndexSeek [a] rows=1800.00 cost=122.00
order=- a ix_country

join estimate 3.0 actual 3

sample 100 joint estimate 2400.0
sample 500 joint estimate 2140.0
sample 1000 joint estimate 1950.0

PASS: marginal, joint, NULL,
optimizer and join reference checks
```

The line formatting may differ slightly.

## **11.18 Implementation scope and limitations**

| Capability                            | Status                               |
| ------------------------------------- | ------------------------------------ |
| Reservoir sampling                    | Implemented                          |
| Population row counting               | Implemented                          |
| NULL statistics                       | Implemented                          |
| Sample NDV                            | Implemented                          |
| MCV collection                        | Implemented                          |
| Histogram construction                | Implemented                          |
| Equality estimation                   | Implemented                          |
| Numeric range estimation              | Implemented                          |
| Joint predicate estimation            | Implemented through retained samples |
| Conditional join estimation           | Implemented                          |
| Existing optimizer integration        | Implemented and tested               |
| Reference result validation           | Passed                               |
| HyperLogLog                           | Explained; not included in module    |
| Persistent statistics catalog         | Future enhancement                   |
| Multivariate MCV compression          | Future enhancement                   |
| Adaptive feedback                     | Teaching example; not integrated     |
| Learned cardinality estimation        | Theory; not integrated               |
| Population NDV extrapolation          | Not implemented                      |
| Persistent v0.5 execution integration | Not tested                           |

**Important engineering limitations:** I chose an adapter-based implementation rather than rewriting the existing optimizer. This preserves the Lesson 26 source, but its original group-cardinality heuristics and some parameterized lookup costing remain unchanged. Multiple join-edge selectivities are still multiplied independently. The statistics module also retains sampled records in memory and assumes comparable column values.

The integration was tested with the actual v0.6 optimizer and its reference interpreter. The earlier persistent execution, heap, B+ tree and buffer-pool modules were not included in this runtime validation.

# **12. Enterprise banking scenarios and practical laboratories**

## **12.1 Laboratory 01 — Create a correlated banking dataset**

This laboratory is compatible with SQL Server, PostgreSQL and MySQL with minor environment-specific adjustments.

Create a digit table:

```
CREATE TABLE l27_digits (
    d INT PRIMARY KEY
);

INSERT INTO l27_digits (d)
VALUES
    (0), (1), (2), (3), (4),
    (5), (6), (7), (8), (9);
```

Create the banking population:

```
CREATE TABLE l27_accounts (
    account_id BIGINT PRIMARY KEY,
    country_code CHAR(2) NOT NULL,
    currency_code CHAR(3) NOT NULL,
    account_status VARCHAR(20) NOT NULL
);
```

Generate 100,000 deterministic records:

```
INSERT INTO l27_accounts (
    account_id,
    country_code,
    currency_code,
    account_status
)
SELECT
    n,

    CASE
        WHEN n <= 20000 THEN 'SG'
        ELSE 'US'
    END,

    CASE
        WHEN n <= 18000
          OR n BETWEEN 20001 AND 27000
        THEN 'SGD'
        ELSE 'USD'
    END,

    CASE
        WHEN n <= 100 THEN 'RESTRICTED'
        ELSE 'ACTIVE'
    END

FROM (
    SELECT
        1
        + a.d
        + b.d * 10
        + c.d * 100
        + d.d * 1000
        + e.d * 10000 AS n

    FROM l27_digits AS a
    CROSS JOIN l27_digits AS b
    CROSS JOIN l27_digits AS c
    CROSS JOIN l27_digits AS d
    CROSS JOIN l27_digits AS e
) AS numbers;
```

Create indexes:

```
CREATE INDEX ix_l27_country
ON l27_accounts(country_code);

CREATE INDEX ix_l27_currency
ON l27_accounts(currency_code);

CREATE INDEX ix_l27_status
ON l27_accounts(account_status);
```

Verify the distribution:

```
SELECT
    country_code,
    currency_code,
    COUNT(*) AS total_rows
FROM l27_accounts
GROUP BY
    country_code,
    currency_code;
```

Expected results:

| Country | Currency | Rows   |
| ------- | -------- | ------ |
| SG      | SGD      | 18,000 |
| SG      | USD      | 2,000  |
| US      | SGD      | 7,000  |
| US      | USD      | 73,000 |

## **12.2 Laboratory 02 — Independence and correlation**

Run these queries separately:

```
SELECT account_id
FROM l27_accounts
WHERE country_code = 'SG';
```

```
SELECT account_id
FROM l27_accounts
WHERE currency_code = 'SGD';
```

```
SELECT account_id
FROM l27_accounts
WHERE country_code = 'SG'
  AND currency_code = 'SGD';
```

Expected actual cardinalities:

| Query           | Actual rows |
| --------------- | ----------- |
| Country = SG    | 20,000      |
| Currency = SGD  | 25,000      |
| Both predicates | 18,000      |

Independence predicts:

\\[ 100000(0.2)(0.25)=5000 \\]

Now investigate each engine's actual estimate using the execution-plan tools introduced in Section 10.

Do not assume all three engines will estimate exactly 5,000 rows. Their estimators differ.

## **12.3 Laboratory 03 — SQL Server multi-column statistics**

Capture the original execution plan.

Then:

```
CREATE STATISTICS st_l27_country_currency
ON l27_accounts (
    country_code,
    currency_code
)
WITH FULLSCAN;
```

Inspect:

```
DBCC SHOW_STATISTICS (
    'l27_accounts',
    'st_l27_country_currency'
);
```

Run:

```
SELECT account_id
FROM l27_accounts
WHERE country_code = 'SG'
  AND currency_code = 'SGD'
OPTION (RECOMPILE);
```

Compare:

| Evidence       | Before    | After     |
| -------------- | --------- | --------- |
| Estimated rows | Record    | Record    |
| Actual rows    | 18,000    | 18,000    |
| Q-error        | Calculate | Calculate |
| Access path    | Record    | Record    |
| Estimated cost | Record    | Record    |
| Logical reads  | Record    | Record    |

The new statistics may improve the estimate, but they do not provide a full joint-frequency distribution. An exact estimate is not guaranteed.

## **12.4 Laboratory 04 — PostgreSQL extended statistics**

First:

```
ANALYZE l27_accounts;
```

Capture:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT account_id
FROM l27_accounts
WHERE country_code = 'SG'
  AND currency_code = 'SGD';
```

Create extended statistics:

```
CREATE STATISTICS st_l27_country_currency
(
    dependencies,
    mcv,
    ndistinct
)
ON country_code, currency_code
FROM l27_accounts;

ANALYZE l27_accounts;
```

Inspect:

```
SELECT
    statistics_name,
    attnames,
    dependencies,
    most_common_vals,
    most_common_freqs,
    most_common_base_freqs
FROM pg_stats_ext
WHERE tablename = 'l27_accounts';
```

Repeat the original query.

The MCV statistics can capture the strong country-currency association, allowing the planner to estimate suitable combinations more accurately.

Also test:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    country_code,
    currency_code,
    COUNT(*)
FROM l27_accounts
GROUP BY
    country_code,
    currency_code;
```

Observe whether the estimated number of groups changes.

## **12.5 Laboratory 05 — MySQL histogram experiment**

Refresh index statistics:

```
ANALYZE TABLE l27_accounts;
```

Capture:

```
EXPLAIN ANALYZE
SELECT account_id
FROM l27_accounts
WHERE country_code = 'SG'
  AND currency_code = 'SGD';
```

Create histograms:

```
ANALYZE TABLE l27_accounts
UPDATE HISTOGRAM ON
    country_code,
    currency_code,
    account_status
WITH 32 BUCKETS;
```

Inspect:

```
SELECT
    COLUMN_NAME,
    JSON_PRETTY(HISTOGRAM)
FROM INFORMATION_SCHEMA.COLUMN_STATISTICS
WHERE TABLE_NAME = 'l27_accounts'
  AND SCHEMA_NAME = DATABASE();
```

Repeat the original query.

MySQL may prefer index-derived information over histogram estimates where appropriate. Creating individual histograms also does not directly capture the joint country-currency distribution.

## **12.6 Laboratory 06 — Rare-event sampling**

The synthetic account dataset contains:

```
Total accounts:      100,000
Restricted accounts:     100
```

The restricted fraction is:

\\[ p=0.001 \\]

For a sample of 100 independent observations:

\\[ P(\text{miss})=(0.999)^{100} \approx0.9048 \\]

There is approximately a 90.48% chance of missing the restricted category entirely.

Python experiment:

```
from random import Random


population = (
    [1] * 100
    + [0] * 99900
)

rng = Random(42)

for sample_size in [
    100,
    500,
    1000,
    5000,
    10000
]:

    misses = 0

    for _ in range(500):

        sample = rng.sample(
            population,
            sample_size
        )

        if sum(sample) == 0:
            misses += 1

    print(
        sample_size,
        misses / 500
    )
```

This experiment samples without replacement, so its exact probabilities differ slightly from the independent-draw approximation.

The purpose is to understand why rare operational categories may require targeted statistics.

## **12.7 Laboratory 07 — Cross-table correlation**

Create a synthetic account-activity table:

```
CREATE TABLE l27_activity (
    account_id BIGINT PRIMARY KEY,
    transaction_count BIGINT NOT NULL
);
```

```
INSERT INTO l27_activity (
    account_id,
    transaction_count
)
SELECT
    account_id,

    CASE
        WHEN country_code = 'SG'
        THEN 60
        ELSE 10
    END

FROM l27_accounts;
```

Calculate:

```
SELECT
    a.country_code,
    COUNT(*) AS accounts,
    SUM(t.transaction_count)
        AS transaction_count
FROM l27_accounts AS a
JOIN l27_activity AS t
    ON t.account_id = a.account_id
GROUP BY a.country_code;
```

Expected distribution:

| Country | Accounts | Transaction count |
| ------- | -------- | ----------------- |
| SG      | 20,000   | 1,200,000         |
| US      | 80,000   | 800,000           |

Singapore contains 20% of the accounts but generates 60% of transaction activity.

A uniform fan-out assumption predicts:

\\[ 2000000(0.2)=400000 \\]

Actual weighted transaction count:

\\[ 1200000 \\]

The discrepancy is 3×.

This compact laboratory demonstrates cross-table activity skew without creating two million physical transaction records. To investigate actual join-output cardinality, expand each activity count into individual transaction rows.

## **12.8 Laboratory 08 — Evaluate MiniDB sample budgets**

```
from statistics_v07 import TableStats


for k in [
    100,
    500,
    1000,
    5000,
    10000
]:

    stats = TableStats.analyze(
        rows=account_scan(),
        columns=[
            "a.country",
            "a.currency"
        ],
        k=k,
        seed=42
    )

    estimated = (
        stats.population
        * stats.joint(predicates)
    )

    print(
        "sample:", k,
        "estimated:", estimated
    )
```

Repeat with several seeds.

Collect:

- Median Q-error.
- 95th-percentile Q-error.
- Maximum Q-error.
- Zero-result prediction failures.
- Statistics collection time.
- Estimation latency.

Use a sufficiently large set of seeds and predicates before interpreting percentiles as meaningful.

## **12.9 Laboratory 09 — HyperLogLog implementation**

The following standalone teaching implementation demonstrates approximate NDV estimation.

```
import hashlib
import math


class HyperLogLog:

    def __init__(self, precision=12):

        if not 4 <= precision <= 18:
            raise ValueError(
                "Unsupported precision"
            )

        self.p = precision
        self.m = 1 << precision
        self.registers = [0] * self.m

    def add(self, value):

        if value is None:
            return

        encoded = str(value).encode()

        digest = hashlib.blake2b(
            encoded,
            digest_size=8
        ).digest()

        h = int.from_bytes(
            digest,
            "big"
        )

        index = h >> (64 - self.p)

        remaining_bits = 64 - self.p

        w = h & (
            (1 << remaining_bits) - 1
        )

        rank = (
            remaining_bits
            - w.bit_length()
            + 1
        )

        self.registers[index] = max(
            self.registers[index],
            rank
        )

    def estimate(self):

        m = self.m

        alpha = {
            16: 0.673,
            32: 0.697,
            64: 0.709
        }.get(
            m,
            0.7213 / (1 + 1.079 / m)
        )

        raw = (
            alpha * m * m
            / sum(
                2.0 ** (-r)
                for r in self.registers
            )
        )

        empty = self.registers.count(0)

        if raw <= 2.5 * m and empty:

            return m * math.log(
                m / empty
            )

        return raw
```

Run:

```
hll = HyperLogLog(precision=14)

for account_id in range(1000000):

    hll.add(account_id)

print(
    "Estimated NDV:",
    round(hll.estimate())
)
```

Compare against the exact NDV of 1,000,000.

This is an educational implementation with small-range correction. It omits production-grade bias corrections, large-range handling and typed canonical encoding.

## **12.10 Banking case study — Payment clearing account**

Suppose a transaction table contains:

```
Total transactions: 500 million

Distinct accounts:  5 million

Clearing account:   50 million transactions
```

Uniform estimate:

\\[ \frac{500000000}{5000000}=100 \\]

Actual clearing account cardinality:

\\[ 50000000 \\]

Q-error:

\\[ 500000 \\]

A plan optimized for an ordinary account could perform disastrously for the clearing account.

Engineering options include:

- Statistics that capture the heavy hitter.
- Parameter-sensitive plan selection.
- Separate workload treatment for clearing operations.
- Partition-aware physical design.
- Appropriate indexes and covering strategies.
- Pre-aggregated reporting structures where business semantics permit.

The correct solution depends on whether the query needs individual transaction records, aggregate balances or settlement summaries.

## **12.11 Banking case study — Fraud investigation**

Consider:

```
SELECT *
FROM transactions
WHERE fraud_status = 'CONFIRMED'
  AND channel = 'MOBILE'
  AND country_code = 'SG'
  AND amount > 10000;
```

Each predicate may be individually selective.

But confirmed fraud cases may exhibit strong dependencies involving channel, country and transaction amount.

An independence estimator can predict almost zero rows while the actual investigation returns thousands.

For fraud workloads, consider:

- Targeted statistics for rare categories.
- Correlated predicate statistics.
- Representative investigation parameters.
- Monitoring recent data distributions.
- Separating transactional and analytical workload requirements.

Never treat an estimated zero cardinality as proof that no fraud records exist.

## **12.12 Banking case study — End-of-day reconciliation**

Consider:

```
SELECT
    p.payment_id,
    p.amount,
    l.amount
FROM payments AS p
JOIN ledger_entries AS l
    ON l.payment_id = p.payment_id
WHERE p.settlement_date = @date
  AND l.posting_status = 'POSTED';
```

Potential estimator difficulties:

| Data characteristic                 | Estimation consequence               |
| ----------------------------------- | ------------------------------------ |
| Daily append-only ingestion         | Ascending-key and freshness problems |
| Multiple ledger entries per payment | Join fan-out                         |
| Currency-dependent activity         | Correlated predicates                |
| Month-end settlement peaks          | Parameter sensitivity                |
| Reversal and adjustment records     | Nonuniform multiplicity              |
| Missing postings                    | Incomplete key containment           |

A financial reconciliation query must be validated at the correct business grain.

If one payment matches multiple ledger entries, an inaccurate estimate may affect performance, but an incorrect aggregation can affect financial correctness.

These are separate engineering concerns.

# **13. Optimization engineering and decision matrices**

## **13.1 Choose the corrective action by root cause**

| Root cause                           | Preferred investigation                         |
| ------------------------------------ | ----------------------------------------------- |
| Stale distribution                   | Targeted statistics refresh                     |
| Insufficient sample                  | Increase collection detail selectively          |
| Heavy-hitter skew                    | MCV, histogram or parameter-specific planning   |
| Same-table correlation               | Extended or multi-column statistics             |
| Cross-table correlation              | Join-frequency analysis and query design        |
| Out-of-range values                  | Statistics freshness and partition strategy     |
| Incorrect distinct estimate          | NDV collection and uniqueness metadata          |
| Incorrect group estimate             | Multivariate NDV                                |
| Generic cached plan                  | Parameter-sensitive planning                    |
| Rare operational subset              | Targeted or filtered statistics where supported |
| Search-space limitation              | Query simplification and optimizer diagnostics  |
| Accurate estimate but slow execution | Cost model, waits, I/O and memory analysis      |

Do not apply statistics updates, index creation or query hints indiscriminately.

Each intervention should correspond to a demonstrated cause.

## **13.2 Statistics strategy by workload**

| Workload             | Important statistical characteristics              |
| -------------------- | -------------------------------------------------- |
| Retail OLTP          | Selective keys, parameter skew                     |
| Core banking         | Account activity distribution, transaction fan-out |
| Payment clearing     | Extreme heavy hitters                              |
| Fraud detection      | Rare events and correlated attributes              |
| Regulatory reporting | Large joins and grouping cardinality               |
| Reconciliation       | Referential coverage and multiplicity              |
| Data warehouse       | Multidimensional distributions                     |
| Streaming ingestion  | Freshness and rapidly changing distributions       |
| Multi-tenant SaaS    | Tenant skew and tenant-specific selectivity        |

## **13.3 Traditional versus advanced estimation approaches**

| Estimator             | Memory           | Estimation speed | Correlation support   | Main limitation           |
| --------------------- | ---------------- | ---------------- | --------------------- | ------------------------- |
| Uniform NDV           | Very low         | Very fast        | None                  | Skew                      |
| Histogram             | Low              | Fast             | Single-column         | Within-bucket assumptions |
| MCV                   | Low–medium       | Fast             | Depends on dimensions | Long-tail approximation   |
| Joint frequency table | Potentially high | Fast             | Strong                | Dimensionality            |
| Sample-based          | Medium           | Sample-dependent | Strong                | Rare-event uncertainty    |
| Bayesian model        | Model-dependent  | Variable         | Strong                | Model construction        |
| Neural estimator      | Model-dependent  | Variable         | Potentially strong    | Drift and inference cost  |
| Feedback estimator    | Low–medium       | Fast             | Observed patterns     | Generalization            |

A hybrid architecture can combine inexpensive conventional estimators with more expensive methods for difficult queries.

# **14. Production readiness**

## **14.1 Statistics subsystem checklist**

**Production implementation checklist**

0/15

Statistics collection uses a consistent data snapshot.

NULL and duplicate semantics are preserved.

Statistics freshness is observable.

Sampling error and rare-value limitations are understood.

Important skewed values receive adequate representation.

Composite and correlated predicates are considered.

Join estimates respect uniqueness and referential constraints.

Access cardinality is distinguished from output cardinality.

Estimated and actual rows are normalized correctly.

Statistics refresh overhead is controlled.

Parameter-sensitive workloads are tested.

Plan regressions are monitored.

Feedback is versioned, bounded and reversible.

Sensitive statistics and samples are access-controlled.

Financial result correctness is independently validated.

This is an engineering readiness checklist, not a knowledge assessment.

## **14.2 Recommended observability metrics**

For a production statistics service or optimizer research project, collect:

| Metric                         | Purpose                        |
| ------------------------------ | ------------------------------ |
| Statistics age                 | Distribution freshness         |
| Modification ratio             | Potential staleness            |
| Sample size                    | Statistical coverage           |
| Statistics collection duration | Operational overhead           |
| Estimation latency             | Planning overhead              |
| Median Q-error                 | Typical accuracy               |
| P95/P99 Q-error                | Tail accuracy                  |
| Signed log error               | Systematic bias                |
| Plan regression rate           | Operational consequence        |
| Spill frequency                | Memory-sizing consequence      |
| Plan variant count             | Parameter-sensitive complexity |
| Feedback acceptance rate       | Adaptive correction usefulness |

Avoid recording sensitive raw predicate values unnecessarily. Statistics and query telemetry can reveal information about underlying financial data.

## **14.3 Statistics lifecycle architecture**

A mature implementation should publish statistics atomically rather than exposing partially updated catalog objects to concurrent optimizers.

This becomes increasingly relevant when we introduce transaction management in Lesson 28.

# **15. Anti-patterns and architectural decisions**

## **15.1 Cardinality estimation anti-patterns**

| Anti-pattern                                            | Consequence                               |
| ------------------------------------------------------- | ----------------------------------------- |
| Assuming uniform distributions                          | Misses heavy hitters                      |
| Assuming all predicates are independent                 | Correlation errors                        |
| Multiplying overlapping range predicates                | Incorrect same-column selectivity         |
| Ignoring NULL semantics                                 | Incorrect cardinality                     |
| Treating sample NDV as population NDV                   | Systematic distinct-count underestimation |
| Assuming all key domains overlap                        | Join overestimation                       |
| Assuming foreign-key joins remain exact after filtering | Incorrect filtered join estimates         |
| Comparing cumulative rows with per-loop estimates       | False Q-error                             |
| Updating every statistic after every modification       | Excessive operational overhead            |
| Increasing all statistics targets indiscriminately      | Planning and collection overhead          |
| Assuming Q-error equals performance degradation         | Incorrect optimization priorities         |
| Applying previous feedback to every parameter           | Unstable estimates                        |
| Trusting learned estimates without fallback             | Out-of-distribution failures              |
| Using estimates to validate financial balances          | Confuses predictions with actual results  |

## **15.2 Architecture Decision Record**

**ADR-MINIDB-007 — Hybrid statistics and cardinality estimation**

| Field              | Decision                                                                      |
| ------------------ | ----------------------------------------------------------------------------- |
| Status             | Accepted for the educational MiniDB implementation                            |
| Context            | v0.6 relies on manually supplied selectivities and simplified NDV-based joins |
| Decision           | Add a statistics collection and estimation adapter                            |
| Base statistics    | Population count, NULL count, sample NDV                                      |
| Distribution model | MCV and approximate histogram buckets                                         |
| Correlation model  | Joint predicate evaluation against retained samples                           |
| Join model         | Conditional sampled key-frequency overlap                                     |
| Integration        | Preserve v0.6 physical optimizer                                              |
| Advantages         | Transparent, reproducible, extensible                                         |
| Disadvantages      | Sampling uncertainty, memory use, limited join-domain modeling                |
| Future direction   | Persistent catalog, sketches, multivariate compression and feedback           |

The adapter approach allows us to improve the statistical subsystem independently of physical plan enumeration.

That separation is consistent with the broader architecture we have been building throughout Phase 02.

# **16. References, summary and next lesson**

## **16.1 Official documentation**

### **SQL Server**

- [Cardinality Estimation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/cardinality-estimation-sql-server?utm_source=chatgpt.com)
- [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics?utm_source=chatgpt.com)
- [DBCC SHOW_STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/database-console-commands/dbcc-show-statistics-transact-sql?utm_source=chatgpt.com)
- [CREATE STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-statistics-transact-sql?utm_source=chatgpt.com)
- [Cardinality Estimation Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-cardinality-estimation-feedback?utm_source=chatgpt.com)
- [Parameter Sensitive Plan Optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization?utm_source=chatgpt.com)

### **PostgreSQL 18**

- [Statistics Used by the Planner](https://www.postgresql.org/docs/18/planner-stats.html?utm_source=chatgpt.com)
- [Row Estimation Examples](https://www.postgresql.org/docs/18/row-estimation-examples.html?utm_source=chatgpt.com)
- [Multivariate Statistics Examples](https://www.postgresql.org/docs/18/multivariate-statistics-examples.html?utm_source=chatgpt.com)
- [CREATE STATISTICS](https://www.postgresql.org/docs/18/sql-createstatistics.html?utm_source=chatgpt.com)
- [ANALYZE](https://www.postgresql.org/docs/18/sql-analyze.html?utm_source=chatgpt.com)
- [PostgreSQL 18 Source Code](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)

### **MySQL 8.4**

- [Optimizer Statistics](https://dev.mysql.com/doc/refman/8.4/en/optimizer-statistics.html?utm_source=chatgpt.com)
- [InnoDB Persistent Optimizer Statistics](https://dev.mysql.com/doc/refman/8.4/en/innodb-persistent-stats.html?utm_source=chatgpt.com)
- [ANALYZE TABLE](https://dev.mysql.com/doc/refman/8.4/en/analyze-table.html?utm_source=chatgpt.com)
- [Optimizer Trace](https://dev.mysql.com/doc/refman/8.4/en/optimizer-tracing.html?utm_source=chatgpt.com)
- [MySQL Server Source Code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)

## **16.2 Foundational academic research**

| Paper                                                                                                 | Main contribution                              |
| ----------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| Selinger et al., *Access Path Selection in a Relational Database Management System*, 1979             | Statistical cost-based optimization            |
| Ioannidis, *The History of Histograms*, 2003                                                          | Histogram evolution and estimation techniques  |
| Stillger et al., *LEO — DB2's LEarning Optimizer*, 2001                                               | Execution feedback                             |
| Flajolet et al., *HyperLogLog: The Analysis of a Near-Optimal Cardinality Estimation Algorithm*, 2007 | Probabilistic distinct counting                |
| Leis et al., *How Good Are Query Optimizers, Really?*, 2015                                           | Practical cardinality and optimizer evaluation |
| Kipf et al., *Learned Cardinalities: Estimating Correlated Joins with Deep Learning*, 2019            | Query-driven neural cardinality estimation     |
| Yang et al., *Deep Unsupervised Cardinality Estimation*, 2019                                         | Autoregressive data-distribution models        |
| Hilprecht et al., *DeepDB: Learn from Data, not from Queries!*, 2020                                  | Data-driven probabilistic estimation           |
| Yang et al., *NeuroCard: One Cardinality Estimator for All Tables*, 2020                              | Learned multi-table distributions              |

## **16.3 Lesson 27 summary**

The most important concepts from this lesson form one connected architecture.

The central engineering lessons are:

- Cardinality estimation is an approximation of data distributions, not an exact execution result.
- Histograms and MCV structures preserve different kinds of statistical information.
- Sampling reduces retained information and can miss rare but important values.
- Correlated predicates invalidate simple independence assumptions.
- Join cardinality depends on key frequencies, multiplicity and domain overlap.
- Estimation errors can propagate through execution trees and change physical plan decisions.
- Better Q-error does not automatically guarantee better runtime.
- Adaptive and learned estimators require safeguards against drift and regressions.

With MiniDB v0.7, our optimizer can now obtain statistics-derived estimates rather than depending entirely on manually supplied selectivity values.

# **Phase 02 learning progress**

**Advanced Database Internals Engineering**

7 / 12 lessons

21

Database Engine Source Code & Architecture

22

Physical Row & Page Internals

23

Advanced B-Tree Implementation

24

Buffer Pool Implementation

25

Query Execution Engine Implementation

26

Query Optimizer Implementation

27

Advanced Cardinality Estimation

28

Transaction Manager Internals

Next

29

Lock Manager & Latch Internals

30

WAL, Redo, Undo & Recovery Implementation

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

Phase 02 coverage

# **58.3%**

Master curriculum coverage

# **27 / 104**

Progress represents lessons covered, not assessed mastery.

# **Next lesson — Lesson 28**

Phase 02 · Advanced Database Internals Engineering

# **Transaction Manager Internals**

Until now, MiniDB has focused on storing, accessing, executing and optimizing data operations. We will next introduce the infrastructure necessary to manage concurrent transactions and consistent database state.

Transaction table architecture

Transaction lifecycle and states

Transaction IDs and timestamps

MVCC and row versioning

Snapshot construction and visibility

ACID and isolation guarantees

Commit and rollback processing

Concurrent transaction anomalies

Version garbage collection

MiniDB v0.7 → v0.8

**Reusable lesson prompt**

Start Lesson 28 — Transaction Manager Internals. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL InnoDB transaction manager internals, ACID implementation, transaction tables, transaction identifiers, transaction state machines, timestamps, commit sequence numbers, transaction lifecycle, MVCC, row version chains, snapshot construction, visibility rules, isolation levels, concurrent transaction anomalies, commit and rollback processing, savepoints, transaction context, version garbage collection, detailed mathematics, internal diagrams, execution plan correlation, Python implementation extending MiniDB v0.7 into v0.8, enterprise banking scenarios and practical laboratories. No knowledge assessment.

&#x20;Copy promptStart Lesson 28&#x20;
