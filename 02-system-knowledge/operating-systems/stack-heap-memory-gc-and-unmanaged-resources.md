---
---
# stack-heap-memory-gc-and-unmanaged-resources

There’s a significant difference in how value and reference types are stored in memory. 

When we create a value-type variable, the value behind the variable is stored on the method stack. When the method returns (finishes running), the stack is cleared.

Reference-type variables are also stored on the stack, but the variable contains the memory address of the region in the heap where the object is actually stored.

When a method finishes running, reference-type variables are also immediately deleted, but the objects these variables were pointing to aren’t cleared instantly. They’re deleted automatically some time later by the garbage collector.

> [!note]+ Thread memory
> In a **multithreaded application**, memory is typically divided into **stack memory** and **heap memory**, and these are managed differently for each thread and across threads.
> 
> > [!note]+ **Thread-Specific Memory: The Stack**
> > Each **thread** in .NET has its own **stack**, and this stack is used for storing:
> > 
> > - **Local variables**: Variables declared within methods (such as `int x = 5;`).
> > - **Method call frames**: The details of function calls (return address, method parameters, etc.).
> > - **Control flow information**: Data related to execution (e.g., where to return after a function call).
> > 
> > **Key Characteristics of Stack Memory in Threads**:
> > 
> > - **Private to each thread**: Every thread has its own stack. When a thread is created, it is assigned a dedicated portion of memory for its stack.
> > - **Limited size**: The stack size is fixed (though it can be adjusted at thread creation time). If a thread exceeds its stack size (e.g., by too many recursive function calls), it results in a **stack overflow**.
> > - **Fast and automatic**: Stack memory is allocated and deallocated automatically. As functions are called, new frames are pushed onto the stack, and as functions return, those frames are popped off.
> > 
> > When a thread executes a method, the data associated with that method (local variables, parameters) is stored in the thread’s **stack**. The stack is organized in a **LIFO (Last In, First Out)** order, meaning that the last function called will be the first to return.
> 
> > [!note]+ **Shared Memory: The Heap**
> > **Heap memory** is shared across all threads in a process. It is used for storing **reference types** such as `class` objects, arrays, and delegates. The heap is not thread-specific, meaning that all threads in a process can access and modify objects stored in the heap.
> > 
> > **Key Characteristics of Heap Memory**:
> > 
> > - **Shared among all threads**: All threads have access to the heap. This allows multiple threads to access and modify the same object, which can lead to concurrency issues if proper synchronization is not used.
> > - **Dynamic size**: The heap can grow as needed (until system memory is exhausted). Memory is allocated dynamically using the `new` keyword in C#, and deallocated automatically by the **garbage collector** (GC) when objects are no longer in use.
> > - **Garbage collection**: The memory on the heap is managed by the **garbage collector**. The GC periodically checks for objects that are no longer referenced and frees their memory to prevent memory leaks.

> [!note]+ Stack memory
> The **stack** is used primarily for storing **value types** (such as `int`, `float`, `struct`, etc.), method call information, and local variables. It's the region of memory where each thread keeps track of its execution state.
> 
> One important property of the stack is that it is very fast to allocate and deallocate memory from it. This is because the stack has a fixed size and the memory is allocated and deallocated in a last-in, first-out manner.
> 
> However, the stack has a limited size and can only store a finite amount of data. If the stack grows too large, it can cause a stack overflow, which can lead to a crash or other unpredictable behavior.
> 
> Each time a function is called, a new block of memory is allocated on the stack for that function’s local variables and parameters. When the function returns, this block of memory is deallocated and the stack pointer moves back to the previous function’s block of memory.
> 
> Each thread has its own stack
> 
> ### Key Characteristics of Stack Memory in .NET:
> 
> - **Automatic memory management**: The stack operates in a **Last In, First Out (LIFO)** manner. When a method is called, a "stack frame" is pushed onto the stack to hold local variables, and when the method finishes, the frame is popped off.
> - **Thread-specific**: Each thread gets its own stack. This is why each thread in a .NET application can independently execute its methods with its own local variables. Each thread has its own stack with a fixed sized
> - **Fixed size**: The stack size is usually limited, and exceeding it (e.g., by deep recursion or too many local variables) will lead to a **StackOverflowException**.
> - **Fast access**: Accessing stack memory is faster because it’s tightly controlled by the runtime, and the memory layout is contiguous (local variables are placed one after the other).
> 
> ```c#
> public void DoWork()
> {
>     int x = 10;          // Local variable on the stack
>     MyStruct myStruct = new MyStruct();  // Struct (value type) on the stack
>     // More code...
> }
> 
> public struct MyStruct
> {
>     public int Field;
> }
> The variable x is a value type (int) and will be stored on the stack.
> myStruct is an instance of a struct, which is a value type, so it also resides on the stack.
> ```
> 
> ### Stack and Value Types:
> 
> - **Value Types**: Types like `int`, `double`, `char`, and `struct` are stored on the stack by default. When a value type is declared, it is placed directly in the stack frame of the calling method.

> [!note]+ Heap memory
> The **heap** is used to store **reference types** (such as classes, arrays, and delegates). The heap is more flexible and can grow and shrink as needed, and memory allocation is managed by the garbage collector (GC).
> 
> When an object is no longer needed, it is the responsibility of the garbage collector to deallocate the memory and reclaim it for future use.
> 
> The heap is a more flexible region of memory than the stack, but it is also slower to allocate and deallocate memory from. This is because the heap has no fixed size and the garbage collector must constantly monitor and manage the memory being used.
> 
> ### Key Characteristics of Heap Memory in .NET:
> 
> - **Garbage-collected**: The memory allocated in the heap is managed by the **garbage collector**. The GC automatically tracks objects that are no longer in use and reclaims the memory to prevent memory leaks.
> - **Shared across threads**: All threads in a process have access to the same heap. This means any object (e.g., an instance of a `class`) created on the heap can be accessed and modified by multiple threads, which requires synchronization if shared state is involved.
> - **Dynamic memory**: The heap allows for dynamic memory allocation, meaning that objects can be created at runtime using `new` or `Array.CreateInstance()`, and their lifetime is managed by the GC.
> - **Slower access**: Access to heap memory is generally slower than stack memory because of the overhead of managing dynamic memory allocation and garbage collection.
> ```c#
> public class MyClass
> {
>     public int Value;
> }
> 
> public void DoWork()
> {
>     MyClass obj = new MyClass();  // Object stored on the heap
>     obj.Value = 10;               // Accessing a field on the heap object
>     // More code...
> }
> MyClass is a reference type, so the object obj is stored in the heap, while the reference (i.e., the memory address pointing to the object) is stored on the stack.
> The Value field is a member of the object stored on the heap.
> ```
>     **Reference Types**: Types like `class`, `array`, `delegate`, and `string` are reference types in .NET, and they are always stored on the heap. When you create an object with `new`, it is allocated on the heap.
> ![](images/stack-heap-memory-gc-and-unmanaged-resources-02.png)

> [!note]+ Example
> ```c#
> object obj; // Stack: Space for pointer (null). Heap: no allocation yet
> obj = new object(); // Heap: Allocate memory for object. Stack: Store the address
> object newObj = obj; //Heap: no allocaiton. Stack: New pointer to the same heap object
> 
> //scope
> {
> 	object obj = new object();
> 	//scope end. Stack reference 'obj' is poped
> 	// Heap object remains until GC
> }
> 
> //Performance
> //Value type array
> struct Point{}
> var points = new Point[100]
> Stack            Heap
> point =>>>>>>> x1|y1|x2|y2
> //Reference type array
> class Point{}
> var points = new Point[100]
> Stack            Heap
> points =>>>>>>> ref =>>>>> class 1
> 								 ref =>>>>> class 2
> ```

> [!note]+ Compare Stack and Heap
>  With reference type, it internally creates a pointer on the stack memory, and the actual object is stored in a different memory location called Heap memory. The Heap Memory location does not track running memory. Heap is used for dynamic memory allocation.
> 
> The reference pointers are allocated on the stack. The statement, **SomeClass cls1,** does not allocate any memory for an instance of **SomeClass.** It only allocates a variable with the name cls1 in the stack and sets its value to null. When it hits the new keyword, it allocates memory in the heap.
> 
> ![](images/stack-heap-memory-gc-and-unmanaged-resources-03.png)
> 
> ![](images/stack-heap-memory-gc-and-unmanaged-resources-01.png)
> 
> | **Aspect** | **Stack** | **Heap** |
> | --- | --- | --- |
> | **Memory Allocation** | Fast, automatic (LIFO)<br>Memory is allocated when a method is called and deallocated when it returns | Slower, requires garbage collection<br>Objects are allocated when the new keyword is used |
> | **Types Stored** | Value types (`int`, `struct`, etc.) | Reference types (`class`, `array`, etc.) |
> | **Lifetime** | Tied to method calls (scope of local variables) | Managed by the garbage collector (GC)<br>Have a lifetime determined by their references |
> | **Thread-specific** | Yes, each thread has its own stack | No, shared among all threads in the process |
> | **Memory Size** | Fixed, small (can lead to `StackOverflow`) | Dynamic, potentially large, limited by system memory |
> | **Access Speed** | Very fast | Slower (due to garbage collection) |

> [!note]+ Garbage collector
> When there are no references pointing to an object, this object is considered an **orphan**. It’s the garbage collector’s job to clear memory areas that aren’t referenced by the application. The garbage collector doesn’t run every time a reference is deleted from the stack. The CLR launches the garbage collector only when necessary (for instance, when the app is running out of memory).

> [!note]+ Finalizer
> These unmanaged objects access the operating system APIs. The garbage collector can handle managed objects, but it doesn’t know how to dispose of unmanaged resources. In these cases, we must implement the cleanup means by ourselves.
> 
> The release of unmanaged resources implies the implementation of one of two mechanisms: creation of a destructor or implementation of the `IDisposable` interface
> 
> ```c#
> class Car
> {
>     // Constructor
>     public Car()
>     {
>     }
> 
>     // Destructor
>     ~Car()
>     {
>         // Instructions to release unmanaged resources
>     }
>     //When compiled, our ~Car() destructor is converted to a code similar to the following:
>     //The garbage collector calls the Finalize() method when removing 
>     //the object from memory. 
>     //We can’t override the Finalize() method manually, 
>     //so we must create a destructor instead. 
>     //The Finalize() method is defined in the System.Object class.
>     protected override void Finalize()
> 	{
> 	    try
> 	    {
> 	        // Instructions to release unmanaged resources
> 	    }
> 	    finally
> 	    {
> 	        base.Finalize();
> 	    }
> 		} 
> }
> ```

> [!note]+ Disposable
> The goal of the `IDisposable` interface is to provide a uniform way to work with objects that interact with unmanaged resources (like files, database connections, and so on). The `IDisposable` interface declares a single `Dispose()` method, in which unmanaged resources must be released:
> 
> ```c#
> // Implement the IDisposable interface
>     public class Course : IDisposable
>     {
>         public string Title { get; set; }
> 
>         ~Course()
>         {
>             Console.WriteLine($"Course object with title {Title} claimed by the garbage collector.");
>         }
> 
>         // We implement this method
>         
>         public void Dispose()
>         {
>             Console.WriteLine("Releasing unmanaged resources...");
>             //For demonstration purposes, 
>             //our Dispose() implementation only holds one Console.WriteLine() statement. 
>             //In real apps, the Dispose() method must contain logic that safely clears the resources used by the object (open file, database connection).
>         }
>     }
> ```
> 
> The execution never reaches the `Dispose()` method. Resources wouldn’t be released, which might lead to memory leaks or the resource being blocked for other applications until we restart our system.
> 
> We’ve considered two approaches to working with unmanaged resources: through destructors and through the `IDisposable` interface. On the one hand, there’s a destructor that may never be executed by the garbage collector. On the other hand, there’s the `Dispose()` method that we might forget to call.
> 
> It’s impossible to completely eliminate human error, but we can combine the usage of both the destructor and the `IDisposable` interface. There’s a pattern to achieving this that’s suggested by Microsoft:
> 
> ```c#
> public class Course : IDisposable
>     {
>         // The field will store whether or not the object was disposed
>         private bool disposed = false;
> 
>         public string Title { get; set; }
> 
>         public void Dispose()
>         {
>             // In this method, we will release both managed and unmanaged resources
>             Dispose(true);
> 
>             // We instruct the garbage collector not to call the destructor,
>             // because we already handled both managed and unmanaged resources
>             GC.SuppressFinalize(this);
>         }
> 
>         // The overload of the Dispose() method
>         // disposing parameter determines whether or not managed resources must be released
>         protected virtual void Dispose(bool disposing)
>         {
>             // If the object is already disposed, nothing to do
>             if (disposed)
>             {
>                 return;
>             }
> 
>             if (disposing)
>             {
>                 // Release managed resources (links to other internal objects, for instance)
>                 Console.WriteLine("Releasing managed resources.");
>             }
> 
>             // Release unmanaged resources
>             Console.WriteLine("Releasing unmanaged resources.");
> 
>             // Set the disposed flag to true
>             disposed = true;
>         }
> 
>         ~Course()
>         {
>             // Inside the destructor, we call Dispose(false),
>             // because we do not want to release managed resources.
>             // The reason is that, by the time the garbage collector calls the destructor,
>             // they may have been already released
>             Dispose(false);
>         }
>     }
> ```
> 
> The cleanup logic is implemented by the overloaded version of the `Dispose()` method. If the `disposing` parameter is set to `true`, then this method is called from the public `Dispose()` method. If `false`, then it’s called from the destructor. When the destructor is called, the `disposing` parameter is set to `false` to avoid cleaning managed resources because we can’t be sure they’re still in memory. In this case, it remains to rely on the destructors of those managed objects. Unmanaged resources are released, indifferent to the value of `disposing`.
> 
> Microsoft’s suggested approach adds a fallback in case we forget to call the `Dispose()` method. Potential memory leaks are still possible if the `Dispose()` method isn’t called explicitly, because the garbage collector might not manage to call the destructor due to app termination.
> 

> [!note]+ Shared resources
> > [!note]+ Memory based
> > - Heap memory
> > - Static variables
> > - Global variables
> 
> > [!note]+ System resources
> > - Files
> > - Network connections
> > - Database connections

> [!note]+ Recommendation
> - We must create a destructor only when the type needs it. The `Finalize()` method severely impacts application performance and shouldn’t be used unless there’s mandatory cleanup.
> - If we call the `Dispose()` method, we need to ensure that `Finalize()` isn’t called. To achieve this, we can use the `GC.SuppressFinalize()` method.
> - If we derive from a class that implements the `IDisposable` interface, in our overridden version, we also need to call the base version:
> ```c#
> protected override void Dispose(bool disposing)
> {
>     ...
>     base.Dispose(disposing)
> }
> 
> ```
> - Consider using Microsoft’s suggested approach.

> [!note]+ Automatic disposing
> ```c#
> using(var course = new Course() { ".NET Fundamentals" })
> {
>     // Use the object
> } // Dispose() called automatically when this ending curly brace is reached
> ```
> 
> The `using` construct wraps a block of code that creates an object of some type that implements the `IDisposable` interface. The object’s `Dispose()` method is called automatically when the code block is completed.
> 
> > We can’t use the `using` block with any arbitrary object. It must implement the `IDisposable` interface.

> [!note]+ Example with File
>  To open it, read it, write to it, or delete it, any programming language must ultimately settle with operating system calls. Because the operating system doesn’t run on top of the CLR, OS calls are considered unmanaged code. Therefore, we must dispose of objects that use such external calls appropriately
> 
> > [!note]+ How .NET works with file
> > A file is nothing but a sequence of bytes. Depending on the file format, this sequence is interpreted differently and the user sees a meaningful output. If we interpret an image as a text, then we get some gibberish output.
> > 
> > In .NET, a sequence of bytes is represented by the `Stream` class inside the `System.IO` namespace. It’s an abstract base class for all streams inside .NET. There are two main operations provided by streams:
> > 
> > - **Reading**: This represents the transfer of bytes from the external environment (file, network connection, keyboard) into the program. For instance, we can read from the stream and save everything as an array of bytes (`byte[]`).
> > - **Writing**: This represents the transference of bytes from the application to the external environment (from `byte[]` to a file, network connection, or an output device).
> > 
> > Depending on the source of a byte sequence, there are various `Stream` types in .NET. For network access, for example, we have `NetworkStream`, and for files, we have `FileStream`. In this lesson, we’re interested in the latter.