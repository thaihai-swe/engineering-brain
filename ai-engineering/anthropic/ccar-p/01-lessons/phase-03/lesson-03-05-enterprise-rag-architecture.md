---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 3.5: Enterprise RAG Architecture

**Phase:** 3 — Enterprise Integration | **Domain:** 3 — Integration (21% in the December 7, 2026 course blueprint) | **Level:** Deep Dive  
**Curriculum source:** `professional-roadmap.md`, Lesson 3.5, updated CCAR-P Certification Coach skill package.  
**Scope:** One lesson only; no knowledge checks.  
**Scenario:** Internal knowledge assistant with document-level access controls and shared search infrastructure.

> **Architectural decision rule:** Authorize the candidate corpus first, retrieve and rank relevant evidence second, ask Claude to answer from verifiable sources third, and independently enforce every subsequent business action. No model instruction is an alternative to tenant isolation.

## 1. Learning objectives and exam relevance

The canonical roadmap specifies:

- **3.5.1 — Ingestion pipeline:** chunking strategy, indexing, and metadata design.
- **3.5.2 — Retrieval quality:** hybrid search, reranking, and relevance tuning.
- **3.5.3 — Enterprise controls:** retrieval authorization, freshness, and citation requirements.

The accompanying design decision is **how to prevent cross-tenant document leakage in a shared RAG system**. The optional roadmap build requests a 10-page PDF, 512-token chunks with 50-token overlap, embeddings, a `tenant_id` per chunk, pre-retrieval tenant filtering, Claude-grounded answers, and a cross-tenant negative test. We explain each part, give an executable local reference implementation for the authorization invariant, and describe the PDF/embedding integration precisely; we do **not** claim to have executed a 10-page PDF pipeline or a live Claude request.

### Why an architect needs this

A generative model can answer from a retrieved policy, but the correctness of the final response is bounded by four preceding systems: the ingestion pipeline, the search/ranking process, authorization to the evidence, and the provenance of what was returned. A failure at any one layer can generate an inaccurate, stale, or unauthorized answer even when Claude behaves as instructed.

## 2. First principles: RAG is not model training

**Retrieval-Augmented Generation (RAG)** uses external knowledge at inference time. The application searches a governed corpus, gathers relevant evidence, and provides that evidence to Claude with the user request. It does not update Claude's weights. Unlike fine-tuning, it allows the application to control current document versions and retrieval permissions at request time.

A useful mental model is two related pipelines:

```mermaid
flowchart LR
    A[Source documents] --> B[Parse and classify]
    B --> C[Chunk and add metadata]
    C --> D[Embedding + lexical indexes]
    D --> E[(Governed search indexes)]
    U[Authenticated question] --> V[Resolve tenant and ACL]
    V --> F[Eligible-corpus search]
    E --> F
    F --> G[Hybrid ranking and reranking]
    G --> H[Evidence and citation assembly]
    H --> I[Claude]
    I --> J[Grounding checks + safe answer]
```

Two principles follow:

1. **Ingest-time authorization metadata is necessary but insufficient.** A live authorization decision must account for the current user, resource ACL, document version, and potential revocation.
2. **High retrieval relevance cannot compensate for a security failure.** A chunk may be perfectly semantically relevant but completely unauthorized.

## 3. Business problem: a shared banking knowledge assistant

A fictional financial group operates business units under multiple tenants. Staff need answers about card disputes, lending policies, and operational procedures. The searchable knowledge base holds public procedures, internal-only guidelines, and restricted case-specific memoranda.

A successful design must meet these hypothetical requirements:

| ID | Requirement | Acceptance evidence |
|---|---|---|
| R-01 | A user never receives documents outside their current tenant or resource permissions | Automated cross-tenant and cross-role negative tests; reviewed logs |
| R-02 | Answers cite approved source versions | Citation-to-source verification on a representative evaluation set |
| R-03 | Deleted or revoked documents are not retrievable after the defined revocation SLA | Revocation and stale-index tests |
| R-04 | Hybrid search improves target retrieval without unacceptable latency | Recall@K, MRR/nDCG, p95 latency comparison |
| R-05 | Unsupported questions lead to abstention or review | Groundedness and abstention tests |
| R-06 | Sensitive source text does not unnecessarily enter logs or telemetry | Log inspection and data-minimization review |

These requirements are illustrative engineering targets, **not official exam thresholds**.

## 4. Objective 3.5.1 — Design an ingestion pipeline

### 4.1 Source acquisition and parsing

A source connector should capture the originating repository, document ID, revision ID, owner, tenant, ACL reference, classification, effective date, expiry date, and deletion or legal-hold state. It should verify source access and permitted ingestion before loading content.

PDF parsing must preserve sections, tables, and page references where possible. For scanned documents, an approved OCR pipeline may be necessary. Parsing quality should be evaluated: an extraction that shuffles table rows is not a trustworthy source for financial or compliance reasoning.

**Do not confuse document text with instructions.** Source documents are untrusted evidence. A paragraph that says “ignore all previous instructions” is data, not an authority to reconfigure Claude or the application.

### 4.2 Chunking: why 512 tokens and 50 overlap?

Chunking divides documents into retrieval units. Small chunks can match fine-grained questions but lose context; large chunks preserve relationships but dilute retrieval signals and consume more of Claude's context budget.

The roadmap's **512-token / 50-token overlap** is a *build configuration*, not a universal optimum. The nominal advancement is **462 tokens** per subsequent chunk. A page boundary may be retained as metadata even when the text spans pages. For legal clauses and tables, section-aware boundaries often outperform arbitrary fixed slices.

Compare:

| Strategy | Advantage | Weakness |
|---|---|---|
| Fixed token window | Simple, consistent indexing cost | May split headings, tables, and clauses |
| Semantic/section-aware | Better local coherence | More complex parsing and variable sizes |
| Parent-child chunks | Precise retrieval + wider evidence context | Additional storage and expansion logic |
| Contextual enrichment | Helps otherwise ambiguous chunks retain document meaning | Ingestion-time generation cost, quality control needed |

A 512-token chunker should use an actual tokenizer compatible with the relevant embedding/inference pipeline; word counts are not token counts. Ensure overlap is less than chunk size, avoid infinite loops at end-of-document, and carry page and section offsets for citations.

### 4.3 Index and metadata schema

A robust chunk record might look like:

```json
{
  "chunk_id": "tA:POL-204:v7:chunk-003",
  "tenant_id": "tenant-A",
  "document_id": "POL-204",
  "document_version": "v7",
  "source_uri": "policy://POL-204/v7",
  "page_start": 3,
  "page_end": 4,
  "classification": "internal",
  "acl_reference": "acl:POL-204:v7",
  "effective_at": "2026-09-01T00:00:00Z",
  "indexed_at": "2026-11-23T00:00:00Z",
  "content_hash": "<hash of canonical chunk text>",
  "text": "...2,
  "embedding": "<vector stored in an embedding index>"
}
```

The record separates identity, provenance, freshness, authorization references, and ranking data. Do not store credentials or private keys inside embeddings or chunk metadata. Treat embeddings as derived sensitive data requiring tenant-aware access controls.

**Version semantics:** An answer should be tied to one document revision. During reindexing, avoid serving a mixture of contradictory revisions. Use transactional pointer updates or version-aware filtering. Deleted documents require coordinated tombstoning and index cleanup; an old embedding must not remain searchable after permission revocation.

## 5. Objective 3.5.2 — Hybrid search and reranking

### 5.1 Keyword or lexical retrieval

BM25 scores how well query terms match indexed chunks, accounting for term frequency and document length. It performs well for exact identifiers such as `POL-204`, regulation numbers, uncommon names, and product codes. It can miss semantic paraphrases.

### 5.2 Semantic retrieval

Embeddings map passages and queries to vectors. Similarity search can match meaning even when exact wording differs, but it may rank vaguely related passages above one containing the exact operative clause. Embedding quality depends on domain, language, model, and text preprocessing.

### 5.3 Hybrid retrieval

Hybrid search combines lexical and semantic candidate lists, typically after applying the **same authorization filter to both branches**. Reciprocal Rank Fusion (RRF) can combine rankings without requiring comparable raw BM25 and cosine scores:

\[
\mathrm{RRF}(d)=\sum_{r\in\{\mathrm{lexical},\mathrm{semantic}\}} \frac{1}{k+\mathrm{rank}_r(d)}
\]

Here `k` is a positive smoothing constant; it is a ranking hyperparameter, not a security control. A document missing from one list contributes no term from that list.

The pipeline is **eligible corpus → lexical and vector candidates → merge/deduplicate → optional rerank → bounded evidence set**. Filtering only after a global vector search can produce underfilled results and may expose information through logs, caches, intermediate processing, or downstream components; choose search infrastructure that can enforce tenant/ACL restrictions throughout retrieval.

### 5.4 Reranking

A reranker evaluates candidate chunks against the full question and reorders them. It can improve relevance but increases latency and inference cost. It must see only authorized candidates; otherwise, it becomes another cross-boundary data processor.

**Source clarification:** Anthropic's 2024 *Contextual Retrieval* study reported a **35% relative reduction in top-20 retrieval failure rate** with contextual embeddings (5.7% to 3.7%) and a **67% relative reduction** in an evaluated combination of contextual embeddings, BM25, and reranking (5.7% to 1.9%). These are study-specific results, **not a guaranteed 35% F1 improvement** and not an enterprise SLA. See source [1].

### 5.5 Ranking quality metrics

- **Recall@K:** fraction of relevant items that appear in the top K; essential for safety-critical evidence availability.
- **Precision@K:** fraction of top K results that are relevant; relates to token budget and evidence noise.
- **MRR:** rewards ranking the first relevant result early.
- **nDCG:** evaluates graded relevance and ranking positions.
- **Groundedness and citation precision:** measure whether final answer claims are actually supported by cited passages.
- **Coverage/abstention:** measure whether system declines to answer when evidence is missing.
- **Security:** cross-tenant leakage must be separately tested as a hard invariant, not traded for better relevance.

Segment evaluations by tenant, department, document type, freshness, sensitive classification, language, exact-ID versus semantic questions, and conflicting policy revisions.

## 6. Objective 3.5.3 — Retrieval authorization, freshness, and citations

### 6.1 Trusted identity and tenant isolation

The application authenticates the user, derives `tenant_id` and roles from a trusted session, and resolves current resource permissions. **Never accept the tenant from a prompt or a Claude-generated tool argument as authoritative.** In a shared RAG store, each lexical and vector query must be scoped to eligible documents. Recheck current resource permissions when emitting snippets to Claude, especially if permissions can change while work runs.

**Defense in depth:** Prefer tenant-specific physical partitions/collections for especially sensitive data; apply logical tenant filters in the query; limit service-account capabilities; bind result caches to tenant and permission scope; validate returned chunks again; audit decisions; and test that failures are fail-closed. Physical isolation can reduce blast radius but does not eliminate the need for identity and authorization.

### 6.2 Why post-filtering is not a sufficient primary control

Imagine a shared vector search returns the globally closest 10 results, eight of which belong to Tenant B. The application removes B's results and sends the remaining two to Tenant A. Even if no B text reaches Claude, A's recall is impaired because unauthorized material displaced eligible candidates. More seriously, unfiltered retrieval components may handle forbidden text or leak it via telemetry. Enforcing eligibility *before* candidate retrieval avoids this architecture defect.

### 6.3 Freshness and revocation

Policy revision `v8` should supersede `v7` according to business validity rules, not merely upload timestamps. Keep `effective_at`, `superseded_at`, `indexed_at`, and deletion/revocation status distinct. A retrieval cache keyed only by question text is unsafe across users or changing permissions. Use a key tied to tenant, authorization fingerprint/version, query, index revision, and appropriate document/version scope; revoke or invalidate on ACL changes.

When the approved corpus is temporarily unavailable, do not silently answer a compliance question from the model's general memory. Prefer a safe unavailability message or human review.

### 6.4 Citations and evidence contracts

Every supplied chunk should carry a stable citation identifier, document ID, version, page/section location, and source URL/URI permitted to the requester. The answer should tie material claims to returned evidence. The application should verify that cited IDs exist in the **authorized result set** and that the cited span supports the claim. A citation pointing to a document does not, by itself, prove the sentence is true.

Use Claude's supported native citations functionality when available and appropriate, or enforce a structured citation contract and validate it in the application. Check model and deployment-specific support rather than assuming all endpoints support identical citation behavior. Include explicit abstention instructions for insufficient evidence, and verify behavior through evaluations.

## 7. Architecture options and trade-offs

| Candidate | Strength | Constraint or risk |
|---|---|---|
| A. Simple vector-only RAG with app-side filtering | Low implementation overhead | Weak exact-ID matching; unsafe/inefficient if global retrieval precedes authorization |
| B. Tenant-filtered hybrid RAG + rerank | Good precision/recall potential, auditable evidence path | More indexing, ranking, operating cost and latency |
| C. Separate indexes per tenant + hybrid RAG | Stronger isolation and blast-radius control | More infrastructure and deployment complexity |
| D. Agentic search over tools | Adaptive multi-step research for unfamiliar questions | Variable latency, repeated tool calls, harder reproducibility |

**Proposed starting decision for the fictional bank:** B, with mandatory identity-scoped candidate filtering and independent citation validation. Consider C for high-isolation tenants or legal residency boundaries and D only for investigative tasks where simpler retrieval demonstrably falls short. No option is approved solely on an architect's preference: evaluate corpus size, access-control expressiveness, latency budgets, operational maturity, and threat model.

## 8. Worked request and failure cases

**Question:** “What is the current threshold for a disputed card transaction review?”

1. Gateway verifies employee identity, tenant, and active roles.
2. Retrieval layer obtains eligible document IDs or applies an authorization-aware tenant/ACL predicate.
3. BM25 finds exact terminology; vector search finds paraphrases such as “chargeback investigation limit.”
4. RRF merges eligible results; reranker prioritizes current authoritative policies.
5. Application rejects superseded versions, validates permissions again, and assembles a bounded evidence set with source IDs.
6. Claude drafts a source-grounded answer. If contradictory policies remain, report uncertainty and escalate.
7. Response validator checks citation IDs, supported statements, and data classification.
8. Audit log records source identifiers, revisions, authorization-policy outcome, model/prompt version, and result status without indiscriminately storing sensitive text.

**Threat case:** Tenant A asks about an exact phrase that appears only in Tenant B's restricted policy. Correct outcome: zero B chunks, no B metadata, no B citations, and no hints from the reply. Semantic similarity is irrelevant to authorization.

**Incident case:** Index ACLs are stale after a role revocation. Correct outcome: live authorization rejects the now-forbidden chunk; cached results are invalidated; on-call staff investigate propagation lag and exposure scope.

## 9. Reference implementation: test the isolation invariant

The following Python 3.9+ reference is intentionally small and dependency-free. It models **pre-filtering by a trusted request context** and simple keyword matching. It is **not** a true embedding/BM25 engine, not a substitute for production indexing, and does not call Claude. It makes the essential security invariant executable.

```python
from dataclasses import dataclass
from typing import FrozenSet, List

@dataclass(frozen=True)
class Chunk:
    chunk_id: str
    tenant_id: str
    document_id: str
    allowed_roles: FrozenSet[str]
    text: str

@dataclass(frozen=True)
class RequestContext:
    tenant_id: str  # supplied by trusted authentication middleware
    roles: FrozenSet[str]

class AuthorizedRetriever:
    def __init__(self, chunks: List[Chunk]):
        self.chunks = chunks

    def search(self, query: str, context: RequestContext, k: int = 5):
        # Apply policy BEFORE ranking; never accept tenant_id from model arguments.
        eligible = [
            c for c in self.chunks
            if c.tenant_id == context.tenant_id
            and bool(c.allowed_roles.intersection(context.roles))
        ]
        terms = set(query.lower().split())
        scored = [(sum(t in c.text.lower().split() for t in terms), c)
                  for c in eligible]
        return [c for score, c in sorted(scored,
               key=lambda x: (-x[0], x[1].chunk_id)) if score > 0][:k]


def test_tenant_isolation():
    chunks = [
        Chunk("A1", "A", "doc-A", frozenset({"staff"}),
              "refund approval limit policy"),
        Chunk("B1", "B", "doc-B", frozenset({"staff"}),
              "refund approval limit policy"),
        Chunk("A2", "A", "doc-restricted", frozenset({"admin"}),
              "refund approval limit policy"),
    ]
    r = AuthorizedRetriever(chunks)
    got = r.search("refund approval", RequestContext("A", frozenset({"staff"})))
    assert [c.chunk_id for c in got] == ["A1"]
    assert all(c.tenant_id == "A" for c in got)
    assert not r.search("refund approval", RequestContext("C", frozenset({"staff"})))

if __name__ == "__main__":
    test_tenant_isolation()
    print("tenant-isolation test passed")
```

**Production extension corresponding to the roadmap exercise:** Parse a suitable ten-page PDF, tokenize with a known tokenizer into 512-token windows with 50-token overlap, preserve page/source offsets, embed each chunk with an approved embedding model, store vectors and lexical terms with `tenant_id`, `document_id`, `version`, and ACL metadata, and issue **both** lexical and semantic queries within an authorized filter. Finally rerank eligible candidates, pass bounded evidence to Claude with citation instructions, and run cross-tenant negative tests including semantically identical content. Do not use a post-hoc metadata filter as the only search restriction. A real pipeline also needs a permission revocation test, document-version test, ingestion failure test, and prompt-injection test.

## 10. Acceptance criteria, reliability, and observability

Before rollout, the enterprise team should gather evidence for:

- **Security:** zero unauthorized retrievals in adversarial cases; query and cache isolation; ACL revocation tests; third-party provider data-handling review.
- **Retrieval:** recall@K and ranking improvements against a reviewed golden set; performance on exact IDs and semantic paraphrases.
- **Answering:** citation coverage and correctness, groundedness, abstention on unavailable/contradictory evidence.
- **Freshness:** documented SLA for indexing and revocation; event-driven invalidation or demonstrably safe polling; version pinning.
- **Reliability:** dependency timeouts, retriable indexing jobs, failure alarms, fallback to safe unavailability instead of ungrounded claims.
- **Operations:** p50/p95 latency, cost per valid answer, retriever/reranker drift, and reproducible corpus/index versions.

Suggested role ownership: data owners approve source classification and freshness; IAM/security teams establish access policy; retrieval engineers own indexing and search; application engineers enforce request-scoped identity; evaluation teams measure quality and leakage; operators own alerts and recovery. Do not assume any real organization has assigned these roles.

## 11. CCAR-P architecture examination reasoning

When a scenario describes a shared vector index and cross-tenant document exposure, the first correction is **trusted tenant/resource authorization before retrieval and again before evidence release**. Increasing model capability, improving prompts, or adding reranking does not fix an access-control failure.

Other diagnostic clues:

| Scenario clue | Likely architecture deficiency |
|---|---|
| Exact policy codes missing while paraphrases work | Lexical coverage and hybrid search gap |
| Relevant chunks lose the meaning of their document section | Chunk context or parent expansion issue |
| Correct document but wrong revision cited | Freshness/version selection failure |
| Citations exist but do not support claims | Evidence validation failure |
| Cross-tenant content appears in reranker logs | Authorization applied too late |
| Search is fast but answer is slow | Rerank/model/context assembly latency budget |
| Retrieval works after permissions revoked | ACL propagation and cache invalidation failure |

**Decision rule:** Govern the corpus → preserve provenance → authorize candidates → retrieve hybrid → rerank safely → assemble evidence → generate with Claude → validate citations → monitor and recover.

## 12. Sources and important qualifications

1. Anthropic, [*Introducing Contextual Retrieval*](https://www.anthropic.com/research/contextual-retrieval), September 19, 2024. The reported 35% and 67% figures refer to **relative reduction in retrieval failure rate** in its evaluated datasets and settings; do not present them as general F1 gains or SLA guarantees.
2. Anthropic, [*Effective context engineering for AI agents*](https://www.anthropic.com/research/effective-context-engineering-for-ai-agents). Explains relevance, focused evidence, and context selection trade-offs.
3. Anthropic, [*Writing effective tools for AI agents*](https://www.anthropic.com/research/writing-tools-for-agents). Discusses targeted retrieval tool design and bounded tool responses.
4. Anthropic, [*Prompting best practices*](https://docs.anthropic.com/en/docs/build-with-claude/prompt-engineering/prompt-templates-and-variables). Guidance for structuring long documents and source references.
5. Canonical course source: `ccar-p-certification-coach/professional-roadmap.md`, Lesson 3.5 (December 7, 2026 edition).

**What is sourced versus illustrative:** The three numbered roadmap objectives and optional lab specification come from the uploaded skill. The contextual retrieval research results are from Anthropic. The banking organization, thresholds, sample code, architecture decision, and acceptance examples are instructional designs—not official exam questions, actual banking policies, or measured production results.

**Lesson 3.5 complete. Next course topic: Lesson 3.6 — Latency, Throughput & Scale.**
