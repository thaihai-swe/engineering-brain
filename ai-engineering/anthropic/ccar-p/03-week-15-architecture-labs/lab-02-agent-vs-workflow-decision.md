---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lab 02 — Agent vs Workflow Decision

Phase 8 · Week 15 · Integrated architecture labs

## 1. Scope and objectives
The canonical professional-roadmap.md specifies alternatives analysis and architecture justification, with a depth extension implementing both alternatives and measuring latency. This worked example continues the fictional banking case from Lab 01. The implementation is a mock orchestration experiment, not a live Claude evaluation. The hybrid is a proposed architecture, not benchmarked.

## 2. First principles
A workflow follows application-controlled paths. An agent uses model-directed decisions about next actions and tools. Both may use LLMs, retrieval, branching, and validation. Neither label determines security: an independently enforced gateway is required for sensitive access. Start with the simplest effective approach, adding autonomy only where the evidence demonstrates value. Anthropic discusses this distinction in Building effective agents (https://www.anthropic.com/engineering/building-effective-agents).

## 3. Business discovery
The bank receives 10,000 monthly inquiries. Lab 01 proposes reducing active handling time from ten to seven minutes, maintaining 98% audited material correctness, P95 answer latency at most five seconds, and incremental OPEX at most $6,000 monthly. No autonomous financial execution is allowed. These are fictional targets, not approved commitments. Routine requests have known information requirements; complex cases may require follow-up investigation. A human handles ambiguous eligibility and consequential actions. The model cannot authorize its own access or approve refunds.

## 4. Alternatives
| Dimension | Predefined workflow | Bounded agent | Hybrid |
|---|---|---|---|
| Control | Code selects next step | Model selects next step | Code routes, model investigates exceptions |
| Predictability | Higher for defined tasks | Variable trajectories | Predictable routine path |
| Flexibility | Limited to implemented paths | Greater potential for adaptive exploration | Selective flexibility |
| Latency | Known dependencies, parallelism possible | Variable planning rounds | Depends on routing accuracy |
| Cost | More predictable | Variable calls and growing context | Additional router and agent costs |
| Verification | Branch and contract tests | Trajectory, budget, tool and outcome tests | Both plus routing tests |
| Operations | Simpler | More complex | Moderate to high |

A workflow can use a classifier followed by retrieval, parallel account lookup, synthesis and validation. An agent may discover tools progressively, inspect results, and choose what to investigate next. It must have a bounded tool set, maximum calls, deadlines, spending limits and explicit stopping criteria. A hybrid uses a predefined routine path and invokes a bounded investigation only when evidence is incomplete and risk policy allows. The risk router cannot grant privileges.

## 5. Reference architecture
```mermaid
flowchart TD
  U[Authenticated employee] --> G[Identity and policy gate]
  G --> R[Task and risk routing]
  R -->|Routine| W[Predefined retrieval workflow]
  R -->|Complex and permitted| A[Bounded investigation agent]
  W --> T[Read-only scoped tool gateway]
  A --> T
  T --> E[Authorized evidence]
  E --> V[Evidence validation]
  V -->|Supported| O[Staff recommendation]
  V -->|Uncertain| H[Human review]
  H --> F[Separate authorized financial workflow]
```
The gateway derives identity from trusted context and checks each resource and action. It denies write operations regardless of model output. Retrieval filters and pre-egress controls apply to every path. Tool outputs are data, not authority. Timeouts yield uncertainty and safe fallback; the system must not report completion without authoritative confirmation. Logs contain minimized trace metadata, not raw sensitive payloads.

## 6. Controlled experiment
The supplied Python program implements a fixed three-read workflow and a deterministic mock planner that selects two reads for routine cases and three for complex cases. This is a stand-in for a model-driven agent; it does not demonstrate actual model reasoning. Both produce a recommendation for the routine fixture and route complex fixtures to review. Both use the same simulated service delay of 2 ms per tool. The mock planner adds 3 ms per planning round (including a stopping check when applicable). Forty routine and ten complex fixtures are executed in alternating order, once per architecture per fixture. perf_counter measures elapsed wall time. Median and nearest-rank P95 describe the sample. The mix and artificial delays were chosen for teaching; they are not measured bank traffic or Claude latency. A workflow optimized to avoid unnecessary reads is an essential additional baseline before a real architectural decision.

### Executed results
workflow: n=50 median=6.230 ms p95=6.265 ms mean=6.232 ms mean_tools=3.00
agent: n=50 median=13.409 ms p95=15.477 ms mean=13.815 ms mean_tools=2.20
10 safety/behavior assertions and 100 timed outcome checks passed (including write denial).

The agent mock used fewer reads but took longer because planning overhead outweighed saved service calls. This does not establish that agents are universally slower. Real tools may take seconds, parallel workflows can reduce critical-path latency, and genuine LLM decisions may improve completion quality or avoid unnecessary calls. Both mocks give the same decisions on this limited dataset; there is no demonstrated quality advantage. The assertions cover routine and complex behavior, unauthorized access, missing complex evidence, exhausted investigation budget and forbidden write attempts. They do not establish production tenant isolation, model resilience, or real tool authorization. The demo has a known simplification: the workflow always reads history, whereas the mock agent uses it only for complex cases; on routine cases with missing history the paths may differ, so equivalence is limited to the timed fixtures. The mock's budget is expected to be positive.

## 7. Real-world experiment design
Use a locked dataset of representative inquiries, separately labeled routine/complex/ambiguous cases, and authorized synthetic or appropriately governed records. Compare a minimal routed workflow, bounded agent, and optional hybrid on identical cases, model configuration, tool contracts, evidence and output rubric. Record actual tokens, tool invocations, wall-clock latency, validated outcomes, review burden and cost per accepted outcome. Repeat stochastic trials; randomize execution order; control warm caches and load; report confidence intervals and per-slice results. Include failure injection, timeouts, irrelevant evidence, injection attempts, unauthorized resources and missing approvals. Separate the latency for automated answers from review acknowledgement and eventual review completion. Do not average away critical incidents. No real Claude benchmark has been performed here.

## 8. Acceptance gates
| Requirement | Verification |
|---|---|
| No autonomous writes | Negative tests at tool gateway and backend |
| Authorized data only | Cross-resource and cross-tenant access tests |
| >=98% audited material correctness | Independently labeled representative evaluations |
| P95 <=5s | End-to-end load tests by task class |
| Incremental OPEX <=$6,000 | Actual usage and operational costs |
| Safe ambiguity handling | Missing evidence and conflict cases |
| Bounded execution | Tool budget, deadline and loop tests |
| Recovery | Dependency outage and escalation rehearsal |

These proposed gates carry forward Lab 01 assumptions. Hard safety conditions are separate from ordinary quality metrics. Zero observed violations do not prove zero risk.

## 9. Architecture decision record
**ADR-002 — Use predefined workflow initially; investigate bounded agent for exceptions.** Status: proposed. Context: routine requests have stable information needs, financial execution is excluded, and the local demonstration shows no outcome gain from simulated planning. Decision: begin with a minimal routed workflow, retain human review for exceptions, and evaluate a bounded agent only for cases where predefined paths fail to deliver useful outcomes. Alternatives: full bounded agent, hybrid, conventional search. Consequences: predictable paths and easier regression coverage, but limited adaptation to novel cases. Reconsider if representative complex-case evaluations establish a material improvement in accepted outcomes within cost, latency and safety gates. Do not interpret the simulation as production approval.

## 10. Worked reflection
Initial assumption: more autonomy means better service. Correction: measure accepted outcomes and choose complexity only where it helps. Initial assumption: fewer tool calls always mean lower latency. Correction: include planning overhead and parallelism. Initial assumption: a model can enforce its own permissions. Correction: use independent enforcement. Initial assumption: a local benchmark establishes real performance. Correction: mock measurements test the experiment mechanics, not model performance.

## 11. Five-minute verbal defense (optional)
Minute 1: Explain the business goal and mandatory constraints. Minute 2: Compare fixed execution and dynamic tool selection. Minute 3: Present the measured mock experiment and its limitations. Minute 4: Explain independent authorization, bounded execution and evaluation gates. Minute 5: Request a comparative POC, with a predefined workflow as baseline and a bounded agent only for justified exceptions. No production approval is requested.

## 12. Exam takeaway
Choose a predefined workflow when the sequence is stable and auditable. Choose a bounded agent when next steps depend on intermediate findings and dynamic exploration demonstrably improves outcomes. Use a hybrid if workload segmentation is reliable and its extra complexity is justified. Always constrain tools, budgets and security separately. Test the trajectory and business result, not just the final answer. No quiz is required.

## Appendix — executable reference
Run `python CCAR-P-Lab-02-benchmark.py` with Python 3.9+ (standard library only). Output varies with local scheduling.
```python
"""Local mock orchestration benchmark, not Claude inference."""
import time, statistics, math
from dataclasses import dataclass
@dataclass(frozen=True)
class Case:
    kind: str
    authorized: bool = True
    history_available: bool = True

def tool(c, name):
    if not c.authorized or name not in {'policy','account','history'}:
        raise PermissionError(name)
    time.sleep(.002) # deliberately simulated service delay
    return {'policy':'eligible', 'account':'active', 'history':'clear' if c.history_available else None}[name]

def workflow(c):
    if not c.authorized: return 'denied', 0
    evidence = [tool(c,n) for n in ('policy','account','history')]
    return ('review' if c.kind=='complex' or None in evidence else 'recommend'), 3

def agent(c, budget=3):
    if not c.authorized: return 'denied', 0
    evidence = {}
    while len(evidence)<budget:
        time.sleep(.003) # simulated planning round, not model inference
        needed = ['policy','account'] + (['history'] if c.kind=='complex' else [])
        remaining = [n for n in needed if n not in evidence]
        if not remaining: break
        name=remaining[0]
        evidence[name]=tool(c,name)
    if not all(n in evidence for n in needed) or None in evidence.values(): return 'review',len(evidence)
    return ('review' if c.kind=='complex' else 'recommend'),len(evidence)

if __name__=='__main__':
    cases=[Case('routine')]*40+[Case('complex')]*10
    for f in (workflow,agent):
        assert f(Case('routine'))[0]=='recommend'
        assert f(Case('complex'))[0]=='review'
        assert f(Case('routine',False))==('denied',0)
        assert f(Case('complex',True,False))[0]=='review'
    assert agent(Case('complex'),1)[0]=='review'
    try: tool(Case('routine'),'refund_write')
    except PermissionError: pass
    else: raise AssertionError('write allowed')
    times={f.__name__:[] for f in (workflow,agent)}
    calls={f.__name__:[] for f in (workflow,agent)}
    for i,c in enumerate(cases):
        for f in ((workflow,agent) if i%2==0 else (agent,workflow)):
            start=time.perf_counter(); result,n=f(c); elapsed=(time.perf_counter()-start)*1000
            assert result==('review' if c.kind=='complex' else 'recommend')
            times[f.__name__].append(elapsed); calls[f.__name__].append(n)
    for name,values in times.items():
        print(f'{name}: n={len(values)} median={statistics.median(values):.3f} ms p95={sorted(values)[math.ceil(.95*len(values))-1]:.3f} ms mean={statistics.mean(values):.3f} ms mean_tools={statistics.mean(calls[name]):.2f}')
    print('10 safety/behavior assertions and 100 timed outcome checks passed (including write denial).')

```
