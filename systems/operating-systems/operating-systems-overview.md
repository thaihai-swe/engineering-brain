---
status: learning
tags: [systems, operating-systems]
updated: 2026-12
---

# Operating Systems Notes
![](assets/os-notes-01.png)

## Race condition - Critical section

Critical section is any piece of code that has the possibility of being executed concurrently by more than one thread of the application and exposes any shared data or resources used by the application for access.

Race conditions happen when threads run through critical sections without thread synchronization. The threads "race" through the critical section to write or read shared resources and depending on the order in which threads finish the "race", the program output changes. In a race condition, threads access shared resources or program variables that might be worked on by other threads at the same time causing the application data to be inconsistent.

![](assets/os-notes-02.png)

## Deadlock

Deadlocks occur when two or more threads aren't able to make any progress because the resource required by the first thread is held by the second and the resource required by the second thread is held by the first.

## Process

- The **process** is the major OS abstraction of a running program. At any point in time, the process can be described by its state: the contents of memory in its **address space**, the contents of CPU registers (including the **program counter** and **stack pointer**, among others), and information about I/O (such as open files which can be read or written).
- The **process API** consists of calls that programs can make related to processes. Typically, this includes creation, destruction, and other useful calls.
- Processes exist in one of many different **process states**, including running, ready to run, and blocked. Different events (e.g., getting scheduled or descheduled, or waiting for an I/O to complete) transition a process from one of these states to the other.
- A **process list** contains information about all processes in the system. Each entry is found in what is sometimes called a **process control block (PCB)**, which is really just a structure that contains information about a specific process.
- Basically the instance that executes your programme
- Has its own memory space and resources
- Operates independently of other processes
- Can contain one to many threads
A typical system might have hundreds of processes running simultaneously.
Each process acts as a container for threads
When a process starts it gets allocated its own memory and resources, which in turn will be shared amongst the threads.
A process can have multiple threads, which can run concurrently (or in parallel on multiple CPU cores) and share the same resources like memory, open files, etc.

```markdown
                  +-------------------------------------+
                  |        Single Process Address Space |
                  |-------------------------------------|
                  | Text (Code)          ← SHARED (RO)   |
                  | Data (Globals)       ← SHARED (RW)   |  ← Global variables accessible by all threads
                  | BSS (Uninit Globals) ← SHARED (RW)   |
                  | Heap (malloc/new)    ← SHARED (RW)   |  ← Dynamic objects shared
                  | Shared Libraries     ← SHARED       |
                  |-------------------------------------|
                  | Thread 1 Private:                   |
                  |   - Registers / Program Counter     |
                  |   - Stack ↓ (local vars, calls)     |  ← Private locals
                  |                                     |
                  | Thread 2 Private:                   |
                  |   - Registers / Program Counter     |
                  |   - Stack ↓ (local vars, calls)     |
                  |                                     |
                  | Thread N Private:                   |
                  |   - Registers / Program Counter     |
                  |   - Stack ↓                         |
                  +-------------------------------------+

→ Shared: Globals, static vars, heap objects → Need synchronization (locks/mutexes) to avoid races.
→ Private: Local function variables (on stack), thread-local storage (e.g., TLS in C++).


Low Addresses
+-------------------------+  ← 0x00000000 (Null pointer trap)
| Text Segment (Code)     |  ← Executable instructions (read-only)
|                         |
+-------------------------+
| Data Segment            |  ← Initialized global/static variables (e.g., int x = 5;)
|                         |
+-------------------------+
| BSS Segment             |  ← Uninitialized globals (zero-filled, e.g., int y[100];)
|                         |
+-------------------------+
| Heap                    |  ← Dynamic memory (malloc/new), grows upward ↑
| (brk/sbrk or mmap)      |
| ...                     |
+-------------------------+  ← Memory Mapping Segment (shared libraries, files)
| Shared Libraries        |
| mmap'd files            |
+-------------------------+
| (Guard/Unused)          |
+-------------------------+
| Stack                   |  ← Automatic variables, function calls, grows downward ↓
| (Main Thread Stack)     |  ← Local variables, return addresses
| ...                     |
High Addresses                   ← 0xFFFFFFFF (or higher in 64-bit)
```

## Thread

- An execution unit within a process
- Each has its own stack
- Shares heap memory with other threads within the same process
- Multithreading is the ability for a programme to execute multiple threads allowing for efficient utilisation of the system resources.

## Concurrency

- When two or more tasks can start, run and complete in overlapping time periods. A concurrent system can have multiple programs "in progress" at the same time, but not necessarily executing simultaneously. Execution is interleaved (one program suspends while another runs).
- Goal: Maximize throughput and minimize latency, especially for I/O-bound tasks.
- Enables a single thread to handle multiple tasks by switching rapidely between them, giving the illusion of simultaneous execution
- Concurrency is about "dealing with lots of things at once."

![](assets/os-notes-03.png)

## Parallelism

- When two or more tasks run at the same time on different threads
- Two tasks executed by two threads
- Parallelism is about "doing lots of things at once."

![](assets/os-notes-04.png)

## **Preemptive Multitasking**

In preemptive multitasking, the operating system preempts a program to allow another waiting task to run on the CPU. Programs or threads can't decide how long or when they can use the CPU. The operating system's scheduler decides which thread or program gets to use the CPU next and for how much time. Furthermore, scheduling of programs or threads on the CPU isn't predictable. A thread or program, once taken off of the CPU by the scheduler, can't determine when it will get on the CPU next. As a consequence, if a malicious program initiates an infinite loop, it only hurts itself without affecting other programs or threads. Lastly, the programmer isn't burdened with deciding when to give control back to the CPU in code.
[Thread and Task](../../languages/csharp/threads-and-tasks.md)
[Asynchronous Programming](../../languages/csharp/asynchronous-programming.md)
[Stack, Heap, Memory GC & Unmanaged Resources](../../languages/csharp/stack-heap-memory-gc-and-unmanaged-resources.md)
![](assets/os-notes-05.png)
[Operating Systems Interview Questions](operating-systems-interview-questions.md)
