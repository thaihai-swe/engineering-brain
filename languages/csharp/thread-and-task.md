---
status: learning
tags: [languages, csharp]
updated: 2026-12
---

# Thread and Task
A thread is the smallest unit of execution within a process. It is a sequence of programmed instructions that can be managed independently
Task represents an asynchronous operation and provides a higher level of abstraction over threading. Tasks are more efficient than threads for many scenarios and work well with async/await
Tasks are executed using threads from the thread pool. The thread pool is a collection of worker threads that can be reused to execute multiple tasks
Using Tasks is generally more efficient than creating new threads for each operation because:
    Thread pool threads are reused, reducing the overhead of thread creation destruction
    The number of active threads is optimized to match the number of CPU cores
A task is a unit of work that can be executed independently of other tasks. Tasks are lightweight and can be scheduled by the operating system to run concurrently on different threads. This makes them ideal for asynchronous programming, where multiple tasks can be executed simultaneously without blocking the main thread.
CPU bound task will run on a thread from the thread pool for its entire duration
I/O bound task will start on a thread, but during Task.Delay, it wont occupy a thread. When it resumes, it might use the same of different thread
