---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 2.5: Prompt Reuse, Caching & Modularization

**Curriculum:** Phase 2 · Week 4 · Domain 2 — Models, Prompting & Context  
**Mode:** Deep Dive | **Blueprint:** CCAR-P v1.1, effective December 7, 2026  
**Status:** Teaching material only. No user assessment is presumed complete.

> **Core principle:** Separate durable instructions from rapidly changing task data; version the reusable components; cache only prompt prefixes whose identity and freshness requirements are understood; and rerun evaluations whenever prompts, models, tools, or policy dependencies change.

## 1. Learning objectives and source alignment

The certification coach's canonical `professional-roadmap.md` specifies:

- **2.5.1 Modular instruction libraries:** shared skills and versioned prompt packages.
- **2.5.2 Prompt caching:** cost trade-offs and cache invalidation strategy.
- **2.5.3 Skills, prompt versions, and regression testing across model upgrades.**

Its scenario is a **10-team organization** standardizing Claude prompts; its design question is when caching introduces staleness and how to mitigate it. Its depth activity is to extend the Lesson 2.2 `PromptLibrary`, benchmark ten identical requests (one cold, nine warm), and explain cache economics and upgrade retesting. The broader Phase 2 real project is an **Enterprise Prompt Service**. This lesson explains and designs these tasks. The benchmark is provided as runnable sample code; no live API benchmark is claimed.

### Why this belongs in an architecture examination

A prompt can be perfectly worded and still be operationally weak. Ten engineering teams maintaining ten nearly identical system prompts may generate inconsistent policies, incompatible output schemas, unnecessary token spend, and deployment drift. The architect must define reusable boundaries, composition rules, ownership, change control, runtime behavior, and evidence of compatibility.

The exam-style question is not “What is a cache?” It is **which parts of an enterprise prompt can be safely reused, under what invalidation conditions, and how the system proves that reuse does not undermine accuracy or governance?**

## 2. Distinguish reuse, caching, and memory

| Mechanism | Meaning | Typical lifetime | What it does *not* guarantee |
|---|---|---|---|
| Prompt module | Reusable instructions/schema/examples stored in version control | Across releases | Correctness or authorization |
| Template rendering | Assemble modules and request variables into a message | One request | Trusted inputs |
| Provider prompt caching | Reuse a previously processed *identical prompt prefix* at inference time | TTL-bound | Updated facts or semantic equivalence |
| Application cache | Reuse rendered prompts, retrieval results, or prior outputs in application storage | Application-defined | Model-side cached prefixes |
| Context memory | Persist/retrieve prior facts, summaries, or state references | Session or longer | Authoritative approval/transaction state |

A **cache hit is not a remembered fact**. Prompt caching does not promise that an updated policy will replace the policy text already sent. Instead, the application must send the intended current prefix and verify the correct versions. Likewise, provider prompt caching is not the same as storing Claude's answer for later reuse.

## 3. Modular design for ten teams

Imagine legal, risk, compliance, procurement, customer operations, treasury, HR, lending, payments, technology, and audit all use Claude. They need common rules and schemas but do not all need each other's domain instructions.

### 3.1 Recommended component model

1. **Organization baseline:** Stable global behavior, evidence requirements, safety principles, formatting conventions. It must not embed secrets or rely on prompts for authorization.
2. **Domain packages:** `legal`, `risk`, `lending`, etc., with domain terminology, task-specific examples, and permitted output schemas.
3. **Task package:** Versioned extraction/summarization/research instructions, a declared schema, and quality criteria.
4. **Runtime request:** Current user task, classification labels, permitted document excerpts, and current workflow state. These are often variable and should follow stable cacheable blocks.
5. **Enforcement layer:** Identity, tenant filtering, tool restrictions, schema validation, policy checks, human approvals, and audit — implemented outside the prompt.

**Suggested source layout** (illustrative):

```text
enterprise-prompt-library/
  manifests/
    legal-contract-extraction-1.4.0.yaml
  shared/
    core/2.1.0.md
    evidence/1.3.0.md
  domains/
    legal/1.4.0.md
    compliance/2.2.0.md
  tasks/
    clause-extraction/3.0.0.md
  schemas/
    legal-clause-v2.json
  examples/
    legal/edge-cases.jsonl
  evaluations/
    legal/regression-cases.jsonl
  releases/
    approved-bundles.json
```

A release manifest should pin dependencies rather than resolving floating `latest` tags:

```yaml
bundle: legal-contract-extraction
version: 1.4.0
core: core/2.1.0
shared_evidence: evidence/1.3.0
domain: legal/1.4.0
task: clause-extraction/3.0.0
schema: legal-clause-v2
model: approved-model-id
policy_revision: legal-policy-2026-11
review_status: proposed
```

This is a **custom application manifest**, not an Anthropic API schema. A real organization must define the approver and release policy; the sample makes no claim of approval.

### 3.2 Compose deterministically

Keep a canonical component order, normalize formatting where appropriate, reject absent manifest references, and use content hashes to identify the exact assembled prefix. Do not silently mix one team's privileged domain module into another team's session. Reuse shared modules by explicit imports rather than copying previous agents' conversation histories.

**Security principle:** A module identifier or prompt version is not an authorization grant. The backend still decides which data and tools a caller can access.

### 3.3 Change management

- **Patch:** Editorial corrections that may still alter behavior: evaluate relevant regression cases.
- **Minor:** Adds compatible instructions/examples: compare quality, latency, and schema compatibility.
- **Major:** Changes semantics or response contract: require versioned migration and rollback plan.

Semantic versioning is a useful internal convention, not a guarantee that prompt behavior changes only in a predictable way. Always run evaluations.

## 4. How Anthropic prompt caching works

Anthropic documents two forms of prompt caching: **automatic caching** with request-level `cache_control`, and **explicit cache breakpoints** on specific blocks. Automatic caching is the recommended starting point for many use cases. Explicit breakpoints are useful when stable instructions and volatile task content must be separated precisely. Actual supported configurations and model details can change; check the current [prompt caching guide](https://platform.claude.com/docs/en/build-with-claude/prompt-caching).

**Key mechanics:**

- The reusable prefix is processed in order **`tools` → `system` → `messages`**. Marking a breakpoint makes the prefix up to that block eligible for cache reuse.
- Cache hits require an **exact matching prefix**, not merely similar wording. Changes to tools, instructions, content, or relevant settings can invalidate the corresponding prefix or subsequent segments.
- The default ephemeral TTL is **5 minutes**; a **1-hour** option is available where supported. A cache may be refreshed by reuse during its lifetime. Verify any platform-specific behavior.
- Minimum cacheable prompt length is **model-dependent**. A very short system prompt may not cache even if `cache_control` is present.
- A cached prefix is still part of model input and subject to its context window. Caching reduces repeated processing charges; it does not create infinite context.
- Review available API usage counters including `cache_creation_input_tokens`, `cache_read_input_tokens`, and ordinary `input_tokens`. Depending on the interface/version, cache creation details may also be nested.

### 4.1 Good prefix placement

```text
[Stable tool definitions, version pinned]       ← potentially cached
[Stable system policy + shared modules]         ← explicit cache breakpoint
[Domain/task instructions, version pinned]      ← potentially separate breakpoint
[Request-specific user identity/context]       ← variable, NOT included in shared prefix
[Fresh authorized documents / user question]    ← variable
```

Place your cache marker on the **last block of a genuinely stable prefix**, not after a timestamp, fresh search result, or the user's question. This is a frequent cause of poor hit rates.

### 4.2 Safe versus unsafe reuse decisions

| Material | Usually cacheable? | Architectural caveat |
|---|---|---|
| Shared extraction instructions | Yes, if stable and long enough | Pin exact version and model/settings |
| Few-shot exemplars | Often | Change triggers new prefix and evaluations |
| Tool schemas | Often | Changing definitions invalidates downstream cache |
| Approved static public reference | Sometimes | Version, rights, and freshness may matter |
| Customer-specific record | Technically possible but not a generic shared prefix | Enforce tenant scope, minimization, isolation |
| Live sanctions or regulatory listing | Generally fetch current authoritative data | Never assume TTL proves regulatory freshness |
| Human approval status | Do not treat as prompt-cache authority | Backend must check current approval at action time |

A provider's cache isolation model differs by platform. Do not treat cache hits or misses as evidence of authorization correctness. Check deployment-specific isolation, data-processing terms, and logging controls.

## 5. Caching economics: why “90%” needs qualification

Current Anthropic pricing documentation (checked November 2026) gives these **multipliers relative to the model's base input-token rate**:

| Operation | Example multiplier |
|---|---:|
| Ordinary uncached input | 1.00× |
| 5-minute cache write | 1.25× |
| 1-hour cache write | 2.00× |
| Cache read on many models | 0.10× |
| Cache read on select newer models | 0.05× or 0.025× |

**Important:** “90% discount” describes the **cached-read token price** on models with the 0.10× multiplier, relative to ordinary input tokens. It does **not** guarantee a 90% reduction in total request cost, because there are initial write charges, uncached request tokens, output tokens, misses, expiration, and sometimes different model multipliers. See [Anthropic pricing](https://platform.claude.com/docs/en/about-claude/pricing).

### 5.1 Worked ten-request calculation

Suppose every request has a **20,000-token stable prefix** and a **500-token dynamic suffix**. For illustration, use a model with 1.25× five-minute writes and 0.10× cached reads. Assume all nine subsequent calls hit before expiration; ignore output tokens to isolate input economics.

Without caching: `10 × (20,000 + 500) = 205,000` base-input-token cost units.

With caching:

- One prefix write: `20,000 × 1.25 = 25,000` units.
- Nine prefix reads: `9 × 20,000 × 0.10 = 18,000` units.
- Ten dynamic suffixes: `10 × 500 = 5,000` units.
- **Total: 48,000** units; **input-only cost reduction ≈ 76.6%**.

Therefore a cache read can be 90% cheaper *per reused token* yet the workload's aggregate input saving is lower. Adding output charges reduces the overall percentage further. For 1-hour TTL, the higher write multiplier changes the break-even point: with 0.10× reads, two subsequent hits are required to beat ordinary input cost for that prefix under the simplified assumptions.

The general cached-prefix break-even condition for **N total identical calls** is:

`write_multiplier + (N − 1) × read_multiplier < N`

subject to successful hits, TTL validity, and all other conditions.

### 5.2 Cost and latency are separate claims

Caching can reduce latency, especially for long prefixes, but actual gains depend on model, service load, network, output length, and other factors. Benchmark time-to-first-token and full-response latency separately. A warm response is not always faster on every request.

## 6. Staleness and invalidation: two different problems

**Technical invalidation** means the prefix no longer matches or the cache entry expires. Provider caching can handle that via exact prefix matching and TTL behavior.

**Business staleness** means the application continues assembling an *old but valid* prompt, policy, or document. The provider cannot detect that your business intended a newer revision. This is the more serious enterprise risk.

### 6.1 Example: ten-team policy update

On Monday, the organization changes a legal policy requiring escalation for a particular clause. Team A deploys bundle `1.4.0`; Team B still uses `1.3.0`. Both prompts are internally consistent and may achieve cache hits. Team B's behavior is nevertheless outdated.

**Mitigation:** Pin a central approved manifest, distribute new policy revisions, block or sunset revoked bundle versions, run evaluations against the changed cases, and record effective versions in request telemetry. An urgent safety or compliance fix may require a fail-closed policy gate even before all teams' prompts are redeployed.

### 6.2 When to invalidate or revalidate

| Change | Required response |
|---|---|
| Shared instruction text changes | New prefix; relevant regressions |
| Prompt bundle version changes | Reassemble from pinned manifest; reevaluate |
| Tool definition changes | Expect downstream cache invalidation; contract tests |
| Model identifier/release changes | Revalidate quality, format, refusals, latency, costs |
| Output schema changes | Compatibility check, migration plan, tests |
| Policy/authorization changes | Backend policy takes effect independently; review prompt bundle |
| Source document changes | Re-fetch or verify source version and effective date |
| TTL expires | Expect cold write on next eligible request |

**Cache invalidation is not a substitute for runtime policy enforcement.** Never use a cached approval, entitlement, or tool decision as evidence that a user remains authorized.

## 7. Architecture: enterprise prompt service

A useful logical topology is:

```mermaid
flowchart TD
  U[Ten business teams] --> G[API Gateway and Auth]
  G --> P[Prompt Service]
  P --> M[Versioned Manifest Registry]
  M --> L[Shared and Domain Modules]
  P --> A[Deterministic Prompt Assembler]
  A --> V[Schema and Policy Preflight]
  V --> C[Claude API with Cache Control]
  C --> O[Output and Evidence Validation]
  O --> B[Backend Policy Gate / Human Review]
  P --> T[Observability: Version and Cache Metrics]
  O --> T
```

**Reference responsibilities:**

- Prompt registry: immutable release manifests, approved/revoked versions, owners, dependency hashes.
- Assembler: deterministic ordering, variable escaping/separation, stable cached prefix, fresh request suffix.
- Model gateway: approved model and region choices, retries, timeouts, usage recording, budget controls.
- Validator: structured output, evidence checks, domain policy checks, failure escalation.
- Runtime policy gate: independent authorization and action approval.
- Monitoring: cost per accepted result, cache hit tokens, cache misses, prompt/model identifiers, quality drift.

The roadmap's real project proposes these endpoints:

| Endpoint | Purpose | Additional architectural consideration |
|---|---|---|
| `GET /prompts/{name}/{version}` | Resolve/render a versioned prompt | Protect restricted templates and prevent secret exposure |
| `POST /validate` | Run Claude and validate output | Rate limits, auth, workload policy, schema and evidence checks |
| `GET /costs/estimate` | Pre-call token/cost estimate | Model-specific pricing, counter accuracy, cache state uncertainty |

The first is illustrative; variable input may be better passed as a structured POST rather than exposed through query strings. This lesson provides an architecture, not an assertion that the service has been deployed.

## 8. Reference Python implementation

This *illustrative* code extends a Lesson 2.2-style prompt library: it constructs a stable system block with `cache_control`, and places variable user data afterward. It avoids hard-coded current model IDs by using an approved model identifier supplied by configuration. For live execution, install the official Anthropic Python SDK, configure credentials, verify the model supports caching and your prompt exceeds the minimum size, and use current SDK interfaces.

```python
from dataclasses import dataclass
from hashlib import sha256
from typing import Dict, List

@dataclass(frozen=True)
class PromptBundle:
    name: str
    version: str
    core: str
    domain: str
    task: str

    def stable_text(self) -> str:
        return "\n\n".join((self.core, self.domain, self.task))

    def digest(self) -> str:
        return sha256(self.stable_text().encode("utf-8")).hexdigest()

class PromptLibrary:
    def __init__(self, bundles: Dict[str, PromptBundle]):
        self.bundles = bundles

    def make_messages(self, name: str, user_document: str):
        bundle = self.bundles[name]
        system = [{
            "type": "text",
            "text": bundle.stable_text(),
            "cache_control": {"type": "ephemeral"},
        }]
        messages = [{
            "role": "user",
            "content": [{"type": "text", "text": user_document}],
        }]
        return system, messages, bundle.digest()

# Example live call shape (requires `anthropic` and an approved model):
# system, messages, digest = library.make_messages("legal", document)
# response = client.messages.create(
#     model=approved_model_id,
#     max_tokens=600,
#     system=system,
#     messages=messages,
# )
# print(response.usage.cache_creation_input_tokens,
#       response.usage.cache_read_input_tokens)
```

**Caveat:** The code demonstrates message composition and an explicit static-prefix cache marker. It does not implement schema enforcement, authorization, registry approvals, cache diagnostics, live token counts, or guaranteed cache hits. For short module bundles, the minimum cacheable token threshold can prevent caching.

### 8.1 Invalidation by version

Application code should resolve an **immutable approved bundle version** and rebuild the assembled system prefix whenever its selected version changes. The `digest()` provides a useful exact-content identifier for local logging; it does not override the provider's prefix-matching mechanism. A business policy revision must also be enforced via the runtime policy gate, not just the prompt text.

## 9. Reproducible benchmark — one cold, nine warm

The following is a *benchmark recipe*, not a report of test execution:

1. Select a real, supported model and sufficiently long stable prefix.
2. Run one request to populate the cache (cold write).
3. Run the same stable prefix nine more times within the TTL, keeping changing data after the cache marker.
4. Record usage: input tokens, cache creation tokens, cache read tokens, output tokens; capture time-to-first-token separately if needed.
5. Compute input cost using the chosen model's **current** pricing multipliers. Compare against an uncached control with equivalent work.
6. Report cold/write misses and effective cache hit rate. Do not silently count a no-hit result as a warm hit.

A compact Python harness, intentionally requiring local SDK credentials, is:

```python
import time
from anthropic import Anthropic

client = Anthropic()  # ANTHROPIC_API_KEY via environment
MODEL = "REPLACE_WITH_APPROVED_MODEL_ID"
STATIC = "<long, stable, approved instructions and examples>"

def run_once():
    started = time.perf_counter()
    response = client.messages.create(
        model=MODEL,
        max_tokens=100,
        system=[{
            "type": "text",
            "text": STATIC,
            "cache_control": {"type": "ephemeral"}
        }],
        messages=[{"role": "user", "content": "Extract the same three labels."}],
    )
    elapsed = time.perf_counter() - started
    u = response.usage
    return {
        "elapsed_s": elapsed,
        "input_tokens": u.input_tokens,
        "cache_write_tokens": u.cache_creation_input_tokens,
        "cache_read_tokens": u.cache_read_input_tokens,
        "output_tokens": u.output_tokens,
    }

results = [run_once() for _ in range(10)]
for i, row in enumerate(results):
    print(i + 1, "cold candidate" if i == 0 else "warm candidate", row)
```

**Important:** Replace the placeholder stable text with a genuinely long approved prefix, and the model with an available supported identifier. Do not run the placeholder as-is and assume caching works. To plot cost and latency, write results to CSV and use a plotting tool; compare against a no-cache control, and distinguish server API latency from client-observed elapsed time.

### 9.1 Simple deterministic unit tests

```python
from hashlib import sha256

b1 = PromptBundle("legal", "1.0.0", "CORE", "LEGAL", "EXTRACT")
b2 = PromptBundle("legal", "1.1.0", "CORE", "LEGAL", "EXTRACT+CHECK")
library = PromptLibrary({"legal": b1})
sys1, msgs1, digest1 = library.make_messages("legal", "Case A")
sys2, msgs2, digest2 = library.make_messages("legal", "Case B")
assert sys1 == sys2                 # stable prefix across different documents
assert msgs1 != msgs2               # variable suffix differs
assert digest1 == digest2
assert b1.digest() != b2.digest()    # changed content means a different prefix
assert sys1[0]["cache_control"] == {"type": "ephemeral"}
```

These tests prove assembly invariants, not actual provider cache hits or extraction quality.

## 10. Regression evaluation across model upgrades

Versioning the prompt alone is insufficient. An enterprise prompt bundle has a compatibility contract with the model, output schema, tool definitions, and evaluation data.

### Release matrix

| Change | Minimum evidence before promotion |
|---|---|
| Prompt wording | Golden examples, adversarial cases, no critical regression |
| Few-shot examples | Quality comparison and token/cost measurement |
| Model upgrade | Output contract, groundedness, refusals, latency, price, failure mode testing |
| Tool schema | Tool invocation behavior, authorization and rollback tests |
| Policy revision | Audit and compliance sign-off where required; immediate backend enforcement |
| Cache strategy | Hit/miss evidence, cost per accepted result, freshness checks |

Capture `bundle_version`, `bundle_digest`, `model_id`, `schema_version`, `policy_revision`, `test_dataset_revision`, and cache usage as separate observability fields. A cache hit tells you a prefix was reused; it does not certify the output against the new model or current policy.

When upgrading the model, run the **same representative suite on both versions**, including edge cases and negative cases. Promote only after agreed gates; canary release and rollback reduce blast radius. Do not infer that a prompt proven safe on one model remains safe on a new model.

## 11. Architecture tradeoffs and decision record

**Candidate A — Copy prompts into each team:** Fast launch, weak central control, high drift risk.  
**Candidate B — Shared registry without caching:** Strong reproducibility, simpler behavior, repeated long-prefix costs.  
**Candidate C — Shared registry + deliberate provider caching:** Reproducible releases and lower repeated-input costs, at the price of cache observability, prefix discipline, and freshness controls.

**Proposed ADR-025: Adopt versioned prompt bundles with explicit cached stable prefixes.**

- **Status:** Proposed; no organizational approval assumed.
- **Context:** Ten teams reuse common instructions but must maintain domain separation and timely policy changes.
- **Decision:** Pin immutable bundle manifests, place stable modules before variable context, use supported cache breakpoints on the static prefix, and enforce authorization/policy outside Claude.
- **Rejected alternatives:** Per-team copies; unversioned global prompt; caching all per-request data indiscriminately.
- **Consequences:** Better consistency and potential cost savings; additional registry, rollout, and instrumentation complexity.
- **Revisit if:** Hit rates are poor, prompts fall under minimum cache thresholds, freshness requirements tighten, or model/provider behavior changes.

## 12. CCAR-P scenario interpretation

**Scenario clue: Ten teams have incompatible extraction responses.** Fix packaging, schemas, ownership, and regression gates, not just prompt wording.

**Scenario clue: Cache hit rate collapses after adding timestamps to system instructions.** The volatile content has entered the cached prefix. Move it to the suffix and maintain exact stable block ordering.

**Scenario clue: A policy update is not reflected despite high cache hits.** This is a release/version selection and business-freshness problem, not proof of provider cache malfunction. Check active bundle revision and backend policy enforcement.

**Scenario clue: A new model is cheaper but outputs subtly different JSON.** Run contract and semantic regression tests, then compare accepted-output cost, not just token price.

**Scenario clue: A cache hit is claimed to authorize a payment.** Incorrect. Cache reuse never substitutes for current entitlement, workflow state, and approval verification.

### Five distinctions to remember

1. **Reuse is not caching:** The first is software modularity; the second is inference optimization.
2. **Exact prefix match is not semantic freshness:** Old content can still match itself.
3. **Read-token discount is not total savings:** Include writes, dynamic input, output, and misses.
4. **Prompt versions are not security controls:** The backend owns authorization and business actions.
5. **Model upgrade requires reevaluation:** A valid cache does not certify quality or safe behavior.

## 13. Final architecture principle

**Modularize → Pin versions → Assemble deterministically → Cache stable prefixes → Verify freshness → Evaluate changes → Monitor actual outcomes.**

For a professional architect, successful prompt infrastructure means that any output can be traced to its exact prompt bundle, model, source versions, tool permissions, and evaluation baseline — with independently enforced security and operational controls.

## 14. References and next roadmap boundary

**Primary curriculum basis:** Uploaded `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, Lesson 2.5.  
**Current technical sources (checked November 23, 2026):**

- Anthropic, [Prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching).
- Anthropic, [Claude pricing — Prompt caching](https://platform.claude.com/docs/en/about-claude/pricing).
- Anthropic, [Tool use with prompt caching](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-use-with-prompt-caching).
- Anthropic, [Cache diagnostics](https://platform.claude.com/docs/en/build-with-claude/cache-diagnostics).

The broader **Phase 2 Enterprise Prompt Service** and its three-template deployment are roadmap project requirements, not claims of completion here. The next roadmap lesson is **Lesson 3.1 — Enterprise Integration Architecture**, following any optional Phase 2 project work.
