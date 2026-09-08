---
Tags:
---
# fundamental-concept

> [!note]+ Mutable - unmutable 
> Data types can be modified without reassignment call MUTABLE
> 

> [!note]+ String - string builder
> - string: **Immutable** (creates a new object on modification).
> - StringBuilder: **Mutable** (modifies the same object, better for performance when modifying strings frequently).

> [!note]+ Read-only - const
> Feature readonly const Value Assignment Assigned in constructor or declaration Must be assigned at declaration Modification Can be changed in constructor Cannot be changed after declaration Runtime or Compile-time? Runtime constant Compile-time constant

> [!note]+ Dispose - finalize
> - Dispose(): Explicitly called to release unmanaged resources (IDisposable).
> - Finalize(): Called by the **Garbage Collector** before the object is destroyed.

> [!note]+ throw - throw ex
> - throw: Preserves the original exception stack trace.
> - throw ex: Resets the stack trace (not recommended).

> [!note]+ boxing - unboxing
> - **Boxing**: Converting a value type (int, double) to a reference type (object).
> - **Unboxing**: Converting a reference type back to a value type.

> [!note]+ yield return
> yield return allows returning elements **one by one** without creating a collection in memory.

> [!note]+ Asynchronous
> **An **[**asynchronous**](https://www.baeldung.com/java-asynchronous-programming)** model allows multiple things to happen at the same time**. When your program calls a long-running function, **it doesn’t block the execution flow**, and your program continues to run. When the function finishes, the program knows and gets access to the result
> 
> When the compiler comes across a method marked as ASYNC,  it generates a state machine for the method. The state machine does the following:
> 
> - Synchronously execute the method up until the first occurrence of `**await**`.
> - Check if the method being awaited is complete or not.
> - If the awaited method is complete, then carry-on executing the rest of the method
> - If the method isn't completed yet then the control is yielded back to the caller of the `**async**` method. The rest of the `**async**` method will get executed as a continuation once the awaited method is complete.
> 
> ```c#
> static async void sleep() {
>       // wait for 3 seconds
>       await Task.Delay(3000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
> 
>     }
> 
>     static void Main()
>     {
>         Stopwatch sw = new Stopwatch();
>         sw.Start();
>         sleep();
>         sw.Stop();
>         Console.WriteLine("Main thread id " + Thread.CurrentThread.ManagedThreadId + " program execution took = " + (sw.ElapsedMilliseconds/1000.0) + " seconds");
> 
>     }
> RESULT: Main thread id 1 program execution took = 0.005 seconds
> ```
> 
> In fact, the program doesn't wait for the asynchronous `**Task.Delay()**` method to finish. This is exactly what is expected of asynchronous behavior! The program control encounters an asynchronous method call and returns back to the main method and exits.
> 
> The async sleep method returns void so there no way to indicate to the main method when the async sleep method finishes. When we return void from async methods, there's no way to query the status of such a method. Such async methods act as fire-and-forget methods.
> 
> ```c#
> static async Task<String> sleep() {
>       // wait for 3 seconds
>       Console.WriteLine("Thread id before: " + Thread.CurrentThread.ManagedThreadId);      
>       await Task.Delay(3000);
>       Console.WriteLine("Thread id after: " + Thread.CurrentThread.ManagedThreadId);
>       return "I slept well!";
>     }
> 
>     static void Main()
>     {
>         Stopwatch sw = new Stopwatch();
>         sw.Start();
>         Task<String> sleepTask = sleep();
>         Console.WriteLine("About to wait in main method for sync sleep method to finish.");
>         String retVal = sleepTask.Result;
>         sw.Stop();
>         Console.WriteLine("Received from asyn method " + retVal);
>         Console.WriteLine("Main thread id " + Thread.CurrentThread.ManagedThreadId + " program execution took = " + (sw.ElapsedMilliseconds/1000.0) + " seconds");
>     }
> 
> Thread id before: 1
> About to wait in main method for sync sleep method to finish.
> Thread id after: 5
> Received from asyn method I slept well!
> Main thread id 1 program execution took = 3.009 seconds
> ```
> 
> Note that the program execution now takes at least three seconds. Another interesting fact to note is the thread Ids. Note that the part in the async sleep method up until the await call is executed by the same thread that executes the main thread. That verifies that the execution of an asyn method is synchronous up until the first `**await**` it encounters. The print statement in the async sleep method after the `**Task.Delay()**` is executed by a different thread from the thread pool. The thread that executes the rest of an async method after an `**await**` expression is governed by the synchronization context concept
> 
> ```c#
> static async Task sleep() {
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
> 
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
>    
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
>     }
> 
>     static void Main()
>     {
>         Stopwatch sw = new Stopwatch();
>         sw.Start();
> 
>         Task t1 = sleep();
>         Task t2 = sleep();
>         Task t3 = sleep();
>         t1.Wait();
>         t2.Wait();
>         t3.Wait();
>         
>         sw.Stop();
>         Console.WriteLine("Main thread id " + Thread.CurrentThread.ManagedThreadId + " program execution took = " + (sw.ElapsedMilliseconds/1000.0) + " seconds");
>     }
> 
> Thread id 6
> Thread id 5
> Thread id 8
> Thread id 5
> Thread id 6
> Thread id 6
> Thread id 7
> Thread id 5
> Main thread id 1 program execution took = 3.01 seconds
> ```
> 
> ```c#
> static async Task sleep() {
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
> 
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
>    
>       // wait for 1 second
>       await Task.Delay(1000);
>       Console.WriteLine("Thread id " + Thread.CurrentThread.ManagedThreadId);
>     }
> 
>     static async Task SuperSleep() {
>         
>         Task t1 = sleep();
>         Task t2 = sleep();
>         Task t3 = sleep();
> 
>         Task combinedTask = Task.WhenAll(t1, t2, t3);
>         await combinedTask;
>     }
> 
>     static void Main()
>     {
>         Stopwatch sw = new Stopwatch();
>         sw.Start();
> 
>         Task superSleepTask = SuperSleep();
>         superSleepTask.Wait();
>         sw.Stop();
>         Console.WriteLine("Main thread id " + Thread.CurrentThread.ManagedThreadId + " program execution took = " + (sw.ElapsedMilliseconds/1000.0) + " seconds");
>     }
> 
> Thread id 5
> Thread id 7
> Thread id 6
> Thread id 5
> Thread id 7
> Thread id 6
> Thread id 8
> Thread id 6
> Thread id 7
> Main thread id 1 program execution took = 3.012 seconds
> ```

> [!note]+ Concurrency and Parallelism
> ![](images/fundamental-concept-02.png)

> [!note]+ Stateless and Stateful
> > [!note]+ **A stateless** system maintains no state of what happened in the past and performs its capabilities purely based on the inputs we provide to it.
> > ![](images/fundamental-concept-03.png)
> 
> > [!note]+ **Stateful** systems are responsible for maintaining and mutating a state. Their results depend on this state.
> > ![](images/fundamental-concept-04.png)
> 
> - Stateful systems are beneficial in real life because computers are much more capable than humans of storing and processing data.
> - Maintaining state involves additional complexity. For example, we must decide what’s the most efficient way to store and process it, how to perform back-ups, etc.
> - As a result, it’s usually wise to create an architecture that contains clear boundaries between stateless components (which perform business capabilities) and stateful components (which handle data)
> 
> Stateless distributed systems are much easier to design, build and scale, compared to stateful ones. The main reason for this is that we consider all the nodes (e.g., servers) of a stateless system identical. This makes it a lot easier for us to balance traffic between them, and scale by adding or removing servers. The main reason for this is that we consider all the nodes (e.g., servers) of a stateless system identical. This makes it a lot easier for us to balance traffic between them, and scale by adding or removing servers.
> 

> [!note]+ Heartbeat Protocol
> The heartbeat protocol is a way of identifying failures in distributed systems. Using this protocol, every node in a cluster periodically reports its health to a monitoring service.

> [!note]+ Why is WebSocket preferred over HTTP(S) protocol for client-server communication?
> HTTP(S) doesn’t keep the connection open for the servers to send frequent data to a client. With HTTP(S) protocol, a client constantly requests updates from the server, commonly called **polling**, which is resource intensive and causes latency. WebSocket maintains a persistent connection between the client and a server. This protocol transfers data to the client immediately whenever it becomes available. It provides a bidirectional connection used as a common solution to send asynchronous updates from a server to a client.

> [!note]+ Manage sensitive data - PII
> ![]()

> [!note]+ Disaster recovery
> ![](images/fundamental-concept-05.gif)

> [!note]+ Encoding Encrypt Token
> ![](images/fundamental-concept-01.png)

> [!note]+ Modularity
> Is a design technique for breaking down the functionalities of large software into smaller parts and allowing each part to communicate with others through standardized interfaces as needed. 
> 
> Benefits:
>     Reduces complexity when every module is designed to be isolated from other modules
>     Provides flexibility when design modules to be loosely coupled. Able to refactor or even replace a module in future
>     Allows to re-using modules across applications 

> [!note]+ Passing by reference/value
> Every language has to make a decision that is derived from the stack vs heap situation. Are variables passed to function by reference or value?
> 
> **Passing by value **means that the compiler **copies **the value of the variable and passes it to the function.
> 
> **Passing by reference **means that the pointer (the memory address of the actual value) is passed to the function.
> 
> **Passing by value**
> 
> - It’s safer because if a function modifies its argument it only has effect in that scope. The variable is not changed in the caller function.
> - On the other hand, it’s not suitable for modifying the original data in the caller if that’s what you need in a specific case.
> - It wastes memory since it makes a copy of every function argument.
> 
> **Passing by reference**
> 
> - It’s unsafe because if a function modifies its argument it has effect outside of its scope. The variable is changed in the caller function as well.
> - On the other hand, it’s suitable for modifying the original data in the caller if that’s what you need in a specific case.
> - It uses less memory since it passes pointers (integers) as function argument.

> [!note]+ Heartbeat
> A **heartbeat message** is a mechanism that helps us detect failures in a distributed system. If there’s a central server, all servers periodically send a heartbeat message to it to show that it’s 
> still alive and functioning. If there’s no central server, all servers randomly select a set of servers and send that set a heartbeat message every few seconds. This way, if there are no heartbeat messages receivedfor awhile, the system can suspect there might be a failure or a crash.

> [!note]+ Eventual Consistency
> Eventual consistency is a consistency model used in distributed systems, including blob stores, where updates to data are not immediately reflected across all nodes or replicas but are guaranteed to propagate and become consistent over time. In the context of blob stores, which are designed to store large amounts of unstructured data (e.g., images, videos, documents), eventual consistency means that when a binary large object (BLOB) is written or updated, it may take some time for all replicas or nodes in the distributed system to reflect the change. During this period, different clients might see different versions of the data (e.g., the old version or the new version) depending on which node they access.
> 
> This model prioritizes availability and partition tolerance (per the CAP theorem) over immediate consistency, making it suitable for systems where high availability and scalability are critical, and slight delays in data synchronization are tolerable. Blob stores like Amazon S3, Azure Blob Storage, or Google Cloud Storage often use eventual consistency for operations like object updates or deletions to ensure low-latency writes and high throughput, especially in globally distributed environments.
> 
> **How It Works in Blob Stores:**
> 
> - When a BLOB is uploaded or updated, the write operation is first applied to a subset of nodes or a primary node.
> - The system then asynchronously replicates the changes to other nodes or regions.
> - Until replication completes, some clients may retrieve the older version of the BLOB, while others see the updated version.
> - Eventually, all nodes converge to the same state, ensuring the latest version of the BLOB is universally accessible.
> 
> > [!note]+ **Scenario Where Eventual Consistency is Acceptable:**
> > Consider a **social media platform** that uses a blob store to store user-uploaded profile pictures. Here’s a detailed scenario:
> > 
> > - **Context:** The platform has millions of users globally, and profile pictures are stored as BLOBs in a distributed blob store. Users can upload new profile pictures at any time, and these images are served to other users viewing their profiles.
> > - **Operation:** A user uploads a new profile picture. The blob store accepts the upload and stores the new image on a primary node, but replication to other nodes (e.g., in different geographic regions) takes a few seconds or minutes due to network latency or system load.
> > - **Eventual Consistency in Action:** For a short period, some users viewing the profile might see the old picture (from a node that hasn’t yet received the update), while others see the new picture (from a node that has been updated). Over time, the blob store ensures all nodes have the new picture, achieving consistency.
> > - **Why It’s Acceptable:**
> >     - **Non-Critical Data:** A profile picture is not mission-critical data. A brief delay in showing the updated picture doesn’t significantly impact user experience or platform functionality.
> >     - **User Expectations:** Users generally tolerate minor delays in seeing updated profile pictures, especially if the platform is otherwise responsive.
> >     - **Scalability and Performance:** Eventual consistency allows the platform to handle high volumes of uploads and serve images quickly across the globe without requiring immediate synchronization, which could slow down the system or increase costs.
> >     - **Trade-Offs:** The platform prioritizes fast writes and availability (users can upload pictures without delay) over instantaneous consistency, aligning with the needs of a scalable, high-traffic application.

> [!note]+ Lazy<T>
> It is a type that provides lazy initialization, meaning that the actual value is only created when it is first accessed

> [!note]+ 202
> **CS fundamental 202 (Không còn 101 nữa  )**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/tcf/2/20/1f609.png)
> 
> Share chút về CS fundamental lụm lặt được mà có thể bị hỏi trong phỏng vấn :)) Mấy công ti from Asia thì tỉ lệ bị hỏi sâu là cao hơn theo kinh nghiệm cá nhân
> 
> **1. Process vs Thread, Scheduling**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Process vs thread khác nhau thế nào ở mức kernel?**(không chỉ nói “process có address space riêng” mà phải biết kernel struct như task_struct, context switch cost, TLB flush, v.v.)
> 
> - **Process vs thread khác nhau thế nào ở mức kernel?**(không chỉ nói “process có address space riêng” mà phải biết kernel struct như task_struct, context switch cost, TLB flush, v.v.)
> 
> **Kernel context switch hoạt động thế nào?**
> 
> - **Kernel context switch hoạt động thế nào?**
> 
> Những gì được save/restore?
> 
> - Những gì được save/restore?
> 
> Vì sao thread switch nhanh hơn process switch?
> 
> - Vì sao thread switch nhanh hơn process switch?
> 
> **Scheduling trong kernel (CFS–Completely Fair Scheduler)**
> 
> - **Scheduling trong kernel (CFS–Completely Fair Scheduler)**
> 
> Linux CFS phân bổ CPU dựa trên red-black tree thế nào?
> 
> - Linux CFS phân bổ CPU dựa trên red-black tree thế nào?
> 
> Ý nghĩa của vruntime là gì?
> 
> - Ý nghĩa của vruntime là gì?
> 
> **System call → từ user space sang kernel space cơ chế thế nào?**(traps, syscall table, mode switch cost)
> 
> - **System call → từ user space sang kernel space cơ chế thế nào?**(traps, syscall table, mode switch cost)
> 
> **2. Memory Management**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Virtual memory hoạt động thế nào?**
> 
> - **Virtual memory hoạt động thế nào?**
> 
> Tại sao backend engineer cần hiểu TLB (Translation Lookaside Buffer)?
> 
> - Tại sao backend engineer cần hiểu TLB (Translation Lookaside Buffer)?
> 
> Điều gì xảy ra khi cache miss trong TLB?
> 
> - Điều gì xảy ra khi cache miss trong TLB?
> 
> **Page table structure (x86_64 4-level page table)**
> 
> - **Page table structure (x86_64 4-level page table)**
> 
> Làm sao kernel map virtual → physical?
> 
> - Làm sao kernel map virtual → physical?
> 
> Huge pages có lợi ích gì cho database/cache servers?
> 
> - Huge pages có lợi ích gì cho database/cache servers?
> 
> **Demand paging & page fault**
> 
> - **Demand paging & page fault**
> 
> Một request backend access dữ liệu chưa có trong RAM thì kernel xử lý ra sao?
> 
> - Một request backend access dữ liệu chưa có trong RAM thì kernel xử lý ra sao?
> 
> **NUMA (Non-Uniform Memory Access)**
> 
> - **NUMA (Non-Uniform Memory Access)**
> 
> Tại sao ảnh hưởng performance của microservice chạy trên nhiều core socket?
> 
> - Tại sao ảnh hưởng performance của microservice chạy trên nhiều core socket?
> 
> **3. Concurrency & Synchronization**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Spinlock vs Mutex vs Semaphore trong kernel khác nhau thế nào?**
> 
> - **Spinlock vs Mutex vs Semaphore trong kernel khác nhau thế nào?**
> 
> Khi nào kernel dùng spinlock thay vì sleep?
> 
> - Khi nào kernel dùng spinlock thay vì sleep?
> 
> **Read-Copy-Update (RCU)**
> 
> - **Read-Copy-Update (RCU)**
> 
> Kernel dùng RCU để làm gì? Tại sao nó phù hợp cho read-heavy workloads?
> 
> - Kernel dùng RCU để làm gì? Tại sao nó phù hợp cho read-heavy workloads?
> 
> **Deadlock detection trong kernel**
> 
> - **Deadlock detection trong kernel**
> 
> Kernel có giải pháp gì khi 2 process giữ lock circular?
> 
> - Kernel có giải pháp gì khi 2 process giữ lock circular?
> 
> **4. I/O and Storage**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Blocking vs Non-blocking vs Async I/O (AIO, io_uring)**
> 
> - **Blocking vs Non-blocking vs Async I/O (AIO, io_uring)**
> 
> Kernel xử lý syscalls như epoll, io_uring thế nào?
> 
> - Kernel xử lý syscalls như epoll, io_uring thế nào?
> 
> **Page cache trong Linux kernel**
> 
> - **Page cache trong Linux kernel**
> 
> Khi backend đọc file hoặc DB, kernel cache dữ liệu ở đâu?
> 
> - Khi backend đọc file hoặc DB, kernel cache dữ liệu ở đâu?
> 
> Write-back vs Write-through strategy.
> 
> - Write-back vs Write-through strategy.
> 
> **Disk scheduling (CFQ, Deadline, Noop)**
> 
> - **Disk scheduling (CFQ, Deadline, Noop)**
> 
> Ảnh hưởng đến DB/Log service ra sao?
> 
> - Ảnh hưởng đến DB/Log service ra sao?
> 
> **5. Networking (backend-critical)**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Socket API thực sự map xuống kernel như thế nào?**
> 
> - **Socket API thực sự map xuống kernel như thế nào?**
> 
> socket(), bind(), listen(), accept() đi qua kernel ra sao?
> 
> - socket(), bind(), listen(), accept() đi qua kernel ra sao?
> 
> **Zero-copy networking**
> 
> - **Zero-copy networking**
> 
> sendfile(), splice(), mmap() giảm copy giữa user/kernel thế nào?
> 
> - sendfile(), splice(), mmap() giảm copy giữa user/kernel thế nào?
> 
> **TCP stack trong kernel**
> 
> - **TCP stack trong kernel**
> 
> Kernel quản lý TCP state machine (SYN, ESTABLISHED, FIN) ở đâu?
> 
> - Kernel quản lý TCP state machine (SYN, ESTABLISHED, FIN) ở đâu?
> 
> Nhiều connection (ephemeral ports, TIME_WAIT) được cleanup thế nào?
> 
> - Nhiều connection (ephemeral ports, TIME_WAIT) được cleanup thế nào?
> 
> **Interrupt vs Polling** trong network driver
> 
> - **Interrupt vs Polling** trong network driver
> 
> Tại sao epoll/I/O uring tốt hơn busy polling?
> 
> - Tại sao epoll/I/O uring tốt hơn busy polling?
> 
> **6. Advanced Topics**
> 
> ![](https://static.xx.fbcdn.net/images/emoji.php/v9/t92/2/16/1f539.png)
> 
> **Kernel space vs User space: tại sao tách biệt?**
> 
> - **Kernel space vs User space: tại sao tách biệt?**
> 
> **Signals**: Cơ chế signal delivery trong kernel (e.g., SIGKILL vs SIGTERM)
> 
> - **Signals**: Cơ chế signal delivery trong kernel (e.g., SIGKILL vs SIGTERM)
> 
> **cgroups & namespaces**: cách kernel isolation làm nền tảng cho Docker/K8s
> 
> - **cgroups & namespaces**: cách kernel isolation làm nền tảng cho Docker/K8s
> 
> **Huge QPS case**:
> 
> - **Huge QPS case**:
> 
> Khi 1M concurrent connections, bottleneck kernel nằm ở đâu?
> 
> - Khi 1M concurrent connections, bottleneck kernel nằm ở đâu?
> 
> Tuning sysctl (somaxconn, tcp_tw_reuse, net.core.somaxconn) có ảnh hưởng thế nào?
> 
> - Tuning sysctl (somaxconn, tcp_tw_reuse, net.core.somaxconn) có ảnh hưởng thế nào?