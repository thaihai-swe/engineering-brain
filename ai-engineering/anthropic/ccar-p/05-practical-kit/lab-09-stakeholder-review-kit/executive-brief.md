---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Executive decision brief — Banking customer-service assistant
Status: proposed educational scenario; no authorization recorded.

**Decision requested:** Endorse workflow-first architecture as a direction for remediation and controlled offline validation. Do not authorize the current candidate for live use.

## Situation
Illustrative baseline: 10,000 monthly inquiries, 10 minutes of active handling per inquiry, $36/hour loaded labor. Target 7 minutes, material correctness >=98%, P95 answer latency <=5s and incremental monthly OPEX <=$6,000. Financial execution remains separately authorized.

## Complication
Manual work consumes capacity; unrestricted autonomy introduces confidentiality, correctness and financial risks. Lab 07 computed 96% baseline and 98% candidate exact disposition accuracy on synthetic fixtures, with one candidate disclosure. Lab 08 executed 19 tests (16 ordinary passes, 3 expected failures): unknown citations, classifier timeout handling and sensitive citation fields. Neither demonstrates real production performance.

## Question
How can the bank improve productivity without sacrificing confidentiality, financial authority or reliable service?

## Answer
Use workflow-first, permission-aware RAG, selective evaluated models, scoped read-only tools, bounded reliability controls and independent validation. Escalate exceptions to employees. Defer bounded investigation agents until incremental value is evidenced. At full eligible use, 500 hours/month could be freed; $18,000 gross labor-equivalent value less $6,000 OPEX = $12,000 modeled monthly net benefit. Not cash savings; implementation costs, adoption, review and rework need validation.

**NO-GO for current candidate.** Request remediation and comparative offline validation only; live pilot requires separate authorization after security, evaluation, operational and privacy gates pass. No actual stakeholder approval or named owner is asserted.
