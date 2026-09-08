---
Tags:
---
# fundamental-concept-comparison
> [!note]+ Heartbeat - Health Check
> | **Aspect** | **Heartbeat** | **Health Check** |
> | --- | --- | --- |
> | **Purpose** | Signals that a component is alive | Assesses if a component is healthy |
> | **Frequency** | Periodic (e.g., every few seconds) | On-demand or scheduled |
> | **Initiator** | Sent by the component itself | Requested by an external system |
> | **Content** | Simple "I'm alive" message | Detailed status (e.g., CPU, memory) |
> | **Complexity** | Lightweight and minimal | More comprehensive and resource-heavy |
> | **Use Case** | Failure detection (e.g., crash) | Readiness for tasks (e.g., traffic) |
> | **Example** | Service pings a monitor every 5s | Load balancer checks service status |
> | **Direction** | Outbound (component to monitor) | Inbound (monitor to component) |
> 
> The key distinction lies in their primary focus and design:
> 
> - A **heartbeat** is explicitly built for low-overhead, frequent liveness confirmation. It’s often just a ping or a minimal signal, not necessarily tied to deeper system state.
> - A **health check** is designed to evaluate operational fitness, which might include liveness but also goes beyond it (e.g., checking disk space, latency, or dependencies). It’s not optimized for the same frequency or simplicity as a heartbeat.
> 
> So, while a health check *can* tell you a component is alive (if it responds), it’s not a strict replacement for a heartbeat. A system might still use heartbeats for rapid failure detection and health checks for broader diagnostics.

> [!note]+ Throughput - Latency
> **Throughput** refers to the rate at which a system processes or completes tasks over a given period of time. It’s a measure of capacity—how much work the system can handle. For example, in a web server, throughput might be measured as requests processed per second. Higher throughput indicates a system can manage more load efficiently. Throughput is defined as the rate of doing work or how much work gets done per unit of time.
> 
> **Latency** is the time it takes for a single task or request to be completed, from start to finish. It’s a measure of delay—how fast the system responds. For instance, in that same web server, latency could be the time between a client sending a request and receiving a response. Lower latency means quicker individual responses. Latency is defined as the time required to complete a task or produce a result. Latency is also referred to as response time. The time it takes for a web browser to download Instagram images from the internet is the latency for downloading the images.
> 
> ### Quick Comparison:
> 
> - **Throughput**: Volume-oriented (e.g., 100 requests/second).
> - **Latency**: Time-oriented (e.g., 50 milliseconds/request).
> - **Relationship**: They’re related but not identical. High throughput doesn’t guarantee low latency (e.g., a system might process many requests but each takes a long time), and low latency doesn’t ensure high throughput (e.g., fast responses but only a few at a time).
> 
> In system design, optimizing one often impacts the other—balancing them depends on the use case (e.g., real-time apps prioritize low latency, batch processing favors high throughput).

> [!note]+ Thread Local - Async Local
> | Thread Local | Async Local |
> | --- | --- |
> | Maintains a separate value for each thread | Maintains value within the logical flow of async operations |
> | Value persists for the entire thread life time  | Maintains context through the async call chain |
> | Best used in scenarios with traditional threading where we need thread-specific storage | Suited for modern async await pattern where we need the value flow with in logical async context,<br>Regardless of which thread executes the code |
> | Does not flow value  across async/await boundaries | Value flow across async/await boundaries |
> 
> ```c#
> static ThreadLocal<int> _threadLocal = new  ThreadLocal<int>(() => 0)
> static AsyncLocal<int> _asyncLocal = new AsyncLocal<int>();
> async Task LocalExampe()
> {
> 	_threadLocal.Value = 42;
> 	_asyncLocal.Value = 42;
> 	await Task.Delay(100); //switch to different thread
> 	//_threadLocal.Value now can be 0
> 	// _asyncLocal.Value  still 42
> }
> ```

> [!note]+ Mutex, Semaphore, and Monitor
> > [!note]+ Mutex
> > Mutex as the name hints implies mutual exclusion. A mutex is used to guard shared data such as a linked-list, an array, or any primitive type. A mutex allows only a single thread to access a resource or critical section.
> > 
> > Once a thread acquires a mutex, all other threads attempting to acquire the same mutex are blocked until the first thread releases the mutex. Once released, most implementations arbitrarily chose one of the waiting threads to acquire the mutex and make progress.
> 
> > [!note]+ Semaphore
> > Semaphore, on the other hand, is used for limiting access to a collection of resources. Think of semaphore as having a limited number of permits to give out. If a semaphore has given out all the permits it has, then any new thread that comes along requesting a permit will be blocked till an earlier thread with a permit returns it to the semaphore. A typical example would be a pool of database connections that can be handed out to requesting threads. Say there are ten available connections but 50 requesting threads. In such a scenario, a semaphore can only give out ten permits or connections at any given point.
> > 
> > A semaphore with a single permit is called a **binary semaphore** and is often thought of as equivalent to a mutex, which isn't completely correct as we'll shortly explain. Semaphores can also be used for signaling among threads. This is an important distinction as it allows threads to cooperatively work towards completing a task. A mutex, on the other hand, is strictly limited to serializing access to shared state among competing threads.
> 
> | **Aspect** | **Mutex** | **Semaphore** | **Monitor** |
> | --- | --- | --- | --- |
> | **Definition** | A mutual exclusion lock that allows only one thread to access a resource at a time. | A synchronization primitive that controls access by maintaining a count of permits. | A high-level synchronization construct that combines mutual exclusion with condition variables for thread coordination. |
> | **Purpose** | Ensures exclusive access to a shared resource, preventing race conditions. | Manages access to a resource with a fixed number of available slots or coordinates thread execution. | Provides a structured way to manage mutual exclusion and thread synchronization with condition variables. |
> | **Ownership** | Typically owned by the thread that locks it; only the owner can unlock. | No concept of ownership; any thread can increment or decrement the count. | Associated with an object; only one thread can hold the monitor’s lock at a time. |
> | **Locking Mechanism** | Binary (locked/unlocked); only one thread can hold the lock. | Counter-based; allows multiple threads (up to the count) to access a resource. | Built-in mutual exclusion lock for a critical section; acquires locks atomically. |
> | **Types** | - Non-recursive (standard): Cannot be locked again by the same thread.- Recursive: Allows the same thread to lock multiple times. | - Binary Semaphore: Count of 1, similar to a mutex.- Counting Semaphore: Count > 1, for multiple resource access. | Typically a single type, encapsulating both a lock and condition variables for waiting/signaling. |
> | **Use Case** | Ensuring only one thread updates a shared counter. | Limiting a thread pool to 5 concurrent database connections. | Implementing a thread-safe queue where producers wait if full and consumers wait if empty. |
> | **Wait/Signal** | No built-in wait/signal mechanism; threads block until the lock is released. | Supports wait (decrement count) and signal (increment count) operations. | Includes condition variables with wait() and notify()/notifyAll() for thread coordination; enforces correct locking in C#. |
> | **Granularity** | Coarse-grained; locks an entire resource. | Flexible granularity; can control access to multiple instances of a resource. | Fine-grained; combines mutual exclusion with condition-based synchronization. |
> | **Implementation** | Provided by OS (e.g., pthread_mutex_t in POSIX, std==mutex in C++). | Provided by OS or libraries (e.g., sem_t in POSIX, std==counting_semaphore in C++20). | Language-level construct (e.g., C#'s Monitor class, Java’s synchronized blocks). |
> | **Interchangeability** | Can be a subset of a monitor but lacks condition variables. | Theoretically interchangeable with monitors; can be constructed from each other or reduced to one another. | Theoretically interchangeable with semaphores; can be constructed from a mutex and condition variable. |
> | **Atomicity** | Requires manual lock acquisition, prone to errors. | Requires manual lock acquisition and release, placing burden on the developer. | Atomically acquires necessary locks, reducing developer responsibility for correct locking. |
> | **Lightweight/Bloat** | Lightweight, minimal overhead. | Lightweight compared to monitors, with less overhead than complex constructs. | Considered bloated compared to semaphores due to additional state and condition variable management. |
> | **Misuse Tendency** | Moderate; risk of deadlocks if locking order is mismanaged. | High; easy to misuse due to manual lock management and forgotten mutex operations. | Lower; pre-packaged solution minimizes misuse compared to semaphores and mutex pairs. |
> | **Developer Dependency** | High; developer must ensure proper lock acquisition and release. | High; developer is responsible for appropriately acquiring and releasing locks. | Low; pre-packaged solution reduces dependency on developer skill to get locking right. |
> | **Condition Variable Enforcement** | No support for condition variables. | No built-in condition variable support; relies on manual signaling. | Enforces correct locking with condition variables (e.g., C# Monitor raises exceptions if wait()/notify() called without lock). |
> | **Multiple Thread Access** | Allows only one thread at a time. | Allows multiple threads based on permit count. | Allows only one thread to own and access the monitor at any point. |
> | **Missed Signals** | Not applicable. | Can address missed signals with careful count management. | Requires additional predicate state apart from condition variables and mutex to handle missed signals. |
> | **Performance** | Lightweight, minimal overhead for simple mutual exclusion. | Slightly more overhead due to counter management, but efficient for resource pools. | Higher overhead due to abstraction, but safer and easier to use correctly. |
> | **Example Scenario** | Ensuring only one thread updates a shared counter. | Limiting a thread pool to 5 concurrent database connections. | Implementing a thread-safe queue with producers and consumers waiting on conditions. |
> | **Language Support** | Widely supported (C, C++, Python, etc.). | Widely supported (C, C++, Java, etc.). | Common in high-level languages (C# Monitor, Java’s synchronized, Python’s threading.Lock with conditions). |
> | **Deadlock Risk** | High if locking order is not managed (e.g., nested locks). | Lower, but possible with improper signaling or resource mismanagement. | Lower due to structured design, but still possible with complex condition logic. |
> | **Flexibility** | Limited to mutual exclusion; less flexible for complex coordination. | More flexible; supports both mutual exclusion and resource counting. | Highly flexible; supports complex synchronization with condition variables. |
> 
> > [!note]+ Semaphore illustration
> > ![](images/fundamental-concept-comparison-01.png)
> 
> > [!note]+ Mutex illustration
> > ![](images/fundamental-concept-comparison-02.png)
> 
> > [!note]+ Monitor illustration
> > ![](images/fundamental-concept-comparison-03.png)

> [!note]+ Class struct record
> ### 
> 
> | **Attribute** | **Class** | **Struct** | **Record Class** | **Record Struct** |
> | --- | --- | --- | --- | --- |
> | **Type** | Reference type, heap-allocated. | Value type, stack/inline-allocated. | Reference type, heap-allocated, with record features. | Value type, stack/inline-allocated, with record features. |
> | **Memory Semantics** | Reference semantics: variables hold references; modifications affect original. | Value semantics: variables hold copies; modifications affect copy only. | Reference semantics, but value-like equality based on field values. | Value semantics, with value-like equality based on field values. |
> | **Mutability** | Mutable by default; immutable with readonly fields or properties. | Mutable by default; immutable with readonly fields or design. | Immutable by default (init-only properties); mutable with standard properties. | Immutable by default (init-only properties); mutable with standard properties. |
> | **Thread Safety** | Not thread-safe if mutable; requires locks for concurrent access. Immutable classes are thread-safe for reads, need synchronization for reference updates. | Immutable structs are thread-safe due to independent copies. Mutable structs need synchronization for shared instances. | Thread-safe for reads due to immutability; needs synchronization for reference updates. | Thread-safe for reads due to immutability and value semantics; needs synchronization for shared instances. |
> | **Concurrency Mechanism** | Locks or concurrent collections for mutable fields; immutable fields safe for reads. | No synchronization for immutable structs; locks for shared mutable instances. | No synchronization for reads; locks for reference updates. | No synchronization for reads; locks for shared instance updates. |
> | **Performance** | Heap allocation has overhead; fast for in-place modifications if mutable. | Fast for small data due to stack allocation; copying can be costly for large structs. | Similar to class, but with expressions and equality checks add minor overhead. | Similar to struct, but record features add minor overhead. |
> | **Memory Usage** | Higher due to heap allocation and garbage collection. | Lower for small structs (stack/inline); higher for large structs due to copying. | Similar to class, with slight overhead for record features. | Similar to struct, with slight overhead for record features. |
> | **Equality** | Reference-based (compares object references). | Value-based (compares field values, requires custom Equals). | Value-based (automatically compares field values). | Value-based (automatically compares field values). |
> | **Inheritance** | Supports inheritance and polymorphism. | No inheritance (except interfaces); value semantics limit polymorphism. | Supports inheritance, but designed for data, not behavior-heavy hierarchies. | No inheritance (except interfaces); value semantics apply. |
> | **Use Case** | Complex objects with behavior, inheritance (e.g., UI components, services).<br>Best for objects with complex behavior, such as entities in an ORM, UI controls, or service classes. Inheritance and polymorphism make classes versatile but increase complexity in concurrent scenarios. | Lightweight data structures (e.g., Point, DateTime).<br><br>Best for small, self-contained data (e.g., Point, Color). Avoid large structs due to copying overhead. Lack of inheritance limits their use for complex hierarchies. | Immutable DTOs, data models with value-like equality (e.g., configuration).<br><br>Perfect for immutable DTOs, configuration objects, or event data. The with expression supports non-destructive updates, aligning with functional programming. | Lightweight, immutable data with value-like equality (e.g., measurements).<br><br>Ideal for small, immutable data structures where value semantics are critical (e.g., coordinates, measurements). Avoid for large data due to copying costs. |
> | **Example** | csharp<br>class Person { public string Name { get; set; } }<br> | csharp<br>struct Point { public int X { get; set; } }<br> | csharp<br>record Person(string Name, int Age);<br> | csharp<br>record struct Point(int X, int Y);<br> |
> | **Thread-Safe Example** | csharp<br>private readonly object _lock = new object();<br>Person p = new Person();<br>lock (_lock) { p.Name = "Bob"; }<br> | csharp<br>Point[] points = new Point[1];<br>lock (_lock) { points[0].X = 10; }<br> | csharp<br>private Person p = new Person("Alice", 30);<br>lock (_lock) { p = p with { Age = 31 }; }<br> | csharp<br>Point[] points = new Point[1];<br>lock (_lock) { points[0] = new Point(10, 20); }<br> |
> | **Limitations** | Mutable classes risk race conditions; heap allocation adds overhead. | Large structs can be inefficient due to copying; no inheritance. | Reference semantics may be unexpected for data-focused types; minor record overhead. | Copying overhead for large structs; no inheritance; minor record overhead. |
> | Concurrency | Mutable classes require explicit synchronization (e.g., locks, ConcurrentDictionary) for thread safety. Immutable classes (e.g., with readonly fields) are thread-safe for reads but need synchronization for reference updates. | Immutable structs are ideal for concurrency due to value semantics—each thread works with its own copy. Mutable structs in shared contexts (e.g., arrays) require synchronization to avoid race conditions. | Thread-safe for reads due to immutability. Reference updates (e.g., using with) require synchronization in multi-threaded scenarios. Value-based equality simplifies data comparison in concurrent systems. | Combines struct’s value semantics with record’s immutability and equality features. Thread-safe for reads; shared instances require synchronization for updates. |

> [!note]+ Event Sourcing - Event Streaming
> | Aspect | Event Sourcing | Event Streaming |
> | --- | --- | --- |
> | Purpose | Persist the state of an entity as a series of immutable events  | Publish and process real-time events between systems |
> | State | State is rebuilt by replaying events | State is usually stored elsewhere event are just updates |
> | Use case | Reliable, audit-friendly storage for domain state | Integrate microservice, analytics, notifications |
> | Durability | Events lives forerever | Events may expired or compacted |
> |   |   |   |

> [!note]+ Event Store - Outbox
> | Aspect | Event Store table | Outbox table |
> | --- | --- | --- |
> | Purpose | Store all domain events as the source of truth (immutable event log) | Store events/messages to be published to external system |
> | Content | Domain events with full business context | Serialized event payload ready for messaging |
> | Write pattern | Append only | Append only but act as a buffer for outbound messages |
> | Read pattern | Used for replaying events to rebuild state or audit | Ready for background process to publish events to message broker |
> | Lifetime | Permanent (for audit, replay) | Temporary until event is published or acknowledge |
> | Goal | maintain source of truth | Reliable event delivery to messaging infrastructure |

> [!note]+ **Latency - Throughput**
