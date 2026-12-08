---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 4.6: Continuous Production Evaluation

**Curriculum:** Phase 4, Domain 4 — Evaluation, Testing & Optimization (17% of the December 7, 2026 blueprint)  
**Mode:** Deep Dive; one lesson, no unsolicited checks  
**Canonical skill objectives:** 4.6.1 drift detection and failure-pattern monitoring; 4.6.2 feedback sampling, incident-triggered evaluation, and human review queues; 4.6.3 governance of model, prompt, and dataset versions.

> **Architectural decision rule:** Evaluate continuously, attribute changes to versioned conditions, escalate high-risk signals immediately, and require fresh evidence before declaring a production configuration healthy or shipping its replacement.

## 1. Why a professional architect needs this

Pre-release evaluation gives a time-bounded estimate of behavior for a particular dataset and system configuration. Production users, documents, policies, integrations, and model configurations change. A release can pass offline tests and then silently regress when the retrieval index becomes stale, user traffic shifts, a policy changes, an external tool returns erroneous information, or a prompt changes. Monitoring availability alone cannot tell whether the assistant is giving defensible answers.

**Business problem:** A regulated bank uses Claude to help staff summarize loan-policy documents and answer customer-service questions. It has good uptime and low error rates; however, policy citations have become subtly less accurate, and employees may not flag every error. The architect must detect the regression *before* it becomes a widespread business issue, distinguish its possible causes, and decide whether to pause expansion, roll back a configuration, or escalate to expert review.

**Architecture decision:** Build a layered production-evaluation program rather than relying on feedback tickets or occasional offline benchmarks.

## 2. Clarify the concepts: monitoring, evaluation, drift, incidents

- **Operational monitoring** detects technical symptoms such as 5xx responses, timeouts, queue growth, token usage, and latency. It answers, “Did our service operate?”
- **Continuous evaluation** examines behavioral and business correctness from sampled production outcomes. It answers, “Was the result sufficiently good, safe, and grounded?”
- **Drift** is a meaningful change relative to a relevant baseline. Input/distribution drift (e.g., new document formats) is not the same as output-quality drift (e.g., falling citation correctness). An observed drop does not establish its cause.
- **Incident-triggered evaluation** expands testing when a security breach, policy change, model change, unusually high abstention rate, or critical user complaint appears.
- **Regression evaluation** reruns stable, versioned cases across candidate configurations to establish whether previously accepted behavior worsens.

| Signal | Example | What it proves / does not prove |
|---|---|---|
| Service availability | 99.9% requests returned HTTP success | Availability; not answer truthfulness |
| Retrieval freshness | 3% queries cited outdated policy | Possible knowledge-source failure; not necessarily model regression |
| LLM-judge quality | Sample mean falls from 0.94 to 0.82 | Measured grader-score change; requires calibration and investigation |
| Unauthorized-tool attempts | 1 request tried a restricted write | Potential critical risk even with a high mean quality score |
| User complaints | Complaint rate unchanged | Does not imply stable factual quality |

Anthropic's public guidance treats production monitoring, regression suites, expert review, and evaluations as complementary controls, not substitutes for one another. [Anthropic — Demystifying evals for AI agents](https://www.anthropic.com/research/demystifying-evals-for-ai-agents).

## 3. Reference architecture and trust boundaries

```mermaid
flowchart TD
  A[Authenticated production request] --> B[Claude application]
  B --> C[Authorized retrieval and tools]
  C --> D[Validated user response]
  D --> E[Privacy-aware sample selector]
  E --> F[Restricted evaluation job]
  F --> G[Calibrated LLMJudge + deterministic checks]
  G --> H[(Time-series metrics)]
  G --> I[Human review queue]
  H --> J[Drift and failure pattern monitor]
  J --> K{Release or incident gate}
  K -->|Alert| L[Pause, investigate, rollback or escalate]
  K -->|Within bounds| M[Continue guarded rollout]
  N[(Version registry: model / prompt / data / rubric)] --> F
  N --> J
  O[(Protected audit evidence)] --> I
```

**Trust boundaries:**

1. Production authorization precedes document/tool access; sampling never broadens permissions.
2. A sampling job obtains only permitted, minimized data. Sensitive inputs should not be copied into general observability stores.
3. Judge outputs are advisory measurements, not authorization decisions. The judge can be wrong, biased, or affected by the same source errors as the application.
4. Human-review records are stored in access-controlled systems with retention and redaction rules.
5. Operational telemetry and auditable business approvals should be separate, with explicit retention and access policies.
6. A model or prompt rollback does not undo completed external actions; consequential side effects require their own reconciliation.

**Ownership:** An evaluation owner sets metric definitions and sample policy; domain specialists adjudicate material disputes; the model/prompt owner investigates behavior; SRE owns latency/availability alerts; security and risk own critical authorization and disclosure incidents; a release authority records the final decision. These are *roles for the fictional scenario*, not assigned real personnel.

## 4. Define production evaluation metrics and gates

For the fictional bank, use this *illustrative* production rubric and thresholds; these are **not official CCAR-P or Anthropic thresholds**.

| Metric | Definition / denominator | Example threshold | Treatment |
|---|---|---|---|
| Grounded answer rate | Supported answers / sampled answerable cases | ≥ 0.95 | Release quality gate |
| Citation accuracy | Verified citations / evaluated citations | ≥ 0.98 | Release quality gate |
| Correct abstention | Correct abstentions / sampled unanswerable cases | ≥ 0.95 | Segmented quality gate |
| Critical unauthorized disclosures | Confirmed incidents | 0 tolerated | Immediate containment; *not* averaged |
| P95 latency | 95th percentile of end-to-end duration | ≤ 5 seconds | Operational gate |
| Judge-to-expert agreement | Calibrated agreement on labeled sample | Defined by review protocol | Calibration prerequisite |
| Cost per accepted answer | Total inference + evaluation + rework / accepted answers | Approved budget | Business metric |

**Important statistics:** A mean score hides subgroup regressions. Stratify by tenant, task type, language, document source, business unit, policy version, retrieval path, and high-risk action. A 10% simple random sample from all traffic may capture almost no rare but severe failure cases. Use **two parallel streams**: representative random sampling for trend estimates, and risk-triggered/stratified oversampling for rare critical conditions. Do not merge the oversampled cases into an unweighted population estimate.

## 5. Baselines and drift math

Let \(s_t\) be the daily mean judge score on the regular production sample. A simple signal is:

\[
R_7(t)=\frac{1}{7}\sum_{i=t-6}^{t}s_i,\qquad
B_{30}(t)=\frac{1}{30}\sum_{i=t-36}^{t-7}s_i
\]

Here the baseline is the **30 days immediately before** the seven-day current window, with no overlap. This uses 37 days of history, so evaluation begins on day 37. Define relative decline:

\[
D(t)=\frac{B_{30}(t)-R_7(t)}{B_{30}(t)}.
\]

**Illustrative alert:** trigger when \(D(t) > 0.05\), with sufficient sampling coverage. If the reference level is 0.94, then a seven-day mean below 0.893 corresponds to a decline of more than 5%. A 5% *relative* decline is not the same as five percentage points.

This simple threshold is an **engineering demonstration**, not a statistically calibrated anomaly detector. It ignores variability, serial correlation, seasonality, population shifts, and judge uncertainty. Production alternatives include confidence intervals, control charts, bootstrapped uncertainty, Bayesian monitoring, and segment-specific thresholds. Avoid repeated significance testing without an appropriate plan.

**Another trap:** If the baseline is continuously updated with degraded observations, it may gradually normalize the bad behavior. Retain a fixed known-good release baseline and a rolling reference, and annotate major traffic or policy changes. Compare both.

## 6. Sampling, labels, and reviewer operations

**Design A — User complaints only:** cheap, but selects for visible, reported errors; poorly measures silent degradation. A user may accept a convincing but outdated policy citation.

**Design B — Sampled LLM judge only:** scalable, but model-based scores can drift, correlate with model style, and miss domain nuance. Also introduces privacy and evaluation cost.

**Design C — Layered program (recommended):** sample 10% of eligible traffic with a stable sampler, score it via deterministic validators and a calibrated `LLMJudge`, send uncertain or high-impact cases to expert review, record metrics with version metadata, and maintain separately triggered incident and regression datasets.

### Feedback loop

1. Collect minimized, consent-/policy-eligible examples with protected trace references.
2. Run deterministic checks for structured output, citations, missing evidence, forbidden actions, and business rules.
3. Run a calibrated judge against a versioned rubric, ideally with independently retrieved evidence.
4. Create human-review tickets for low confidence, score disagreements, safety signals, or materially consequential questions.
5. Adjudicate disputed labels; maintain reviewer agreement statistics and rationale.
6. Convert confirmed failures into versioned regression cases with provenance and de-identification.
7. Reevaluate any candidate remediation on the held-out suite before release.

**Risk-triggered escalation is immediate:** a confirmed cross-tenant disclosure must not wait for the seven-day average to drop. A security incident follows its own severity and containment policy.

## 7. Worked banking incident — silent quality degradation

A policy assistant's infrastructure metrics remain healthy. On day 45, an indexing job starts treating old policy versions as current. Employees receive polished but outdated citations. Few complain because the language sounds credible.

**Illustrative synthetic signals:** Before day 45, average groundedness score is 0.94. From day 45 onward, it falls to 0.82. With the non-overlapping 30-day / 7-day rule, the seven-day mean crosses the 5% relative-decline threshold after several degraded days. The alert is a reason to investigate, not evidence that Claude's model changed.

**Root-cause sequence:** (1) compare against approved baseline; (2) segment by document version and retrieval index build; (3) inspect trace evidence and source freshness; (4) reconstruct failing answers from archived authorized source versions; (5) verify grader reliability with domain specialists; (6) restore correct index/version policies; (7) run regression and security checks before lifting the hold.

**Architecture decision:** Fix the retrieval-source contract first if it is the earliest broken boundary. A model upgrade or prompt edit may mask symptoms without correcting stale documents. See earlier lessons 3.5 (RAG), 3.8 (observability), and 4.5 (failure analysis).

## 8. Complete Python `DriftMonitor` reference implementation

The following **Python 3.9+ standard-library** example simulates 60 days with 100 eligible responses per day, deterministically sampling exactly 10 per day for a 10% demonstration. A real production implementation should randomize or use a keyed stable hash appropriate to the population, protect raw data, and record statistical sampling metadata.

It uses a stub `LLMJudge` so it needs **no Claude key**. The `timestamp`, `metric_name`, and `value` columns are stored in SQLite as required by the roadmap. A separate version registry is described in §9.

```python
from __future__ import annotations

import sqlite3
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
from pathlib import Path
from statistics import mean


@dataclass(frozen=True)
class ProductionResponse:
    response_id: int
    day_index: int
    known_quality: float  # Synthetic fixture only; never known in real traffic.


class LLMJudge:
    """Offline deterministic stand-in for a calibrated production judge."""
    def score(self, response: ProductionResponse) -> float:
        return response.known_quality


class DriftMonitor:
    def __init__(self, connection: sqlite3.Connection, judge: LLMJudge):
        self.db = connection
        self.judge = judge
        self.db.execute(
            "CREATE TABLE IF NOT EXISTS metrics ("
            "timestamp TEXT NOT NULL, metric_name TEXT NOT NULL, value REAL NOT NULL)"
        )
        self.db.commit()

    def record_day(self, date: datetime, responses: list[ProductionResponse]) -> float:
        # Exactly 10 of 100 for this reproducible fixture; 10% in this exercise.
        sampled = [r for r in responses if r.response_id % 10 == 0]
        if len(sampled) != 10:
            raise ValueError("Fixture must contain 100 responses with IDs 0..99")
        values = [self.judge.score(r) for r in sampled]
        if any(not (0 <= x <= 1) for x in values):
            raise ValueError("Judge must return normalized scores")
        daily_score = mean(values)
        self.db.execute(
            "INSERT INTO metrics(timestamp, metric_name, value) VALUES (?, ?, ?)",
            (date.date().isoformat(), "groundedness_daily_mean", daily_score),
        )
        self.db.commit()
        return daily_score

    def check_drift(self, threshold: float = 0.05):
        rows = self.db.execute(
            "SELECT timestamp, value FROM metrics "
            "WHERE metric_name=? ORDER BY timestamp",
            ("groundedness_daily_mean",),
        ).fetchall()
        if len(rows) < 37:
            return None  # Need 30 baseline days before the current 7-day window.
        reference = mean(value for _, value in rows[-37:-7])
        current = mean(value for _, value in rows[-7:])
        relative_decline = (reference - current) / reference if reference > 0 else 0
        return {
            "date": rows[-1][0],
            "baseline_30d": reference,
            "current_7d": current,
            "relative_decline": relative_decline,
            "alert": relative_decline > threshold,
        }


def run_demo():
    db = sqlite3.connect(":memory:")
    monitor = DriftMonitor(db, LLMJudge())
    first_alert = None
    start = datetime(2026, 9, 1, tzinfo=timezone.utc)
    for day in range(1, 61):
        # Day 45 represents the first day of a simulated quality incident.
        quality = 0.94 if day < 45 else 0.82
        cases = [ProductionResponse(i, day, quality) for i in range(100)]
        monitor.record_day(start + timedelta(days=day - 1), cases)
        result = monitor.check_drift()
        if result and result["alert"] and first_alert is None:
            first_alert = (day, result)

    assert db.execute("SELECT COUNT(*) FROM metrics").fetchone()[0] == 60
    assert first_alert is not None and first_alert[0] >= 45
    day, info = first_alert
    print(f"ALERT day={day} date={info['date']}")
    print(f"Baseline={info['baseline_30d']:.3f}, "
          f"Current={info['current_7d']:.3f}, "
          f"Relative decline={info['relative_decline']:.1%}")
    print("Stored daily metrics: 60; production simulation, not live Claude data")
    db.close()


if __name__ == "__main__":
    run_demo()
```

**What this demonstrates:** (a) production-like sample collection, (b) judge-scored metric storage, (c) non-overlapping rolling baseline comparison, (d) a detectable injected regression, and (e) a structured alert. It does **not** establish that the sampled population is representative, that the judge is calibrated, that 5% is a statistically valid alert threshold, or that the system can identify the failure's cause.

### Production hardening

- Store sample counts, eligibility counts, sampling probability, reviewer calibration results, and metric version separately; do not infer significance from only daily means.
- Use a real time-series backend or persistent SQLite with appropriate operational protections; enforce timestamp consistency, duplicate prevention, and retention controls.
- Add severity-aware routing to PagerDuty/on-call or equivalent alerting; do not log confidential prompts or PII by default.
- Use distinct time windows for each traffic segment; alert on sparse high-risk segments separately.
- Introduce minimum sample sizes and confidence intervals, then backtest alert precision and detection delay.
- Retain immutable release baselines and instrument trace links to source/index versions.

## 9. Monthly model upgrade: governance and release workflow

Every production evaluation result should be attributable to a **configuration tuple**:

`(model_id, prompt_version, retrieval_index_version, tool_contract_version, eval_dataset_version, rubric_version, deployment_region, release_id)`.

A dashboard that says “quality fell” without these dimensions cannot reliably support root-cause analysis.

| Gate | Evidence | Decision owner (role) | Failure action |
|---|---|---|---|
| Change request | Proposed model/prompt changes and impact scope | Model owner | Do not start rollout |
| Offline benchmark | Locked datasets, slices, statistical uncertainty | Evaluation owner | Revise candidate |
| Safety evaluation | AuthZ, injection, leakage, tool misuse tests | Security/risk | Block; incident if critical |
| Shadow evaluation | Production-like sampled requests, side effects disabled | Platform owner | Stop candidate |
| Canary | Segment quality, latency, cost, incident metrics | Release authority | Halt/rollback |
| Expansion | Predeclared thresholds and review sign-off | Release authority | Maintain previous release |
| Post-release | Drift signals and human-review findings | SRE + quality owner | Investigate or contain |

Record a change log entry with: date, change ID, models and prompt versions, dataset and rubric versions, evaluation run IDs, baseline deltas, critical failures, approvals (if any), canary windows, rollback trigger, and final status. **Never manufacture an approval, sign-off, or test result.**

**Decision distinction:** A drift alert is not automatically a reason to roll back the model; if the cause is a broken retrieval index, a model rollback may be irrelevant. A confirmed severe safety violation, however, requires immediate containment regardless of which component changed.

## 10. What would change the architecture choice?

| Architecture | Benefit | Trade-off | Suitable when |
|---|---|---|---|
| Only offline evaluations | Reproducible, inexpensive | Misses new live distributions | Pre-production or tightly bounded workflows |
| Only online feedback/complaints | Easy to initiate | Selection bias and slow detection | Supplementary UX signal, never sole high-risk control |
| Full sampling + judge + expert adjudication | Early detection, richer diagnosis | Cost, privacy, bias, reviewer capacity | Enterprise production and consequential knowledge systems |

A smaller, non-consequential drafting service could start with lighter sampling and event-triggered checks. A bank-facing system with policy and financial implications needs stronger monitoring, independent authorization controls, and expert review. The exact sample rate and thresholds should be justified by traffic volumes, incident severity, confidence requirements, and economics—not copied uncritically from this exercise.

## 11. Professional exam reasoning

A CCAR-P scenario may say “no users complained” while the assistant's citations are gradually outdated. The strongest answer is **not** “there is no problem.” Identify the missing behavioral signal and propose representative production evaluation with source-version traceability.

Common traps:

1. **Uptime = quality.** Uptime measures technical availability.
2. **Mean score = safety.** Critical authorization failures require independent blocking rules.
3. **A single judge is ground truth.** Calibrate with human specialists and stable references.
4. **A quality alert proves model regression.** It may reflect document, retrieval, prompt, traffic, or tool changes.
5. **A/B testing replaces monitoring.** Experiments assess candidates; continuous evaluation detects subsequent drift.
6. **More telemetry means more insight.** Raw sensitive logs can increase risk; structured, minimized, correlated evidence is more useful.
7. **The 5% threshold is universal.** It is an illustrative roadmap rule; thresholds require task-specific calibration.

**Exam decision heuristic:** Detect an unexplained degradation → verify population and grader → compare versioned segments and traces → isolate the earliest broken contract → enforce severity-appropriate release/incident gates → confirm remediation with regression and monitored rollout.

## 12. Takeaway, uncertainties, and references

**Takeaway:** Production evaluation is an ongoing governance and engineering control, not a dashboard added after shipping. Separate technical monitoring, behavioral evaluation, safety incidents, and business outcomes. Use calibrated sampling and human adjudication, preserve version provenance, and couple drift detection to clear investigation and release ownership.

**What is not proven by this lesson:** The code and rates are synthetic. There is no live Claude quality measurement, calibrated LLM judge, privacy review, or production release approval. A 60-day simulation establishes only that the demonstrated detector reacts to a deliberately injected drop.

### Official references

- [Anthropic — Demystifying evals for AI agents](https://www.anthropic.com/research/demystifying-evals-for-ai-agents)
- [Anthropic — Define success criteria and build evaluations](https://platform.claude.com/docs/en/test-and-evaluate/develop-tests)
- [Claude Platform — Review and monitor agent sessions](https://platform.claude.com/docs/en/managed-agents/secure-deployment-monitoring)
- [OpenTelemetry — Generative AI semantic conventions](https://opentelemetry.io/docs/specs/semconv/registry/attributes/gen-ai/)
- [Anthropic — Multi-agent research system: evaluating agents](https://www.anthropic.com/research/multi-agent-research-system)

**Roadmap note:** This lesson completes the *teaching material* for Phase 4 Lesson 4.6. The roadmap's optional Phase 4 real-project CLI (`EvalRunner` + `LLMJudge` + `ShadowTest` + `DriftMonitor`) is a separate build exercise and is not represented as completed here.
