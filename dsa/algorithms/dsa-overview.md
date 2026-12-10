---
status: learning
tags: [dsa, algorithms]
updated: 2026-12
---

# DSA Overview

## Definition

### Data structure

Defined as a particular way of storing and organizing data to use data efficiently and effectively

Minimize the time and space complexities

### Algorithm

Defined as a set of well-defined instructions typically used to solve a problem.

Set of operations performed in a step-by-step manner to execute a task.

## Big O

[https://neetcode.io/courses/lessons/big-o-notation](https://neetcode.io/courses/lessons/big-o-notation)

| Notation | Name | Description | Growth Pattern | Example | 10 element | 100 element | 1000 element |
| --- | --- | --- | --- | --- | --- | --- | --- |
| O(1) | Constant | Always takes same time regardless of in put size | Stay constant regardless of in put size<br>No change | Array access | 1 | 1 | 1 |
| O(log n)  | Logarithmic | Time increases logarithmically with input | When input size double, only need 1 extra steps<br>Very slow increase | Binary search | log(2 10) ~ 3 | log(2 100) ~ 7 | log(2 1000) ~ 10 |
| O (n)  | Linear | Time increases with linear input | Directly proportional to input size<br>Linear increase | Linear search | 10 | 100 | 1000 |
| O (n * log n) | Linearithmic | Combine linear and Logarithmic growth | Growth is n * log n<br>Increase faster than linear | Merge sort | 30 | 664 | 9966 |
| O (n^2) | Quadratic | Time increases with square of input | Growth is square of input size<br>Square growth | Bubble sort | 100 | 10k  | 1m |
| O (2^n) | Exponential | Time doubles with each + 1 to input | Each +1 to input doubles operations | Recursive Fibonacci | 1024 |   |   |

![](assets/dsa-overview-01.png)
[Algorithm Decision Guide](algorithm-selection-guide.md)
[Data Structures](../README.md)
[Algorithms Overview](algorithms-overview.md)
[Decision Techniques and Patterns](decision-technique-and-patterns.md)
