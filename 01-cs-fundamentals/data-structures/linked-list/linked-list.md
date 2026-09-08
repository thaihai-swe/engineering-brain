---
---
# linked-list

A linked list is a common data structure made of one or more nodes. Each node contains a value and a pointer to the previous/next node forming the chain-like structure. These nodes are stored randomly in the system's memory, which improves its space complexity compared to the array.

**Linked Lists Good at 😀:**

- Fast insertion
- Fast deletion
- Ordered
- Flexible size

**Linked Lists Bad at 😒:**

- Slow Lookup
- More Memory

> [!note]+ Double linked list
> - Doubly linked lists can be traversed in both directions, which makes them more compatible with complex algorithms.
> - Nodes in doubly linked lists require extra memory to store the `previousElement` pointer.
> - Deletion is more efficient in doubly linked lists as you do not need to keep track of the previous node. You already have a backward pointer for it.