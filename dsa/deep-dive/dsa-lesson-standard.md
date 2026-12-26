# DSA Engineering Lesson Standard v1.0

This is the mandatory standard for all 150 lessons. Teach fundamentals, representations, mathematics, proofs, implementations and tradeoffs before LeetCode. Lessons 001–022 have no LeetCode assignments. Starting at lesson 023, guided practice is optional after instruction and the implementation lab; the learner may defer all platform problems until later. No knowledge assessment, quiz, scored exercise or timed examination. Software tests validate code, not the learner.

## 16 sections

### 01 — Learning objectives and prerequisites
- State canonical ID, title, phase, direct prerequisites, prior MiniDSA version and concrete objectives.
- Refresh prerequisite mathematics and syntax; explain in/out of scope.
- Motivate the topic with practical engineering, such as synthetic banking ledger or scheduler.

### 02 — Fundamental concepts and terminology
- Define ADT, operations, inputs/outputs, preconditions/postconditions and restrictions.
- Distinguish logical behavior, interface, representation and implementation.
- Discuss alternatives, duplicates, invalid inputs and edge conditions.

### 03 — Mathematical foundations
- Introduce notation, cost model and required concepts; derive relevant recurrence, probability, sums or graph algebra.
- Include numerical worked calculations. State assumptions and distinguish bit cost from unit-cost RAM.
- Do not force unrelated mathematics.

### 04 — Internal architecture and memory layout
- Draw labeled representations, records, references, frames, tables, memory/state layout and mutation.
- Identify metadata and invariants; distinguish runtime-specific details from language guarantees.
- For theory-only topics, diagram state or computation instead of inventing physical memory details.

### 05 — Algorithm mechanics and execution diagrams
- Explain pseudocode step by step with meaningful variable names.
- Trace data flow, decision points, boundaries, errors and termination.
- Contrast relevant variants; show intermediate snapshots rather than only outputs.

### 06 — Step-by-step worked examples
- Trace a deterministic typical case, an edge case and a counterexample/adversarial input where meaningful.
- Derive expected outputs and work count by hand.
- Use small, readable examples, then illustrate scaling; no compulsory exercise.

### 07 — Correctness proofs and invariants
- Specify representation or loop invariant and termination conditions.
- Show initialization, maintenance, termination; use induction, exchange/cut proofs or contradiction as appropriate.
- Distinguish proof sketch, formal proof, and empirical software test.

### 08 — Time and space complexity
- Derive costs via loops, states, recurrence, search space or graph size.
- Clarify auxiliary vs output space; worst/expected/amortized distinctions and assumptions.
- Discuss output-sensitive and pseudopolynomial costs when appropriate; compare alternatives.

### 09 — Implementation from scratch in C#
- Provide compiling source where feasible or label snippets illustrative. Use typed APIs, null/bounds/error policy, checked or wide arithmetic when relevant.
- Implement the core algorithm without hiding it behind an equivalent standard-library operation; basic storage and reference baselines allowed.
- Include example invocation and tests; actually build/run when tools available, recording exact results and failures.

### 10 — Implementation from scratch in Python
- Implement the same behavioral contract independently with type hints and idiomatic control flow; explicit state, boundaries and exceptions.
- Explain arbitrary-precision integer, Unicode, recursion and reference semantics compared with C#.
- Include deterministic tests and differential/randomized tests where useful; state what ran or did not run.

### 11 — Standard library and source-code investigation
- Compare with public APIs (List, Dictionary, PriorityQueue, Python list, dict, heapq, deque etc.).
- Inspect pinned runtime release/commit and actual source path when feasible; distinguish inspected source from links to investigate later.
- Discuss guarantees, optimizations and limitations; for theory-only topics compare with academic notes.

### 12 — Performance benchmarking and optimization
- Separate operation-count proofs from measured time and allocation.
- Record input distribution, n, seed, runtime/CPU/environment, warmup, repeated samples and timing scope.
- Compare equivalent workload semantics; report median/quantiles, raw data and caveats. Release .NET/BenchmarkDotNet when available; Python timeit/perf_counter or pyperf.
- Never claim a run or speedup that did not happen. Explain next optimization and protect regression baseline.

### 13 — Problem-solving patterns and algorithm selection
- Derive candidate technique from constraints, invariants, input properties and resource needs.
- Contrast alternatives, tradeoffs, invalid assumptions and counterexamples.
- Connect to adjacent lessons and real engineering use cases; no compulsory problem solving.

### 14 — Guided LeetCode solutions (after conceptual instruction)
- Lessons 001–022: state no LeetCode assigned. Other lessons: use exact primary IDs in workbook after sections 01–13; if none, focus on original worked examples or lab.
- For each worked problem: paraphrase goal, verify accessible constraints, derive baseline, justify optimized invariant, trace example, implement original C#/Python solution, analyze complexity and validate edge cases.
- Premium flags inherited. Do not invent inaccessible problem constraints, copy protected text or claim live verification. Alternate techniques are secondary review; no second primary assignment.
- User can defer practice until after fundamentals or entire theory track. No grading or timed assessment.

### 15 — Practical engineering laboratories and applications
- Use lesson-specific lab with synthetic data, inputs, expected observable outputs, procedure and interpretation.
- For MiniDSA implementation, start from actual previous package, preserve behavior or document breaking changes, run prior and full regression when possible.
- Include unit/property/differential test evidence and reproducible benchmark results where actually measured.
- Distinguish implemented behaviors from proposed production architecture. Use fictional banking data only.

### 16 — Technical summary, official references and next lesson prompt
- Summarize core concepts, complexity table, invariants and tradeoffs.
- List actual artifacts, test/benchmark evidence, failures, limitations and future work.
- Link course/author/official runtime references; identify supplementary community resources separately.
- Provide next canonical lesson ID/title, prior package version, next objectives, lab and no knowledge assessment. Lesson 150 closes with capstone and revision roadmap.

## Reusable lesson-generation prompt

> Start Lesson NN — [canonical title]. Follow DSA Engineering Master Roadmap v1.0 and the established 16-section lesson standard. Teach me in full technical detail with prerequisites, mathematical derivations, internal architecture, execution diagrams, worked traces, correctness proofs, time/space analysis, C# and Python implementations from scratch, standard-library/source investigation, performance benchmark methodology, pattern selection, practical engineering labs and synthetic banking use cases. Use the actual workbook primary assignments only after teaching their fundamentals. Continue from the actual prior MiniDSA package, run regression and benchmark evidence where executable, distinguish results from proposed designs, include references and the next lesson prompt. No knowledge assessment.

## Evidence labels

- Implemented and tested: actual code and command outputs, pass/fail counts and environment.
- Implemented, not executed: code exists; explain why execution unavailable.
- Illustrative/proposed: design or pseudocode only.
- Measured: actual workload, environment and samples; no unsupported speedup.
- Analytical: derivation from assumptions, not a measured result.

Implementation tests are mandatory when feasible, but never used as learner assessment. 
