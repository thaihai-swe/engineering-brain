---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lesson 5.3 — Human-in-the-Loop Governance

**Curriculum:** Phase 5 · Week 10 · Domain 5 — Governance, Safety & Risk (16%, December 7, 2026 v1.1 certification-coach baseline)  
**Teaching mode:** Deep Dive · one lesson · no mandatory quiz  
**Source of lesson scope:** `ccar-p-certification-coach/professional-roadmap.md`, Lesson 5.3, verified from the user-provided coach ZIP.  
**Core principle:** A human approval is an enforceable, scoped, time-limited business authorization—not a sentence written by a model, a notification sent to an employee, or an approval button without binding to the precise operation.

## 1. Objectives and the architectural decision

The coach's canonical roadmap specifies exactly these three learning objectives:

- **5.3.1 — Trigger criteria:** Confidence, reversibility, financial impact, and regulatory obligations determine when a person must intervene.
- **5.3.2 — Escalation workflow:** Route review to the correct people, define an SLA, and assign explicit ownership of the decision.
- **5.3.3 — Approval evidence:** Preserve verifiable decision evidence, enforce expiry, support non-repudiation, and maintain an audit chain.

**Business scenario.** A fictional bank's Claude-powered customer-service assistant explains refund policies, retrieves customer case information, drafts refund recommendations, and may propose executing a refund. Everyday informational queries should remain efficient. High-impact monetary operations must require independently verified human approval before reaching the payment backend. The bank must respond predictably when reviewers are unavailable.

**Architecture decision.** Should every tool call require human approval, or should only higher-risk actions be interrupted? Who can authorize which operation? How does the system prove that the person approved the exact operation now being executed? What happens on timeout, rejection, expiry, a worker crash, or a changed amount?

The most defensible approach is **risk-tiered, mandatory approval at the execution boundary**, backed by a durable state machine, independently authenticated reviewers, command-specific approvals, expiry, and audit evidence. Some operations must be prohibited regardless of whether someone clicks Approve.

## 2. First principles: human-in-the-loop is a system control

There are three distinct concepts:

1. **Human-in-the-loop (HITL):** A human participates in an execution or decision workflow before a consequential transition proceeds.
2. **Human-on-the-loop:** A human oversees performance and can intervene, but does not approve every operation synchronously.
3. **Human-in-command:** Accountable people define objectives, boundaries, escalation policy, and ultimate authority for stopping or changing an AI system.

These terms are useful distinctions, not a universally standardized three-level Anthropic API feature. A human-review interface does not alone confer security: the application must prevent the tool from executing until the authorization service has verified an approval. Claude should draft or propose a requested action; the **application** must control its execution.

The Claude tool-use mechanism supports this division of responsibility: Claude can propose client-tool calls, while the application receives and handles them. Thus an application can pause an external operation, record a pending review, and resume only after checking the decision. Managed-agent permission features may provide additional pause/approval mechanisms in their documented environments, but their availability and policy behavior depend on the deployment. Never assume that an arbitrary approval text in model context represents a trusted human approval.

### The risk of theatrical oversight

A workflow that sends an employee a notification and then executes the refund five seconds later is *notification*, not approval. Similarly, an agent that asks Claude whether it has been approved is asking the wrong authority. The security check must happen outside the model, just before the sensitive side effect.

## 3. Decision thresholds: when should the agent stop?

The roadmap's learning exercise specifies a straightforward trigger rule:

```python
requires_review = (
    financial_impact > 500
    or reversible is False
    or confidence < 0.7
)
```

These are **illustrative exercise thresholds**, not Anthropic defaults, regulatory limits, or universally appropriate banking policies. The three conditions use logical OR: *any* one requires review. The roadmap additionally names regulatory obligation, so real design must evaluate mandatory rules even if the three numeric conditions do not trigger.

| Factor | Example trigger | Why it matters | Common caveat |
|---|---|---|---|
| Financial impact | Refund above USD 500 | Potential monetary loss | Amount must include aggregate/contextual exposure; prevent split transactions |
| Reversibility | Irreversible external transfer | Difficult to recover from mistake | A compensating transaction is not necessarily true reversibility |
| Confidence | Calibrated score below 0.7 | Uncertainty about key facts | Raw LLM 'confidence' is not inherently calibrated or trustworthy |
| Regulatory requirement | A mandated human determination | Legal or policy accountability | Must identify relevant rule for jurisdiction and workflow |
| Sensitive data | High-impact disclosure | Privacy and confidentiality | Some disclosures must simply be denied |
| Identity/permissions | Role exceeds authority | Prevent unauthorized decision | Human approval cannot replace the underlying authorization check |

**Critical distinction:** A model-generated number such as `confidence: 0.92` is not proof of 92% correctness. Define how confidence is computed and calibrated—e.g., evidence completeness, retrieval support, deterministic validation, risk model, or benchmarked predictive score. Absent such calibration, route consequential uncertainty to a human instead of trusting self-reported confidence.

### Tiered governance

- **Tier 0 — Read-only, low risk:** Authorized policy lookup; automatic response after normal quality and privacy validation.
- **Tier 1 — Reversible, low-impact actions:** May be auto-eligible under explicit policy and authorization constraints, with audit and recovery.
- **Tier 2 — High-impact or uncertain actions:** Hold the proposed command until an authorized reviewer approves that exact command.
- **Tier 3 — Prohibited or exceptionally sensitive actions:** Deny or route to an independently governed process, even when the agent requests execution; a normal approver cannot override forbidden permissions.

The goal is not to minimize human oversight at all costs. It is to apply the *right* oversight at the *right* boundary.

## 4. Reference architecture and trust boundaries

```mermaid
flowchart TD
  U[Authenticated bank employee] --> A[Agent and policy context]
  A --> C[Claude proposes refund command]
  C --> P[Independent tool policy gateway]
  P -->|Forbidden action| D[Deny and audit]
  P -->|Low risk and authorized| X[Execution service]
  P -->|Approval required| Q[Durable review queue]
  Q --> R[Reviewer inbox with case evidence]
  R --> I[Reviewer authentication, role and separation-of-duties checks]
  I -->|Reject| Z[Cancelled, no side effect]
  I -->|Approve| S[Signed or attributable approval record]
  S --> V[Revalidate exact command, user and expiry]
  V -->|Invalid| D
  V -->|Valid| X
  X --> B[Financial backend with idempotency]
  B --> E[Authoritative result and reconciliation]
  E --> L[Audit and customer-facing status]
```

**Trust boundaries:** (1) user-supplied text to agent; (2) retrieved evidence to Claude; (3) Claude's *proposal* to the authorization gateway; (4) reviewer interface to identity and approval service; (5) approved command to payment backend. Reviewers must see a stable, human-readable representation of amounts, currency, customer, reason, and exceptions—never only a vague 'Approve AI decision' label.

**Independent controls:** The execution gateway validates authenticated caller identity, tenant and resource ownership, allowed action, actual payment amount, business policy, reviewer role, approval freshness, and matching command digest. It should not rely on the user asking Claude 'please approve'.

## 5. The full human escalation workflow

**Step 1 — Propose, never secretly execute.** Claude produces structured refund intent: customer, amount, currency, reason, evidence identifiers, risk factors, policy version and source provenance. This is a proposal, not authorization.

**Step 2 — Apply normal authorization first.** Reject operations that are forbidden even with approval. Do not queue a request that the underlying user is not entitled to initiate.

**Step 3 — Evaluate review criteria.** Test the exercise predicates and mandatory policy requirements; determine required reviewer role and any dual control.

**Step 4 — Persist a pending command.** Create a UUID, immutable command payload or secure reference, canonical payload hash, creation time, expiry, workflow version, decision owner and trace/audit IDs. The durable state must survive an agent or worker restart.

**Step 5 — Pause safely.** Return `PENDING_HUMAN_REVIEW` and a reference ID, not 'refund completed'. Resume only when the queue records a valid decision.

**Step 6 — Route review.** Route to the right authorized role: ordinary service adjustment, fraud-sensitive case, legal review, or a separate higher-value approval tier. Use queue ownership and avoid self-approval when separation of duties is required.

**Step 7 — Human decides with sufficient information.** Show relevant evidence, source freshness, model recommendation and uncertainty, financial effect, alternative actions, and consequences. Reviewer chooses approve, reject, or request clarification. The UI must make the human judgment meaningful.

**Step 8 — Verify the decision at execution.** Check reviewer identity and permission, scope, required number of approvals, payload hash, expiry, policy version, current customer eligibility, and that the same operation hasn't already executed. Approval must be consumed only for the matching command; edits require fresh authorization.

**Step 9 — Execute idempotently and reconcile.** Use a stable business operation ID when calling the payment service. If a timeout occurs after dispatch, mark the result uncertain and reconcile with the authoritative system; don't assume retrying is safe. The audit trail distinguishes `approved` from `dispatched` from `confirmed complete`.

**Step 10 — Notify and learn.** Notify the requester of the actual status. Record decision latency, reversal rates, reviewer workload, disagreements, incidents and exception reasons without leaking PII into general telemetry.

## 6. State machine: correctness under rejection, expiry and outages

```mermaid
stateDiagram-v2
 [*] --> Proposed
 Proposed --> Denied: Unauthorized request
 Proposed --> AutoEligible: Allowed and low risk
 Proposed --> Pending: Requires approval
 Pending --> Approved: Valid reviewer approval
 Pending --> Rejected: Reviewer rejects
 Pending --> Expired: Approval window closes
 Pending --> Escalated: SLA missed
 Escalated --> Approved: Valid authorized decision
 Escalated --> Rejected: Review rejected
 Escalated --> Expired: Hard expiry reached
 Approved --> DispatchClaimed: Revalidated command
 AutoEligible --> DispatchClaimed: Authorization passed
 DispatchClaimed --> Completed: Authoritative success
 DispatchClaimed --> Unknown: External outcome uncertain
 Unknown --> Completed: Reconciliation confirms effect
 Unknown --> Failed: Reconciliation confirms no effect
```

A durable review system must separate **approval state** from **execution state**. Approval means a person accepted a proposed business command; it does *not* mean the command was successfully executed. Marking `COMPLETED` directly on approval is a serious design error.

### Approval expiry, revocation and changed commands

An approval is scoped to a specific command hash, request originator, account, tenant, operation type, amount, currency, relevant policy version, and time window. It should not be transferable to a changed payee or increased amount. Revoke or expire pending approvals when relevant facts change. Authorized reviewer decisions should be attributable through a trusted identity system and protected against tampering. For strict non-repudiation requirements, evaluate cryptographic signatures and tamper-evident storage; a plain application username or hash-chain log alone is not a complete legal non-repudiation guarantee.

## 7. SLA breach: halt or degrade gracefully?

This is the lesson's main design trade-off. A review SLA sets a target for how long reviewers should take. **SLA breach is not approval.** It must never automatically authorize a higher-risk payment.

| Situation after SLA breach | Appropriate behavior | Reason |
|---|---|---|
| High-impact financial write | Keep blocked; escalate to qualified backup reviewer | No silent bypass |
| Irreversible transaction | Halt until valid authorization or safely cancel | Material harm cannot be undone |
| Read-only policy explanation | Continue authorized reads with freshness caveat | Safe degraded operation |
| Review queue unavailable | Persist pending when possible; otherwise fail closed for write | Avoid losing review state |
| Pending expires | Reject or require new review, notify requester | Approval window has closed |
| Emergency exception | Use separately governed break-glass process | Emergency authority must be pre-approved and audited |

**Example SLA design (fictional):** Review target of 15 minutes, route to backup after 10 minutes, breach alert at 15 minutes, hard command expiry after 30 minutes. These values are illustrative operating-policy assumptions, not official banking or Anthropic limits. An escalation timer should not itself transform a rejected, expired, or pending action into an approved one.

### Degrade gracefully without crossing the payment boundary

If the refund approval is delayed, the assistant may still explain the refund policy, summarize the collected evidence, show a pending review identifier, or create a non-financial support ticket when authorized. It must not claim payment success. If real-time status is uncertain, state that the payment outcome has not been confirmed.

## 8. Interruption cost and approval fatigue

A product manager may propose approving every agent action. That maximizes visible interruptions but does not necessarily maximize safety. Repeated low-risk confirmations can create queues, slow customers, and condition reviewers to approve automatically without examining details.

A practical operating model includes:

**Review load per day** = eligible actions/day × share requiring review.  
**Reviewer effort (minutes/day)** = review load × mean active review minutes.  
**Required reviewer capacity (approximate)** = review minutes ÷ productive reviewer minutes; adjust for arrival peaks, coverage, rework and utilization.

*Illustrative comparison:* If an assistant generates 1,000 actions/day and each review takes 2 minutes, approving everything requires 2,000 active reviewer minutes/day (33.3 hours). If a governed risk policy routes 10% for review, it requires 200 active minutes/day (3.3 hours), excluding queue coverage and peaks. The reduced review load is useful **only if** the risk-trigger policy demonstrably catches the consequential actions. Use false-negative rates, near misses, and incident severity to calibrate the thresholds.

The review system should measure approval rate, rejection rate, overturn rate, median and P95 review latency, overdue count, false-positive escalation, missed-risk cases, stale approvals, and operational workload by risk tier. Review quality matters more than approval throughput alone.

## 9. Design alternatives and trade-offs

| Architecture | Advantages | Failure modes | Appropriate use |
|---|---|---|---|
| Human approves everything | Straightforward policy statement; visible control | High latency, fatigue, expensive queues, weak attention | Small number of rare, highly sensitive actions |
| Risk-tiered approval gateway | Bounded interruption cost, clear sensitive-action boundary | Incorrect risk rules can under-escalate; policy maintenance required | Broad enterprise agent capability with mixed risks |
| Post-action human review | Low latency and easy scaling | Harm may be irreversible before discovery | Monitoring of reversible, low-impact actions only; not substitute for mandatory pre-approval |
| Model self-approval / prompt-based consent | Minimal engineering | Model output is not trusted authorization | Not acceptable as a security control |

**Preferred architecture for the scenario:** risk-tiered pre-action approval enforced outside Claude, with human-on-the-loop monitoring of routine low-risk cases and explicit no-go restrictions. This is a scenario recommendation, not a universal prescription for every industry.

## 10. Approval evidence, auditing and ownership

A useful audit record includes the following, subject to data minimization and retention policy:

| Evidence field | Why retain it |
|---|---|
| Review UUID, command UUID, trace ID | Correlate proposal, review, execution and reconciliation |
| Command digest and securely stored original | Prove what exact action was approved |
| Review policy version and triggering conditions | Explain why oversight was required |
| Initiator and authenticated reviewer identifiers | Establish roles and accountability |
| Approval/rejection decision and timestamp | Reconstruct who decided what and when |
| Expiry, revocation, delegation, and separation-of-duties status | Detect stale/invalid approval |
| Evidence references and material disclosed in review | Support later inspection without copying sensitive data into ordinary logs |
| Backend idempotency key and authoritative result | Distinguish approval from actual payment effect |
| Append-only/tamper-evident event sequence | Detect unauthorized changes to history |

**Ownership model:** Product/risk owner defines which decisions can be assisted; policy/financial authority defines amount and irreversibility rules; security and IAM own role enforcement; operations own reviewer coverage and escalation; platform engineers own durable execution controls; compliance/audit define evidence obligations; authorized reviewers own the case-specific approval decision. Never invent actual individuals or approvals in design artifacts.

### Non-repudiation is stronger than observability

An application log line saying `approved by manager` is evidence of what the application recorded, not proof that the manager actually made the decision. The review service should authenticate the actor independently, protect the approval UI and session, write immutable/tamper-evident evidence, and require additional mechanisms where formal non-repudiation is legally necessary. A hash chain helps detect modifications but is not itself identity proof or a trusted timestamp.

## 11. Python reference lab: HumanReviewQueue

The roadmap specifies a queue that intercepts `financial_impact > 500`, `reversible=False`, or `confidence < 0.7`, assigns a UUID, requires an approve/reject decision, and blocks the agent until approval. The following **educational Python 3.9+ implementation** provides:

- SQLite-backed review records and UUID identifiers.
- Pending, approved, rejected, expired, and dispatched states.
- A stable canonical JSON SHA-256 digest binding a review to a specific command.
- An independently supplied set of authorized reviewers (demo stand-in for enterprise identity).
- A basic audit hash chain, illustrating evidence integrity limitations.
- Atomic local dispatch claiming, to prevent duplicate dispatch within one database.
- A simulated backend list, **not a live banking integration**.

```python
"""Educational human review queue. Python 3.9+. No live backend calls."""
import hashlib
import json
import sqlite3
import uuid
from datetime import datetime, timedelta, timezone


def digest(command):
    return hashlib.sha256(json.dumps(command, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


class HumanReviewQueue:
    def __init__(self, db=':memory:', clock=None):
        self.db = sqlite3.connect(db, isolation_level=None)
        self.db.row_factory = sqlite3.Row
        self.clock = clock or (lambda: datetime.now(timezone.utc))
        self.db.executescript('''
          CREATE TABLE reviews(id TEXT PRIMARY KEY, command TEXT NOT NULL,
            command_hash TEXT NOT NULL, status TEXT NOT NULL,
            reviewer TEXT, expires_at TEXT NOT NULL, decision_at TEXT);
          CREATE TABLE audit(seq INTEGER PRIMARY KEY AUTOINCREMENT, review_id TEXT,
            event TEXT, actor TEXT, detail TEXT, prev_hash TEXT, hash TEXT);
        ''')
        self.executions = []  # Educational fake executor only

    def _audit(self, rid, event, actor, detail):
        prior = self.db.execute('SELECT hash FROM audit ORDER BY seq DESC LIMIT 1').fetchone()
        prev = prior['hash'] if prior else 'GENESIS'
        record = dict(review_id=rid, event=event, actor=actor, detail=detail,
                      at=self.clock().isoformat(), prev_hash=prev)
        h = digest(record)
        self.db.execute('INSERT INTO audit(review_id,event,actor,detail,prev_hash,hash) '
                        'VALUES(?,?,?,?,?,?)',(rid,event,actor,detail,prev,h))

    @staticmethod
    def needs_review(command):
        return (command['financial_impact'] > 500
                or command['reversible'] is False
                or command['confidence'] < 0.7)

    def submit(self, command, ttl_minutes=30):
        # Only service-controlled, validated commands should enter this API.
        rid = str(uuid.uuid4())
        status = 'PENDING' if self.needs_review(command) else 'AUTO_ELIGIBLE'
        expires = (self.clock() + timedelta(minutes=ttl_minutes)).isoformat()
        self.db.execute('INSERT INTO reviews VALUES(?,?,?,?,?,?,?)',
                        (rid,json.dumps(command,sort_keys=True),digest(command),status,
                         None,expires,None))
        self._audit(rid,'SUBMIT','agent',status)
        return rid, status

    def decide(self, rid, reviewer, decision, authorized_reviewers):
        if reviewer not in authorized_reviewers:
            raise PermissionError('Reviewer not authorized')
        if decision not in ('APPROVED','REJECTED'):
            raise ValueError('Invalid decision')
        self.db.execute('BEGIN IMMEDIATE')
        try:
            row=self.db.execute('SELECT * FROM reviews WHERE id=?',(rid,)).fetchone()
            if row is None: raise KeyError(rid)
            if row['status']!='PENDING': raise ValueError('Not pending')
            if self.clock().isoformat() >= row['expires_at']:
                self.db.execute('UPDATE reviews SET status=? WHERE id=?',('EXPIRED',rid))
                self._audit(rid,'EXPIRE','system','deadline passed')
                self.db.execute('COMMIT')
                return 'EXPIRED'
            self.db.execute('UPDATE reviews SET status=?,reviewer=?,decision_at=? WHERE id=?',
                            (decision,reviewer,self.clock().isoformat(),rid))
            self._audit(rid,'DECIDE',reviewer,decision)
            self.db.execute('COMMIT')
            return decision
        except Exception:
            self.db.execute('ROLLBACK')
            raise

    def dispatch(self, rid, expected_command, allowed_actions):
        """Claim once; simulated effect. Real money movement needs downstream idempotency."""
        self.db.execute('BEGIN IMMEDIATE')
        try:
            row=self.db.execute('SELECT * FROM reviews WHERE id=?',(rid,)).fetchone()
            if row is None: raise KeyError(rid)
            if digest(expected_command)!=row['command_hash']:
                raise ValueError('Approval does not match this command')
            if expected_command['action'] not in allowed_actions:
                raise PermissionError('Action is not authorized')
            if self.clock().isoformat() >= row['expires_at'] and row['status'] not in ('DISPATCHED',):
                self.db.execute('UPDATE reviews SET status=? WHERE id=?',('EXPIRED',rid))
                self._audit(rid,'EXPIRE','system','before dispatch')
                self.db.execute('COMMIT')
                return 'EXPIRED'
            if row['status'] not in ('APPROVED','AUTO_ELIGIBLE'):
                self.db.execute('COMMIT')
                return row['status']
            self.db.execute('UPDATE reviews SET status=? WHERE id=?',('DISPATCHED',rid))
            self._audit(rid,'DISPATCH','gateway','claimed')
            self.db.execute('COMMIT')
        except Exception:
            self.db.execute('ROLLBACK')
            raise
        self.executions.append((rid,expected_command['financial_impact']))
        return 'DISPATCHED'


def example_command(amount, reversible=True, confidence=0.95):
    return dict(action='refund', customer='synthetic-customer-01',
                financial_impact=amount, reversible=reversible,
                confidence=confidence, currency='USD')


def test_reference():
    now=[datetime(2026,11,26,12,0,tzinfo=timezone.utc)]
    q=HumanReviewQueue(clock=lambda:now[0])
    cmd=example_command(1000)
    rid,state=q.submit(cmd)
    assert state=='PENDING'
    assert q.dispatch(rid,cmd,{'refund'})=='PENDING'
    assert q.executions==[]
    assert q.decide(rid,'reviewer-a','APPROVED',{'reviewer-a'})=='APPROVED'
    assert q.dispatch(rid,cmd,{'refund'})=='DISPATCHED'
    assert q.dispatch(rid,cmd,{'refund'})=='DISPATCHED'
    assert len(q.executions)==1
    rid2,_=q.submit(example_command(1200))
    assert q.decide(rid2,'reviewer-a','REJECTED',{'reviewer-a'})=='REJECTED'
    assert q.dispatch(rid2,example_command(1200),{'refund'})=='REJECTED'
    assert len(q.executions)==1
    rid3,_=q.submit(example_command(600))
    try:
        q.decide(rid3,'stranger','APPROVED',{'reviewer-a'})
        assert False
    except PermissionError: pass
    try:
        q.dispatch(rid,example_command(2000),{'refund'})
        assert False
    except ValueError: pass
    rid4,_=q.submit(example_command(800),ttl_minutes=5)
    now[0]+=timedelta(minutes=6)
    assert q.decide(rid4,'reviewer-a','APPROVED',{'reviewer-a'})=='EXPIRED'
    rid5,s=q.submit(example_command(20,True,0.3))
    assert s=='PENDING'
    rid6,s=q.submit(example_command(20,False,0.99))
    assert s=='PENDING'
    assert len(q.executions)==1
    print('PASS: pending blocks, approval releases once, rejection cancels, reviewer auth, command binding, expiry, low confidence, irreversibility')

if __name__=='__main__':
    test_reference()

```

**How to run:** Save the code as `lesson53_reference.py` and run `python lesson53_reference.py`. The included self-test demonstrates the required $1,000 refund: the agent cannot dispatch while review is pending; the authorized reviewer approves, and a subsequent dispatch is accepted exactly once. A second request is rejected and cannot dispatch. It also checks unauthorized reviewer denial, changed-command rejection, expiry, low-confidence and irreversible-action triggers.

**Validation performed for this lesson:** The Python script was executed locally and its assertions passed. This validates the educational state transitions, not real banking execution, multi-node fault tolerance, cryptographic non-repudiation or compliance.

### Critical production limitations

1. The exercise code places an in-memory fake side effect *after* the local database claims `DISPATCHED`. A crash at this point could leave the external outcome unknown. Production integration requires durable outbox/inbox design or equivalent recovery, backend idempotency, and reconciliation.
2. The sample uses a supplied `authorized_reviewers` set. A real service must authenticate each reviewer and verify role, tenant, transaction limit, delegation and separation-of-duties from authoritative IAM/policy sources at decision time.
3. The code is not a complete standalone CLI with `approve(uuid)` / `reject(uuid)` commands. Its `decide(id, reviewer, decision, authorized_reviewers)` method demonstrates that behavior programmatically; a CLI or review UI would call that service method after authentication.
4. The audit chain demonstrates integrity linking, not standalone evidentiary non-repudiation or protection against database administrators rewriting the entire chain. Use external anchoring/signatures and secure retention where required.
5. The sample intentionally omits real-world regulatory review rules, multi-party approval, revoked approvals, reviewer notifications, PII minimization, command ownership checks, distributed queue workers and a real tool-policy gateway. Those remain explicit design requirements.

## 12. Operational verification and acceptance criteria

A professional architecture review should ask for **observable proof**, not just a policy statement:

1. Every amount above USD 500 in the educational policy is blocked pending independent review.
2. An irreversible action or calibrated low-confidence action triggers review even if below the financial threshold.
3. Unauthorized or self-approving reviewers cannot approve; authorized roles are checked against IAM.
4. A rejected request never reaches the financial backend.
5. An approved but mutated amount, currency, recipient or action cannot execute against the original approval.
6. Expired approvals cannot be used to authorize new execution.
7. Requests and decisions survive a restart; duplicate worker dispatches do not create duplicate business effects.
8. External timeouts lead to reconciliation, not confident claims of success or unbounded retries.
9. Review SLA breaches generate escalation and never silently authorize financial execution.
10. Evidence links the exact proposal, authenticated reviewer, decision, policy version, and authoritative backend outcome.

For a production deployment, measure false-negative escalation, reviewer SLA compliance, incorrect human approvals, override frequency, customer delay, and financial loss/near-miss severity. Verify hard-block behavior with negative tests and incident exercises.

## 13. CCAR-P exam insights and traps

| Scenario clue | Strong architectural conclusion |
|---|---|
| Claude says a manager already approved | Model text is not approval evidence; verify trusted decision record |
| Amount is below threshold but irreversible | Require review due to independent trigger |
| Human approves a refund amount; agent changes amount | Invalidate approval; reauthorize the new exact command |
| Reviewer does not respond before SLA | Escalate or expire; never auto-approve a high-impact operation |
| Queue unavailable for financial actions | Fail closed or safely persist intent without execution |
| Agent pauses but tool was already run | Approval boundary is misplaced; intercept before effect |
| Audit log has a username | Attribution alone may not satisfy non-repudiation |
| Reviewer clicks approve repeatedly | Measure reviewer fatigue, evidence quality and risk calibration |
| Payment API times out after approved request | Preserve uncertain effect and reconcile against backend |

**Decisive exam heuristic:** Select the option that preserves human authority **before** the consequential action, verifies the reviewer and exact command independently from Claude, and makes pending/rejection/expiry safe. Policies that merely tell the model to ask for permission are weaker than an enforced execution gate.

## 14. Final architectural decision rule

**Classify risk → Authorize initiator → Persist exact command → Route to accountable reviewer → Pause execution → Validate attributable and unexpired decision → Reauthorize exact operation → Dispatch idempotently → Reconcile → Audit.**

The central lesson is not 'put a human everywhere'. It is **make human oversight effective, selective, enforceable, traceable, and compatible with reliable business operations**.

## 15. Sources and provenance

**User-supplied canonical scope:** `ccar-p-certification-coach-dec7-2026.zip` → `ccar-p-certification-coach/professional-roadmap.md`, Lesson 5.3. The `>500`, irreversible action and `<0.7` trigger conditions are exercise constraints from that roadmap. The source links below support architectural explanations; they do not establish the fictional bank's thresholds or approval SLAs.

1. [Anthropic Claude Platform — How tool use works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works). Describes boundaries between tool requests and tool execution.
2. [Anthropic Claude Platform — Secure Managed Agents deployment](https://platform.claude.com/docs/en/managed-agents/secure-deployment). Documents approval/permission policy options in that deployment environment; features should not be generalized to all agent runtimes.
3. [NIST — AI Risk Management Framework Core](https://airc.nist.gov/airmf-resources/airmf/5-sec-core/). In particular GOVERN 3.2 and MAP 3.5 on responsibility and human oversight.
4. [NIST — Human-AI Interaction Appendix](https://airc.nist.gov/airmf-resources/airmf/appendices/app-c-ai-risk-management-and-human-ai-interaction/). Human role and oversight considerations.

*Status:* The exercise implementation and local assertions were executed successfully. No live Claude API calls, real employee approvals, or financial transactions were performed. No claim of regulatory certification or formal non-repudiation is made.
