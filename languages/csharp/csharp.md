---
status: learning
tags: [languages, csharp]
updated: 2026-12
---

# C# Reference
![](assets/csharp-01.png)

## ### == and Equal

Value type: compare object by value

Reference type: == performs an identity comparison, i.e. it will only return true if both references point to the same object. While Equals() method is expected to perform a value comparison, i.e. it will return true if the references point to objects that are equivalent.
![](assets/csharp-02.png)

## Class, record, struct

| Feature | **Class** | **Struct** | **Record** |
| --- | --- | --- | --- |
| **Primary Purpose** | Behavior + Data | Lightweight Data | Immutable Data |
| **Mutability** | Mutable (by default) | Immutable (encouraged) | Immutable (default) |
| **Inheritance** | Yes | No | No |
| **Allocation** | Heap | Stack (usually) | Heap |
| **Equality** | Reference equality | Value equality | Value equality |
| **Syntax Complexity** | Verbose | Simple | Concise |
| **Ideal for** | Complex objects | Lightweight structures | Data models, DTOs |

### Use Cases Summary

1. **Class**: For complex objects with state and behavior, use classes in cases such as UI elements, business objects, or any domain that benefits from inheritance and encapsulation.
2. **Struct**: When performance and memory are critical, or for simple data-only types, structs are ideal for small data representations like `Vector3` in graphics programming or as temporary data containers.
3. **Record**: Best for data-centric, immutable models that require equality comparisons or concise data representations, such as configuration models, DTOs in web APIs, or immutable entities in a functional programming context.
