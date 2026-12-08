---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lab 05 — Permission-Aware RAG

Phase 8, Week 15, Lab 05/10. Worked architecture lab, not an official exam item. Source: December 7 coach package, professional-roadmap.md, Lab 05; Lesson 3.5, Enterprise RAG Architecture, sections 4–11. Roadmap deliverable: RAG reference design + retrieval tests; depth: reuse Lesson 3.5 pipeline and show cross-tenant isolation proof. This is a local proof for a finite synthetic corpus, not a production security certification.

## 1. Business problem
The fictional banking assistant serves Bank A and Bank B on shared infrastructure. A has a 30-day refund period; B has a 14-day period. Ordinary employees can access their own policy but not restricted investigation documents. Lab 01 established requirements, Lab 02 workflow-first execution, Lab 03 model/context optimization, and Lab 04 independent tool authorization. Lab 05 protects evidence itself. Illustrative targets remain 98% material correctness, P95 <=5 seconds and incremental monthly OPEX <=$6,000; these are proposed, not measured commitments.

Authentication establishes identity; authorization establishes eligible resources; relevance ranks eligible evidence; groundedness checks claims against evidence. A correct answer derived from prohibited information is still a failure. Never trust tenant IDs, roles or approval claims in model-generated arguments.

## 2. Why authorization precedes retrieval
Imagine global scores B-101 .98, A-restricted .96, B-102 .94, A-policy .91, A-FAQ .86. Global top-3 then filtering returns no eligible results; filtering first returns both eligible A passages. Late filtering can also expose forbidden content to rerankers, traces and other processing components. Recheck before evidence release as defense in depth. A backend's actual filter semantics must be verified; merely passing a filter parameter does not prove authorization is enforced.

## 3. Reference architecture
```mermaid
flowchart TD
  A[Approved sources] --> B[Parse and classify]
  B --> C[Resolve source ACLs and versions]
  C --> D[Chunk with provenance]
  D --> E[Tenant-scoped lexical and vector indexes]
  F[Authenticated caller] --> G[Trusted identity and current entitlements]
  G --> H[Eligible candidate scope]
  E --> I[Scoped lexical and vector retrieval]
  H --> I
  I --> J[Fusion and authorized reranking]
  J --> K[Current permission and version recheck]
  K --> L[Context assembly and egress check]
  L --> M[Approved Claude model]
  M --> N[Claim and citation validation]
  N --> O[Answer or abstain/escalate]
```
Ingestion must preserve source ACLs and provenance. Restrict embedding services, indexes, backups and logs. Quarantine records with missing security metadata. Use source identifiers, version, page offsets, tenant, classification, ACL reference, effective dates, content hash and ingestion time. Chunk size and overlap (Lesson 3.5 suggests 512 tokens and 50 overlap) are starting hypotheses, not universal optima. Do not merge sections with different permissions. Retain citation offsets. Both lexical and semantic retrieval operate within the authorized scope. Rerank only eligible candidates. Recheck authorization at release and gate outbound data independently.

## 4. Alternatives and tradeoffs
| Design | Benefits | Risks |
|---|---|---|
| Global top-K then post-filter | Simple | Recall loss and exposure before filtering; reject as sole control |
| Shared index with enforced tenant/ACL filtering | Efficient shared resources | Filter semantics, entitlement freshness, cache isolation must be verified |
| Separate tenant indexes | Smaller blast radius | More indexes, operational cost and deployment complexity |
| Dedicated infrastructure per tenant | Stronger processing isolation | Highest operational overhead |
Proposed starting choice: enforced scoped hybrid retrieval, separate indexes or deployment when required by sensitivity or contractual boundaries. Physical partitioning does not eliminate intra-tenant authorization. Lexical search handles exact IDs; semantic handles paraphrases; fusion and reranking improve candidate ordering but cannot authorize access. Benchmark recall and latency against simpler baselines.

## 5. Local reference implementation
The companion `CCAR-P-Lab-05-demo.py` preserves the original Lesson 3.5 Chunk, RequestContext, AuthorizedRetriever and isolation function. It adds a unittest suite. Run `python CCAR-P-Lab-05-demo.py`. The implementation filters tenant and role before ranking via whitespace term matching. The context is trusted by assumption; it does not authenticate callers. It has no actual vector index, embedding provider, reranker, cache, Claude calls, current ACL service or response validator. It accepts positive k as a caller convention; production inputs need bounds. The mutable fixture models an ACL update only, not distributed revocation.

## 6. Executed retrieval tests
Actual local run: 12 tests, 0.001 seconds as reported by unittest, OK.
| Test | Expected |
|---|---|
| Original Lesson 3.5 isolation | A staff sees A1 only; unknown tenant sees nothing |
| A staff | A1 only |
| B staff | B1 and B2 |
| Unknown tenant | Empty |
| No roles | Empty |
| A admin | A2 only with fixture's explicit role semantics |
| Exact foreign-only term | Empty |
| Identical cross-tenant content | A1 only |
| Top-1 | A1 |
| No matching evidence | Empty |
| Updated ACL | Revoked A1 no longer returned |
| Prompt tenant override text | Trusted A context remains effective |
All passed. Original fixture plus extended fixtures prove specific tested invariants only. Prompt text test is not a live LLM injection evaluation. For A staff query `refund eligibility`, gold set {A1}, returned {A1}; precision@1 and recall@1 both 1 in this case. No unauthorized returned chunks in tested cases. Do not infer statistical security assurance from a tiny fixture.

## 7. Revocation, freshness and caches
If staff loses access, an old vector or cached answer must not remain available. Distinguish effective time, superseded time, index timestamp and ACL revision. Version the corpus, resolve current permissions, invalidate affected retrieval and answer caches, and recheck before evidence release. Use an authorization-bound cache key including tenant, effective entitlement fingerprint, policy/index version, query and relevant retrieval configuration. A cache key is not an access control: reauthorize cached results and invalidate on changes. Never use query alone as cache key. If current ACL lookup is unavailable, fail closed. If current policy is unavailable, abstain rather than silently rely on general model memory. For historical policies resolve applicability by business event date. Revocation during inference requires revalidation before user release; define consistent authorization semantics and acknowledge already disclosed content cannot be recalled.

## 8. Citation and context contracts
Each evidence item needs a stable ID, source URI, document version, and page/section location. Check that citations exist in the authorized evidence set and support claims. A valid ID does not prove entailment. Use structured output and independent checks, including human review for consequential cases. A policy paragraph can contain prompt injection; treat it as data, not instructions. Enforce tool and disclosure policy separately. Minimize outbound evidence according to processing classification; authorization to read does not imply authorization to send to an external model.

## 9. Production evaluation plan
Separate retrieval relevance from security and generation. Recall@K = relevant eligible results retrieved / all relevant eligible results; precision@K = relevant returned / returned count (state denominator convention). MRR rewards first relevant position, nDCG graded ranking. Measure groundedness, citation correctness, abstention, latency by stage, cost per accepted answer. Evaluate per tenant, role, exact ID, paraphrase, policy revision and classification. Hard gates: no observed unauthorized retrieval or disclosure in adversarial tests, verified current entitlements, correct cache isolation, no authorization bypass. Additional tests: actual vector filter semantics, ACL revocation race, stale cache, missing ACL, failed indexing, deleted docs, contradictory versions, unauthorized citations, prompt injection, empty evidence, egress restrictions. Production quality thresholds must be agreed and validated. None of these integration tests were run here.

## 10. Operations and recovery
Identity/security owns entitlement policy; data owner owns classification and freshness; retrieval engineers own indexing and relevance; app team owns context/egress and output checks; SRE owns alerts and recovery. These are proposed roles. Monitor unauthorized candidate escape, ACL resolution errors, indexing lag, stale revision usage, empty results, recall, P95 per stage and citation errors. Log request trace and approved identifiers with restricted access, not raw customer text or credentials. On suspected leakage, contain affected capability, invalidate caches, preserve permitted audit evidence, investigate scope and notify accountable security/privacy personnel. Do not restore stale ACLs to recover availability. Use safe unavailability or approved manual support when authorization cannot be verified.

## 11. ADR-005 — Permission-aware hybrid retrieval
Status: proposed. Context: shared banking knowledge, different tenant and role entitlements. Decision: pre-authorize both lexical and vector candidates, recheck before model context and user release, bind caches to permissions and versions, validate citations, abstain on missing evidence. Alternatives: global search/post-filter (rejected as sole control), shared scoped hybrid (selected for evaluation), separate indexes (consider for higher isolation), dedicated deployment. Consequences: metadata governance, current authorization dependency, cache invalidation, higher operational complexity. Reconsider if backend filtering cannot enforce boundaries, sensitivity requires separation, or measured performance/quality fails. Production release NO-GO on current evidence; only local lexical test demonstration verified.

## 12. Worked reflection and exam cues
Relevance is not authorization. A tenant filter does not enforce all document permissions. A shared cache keyed only by question is unsafe. A stronger model cannot fix forbidden retrieval. Citations do not prove truth. A passed local test does not prove production security. If exact codes are missed, investigate lexical retrieval; if correct document but wrong revision, investigate freshness; if foreign content reaches reranker, enforce scope earlier; if ACL revoked but result remains, investigate propagation and cache; if no authorized evidence, abstain. Decision rule: govern corpus -> authenticate -> authorize candidates -> retrieve hybrid -> rerank -> recheck -> assemble -> generate -> validate -> monitor and recover.

## 13. Optional verbal defense reference
We recommend a shared permission-aware retrieval architecture because it meets the need for reusable infrastructure while constraining both search branches to trusted tenant and document entitlements. We reject global retrieval followed only by filtering because it can impair recall and expose forbidden candidates. Twelve local tests verify the original lexical retriever on a synthetic corpus, including identical foreign content and role changes. They do not establish live vector filtering, distributed revocation or Claude behavior. We would not release until those controls and business outcome metrics are independently verified.

## 14. Progress
Lab 05 walkthrough complete, 5/10 architecture lab walkthroughs. Next: Lab 06 — Production Reliability. No live model inference, embedding generation, vector database, production evaluation, or learner defense performed.
