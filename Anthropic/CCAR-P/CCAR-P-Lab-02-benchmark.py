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
