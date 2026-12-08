---
status: learning
tags: [dsa, data-structures]
updated: 2026-12
---

# Array
A contiguous block of memory storing elements of the same type
Collection of items of some data type stored at contiguous (one after another) memory locations.
Contiguous area of memory consisting of equal-size elements indexed by integer
Fixed-size (once created, size can not be changed)
Contiguous memory allocation

## Memory concepts:

When declaring an array variable, a reference is created on the stack. This reference does not contain the actual array data, instead, it holds the memory address of the array object on the heap

Stack: number (reference type) → 0x1000 → points to the array object on the heap

Heap:
    0x1000: object header with metadata about array (type, length,..)
    0x1008: 1
    0x100C: 2

![](assets/array-01.png)

## Memory efficient

The contiguous storage allows for efficient memory access

The CPU can easily predict and prefetch subsequent elements,leading to better performance, especially when iterating though array

When the array is no longer referenced (out of scope) the GC can reclaim this entire block of memory of once

## Compare array linked list

| **Operation** | **Linked List** | **Array** |
| --- | --- | --- |
| Access | O(n) | O(1) |
| Insert (at head) | O(1) | O(n) |
| Delete (at head) | O(1) | O(n) |
| Insert (at tail) | O(n) | O(n) |
| Delete (at tail) | O(n) | O(n) |

![](assets/array-02.png)

!![](assets/array-access-element.png)
