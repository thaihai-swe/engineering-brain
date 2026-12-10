---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Search Primitives 

Distance Metrics — how Lakebase measures vector similarity (L2, cosine, inner product) and which operator class to choose.
Approximate Nearest-Neighbor (ANN) Search — how lakebase_ann indexes partition the vector space to trade a small amount of accuracy for large speedups over exact KNN.
Lakebase ANN Parameters — the session-level knobs (probes, epsilon, prefilter) that tune recall vs. speed at query time.
BM25 Full-Text Search — how lakebase_bm25 indexes rank documents by lexical relevance using term frequency, inverse document frequency, and length normalization.

## Distance Metrics

When you create a lakebase_ann index in Lakebase, you choose an operator class that determines how similarity between two vectors is measured. The choice should match how your embedding model was trained — most text embedding models use cosine similarity, but Euclidean (L2) and inner product are available when your use case requires them.

![alt text](assets/04-search-primitives/image.png)

## Approximate Nearest-Neighbor (ANN) Vector Search

Exact nearest-neighbor search compares the query vector against every row in the table — accurate, but far too slow for production workloads. Lakebase's lakebase_ann index uses an Inverted File (IVF) structure that clusters vectors into partitions around centroids at build time. At query time, only the partitions whose centroids are closest to the query are scanned. This trades a small amount of recall for dramatically faster search, making it practical to search millions of vectors in milliseconds.

![alt text](assets/04-search-primitives/image-1.png)

## Lakebase ANN Parameters

After creating a lakebase_ann index, you can tune the recall vs. speed trade-off at query time using three session-level settings (GUCs). The defaults ('auto') work well in most cases, but you can override them per session when you need higher recall for evaluation benchmarks or lower latency for production serving.

![alt text](assets/04-search-primitives/image-2.png)

## BM25 Full-Text Search

Vector search finds semantically similar content, but sometimes you need exact keyword matching — for product names, error codes, proper nouns, or any term where spelling matters more than meaning. Lakebase's lakebase_bm25 index provides production-grade full-text search that ranks results using the BM25 algorithm, which improves on Postgres's built-in ts_rank by incorporating corpus-wide statistics for more stable, accurate scoring as data grows.


![alt text](assets/04-search-primitives/image-3.png)
