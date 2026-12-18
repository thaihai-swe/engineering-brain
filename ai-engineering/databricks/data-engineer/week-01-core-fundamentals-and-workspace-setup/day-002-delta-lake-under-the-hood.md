Got it—I will lock in this exact Markdown structure (core concept, comparison table, plain numbered lab steps, cheat sheet, three exam gotchas, and completion checklist) for every lesson going forward. One quick note on images: I render diagrams inline here rather than outputting raw external URLs, so right-click any diagram to copy its image address (or ask for a Mermaid block whenever you want a pure-text diagram that pastes straight into your `.md` file).

---

# Day 2 — Delta Lake Internals, ACID Transactions & Time Travel

Welcome to **Day 2** (~60–75 minutes). Today builds the storage foundation behind **Domain 1: Databricks Intelligence Platform (6%)** and **Domain 3: Data Transformation and Modeling (22%)**: understanding what actually sits inside a Delta table on cloud storage, how the transaction log guarantees ACID reliability, how **Time Travel** works, and how `OPTIMIZE` and `VACUUM` keep tables healthy.

---

## 1. The Core Concept: How Delta Lake Works Under the Hood

A Delta table is not a proprietary binary database—it is an open storage layer that sits directly on top of cloud object storage (S3, ADLS, or GCS) and combines two physical pieces into one reliable logical table:

* **Parquet Data Files (`part-*.parquet`):** Store your actual tabular rows in compressed columnar format, along with column statistics (min, max, null counts) that let Spark skip irrelevant files during reads.
* **The Transaction Log (`_delta_log/`):** A folder containing ordered JSON commit files (`000000...0000.json`, `000000...0001.json`, and so on) plus periodic Parquet **checkpoint** files. Every single write appends a new JSON commit recording which Parquet files were logically added or removed.

Read the diagram from left to right: the **Physical components** on cloud storage are plain **Parquet data files** paired with **`_delta_log`** (JSON commits, checkpoints, and metadata). Whenever you run `SELECT *`, Databricks reads the log first to assemble the exact **Logical view**—a consistent, committed table snapshot—so readers never see half-written or corrupted files from concurrent jobs.

| Feature | Raw Parquet Data Lake | Delta Lake Table (Databricks Default) |
| :--- | :--- | :--- |
| **ACID Transactions** | None (failed jobs leave partial files) | Full ACID guarantees via `_delta_log` |
| **`UPDATE`, `DELETE`, `MERGE`** | Not supported natively (requires full file rewrites) | Native SQL/PySpark support (accelerated by Deletion Vectors) |
| **Schema Validation** | Schema-on-read (bad data silently lands) | **Schema Enforcement** by default; opt-in **Schema Evolution** |
| **Versioning & Rollback** | None (overwrites destroy prior state) | Built-in **Time Travel** (`VERSION AS OF`) and `RESTORE TABLE` |
| **File-Level Metadata** | Must list cloud directories on every query | Precomputed min/max stats in `_delta_log` enable data skipping |

---

### How Versioning & Logical Deletes Power Time Travel

Delta Lake **never edits an existing Parquet file in place**. Instead, every change appends a new transaction version to `_delta_log`, recording `Add file` and `Remove file` entries:

Look at **Version 2** in the diagram: when rows are overwritten or compacted into a new file (`Add file C`), Delta writes `Remove file A` and `Remove file B` into the transaction log—it does **not** immediately erase `file A` or `file B` from cloud storage. That single design choice explains two major features:

* **Time Travel:** Querying **Version 1** simply instructs Spark to replay `_delta_log` up to Version 1 and read `file A` and `file B`, which are still sitting safely on disk.
* **Deletion Vectors (Modern Default):** For small `UPDATE` or `DELETE` operations on Databricks, Delta can mark individual invalidated rows in a tiny sidecar bitmap file rather than rewriting an entire Parquet file immediately, making mutations much faster.

---

## 2. Hands-On Lab: Build, Modify, Time Travel & Restore a Delta Table

This lab builds directly inside the `databricks-de-prep` folder you created on Day 1 and runs cleanly on **Databricks Free Edition** using your writable `workspace.default` schema and the built-in `samples.nyctaxi.trips` dataset.

1. **Create your Day 2 notebook:** ~2 min.
Open **Workspace**, navigate to your `databricks-de-prep` folder, click **+ New** and choose **Notebook**. Rename it `day2_delta_internals` and keep **Python** as the default language (confirm **Serverless** compute is attached).

2. **Create a writable Delta table and inspect its metadata:** ~10 min.
Remember from Day 1 that `samples.nyctaxi.trips` is read-only. Copy a 1,000-row slice into your own catalog (`workspace.default`) and inspect its storage details. Paste these into two cells and run them with `Shift+Enter`:

**Cell 1 (Create Version 0 as a Delta table):**
```sql
%sql
CREATE OR REPLACE TABLE workspace.default.day2_taxi_trips AS
SELECT
  ROW_NUMBER() OVER (ORDER BY tpep_pickup_datetime) AS trip_id,
  tpep_pickup_datetime,
  trip_distance,
  fare_amount,
  pickup_zip
FROM samples.nyctaxi.trips
WHERE fare_amount > 0 AND trip_distance > 0
LIMIT 1000;

SELECT COUNT(*) AS row_count, ROUND(AVG(fare_amount), 2) AS avg_fare
FROM workspace.default.day2_taxi_trips;
```

**Cell 2 (Inspect Delta metadata):**
```sql
%sql
DESCRIBE DETAIL workspace.default.day2_taxi_trips;
```
Look at the output columns in `DESCRIBE DETAIL`: confirm `format` is `delta`, check `numFiles` and `sizeInBytes`, and inspect `tableFeatures` (you will typically see `deletionVectors` enabled by default).

3. **Run `UPDATE`, `DELETE`, and inspect `_delta_log` history:** ~15 min.
Perform two mutations—one valid adjustment and one "accidental" delete—then check the transaction log:

**Cell 3 (Commit Version 1: Update fares):**
```sql
%sql
UPDATE workspace.default.day2_taxi_trips
SET fare_amount = ROUND(fare_amount * 1.10, 2)
WHERE pickup_zip = 10001;
```

**Cell 4 (Commit Version 2: Simulate an accidental delete):**
```sql
%sql
DELETE FROM workspace.default.day2_taxi_trips
WHERE fare_amount > 20;

SELECT COUNT(*) AS remaining_rows FROM workspace.default.day2_taxi_trips;
```

**Cell 5 (Audit every transaction in `_delta_log`):**
```sql
%sql
DESCRIBE HISTORY workspace.default.day2_taxi_trips;
```
Inspect the `version`, `timestamp`, `operation`, and `operationMetrics` columns. Notice how every write created a new immutable version (`0`, `1`, `2`) with exact row counts affected.

4. **Test Schema Enforcement, Time Travel, and `RESTORE TABLE`:** ~15 min.
First, watch **Schema Enforcement** block a mismatched write. Then use **Time Travel** to compare Version 1 against Version 2 and roll back the accidental delete:

**Cell 6 (Trigger Schema Enforcement — expect an error!):**
```python
from pyspark.sql import Row

# Intentionally pass an unexpected column 'driver_rating'
bad_df = spark.createDataFrame([
    Row(trip_id=9999, trip_distance=2.5, fare_amount=15.0, driver_rating=5)
])

try:
    bad_df.write.mode("append").saveAsTable("workspace.default.day2_taxi_trips")
except Exception as e:
    print("Blocked by Schema Enforcement:", str(e)[:250])
```

**Cell 7 (Compare current state vs. Version 1, then restore):**
```sql
%sql
-- Compare row counts across versions
SELECT 'Current (v2)' AS state, COUNT(*) AS rows FROM workspace.default.day2_taxi_trips
UNION ALL
SELECT 'Before Delete (v1)' AS state, COUNT(*) AS rows FROM workspace.default.day2_taxi_trips VERSION AS OF 1
UNION ALL
SELECT 'Original (v0)' AS state, COUNT(*) AS rows FROM workspace.default.day2_taxi_trips VERSION AS OF 0;

-- Roll back to Version 1 (this appends Version 3 to _delta_log!)
RESTORE TABLE workspace.default.day2_taxi_trips TO VERSION AS OF 1;

SELECT COUNT(*) AS restored_rows FROM workspace.default.day2_taxi_trips;
```

5. **Run `OPTIMIZE` and preview `VACUUM` safely:** ~10 min.
Compacting small files improves read speed, while `VACUUM` cleans up stale files no longer referenced by recent versions. Always test `VACUUM` with `DRY RUN` first:

**Cell 8 (Compact files and preview Vacuum):**
```sql
%sql
-- Compact small Parquet files and materialize any deletion vectors
OPTIMIZE workspace.default.day2_taxi_trips;

-- Preview which files WOULD be physically deleted (safe, deletes nothing)
VACUUM workspace.default.day2_taxi_trips DRY RUN;

-- Check the final history including RESTORE and OPTIMIZE commits
DESCRIBE HISTORY workspace.default.day2_taxi_trips;
```
Notice that `VACUUM ... DRY RUN` returns zero files right now—because every old file in this lab is less than 7 days (168 hours) old, which is inside Delta's default safety retention window.

---

## 3. Day 2 Cheat Sheet: Essential Delta Lake Commands

Memorize what each command does and whether it creates a new entry in `_delta_log`:

| Command | Purpose | Key Rule / Detail |
| :--- | :--- | :--- |
| **`DESCRIBE DETAIL tbl`** | Shows format, file count, size, and table features | Confirms whether a table is Delta and if Managed vs. External |
| **`DESCRIBE HISTORY tbl`** | Lists every commit version, user, and metrics | Reads metadata straight from `_delta_log` |
| **`SELECT ... VERSION AS OF n`** | Queries an older table snapshot by integer version | Also supports `TIMESTAMP AS OF 'YYYY-MM-DD HH:MM:SS'` |
| **`RESTORE TABLE tbl TO VERSION AS OF n`** | Rolls a table back to an earlier version | **Appends a new commit version**—never erases history |
| **`OPTIMIZE tbl`** | Compacts many small Parquet files into larger ones | Improves read throughput; pairs with Liquid Clustering or `ZORDER` |
| **`VACUUM tbl`** | Physically deletes unreferenced old Parquet files | Default retention is **7 days (168 hours)**; frees cloud storage |
| **`VACUUM tbl DRY RUN`** | Lists files eligible for deletion without deleting them | Best practice before running a real `VACUUM` |

### Three Exam-Relevant Gotchas From Day 2

1. **`VACUUM` permanently removes your ability to Time Travel past the retention window.** Even though `_delta_log` retains JSON commit metadata for **30 days** by default (`delta.logRetentionDuration`), `VACUUM` physically deletes stale data files older than **7 days** (`delta.deletedFileRetentionDuration`). Once those Parquet files are deleted, querying older versions fails.
2. **Never force `VACUUM RETAIN 0 HOURS` on active tables.** Databricks blocks retention periods under 168 hours by default (`spark.databricks.delta.retentionDurationCheck.enabled = true`) because deleting uncommitted or recently replaced files can corrupt concurrent streaming jobs and active readers.
3. **Schema Enforcement is ON by default; Schema Evolution is OPT-IN.** Appending data with extra or mismatched columns fails automatically to protect downstream tables unless you explicitly allow evolution (for example, `.option("mergeSchema", "true")` in PySpark or `MERGE WITH SCHEMA EVOLUTION` in SQL).

---

## Day 2 Completion Check

Before moving on to Day 3, make sure you can check off all three:
- [ ] Can explain how Parquet data files and `_delta_log` work together to provide ACID transactions and Time Travel.
- [ ] Created `workspace.default.day2_taxi_trips`, ran `UPDATE`/`DELETE`, triggered Schema Enforcement, and successfully rolled back with `RESTORE TABLE`.
- [ ] Know the exact difference between `OPTIMIZE` (compacts files for performance) and `VACUUM` (deletes stale files after the 7-day default retention window).
