---
---
# asynchronous-programming

Asynchronous programming in .NET **allows a program to perform tasks without blocking the main thread,** enabling the program to remain responsive. This is particularly useful for tasks that might take some time, such as f**ile I/O operations, network requests, or any other long-running processes.**

Asynchronous* *programming* *is a means of parallel programming in which a unit of work runs separately from the main application thread and notifies the calling thread of its completion,* *failure* *or progress. An asynchronous program doesn’t wait for a task to complete before moving on to the next task.

Asynchronous execution doesn't necessarily execute code line by line, that is, instructions may not run in the sequence that they appear in the code. Async execution can invoke a method and move on to the next line of code without waiting for the invoked function to complete or receive its result. Usually, such methods return an entity sometimes called **future** or **promise** that is the representation of an in-progress computation. The program can query for the status of the computation via the returned future or promise and retrieve the result once completed. Another pattern is to pass a callback function to the asynchronous function call, which is invoked with the results when the asynchronous function is done processing. Asynchronous programming is an excellent choice for applications that do extensive network or disk I/O and spend most of their time waiting. As an example, Javascript enables concurrency using AJAX library's asynchronous method calls. In non-threaded environments, asynchronous programming provides an alternative to threads in order to achieve concurrency and fall under the cooperative multitasking model.

> [!note]+ Task
> A task is a unit of work that can be executed asynchronously on a separate thread. It resembles a thread but is actually at a higher level.
> 
> Basically, when a method is marked as a Task, the thread pool will allocate an available thread to complete it.
> 
> Upon completion, the thread goes back to the threadpool to pick-up new tasks.
> 
> A `Task` already represents an asynchronous operation.
> 
> The `await` keyword is only used to asynchronously wait for a task to complete and to capture its result or handle any exceptions that may occur.
> 

> [!note]+ Async Works on I/O Bound, Not CPU-Bound, Tasks
> Because asynchronous programming is about tasks, we need to specify what kinds of tasks benefit from using it. Such tasks are said to be *I/O-bound*, so as to differentiate them from *CPU-bound* tasks.
> 
> CPU-bound tasks are tasks which rely on the computation speed of the machine to execute quickly, such as complex mathematical calculations. Said computations will occupy the processor's time, and while they are being executed the processor does not need to wait for any other inputs. These kinds of tasks do not benefit from asynchronous programming.
> 
> I/O-bound tasks are those that require a response from outside sources. Such outside sources might include a database, a service, a REST API, or others. When making calls to these sources, the processor often has to "wait" for them to respond.
> 
> In a "normal" environment (i.e. a synchronous one) the thread executing the code will just sit and wait for the outside source to respond after having called it. Asynchronous programming allows the thread to leave a "marker" at the point where it would normally have to wait so that a thread can return to that point at a later time, when the outside source will have responded. (It is this marker which includes the SynchronizationContext from earlier.)
> 
> Asynchronous programming provides zero benefits to CPU-bound tasks; there's no "waiting" involved.

> [!note]+ Recognize CPU-bound and I/O-bound work
> - Will your code be "waiting" for some sort of **out-of-process operation**, such as data from a database, network or file-system? If the answer is "Yes", then it is I/O bound work.
> - Will your code be performing some sort of** in-process operation**, such as an expensive computation? If the answer is "Yes", then it is CPU bound work.
> 
> > [!note]+ CPU bound
> > Programs which are compute-intensive, i.e. where the program execution requires very high utilization of the CPU (close to 100%), are called CPU bound programs. Such programs primarily depend upon improving CPU speed to decrease program completion time.
> > 
> > If a CPU bound program is provided a more powerful CPU it can potentially complete faster. Eventually, there is a limit on how powerful a single CPU can be. At this point, the recourse is to harness the computing power of multiple CPUs and structure your program code in a way that can take advantage of the multiple CPU units available. Say we are trying to sum up the first 1 million natural numbers. A single-threaded program would sum in a single loop from 1 to 1000000. To cut down on execution time, we can create two threads and divide the range into two halves. The first thread sums up the numbers from 1 to 500000 and the second sums up the numbers from 500001 to 1000000. If there are two processors available on the machine, then each thread can independently run on a single CPU in parallel. In the end, we sum up the results from the two threads to get the final result. Theoretically, the multithreaded program should finish in half the time that it takes for the single-threaded program. However, there will be a slight overhead of creating the two threads and merging the results from the two threads.
> 
> > [!note]+ I/O Bound
> > I/O bound programs are the opposite of CPU bound programs. Such programs spend most of their time waiting for input or output operations to complete while the CPU sits idle. I/O operations can consist of operations that write or read from main memory or network interfaces. Because the CPU and main memory are physically separate, a data bus exists between the two to transfer bits to and fro. Similarly, data needs to be moved between network interfaces and CPU/memory. Even though the physical distances are tiny, the time taken to move the data across is long enough for several thousand CPU cycles to go to waste. This is why I/O bound programs would show relatively lower CPU utilization than CPU bound programs.

> [!note]+ Example and explanation
> ```c#
> public async Task<int> GetMessageLengthAsync()
> {
>     Task<string> stringTask = GetTimeTakingMessageAsync(); // calls a long running operation
>     DoIndependentWork(); // does some independent work meanwhile
>     string message = await stringTask; // suspends & awaits the result
>     int length = message.Length; // once done, does some work on the awaited result
>     return length; // then returns the final int result to the caller
> }
> 
> private async Task<string> GetTimeTakingMessageAsync()
> {
>     await Task.Delay(3000);
>     return "Some message";
> }
> 
> private void DoIndependentWork()
> {
>     Console.WriteLine("Doing some synchronous work.");
> }
> ```
> 
> ![](images/asynchronous-programming-01.png)
> 
> 1. First an external method, say **CallingMethod()** calls our **GetMessageLengthAsync()** method. Let's call the thread that makes this call as the **main thread** (the green lines).
> 2. **GetMessageLengthAsync()** makes a call to another async method on the same thread, just like any normal code execution.
> 3. The **GetTimeTakingMessageAsync()** method being an async method, returns control immediately to its caller (GetMessageLengthAsync), leaving the work of getting message to be done in background.
> 4. **GetMessageLengthAsync()** continues its execution normally and makes a call to a method called **DoIndependentWork()** that does not depend on the message result from **GetTimeTakingMessageAsync()**. This is called synchronously on the main thread.
> 5. After **DoIndependentWork()** completes, control of execution comes back to **GetMessageLengthAsync()**.
> 6. The execution hits the line with the **await **keyword, which instructs the method to wait **asynchronously (not block)** for the message. At await, the main thread suspends the work on this method, and returns to **CallingMethod()** where it is free to do other stuff. Just before this, CLR captures what is called the **synchronization context** (more on that on another part of the series).
> 7. At a later point of time, when the message is fully received, the continuation of the rest of the code is invoked after the await keyword on **GetMessageLengthAsync()**. Depending on the captured context, the rest of the code might run on the same main thread, or another thread.
> 8. Finally, the rest of the code is executed and upon completion the final result is returned to **CallingMethod()**.
> 
> ```c#
> using System;
> using System.Net.Http;
> using System.Threading.Tasks;
> 
> namespace IOBoundOperation
> {
>     class Program
>     {
>         static async Task Main()
>         {
>             Console.WriteLine($"Thread {Environment.CurrentManagedThreadId} starts execution of {nameof(Main)}.");
> 
>             var resultTask = GetFirstCharactersAsync("http://www.dotnetfoundation.org", 10);
> 
>             for (var i = 0; i < 10; i++)
>             {
>                 Console.WriteLine($"Doing random work on thread {Environment.CurrentManagedThreadId} in {nameof(Main)}.");
>             }
> 
>             var result = await resultTask;
> 
>             Console.WriteLine($"Thread {Environment.CurrentManagedThreadId} result in {nameof(Main)}: {result}");
> 
>             Console.ReadLine();
>         }
> 
>         private static async Task<string> GetFirstCharactersAsync(string url, int count)
>         {
>             Console.WriteLine($"Thread {Environment.CurrentManagedThreadId} starts execution of {nameof(GetFirstCharactersAsync)}.");
> 
>             // Execution is synchronous here
>             using var client = new HttpClient();
> 
>             var pageTask = client.GetStringAsync(url);
> 
>             // Try to change here the value from 10 -> 10000 to see how the await pageTask 
>             // below will run synchronously as the Task will have already been completed.
>             for (var i = 0; i < 10; i++)
>             {
>                 Console.WriteLine($"Doing random work on thread {Environment.CurrentManagedThreadId} in {nameof(GetFirstCharactersAsync)}.");
>             }
> 
>             // Execution of GetFirstCharactersAsync() is yielded to the caller here
>             // GetStringAsync returns a Task<string>, which is *awaited*
>             var page = await pageTask;
> 
>             Console.WriteLine($"Thread {Environment.CurrentManagedThreadId} resumes execution of {nameof(GetFirstCharactersAsync)} when the client.GetStringAsync task completes.");
> 
>             // Execution resumes when the client.GetStringAsync task completes,
>             // becoming synchronous again.
>             return count > page.Length ? 
>                 page : page[..count];
>         }
>     }
> }
> ```
> 
> ![](images/asynchronous-programming-02.png)

> [!note]+ Await
> **Await from the developer's perspective**, means that the developer can provide other work for the original thread to do while awaiting some long-running operation. The fact that await frees the thread up to do other things, in case there is a GUI, means that **the UI thread can remain responsive to additional user actions and input**. Even if there is no GUI, for example in the case of ASP.NET, freeing up a thread potentially means **greater scalability, allowing a single server to handle more requests concurrently**.
> 
> **Await from the perspective of the calling method**, means that await doesn't block and this non-blocking behavior **returns control immediately to the calling method**.
> 
> The `async` and `await` keywords are fundamental to asynchronous programming with tasks. The `async` keyword marks a method as asynchronous, indicating that it may contain asynchronous operations. The `await` keyword is used to suspend the execution of an asynchronous method until the asynchronous operation completes. Asynchronous methods enable non-blocking I/O operations, allowing the main thread to remain responsive while asynchronous operations are in progress. This improves the overall responsiveness of the application.
> 

> [!note]+ Task and ValueTask
> `Task` an object is created on the heap memory. This object contains the state of our code segment that runs either synchronously or asynchronously and will complete eventually. The different states(such as completed, canceled, and failed) of `Task` are accessible using different properties.
> 
> Similar to `Task, ValueTask` helps us to manage the status of future completing code. **But unlike** `Task`, `ValueTask` **is of type** `struct` **which creates a fundamental difference in the way memory is allocated for** `Task` **and** `ValueTask`.
> 
> When should you use **ValueTask**?
> 
> - When your method often returns immediately without waiting
> - When you're dealing with lots of small, fast operations
> - When you're building high-performance systems
> - Benefits of `ValueTask` over `Task` are results of it being a `struct` type. `structs` are stored on the stack rather than the heap, and they are automatically cleaned up when they go out of scope. As a result, `ValueTask` significantly reduces the memory pressure on the garbage collector. Moreover, in a scenario where the hot path in our code executes synchronously, it is better to use `ValueTask` instead of `Task`. The **hot path is a section of our code that executes frequently**.