# DSA Engineering Lesson Standard

This is the mandatory standard for all 200 lessons. Teach fundamentals, representations, mathematics, proofs, implementations and tradeoffs before LeetCode. Lessons 001–022 have no LeetCode assignments. Starting at lesson 023, guided practice is optional after instruction and the implementation lab; the learner may defer all platform problems until later. No knowledge assessment, quiz, scored exercise or timed examination. Software tests validate code, not the learner.

## Standalone lesson delivery policy

- Start directly with the canonical lesson title and instructional content. Omit introductory metadata cards, progress dashboards, cumulative project development and project-specific progress/regression reports.
- Each lesson is self-contained. Prior lessons are conceptual prerequisites only, never required source files, project packages, repositories or shared implementation state.
- Teach complete, independent C# and Python examples inline; include relevant deterministic software tests and concise benchmark evidence when executable. Do not generate ZIP files, downloadable project packages or separate project deliverables unless explicitly requested by the learner.
- All phase capstones are standalone technical laboratories. Use synthetic enterprise banking scenarios where relevant; do not require ongoing project integration.
- Preserve all 16 sections, the fundamentals-first sequence, optional practice only from Lesson 023 onward and the no-knowledge-assessment rule.

## 16 sections

### 01 — Learning objectives and prerequisites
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
- Never claim a run or speedup that did not happen. Explain next optimization and compare against a reproducible lesson-local baseline.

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
- Provide a self-contained scenario with all code, fixtures and run instructions within the lesson; run lesson-local software tests when possible. Do not require earlier implementations or package integration.
- Include unit/property/differential test evidence and reproducible benchmark results where actually measured.
- Distinguish implemented behaviors from proposed production architecture. Use fictional banking data only.

### 16 — Technical summary, official references and next lesson prompt
- Summarize core concepts, complexity table, invariants and tradeoffs.
- Summarize lesson-local test/benchmark evidence, failures and limitations concisely; do not include project-specific progress reports or deliverable inventories.
- Link course/author/official runtime references; identify supplementary community resources separately.
- Provide next canonical lesson ID/title, next objectives, standalone lab and no knowledge assessment. Lesson 150 closes the core track; Lesson 200 closes the full curriculum with a standalone capstone and revision roadmap.

## Reusable lesson-generation prompt

> Start Lesson NN — [canonical title]. Follow DSA Engineering Master Roadmap and the established 16-section lesson standard. Teach me in full technical detail with prerequisites, mathematical derivations, internal architecture, execution diagrams, worked traces, correctness proofs, time/space analysis, C# and Python implementations from scratch, standard-library/source investigation, performance benchmark methodology, pattern selection, practical engineering labs and synthetic banking use cases. Use the actual workbook primary assignments only after teaching their fundamentals. Use standalone inline C# and Python examples, lesson-local software tests and benchmark evidence where executable. Do not develop a cumulative project, depend on prior source code, generate ZIP deliverables or include project progress reports. Distinguish actual results from proposed designs, include references and the next lesson prompt. No knowledge assessment.

## Evidence labels

- Implemented and tested: actual code and command outputs, pass/fail counts and environment.
- Implemented, not executed: code exists; explain why execution unavailable.
- Illustrative/proposed: design or pseudocode only.
- Measured: actual workload, environment and samples; no unsupported speedup.
- Analytical: derivation from assumptions, not a measured result.

Implementation tests are mandatory when feasible, but never used as learner assessment. 
