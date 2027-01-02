# **Lesson 021 — CPU, Instructions, Cores and Hardware Threads**

# **1. Context and Motivation**

In Phase 02, we learned to mathematically model and measure system performance using latency, throughput, concurrency, utilization, probability, queueing theory and benchmarking.

We now begin Phase 03 — **Computer Architecture, OS and Runtime**.

Instead of treating computing infrastructure as a black box, we will investigate what actually happens inside it.

Consider a banking transfer request:

```http
POST /api/transfers

{
    "sourceAccount": "ACC001",
    "destinationAccount": "ACC002",
    "amount": 1000.00,
    "currency": "SGD"
}
```

When the application processes this request, the CPU executes machine instructions to:

- Parse JSON.
- Validate request parameters.
- Authenticate the caller.
- Verify cryptographic signatures.
- Execute business rules.
- Calculate monetary amounts.
- Allocate and access objects.
- Prepare database commands.
- Serialize the response.

Even an apparently simple C# statement:

```csharp
decimal remainingBalance = balance - amount;
```

may translate into multiple machine instructions, depending on the data representation, compiler, runtime and processor architecture.

The CPU is one of the foundational execution resources of practically every software system.

## **1.1 From system design to hardware execution**

Business operation: TransfermoneyApplication code: C# orPythonCompiler or interpreterMachine instructionsCPU instruction executionRegisters and execution unitsCPU caches and mainmemoryCPU cycles and servicedemandApplication latency andthroughputInfrastructure capacity andarchitecture

Understanding this relationship allows us to explain:

- Why adding more threads sometimes makes an application slower.
- Why two 3 GHz CPUs can have significantly different performance.
- Why 16 logical processors are not necessarily equivalent to 16 physical cores.
- Why asynchronous programming does not eliminate CPU bottlenecks.
- Why certain code patterns produce higher CPU utilization.
- Why branch prediction, vectorization and instruction dependencies affect throughput.
- Why cloud vCPU counts should not be treated as universal performance units.

# **2. Prerequisites and Learning Objectives**

## **2.1 Relationship to previous lessons**

| Previous concept | Application in CPU architecture                  |
| ---------------- | ------------------------------------------------ |
| Time and units   | CPU clock periods and instruction timing         |
| Latency          | Time required to execute instructions            |
| Throughput       | Instructions and operations completed per second |
| Concurrency      | Hardware threads and instruction overlap         |
| Parallelism      | Multiple cores and execution units               |
| Utilization      | CPU busy time and resource occupancy             |
| Statistics       | Variable instruction and request execution times |
| Tail latency     | CPU contention and scheduling delays             |
| Queueing theory  | Runnable tasks competing for processors          |
| Benchmarking     | Measuring CPU performance correctly              |

## **2.2 Learning objectives**

By the end of this lesson, you will understand:

1. How a computer represents and executes programs.
2. The difference between instruction set architecture and microarchitecture.
3. How CPU registers, ALUs and control units operate.
4. How instruction pipelines improve throughput.
5. Why data dependencies and branches create stalls.
6. How modern processors execute instructions out of order.
7. How superscalar execution and SIMD achieve different kinds of parallelism.
8. The relationship between physical cores, logical processors and application threads.
9. How to calculate CPU execution time using frequency, CPI and IPC.
10. How to measure CPU service demand and infrastructure capacity.
11. How CPU behavior affects enterprise banking workloads.
12. How to investigate CPU performance using controlled experiments.

# **3. Terminology and Computer Architecture Foundations**

## **3.1 What is a computer?**

A computer is a programmable machine that receives inputs, executes instructions, manipulates data and produces outputs.

At a fundamental level:

\\[ \text{Computer behavior} = \text{Program} + \text{Input data} + \text{Machine state} \\]

Its primary hardware components include:

| Component                | Responsibility                                |
| ------------------------ | --------------------------------------------- |
| CPU                      | Execute instructions                          |
| Main memory (RAM)        | Hold active programs and data                 |
| Storage                  | Persist data                                  |
| Input/output controllers | Communicate with external devices             |
| Interconnect             | Transfer information between components       |
| Clock                    | Coordinate time-dependent hardware operations |

## **3.2 Von Neumann architecture**

The classical Von Neumann architecture uses a stored-program model in which program instructions and data reside in a common addressable memory.

Conceptual stored-program computer. Modern processors use substantially more sophisticated interconnects and cache hierarchies.

The key idea is that a program is itself stored as binary data in memory. The CPU retrieves that binary representation and interprets it as instructions.

## **3.3 Von Neumann versus Harvard architecture**

| Characteristic                           | Von Neumann               | Harvard                                |
| ---------------------------------------- | ------------------------- | -------------------------------------- |
| Instruction and data memory              | Shared                    | Separate                               |
| Instruction/data pathways                | Conceptually shared       | Separate                               |
| Simultaneous instruction and data access | May compete               | Can occur independently                |
| Typical conceptual application           | General-purpose computing | Embedded and signal-processing systems |

Many modern general-purpose CPUs use a modified Harvard-like internal organization:

```plaintext
                CPU Core
              /          \
      L1 instruction    L1 data
          cache          cache
              \          /
              Unified L2
                   |
              Main memory
```

They have a unified program-visible memory address space but separate instruction and data caches at some levels.

We will investigate cache architecture in Lesson 022.

## **3.4 Instruction set architecture (ISA)**

An ISA is the architectural contract between executable software and a processor.

It specifies such properties as:

- Available machine instructions.
- Architectural registers.
- Data types and operand sizes.
- Memory addressing.
- Instruction encoding.
- Exception behavior.
- Privilege levels.
- Atomic operations.
- Architectural memory-ordering guarantees.

Examples include:

| ISA family | Typical systems                                   |
| ---------- | ------------------------------------------------- |
| x86-64     | General-purpose servers and desktop systems       |
| AArch64    | ARM-based servers and mobile devices              |
| RISC-V     | Embedded, research and general-purpose processors |

An executable compiled for one ISA cannot generally execute directly on another ISA without translation, emulation or recompilation.

## **3.5 Microarchitecture**

Microarchitecture is the hardware implementation of an ISA.

Two CPUs can support the same architectural instructions while having different internal designs.

| ISA                            | Microarchitecture                          |
| ------------------------------ | ------------------------------------------ |
| Defines what instructions mean | Determines how instructions execute        |
| Visible to executable software | Much of it is internal to the processor    |
| Registers and memory semantics | Physical register files and schedulers     |
| Instruction encoding           | Decoders and micro-operation generation    |
| Architectural correctness      | Pipelines, execution ports and speculation |

For example, two x86-64 processors may execute the same `ADD` instruction but have different:

- Clock frequencies.
- Pipeline depths.
- Execution port counts.
- Cache capacities.
- Branch predictors.
- Instruction throughput.
- Power consumption.

**ISA compatibility does not imply identical performance.**

## **3.6 RISC and CISC**

| Characteristic           | RISC design tradition                       | CISC design tradition                     |
| ------------------------ | ------------------------------------------- | ----------------------------------------- |
| Instruction organization | Generally simpler, regular instructions     | More varied instruction forms             |
| Encoding                 | Often regular or fixed-width base encodings | Frequently variable-length                |
| Memory access            | Usually explicit load/store operations      | May combine memory access with arithmetic |
| Examples                 | ARM, RISC-V                                 | x86                                       |

Modern implementations blur this distinction.

A complex architectural instruction may decode into simpler internal operations, while implementations of RISC ISAs can use highly sophisticated out-of-order execution engines.

It is incorrect to conclude that one ISA is automatically faster merely because its instructions appear simpler.

# **4. Mental Models: What a CPU Actually Does**

## **4.1 A CPU executes machine instructions, not source code**

Consider:

```csharp
int result = a + b;
```

A simplified translation might be:

```asm
mov eax, 10
mov ebx, 20
add eax, ebx
```

Here:

1. Load 10 into register `EAX`.
2. Load 20 into register `EBX`.
3. Add their values and place the result in `EAX`.

Final state:

```plaintext
EAX = 30
EBX = 20
```

Real compiler-generated assembly depends on optimization, calling conventions and surrounding code.

## **4.2 CPU as a state-transition machine**

Recall correctness and invariants from Lesson 007.

A processor executes instructions that transform machine state:

\\[ S\_{t+1}=\delta(S_t,I_t) \\]

Where:

- \\(S_t\\): current architectural state.
- \\(I_t\\): current instruction.
- \\(\delta\\): instruction transition function.
- \\(S\_{t+1}\\): resulting state.

For an addition:

\\[ R_3'=R_1+R_2 \\]

Other state updates may include:

- Status flags.
- Program counter.
- Architectural exceptions.

The correctness requirement is that a CPU must preserve the architectural meaning of the program, even when its internal execution order is more complicated.

## **4.3 Registers**

A register is a small, directly accessible storage location within the architectural execution model of a CPU.

Registers hold:

- Integer operands.
- Floating-point values.
- Memory addresses.
- Vector values.
- Instruction addresses.
- Processor status.

Examples of x86-64 architectural registers:

| Register              | Typical purpose                                         |
| --------------------- | ------------------------------------------------------- |
| `RAX`                 | General-purpose integer register; often function result |
| `RBX`                 | General-purpose register                                |
| `RCX`                 | General-purpose register, commonly used for counts      |
| `RDX`                 | General-purpose register                                |
| `RSP`                 | Stack pointer                                           |
| `RBP`                 | General-purpose register, sometimes frame pointer       |
| `RIP`                 | Instruction pointer                                     |
| `RFLAGS`              | Architectural status and control flags                  |
| `XMM` / `YMM` / `ZMM` | Vector registers, where supported                       |

Register names, widths and availability differ by ISA.

## **4.4 Program counter**

The program counter, or instruction pointer, identifies where instruction execution proceeds.

A simplified progression is:

```plaintext
Address      Instruction
0x1000       MOV
0x1005       ADD
0x1007       CMP
0x100A       JUMP
```

For a fixed sequential path:

\\[ PC\_{\text{next}}=PC\_{\text{current}}+\text{instruction length} \\]

Branches, function calls, returns and exceptions can change the next instruction address.

## **4.5 Stack pointer**

The stack pointer identifies the current stack position according to the ISA and calling convention.

A stack may contain:

- Function return addresses.
- Saved registers.
- Local variables.
- Temporary values.
- Function arguments, depending on the calling convention.

Not every local variable is stored on the stack. Optimizing compilers frequently retain values in registers or eliminate them entirely.

## **4.6 Arithmetic logic unit (ALU)**

An ALU performs operations such as:

- Addition and subtraction.
- Bitwise AND, OR and XOR.
- Shifts.
- Comparisons.

Multiplication, division, floating-point and vector operations may use specialized execution units.

Example: four-bit binary addition.

```plaintext
  0101   (5)
+ 0011   (3)
------
  1000   (8)
```

The CPU uses electrical logic circuits to perform these transformations.

### **Full-adder equations**

For input bits \\(A\\), \\(B\\) and carry-in \\(C\_{\text{in}}\\):

\\[ S=A\oplus B\oplus C\_{\text{in}} \\]

\\[ C\_{\text{out}}=(A\land B) \lor(C\_{\text{in}}\land(A\oplus B)) \\]

Real high-performance arithmetic circuits use various carry-propagation and parallelization techniques rather than necessarily chaining simple adders serially.

# **5. Mathematics and Formal CPU Performance Models**

## **5.1 CPU frequency and clock period**

CPU frequency describes the rate of clock cycles.

\\[ f=\frac{\text{cycles}}{\text{second}} \\]

For a 3 GHz processor:

\\[ f=3\times10^9\text{ cycles/s} \\]

The clock period is:

\\[ \boxed{T\_{\text{cycle}}=\frac{1}{f}} \\]

| CPU frequency | Clock period |
| ------------- | ------------ |
| 1 GHz         | 1 ns         |
| 2 GHz         | 0.5 ns       |
| 2.5 GHz       | 0.4 ns       |
| 3 GHz         | 0.333 ns     |
| 4 GHz         | 0.25 ns      |
| 5 GHz         | 0.2 ns       |

A clock cycle is not necessarily the time required to complete an instruction.

Some instructions require several cycles. Modern processors can also overlap instructions and retire multiple instructions in one cycle.

## **5.2 Cycles per instruction (CPI)**

Let:

- \\(C\\): measured processor cycles.
- \\(I\\): retired architectural instructions.

Then:

\\[ \boxed{CPI=\frac{C}{I}} \\]

Suppose a program retires 100 million instructions while consuming 150 million cycles.

\\[ CPI=\frac{150000000}{100000000}=1.5 \\]

A lower CPI indicates fewer cycles per retired instruction for that measured workload and measurement domain.

## **5.3 Instructions per cycle (IPC)**

\\[ \boxed{IPC=\frac{I}{C}} \\]

For the previous example:

\\[ IPC=\frac{100000000}{150000000}=0.667 \\]

For compatible measurements:

\\[ \boxed{IPC=\frac{1}{CPI}} \\]

| CPI  | IPC  |
| ---- | ---- |
| 4    | 0.25 |
| 2    | 0.50 |
| 1    | 1    |
| 0.5  | 2    |
| 0.25 | 4    |

IPC greater than one is possible because modern superscalar processors can process multiple instructions simultaneously.

When comparing different ISAs or compiler output, a greater IPC does not necessarily mean greater application performance. The number and kind of instructions required to perform the same business operation can differ.

## **5.4 Fundamental CPU execution-time equation**

We have:

\\[ C=I\times CPI \\]

And:

\\[ T\_{\text{CPU}}=\frac{C}{f} \\]

Combining:

\\[ \boxed{ T\_{\text{CPU}}= \frac{I\times CPI}{f} } \\]

Equivalent formulation:

\\[ \boxed{ T\_{\text{CPU}}= \frac{I}{IPC\times f} } \\]

This is the fundamental CPU performance equation for a consistent instruction/cycle measurement and effective clock frequency.

### **Three main optimization dimensions**

| Dimension         | Optimization objective                         |
| ----------------- | ---------------------------------------------- |
| Instruction count | Perform less work                              |
| CPI               | Execute existing instructions more efficiently |
| Frequency         | Reduce the duration of each clock cycle        |

These dimensions are related. Reducing instruction count can increase CPI, and raising frequency can change power consumption, memory-relative latency or sustained throughput.

## **5.5 Worked example**

Suppose an API request requires:

- 12 million retired instructions.
- CPI = 2.
- CPU frequency = 3 GHz.

\\[ T=\frac{12000000(2)}{3000000000} \\]

\\[ \boxed{T=8\text{ ms}} \\]

If we reduce CPI from 2 to 1.5:

\\[ T'=\frac{12000000(1.5)}{3000000000} \\]

\\[ T'=6\text{ ms} \\]

Performance improvement:

\\[ \frac{8-6}{8}=25\\% \\]

Speedup:

\\[ \frac{8}{6}=1.333 \\]

The same application logic can become faster without changing CPU frequency.

### **Interactive CPU execution-time calculator**

Retired instructions

12 million

Cycles per instruction

2.00

Effective CPU frequency

3.0 GHz

CPU execution time

# **8.000 ms**

Instructions per cycle

# **0.50**

Required CPU cycles

## **24.00 million**

Ideal single-core operation capacity

## **125.0 ops/s**

Analytical model assuming consistent frequency and measured CPI. It excludes additional waiting and external I/O.

## **5.6 Instruction latency versus instruction throughput**

Instruction latency describes how long it takes for the result of an instruction to become available to a dependent instruction.

Instruction throughput describes how frequently independent instructions of a particular type can begin or complete under suitable conditions.

Suppose a multiplication unit has:

- Latency: 3 cycles.
- Reciprocal throughput: 1 cycle per instruction.

Then a dependent sequence:

```plaintext
A = A × B
A = A × B
A = A × B
A = A × B
```

Requires approximately:

\\[ 4(3)=12\text{ cycles} \\]

But four independent multiplications can be pipelined:

```plaintext
A = A × X
B = B × Y
C = C × Z
D = D × W
```

The first instruction completes after three cycles, while the others can follow at one-cycle intervals.

\\[ T\approx3+(4-1)(1)=6\text{ cycles} \\]

This assumes a suitable pipelined execution unit and no other bottlenecks.

| Property         | Instruction latency                     | Instruction throughput                            |
| ---------------- | --------------------------------------- | ------------------------------------------------- |
| Primary question | How long until the result is available? | How frequently can independent work be processed? |
| Unit             | Cycles                                  | Instructions/cycle or cycles/instruction          |
| Main limitation  | Dependency chains                       | Execution resources                               |
| Analogy          | Service duration                        | Service capacity                                  |

This is the hardware-level version of the distinction we learned in Lessons 012 and 013.

# **6. Internal CPU Microarchitecture**

## **6.1 Modern out-of-order CPU anatomy**

Modern high-performance CPUs typically contain a front end, execution back end, memory subsystem and retirement machinery.

Conceptual modern out-of-order core. Actual execution ports, queue sizes, widths and operation placement vary by processor.

## **6.2 Component responsibilities**

| Component                     | Responsibility                                          |
| ----------------------------- | ------------------------------------------------------- |
| Branch predictor              | Predict the likely next instruction path                |
| Instruction cache             | Supply recently accessed machine instructions           |
| Fetch unit                    | Retrieve instruction bytes                              |
| Instruction decoder           | Interpret instructions and generate internal operations |
| Micro-op cache, where present | Reuse previously decoded operations                     |
| Register renamer              | Map architectural registers to physical registers       |
| Scheduler                     | Issue instructions whose dependencies are ready         |
| Integer execution units       | Execute integer arithmetic and logic                    |
| Floating-point units          | Execute floating-point operations                       |
| SIMD units                    | Process vector operations                               |
| Load/store units              | Access data through the memory hierarchy                |
| Reorder buffer or equivalent  | Track in-flight operations and architectural retirement |
| Retirement machinery          | Commit architecturally correct instruction results      |

Intel documents these concepts in its processor optimization manuals, including out-of-order scheduling, register renaming and retirement; other processor families implement related principles with different internal structures.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cdrdv2-public.intel.com\&sz=32)

cdrdv2-public.intel.com



## **6.3 Front end**

The front end is responsible for supplying instructions.

Potential front-end bottlenecks include:

- Instruction-cache misses.
- Instruction translation misses.
- Branch mispredictions.
- Decode throughput limitations.
- Insufficient instruction fetch bandwidth.
- Large instruction footprints.

An execution core may have unused arithmetic units simply because the front end cannot provide enough ready work.

## **6.4 Machine instruction encoding**

Machine instructions consist of bit patterns defined by the ISA.

Consider this x86-64 example:

| Assembly instruction | Example encoding |
| -------------------- | ---------------- |
| `mov eax, 42`        | `B8 2A 00 00 00` |
| `add eax, 1`         | `83 C0 01`       |
| `ret`                | `C3`             |

In the first instruction:

```plaintext
B8             MOV opcode for EAX with immediate operand
2A 00 00 00    Immediate integer 42 in little-endian order
```

The instruction decoder interprets the opcode and operands.

Common encoding components include:

- Opcode.
- Register selection.
- Immediate operands.
- Addressing information.
- Optional prefixes.
- Displacements.

x86 instructions have variable-length encodings. AArch64's ordinary A64 instructions use fixed 32-bit encodings.

## **6.5 Machine instructions and micro-operations**

One architectural instruction may translate into one or more internal micro-operations, commonly called micro-ops or µops.

Consider:

```asm
add rax, [rbx]
```

A conceptual decomposition is:

```plaintext
1. Determine the memory address represented by RBX.
2. Obtain the operand from memory.
3. Add that operand to RAX.
4. Produce the updated architectural result.
```

The actual micro-op count depends on the processor and may involve fusion or other optimizations.

Therefore:

\\[ \text{Architectural instruction count} \ne \text{Micro-operation count} \\]

A processor may also perform speculative micro-operations that never retire.

## **6.6 Execution ports and functional units**

Execution ports provide pathways from scheduling machinery to execution resources.

A hypothetical processor might contain:

| Port   | Supported operation examples            |
| ------ | --------------------------------------- |
| Port 0 | Integer arithmetic, some multiplication |
| Port 1 | Integer arithmetic                      |
| Port 2 | Loads                                   |
| Port 3 | Loads                                   |
| Port 4 | Store-related operations                |
| Port 5 | SIMD or branch operations               |

This is an illustrative configuration, not a specification of a particular modern CPU.

If an operation requires a unit available through only one port, that port can become a bottleneck even when other ports are idle.

For each resource \\(j\\):

\\[ T\_{\text{cycles}}\ge \frac{\text{operations requiring resource }j} {\text{resource capacity per cycle}} \\]

For a simplified instruction stream:

\\[ T\_{\text{execution}}\ge \max\left( T\_{\text{critical path}}, T\_{\text{front end}}, T\_{\text{execution resources}}, T\_{\text{retirement}} \right) \\]

This is closely related to the bottleneck law from Lesson 015.

# **7. Instruction Execution, Pipelining and Dependencies**

## **7.1 Fetch-decode-execute cycle**

The simplified instruction lifecycle is:

```plaintext
Fetch
  ↓
Decode
  ↓
Read operands
  ↓
Execute
  ↓
Access memory when required
  ↓
Write result
  ↓
Advance architectural program state
```

A classical five-stage instructional pipeline uses:

| Stage              | Abbreviation | Responsibility                     |
| ------------------ | ------------ | ---------------------------------- |
| Instruction fetch  | IF           | Fetch instruction                  |
| Instruction decode | ID           | Decode and obtain operands         |
| Execute            | EX           | Compute or determine address       |
| Memory access      | MEM          | Perform memory operation if needed |
| Write-back         | WB           | Write result                       |

Modern processors have more complicated pipelines. The five-stage model provides a foundation for understanding overlap and hazards.

## **7.2 Sequential instruction execution**

Assume:

- Five stages.
- Each stage takes one cycle.
- No overlap.

For four instructions:

\\[ C\_{\text{sequential}}=4(5)=20\text{ cycles} \\]

## **7.3 Pipelined execution**

With an ideal pipeline, multiple instructions occupy different stages simultaneously.

\\[ C\_{\text{pipeline}}=k+n-1 \\]

Where:

- \\(k\\): pipeline depth.
- \\(n\\): instruction count.

For five stages and four instructions:

\\[ C=5+4-1=8 \\]

Speedup:

\\[ S=\frac{20}{8}=2.5 \\]

For a large number of independent instructions:

\\[ \lim\_{n\to\infty} \frac{nk}{n+k-1}=k \\]

This is the idealized pipeline speedup assuming equal stage timing, no hazards and no extra pipeline register overhead.

## **7.4 Pipeline execution timeline**

### **Interactive instruction pipeline**

Pipeline stages

5

Instructions

5

Additional global stall cycles

0

Non-overlapping execution

# **25 cycles**

Modeled pipelined execution

# **9 cycles**

Batch IPC

## **0.556**

Pipeline speedup

## **2.78×**

A simplified pipeline timeline with a shared stall penalty before execution. Real hazards and pipeline recovery can stall different stages or instructions differently.

## **7.5 Pipeline hazards**

A hazard is a condition that prevents an instruction from proceeding as expected.

Three fundamental classifications:

| Hazard            | Cause                                  |
| ----------------- | -------------------------------------- |
| Data hazard       | Operand dependency                     |
| Control hazard    | Uncertain instruction path             |
| Structural hazard | Competing demand for hardware resource |

### **Data hazards**

Consider:

```asm
I1: ADD R1, R2, R3
I2: MUL R4, R1, R5
```

Instruction I2 cannot use the final value of R1 until I1 produces it.

### **Structural hazards**

Two operations may need the same multiplier during the same cycle.

If only one relevant unit is available, one operation must wait.

This is resource contention at the hardware level.

### **Control hazards**

Consider:

```csharp
if (balance >= amount)
{
    Approve();
}
else
{
    Reject();
}
```

The processor needs to determine or predict which instruction path follows the conditional branch.

## **7.6 Data dependencies**

| Type | Name              | Description                                              |
| ---- | ----------------- | -------------------------------------------------------- |
| RAW  | Read after write  | A later instruction needs an earlier result              |
| WAR  | Write after read  | A later write must not overwrite an earlier unread value |
| WAW  | Write after write | Multiple writes target the same architectural register   |

### **True dependency — RAW**

```plaintext
I1: R1 = R2 + R3
I2: R4 = R1 × R5
```

I2 depends on the result of I1.

This is a true data dependency and cannot be eliminated merely by changing register names.

### **False dependencies — WAR and WAW**

```plaintext
I1: R4 = R1 + R2
I2: R1 = R5 + R6
```

I2 overwrites R1, but I1 needs its previous value.

Physical register renaming can eliminate this particular naming conflict.

## **7.7 Register renaming**

Consider:

```plaintext
I1: R1 = R2 + R3
I2: R4 = R1 + R5
I3: R1 = R6 + R7
I4: R8 = R1 + R9
```

Without renaming, both I1 and I3 write R1.

The CPU may assign distinct physical registers:

```plaintext
I1: P10 = R2 + R3
I2: P11 = P10 + R5
I3: P12 = R6 + R7
I4: P13 = P12 + R9
```

Now:

- I2 depends on P10.
- I4 depends on P12.
- I1 and I3 no longer conflict merely because they reuse the name R1.

I1: produce P10I2: consume P10I3: produce P12I4: consume P12

Register renaming enables independent operations to execute concurrently while preserving the semantics of the original program.

# **8. Advanced Execution Architecture and Internal Timelines**

## **8.1 Instruction-level parallelism (ILP)**

Instruction-level parallelism is the ability to execute multiple independent operations from an instruction stream concurrently.

Consider:

```plaintext
A = B + C
D = E + F
G = H + I
J = K + L
```

These four arithmetic operations are mutually independent, assuming their input values are ready.

A processor with sufficient execution resources can process several of them together.

Contrast this with:

```plaintext
A = B + C
D = A + E
G = D + H
J = G + K
```

The second sequence is one long dependency chain.

The CPU critical path is fundamentally a dependency graph.

For operations with latency \\(l_i\\):

\\[ T\_{\text{critical}} = \max\_{\pi}\sum\_{i\in\pi}l_i \\]

This is the same critical-path principle we used for distributed systems in Lesson 012.

## **8.2 Superscalar execution**

A superscalar processor is designed to process multiple independent operations per clock cycle.

A simplified four-wide machine:

```plaintext
Clock cycle 1: I1, I2, I3, I4
Clock cycle 2: I5, I6, I7, I8
Clock cycle 3: I9, I10, I11, I12
```

The actual limits depend on:

- Decode width.
- Issue width.
- Retirement width.
- Execution-unit throughput.
- Dependencies.
- Memory access.
- Branch prediction.

Different pipeline widths need not be equal.

A four-wide front end does not guarantee sustained IPC of four.

## **8.3 Out-of-order execution**

Suppose the original instruction sequence is:

```plaintext
I1: Load A from memory
I2: B = A + 10
I3: C = D + E
I4: F = G × H
```

If I1 waits for memory, I2 cannot execute.

However, I3 and I4 may already have all their operands.

A strict in-order execution engine may stall behind I2.

An out-of-order scheduler can execute I3 and I4 while I1 is waiting.

Out-of-order execution increases utilization of available hardware resources by scheduling ready work instead of unnecessarily waiting on unrelated dependencies.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cdrdv2-public.intel.com\&sz=32)

cdrdv2-public.intel.com



## **8.4 Reorder buffer (ROB)**

A reorder buffer tracks in-flight instructions and their completion state.

Conceptually:

| Program order | Instruction | Execution state |
| ------------- | ----------- | --------------- |
| 1             | Load A      | Waiting         |
| 2             | Calculate B | Waiting for A   |
| 3             | Calculate C | Completed       |
| 4             | Calculate F | Completed       |

Even if I3 and I4 finish execution first, architectural retirement normally proceeds in program order on conventional out-of-order cores.

This supports correct exception behavior and architectural state transitions.

The ROB is finite. A sufficiently long delay near its head can prevent new instructions from entering the execution window even if some execution units are idle.

## **8.5 Retirement**

Distinguish four events:

| Event    | Meaning                                       |
| -------- | --------------------------------------------- |
| Decode   | Instruction is interpreted                    |
| Issue    | Ready operation is sent to execution          |
| Complete | Result becomes available internally           |
| Retire   | Instruction becomes architecturally committed |

An instruction that executes speculatively may never retire.

Consequently:

```plaintext
Executed operations ≠ Retired architectural instructions
```

Store visibility, memory ordering and retirement are also distinct concepts. A retired store can still await draining through a store buffer, subject to architectural memory guarantees.

## **8.6 Branch prediction**

A conditional branch changes the program's instruction path.

```csharp
if (transaction.Amount > transactionLimit)
{
    RejectTransaction();
}
else
{
    ContinueValidation();
}
```

The processor may start fetching and executing along a predicted path before the condition is resolved.

If prediction is correct, the pipeline continues with little additional disruption.

If prediction is wrong, younger wrong-path operations must be discarded and instruction fetch redirected to the correct path.

### **Branch prediction execution flow**

Correct predictionMisprediction

Prediction avoids unnecessary instruction-path recovery.

## **8.7 Saturating-counter branch predictor**

A simple teaching model uses four states:

| State              | Prediction |
| ------------------ | ---------- |
| Strongly not taken | Not taken  |
| Weakly not taken   | Not taken  |
| Weakly taken       | Taken      |
| Strongly taken     | Taken      |

On a taken branch, increment the state, saturating at the maximum.

On a not-taken branch, decrement the state, saturating at zero.

```plaintext
Strongly NT ↔ Weakly NT ↔ Weakly T ↔ Strongly T
             Taken  →
         ←  Not taken
```

A two-bit predictor does not change its preferred prediction after a single contrary outcome when it starts in a strong state.

Modern branch predictors are much more sophisticated and can use global history, local history, target prediction and multiple interacting prediction structures.

## **8.8 Mathematical branch misprediction cost**

An introductory approximate CPI model is:

\\[ CPI\_{\text{effective}} \approx CPI\_{\text{base}}+ f_b p_m P_m \\]

Where:

- \\(f_b\\): branches per retired instruction.
- \\(p_m\\): misprediction probability per branch.
- \\(P_m\\): effective cycles lost per misprediction.

Assume:

- Base CPI = 0.5.
- 20% of instructions are branches.
- 10% of branches are mispredicted.
- Effective misprediction penalty = 15 cycles.

\\[ CPI=0.5+0.2(0.1)(15) \\]

\\[ \boxed{CPI=0.8} \\]

IPC decreases from:

\\[ IPC\_{\text{base}}=2 \\]

to:

\\[ IPC\_{\text{effective}}=1.25 \\]

This additive penalty model is illustrative. Real execution can overlap some costs, and actual misprediction penalties depend on the microarchitecture and surrounding instruction stream.

### **Branch misprediction cost calculator**

Branch instruction fraction

20%

Mispredicted branches

10%

Effective misprediction penalty

15 cycles

Effective CPI

# **0.800**

Effective IPC

# **1.250**

Execution-time amplification

## **1.60×**

Estimated misses per million instructions

## **20,000**

Base CPI is fixed at 0.5. Other bottlenecks and overlapping stall costs are excluded.

## **8.9 Speculative execution**

Speculative execution is the execution of operations before it is fully established that their architectural results will be required.

It can improve performance by overlapping otherwise idle cycles.

Architectural correctness requires that incorrect speculation does not commit incorrect program results.

However, certain microarchitectural side effects, such as cache state changes, may persist after discarded speculation. This distinction is important for security and explains the existence of speculative-execution side-channel mitigations.

## **8.10 SIMD and vectorization**

SIMD means **Single Instruction, Multiple Data**.

A scalar instruction processes individual data elements.

A vector instruction processes multiple elements in parallel.

Vector lane count is:

\\[ N\_{\text{lanes}}= \frac{\text{vector register width}} {\text{element width}} \\]

| Vector width | 32-bit elements | 64-bit elements |
| ------------ | --------------- | --------------- |
| 128 bits     | 4               | 2               |
| 256 bits     | 8               | 4               |
| 512 bits     | 16              | 8               |

Actual vector performance depends on instruction support, execution throughput, memory bandwidth, data layout and frequency.

SIMD is particularly useful for:

- Analytical processing.
- Image processing.
- Batch financial calculations.
- Risk modeling.
- Numerical algorithms.
- Cryptographic implementations that support specialized instructions.
- Searching and filtering arrays.

It does not automatically make arbitrary business logic faster.

In banking applications, vectorization must also preserve monetary rounding, overflow handling and other financial invariants.

# **9. Physical Cores, Logical Processors and Hardware Threads**

## **9.1 Physical CPU core**

A physical core is a hardware execution engine that can execute an instruction stream.

A modern processor package may contain many physical cores.

```plaintext
Processor package
    ├── Core 0
    ├── Core 1
    ├── Core 2
    ├── Core 3
    └── Shared infrastructure
```

Each core typically contains its own execution resources and some private caches, while other resources may be shared.

## **9.2 Logical processor**

A logical processor is an execution context exposed to the operating system for scheduling software threads.

For example, an eight-core processor with two-way simultaneous multithreading enabled may expose 16 logical processors.

\\[ N\_{\text{logical}}=N\_{\text{physical cores}}\times H \\]

Where \\(H\\) is the number of hardware thread contexts per core, assuming a uniform topology.

## **9.3 Simultaneous multithreading (SMT)**

SMT allows one physical core to maintain multiple hardware thread contexts and execute instructions from those contexts using shared physical resources.

Intel's Hyper-Threading is one implementation of this general concept.

Two physical cores with two hardware thread contexts each. The operating system sees four logical processors, but there are only two physical execution cores.

Each hardware thread has its own architectural execution context, including its architectural register state and instruction position.

However, sibling threads may share:

- Execution units.
- Front-end bandwidth.
- Cache capacity.
- Load/store resources.
- Memory bandwidth.
- Power and thermal budgets.

The exact sharing and partitioning arrangements are microarchitecture-specific.

## **9.4 Why SMT can improve throughput**

Suppose hardware thread A is waiting for data from memory.

Without another ready instruction stream, parts of its core may be idle.

With SMT, thread B can potentially use some of those otherwise idle execution resources.

This can improve total throughput.

However, when both threads already saturate the same resources, they compete for them.

Therefore:

\\[ \boxed{ \text{Two SMT threads}\ne\text{two physical cores} } \\]

SMT throughput benefit is workload-dependent and may come at the cost of increased individual-thread latency.

## **9.5 Hardware thread versus software thread**

| Concept          | Meaning                                               |
| ---------------- | ----------------------------------------------------- |
| Physical core    | Hardware execution engine                             |
| Hardware thread  | Hardware architectural execution context              |
| Logical CPU      | Schedulable processor exposed to the OS               |
| OS thread        | Software execution entity scheduled onto logical CPUs |
| .NET task        | Higher-level unit of asynchronous or concurrent work  |
| Python coroutine | Cooperatively scheduled asynchronous computation      |

A server can have:

```plaintext
8 physical cores
16 logical processors
200 OS threads
5,000 asynchronous tasks
```

It does not have 5,000 simultaneous CPU execution engines.

Runnable software threads share the available scheduling and hardware resources.

## **9.6 Multicore parallelism**

A workload can exploit several different forms of parallelism:

| Type                          | Parallel unit                                       |
| ----------------------------- | --------------------------------------------------- |
| Instruction pipelining        | Different stages of multiple instructions           |
| Instruction-level parallelism | Independent operations                              |
| Superscalar execution         | Multiple operations per cycle                       |
| SIMD                          | Multiple elements within vector instructions        |
| SMT                           | Multiple hardware instruction streams within a core |
| Multicore execution           | Separate physical CPU cores                         |
| Distributed execution         | Separate computers                                  |

Instruction pipelining

Overlapping stages

Superscalar execution

Multiple independent operations

SIMD

Multiple data elements

SMT

Sharing one core

Multicore execution

Independent physical cores

These forms are complementary. A modern application can exploit several simultaneously.

## **9.7 CPU affinity**

CPU affinity restricts a thread or process to a selected set of logical processors.

Potential benefits:

- More consistent experimental placement.
- Reduced CPU migration.
- Improved cache locality.
- Isolation of selected workloads.
- Avoidance of unwanted sibling competition.

Potential disadvantages:

- Reduced scheduling flexibility.
- Uneven utilization.
- Accidental concentration on shared SMT resources.
- Poor NUMA placement.
- Lower overall throughput.

CPU affinity must be applied intelligently. Pinning a process to logical CPUs 0 and 1 does not guarantee that it is using two separate physical cores.

### **Linux example**

```bash
taskset -c 0 python cpu_benchmark.py
```

Inspect available CPU affinity in Python:

```python
import os

if hasattr(os, "sched_getaffinity"):
    print(os.sched_getaffinity(0))
```

Modern deployment environments may also restrict available CPU capacity through cgroup quotas, independently of the logical CPUs visible to the process.

# **10. Engineering Trade-offs in CPU Architecture**

## **10.1 CPU frequency versus IPC**

Compare two hypothetical processors executing the same one billion architectural instructions.

| Processor | Frequency | CPI | Execution time |
| --------- | --------- | --- | -------------- |
| CPU A     | 4 GHz     | 2   | 0.500 s        |
| CPU B     | 3 GHz     | 1   | 0.333 s        |

Calculation:

\\[ T_A=\frac{10^9(2)}{4\times10^9}=0.5 \\]

\\[ T_B=\frac{10^9(1)}{3\times10^9}=0.333 \\]

CPU B is approximately 1.5 times as fast for this particular workload, despite having a lower frequency.

A processor's GHz rating is not a complete performance specification.

## **10.2 Frequency scaling**

Modern processors may dynamically change operating frequency according to factors such as:

- Workload.
- Active core count.
- Power budgets.
- Temperature.
- Firmware and operating-system policy.

A heavily loaded multicore system may operate at a different sustained frequency from a lightly loaded single-core system.

## **10.3 Turbo boost**

A processor may temporarily operate above its nominal base frequency when sufficient power and thermal headroom exist.

For performance planning, distinguish:

- Advertised maximum boost.
- Single-core frequency.
- Sustained all-core frequency.
- Actual effective frequency during the workload.

A bank's continuous application workload should be capacity-planned using sustainable measured performance rather than a short-duration peak frequency.

## **10.4 Thermal throttling**

If a processor approaches its thermal or electrical limits, hardware control systems may reduce frequency or activity.

The basic dynamic-power relationship is:

\\[ P\_{\text{dynamic}}\approx\alpha C V^2 f \\]

Where:

- \\(\alpha\\): switching activity.
- \\(C\\): effective switched capacitance.
- \\(V\\): operating voltage.
- \\(f\\): frequency.

Increasing voltage increases dynamic power approximately quadratically in this simplified model.

Total processor power also includes leakage and other components.

### **Why this matters for system design**

A five-second CPU benchmark may appear faster than an eight-hour sustained workload if thermal and power behavior differs.

This reinforces the benchmark methodology from Lesson 020.

## **10.5 Branching versus branchless processing**

Consider:

```csharp
if (value > threshold)
    count++;
```

An alternative representation might be:

```csharp
count += value > threshold ? 1 : 0;
```

Neither source-code form guarantees a branch or branchless machine implementation.

The compiler may generate:

- Conditional branches.
- Conditional moves.
- Compare-and-set instructions.
- Vector masks.

Branchless processing can help when a branch is difficult to predict, but may perform extra work when the branch is highly predictable.

Always inspect actual generated code and measure representative data distributions.

## **10.6 Branch prediction in banking workloads**

Some banking branches may be highly predictable:

```plaintext
98% of transactions have valid request format.
99% of authenticated sessions are valid.
```

Other branches may exhibit irregular patterns:

```plaintext
Fraud-risk decisions.
Transaction-limit evaluations.
Account-status combinations.
Complex fee schedules.
```

Statistical predictability depends on more than the total percentage of outcomes. Outcome order matters.

For instance:

```plaintext
TTTTTTTTTTNNNNNNNNNN
```

and:

```plaintext
TNTNTNTNTNTNTNTNTNTN
```

contain the same proportion of taken and non-taken outcomes, but have different patterns.

Different predictors may learn these patterns with different accuracy.

## **10.7 SIMD versus ordinary scalar execution**

| Consideration                | Scalar                 | SIMD                                       |
| ---------------------------- | ---------------------- | ------------------------------------------ |
| Irregular control flow       | Often easier           | May require masks or additional processing |
| Independent uniform elements | Less parallel          | Strong candidate                           |
| Code portability             | Generally high         | May require runtime feature detection      |
| Numerical behavior           | Easier to reason about | Reduction order can differ                 |
| Memory bandwidth             | May be sufficient      | Can become limiting                        |
| Implementation complexity    | Lower                  | Potentially higher                         |

For monetary accounting, preserve exact arithmetic semantics. Never replace decimal or appropriately scaled integer calculations with binary floating-point merely to obtain vectorization.

# **11. CPU Performance, Capacity and Parallel Speedup**

## **11.1 CPU time versus wall-clock time**

Wall-clock time measures elapsed duration.

CPU time measures accumulated execution time while threads consume CPU resources, within the selected measurement scope.

Consider a banking request:

```plaintext
CPU parsing                      2 ms
Wait for database connection    10 ms
CPU transaction preparation      3 ms
Wait for database response      60 ms
CPU response serialization       1 ms
```

Total wall-clock response time:

\\[ R=2+10+3+60+1=76\text{ ms} \\]

Application CPU service demand:

\\[ D\_{\text{CPU}}=2+3+1=6\text{ ms} \\]

CPU demand determines application CPU capacity. End-to-end response time determines request occupancy and customer experience.

They must not be substituted for one another.

## **11.2 Parallel execution and accumulated CPU time**

Suppose four CPU-intensive tasks run concurrently on four independent processors.

Each consumes one CPU-second.

Ideal wall-clock duration:

\\[ T\_{\text{wall}}=1\text{ s} \\]

Total CPU time:

\\[ T\_{\text{CPU}}=4\text{ CPU-seconds} \\]

Average CPU occupancy:

\\[ C\_{\text{used}}=\frac{T\_{\text{CPU}}}{T\_{\text{wall}}}=4 \\]

This is why process CPU-time measurements can exceed elapsed wall time in multithreaded applications.

## **11.3 CPU utilization**

For \\(m\\) processing units over interval \\(T\\):

\\[ \boxed{ U\_{\text{CPU}}= \frac{T\_{\text{CPU}}}{mT} } \\]

Suppose:

- 8 available CPU units.
- 10-second observation window.
- 52 accumulated CPU-seconds.

\\[ U=\frac{52}{8(10)}=0.65 \\]

\\[ \boxed{U=65\\%} \\]

Be aware of monitoring conventions:

- Some tools report 100% per logical CPU.
- Some normalize to 100% for the entire system.
- Some container metrics use CPU cores or CPU-seconds per second.

SMT logical CPU busy time is also not a direct measurement of how fully shared execution ports or other physical resources are utilized.

## **11.4 CPU service demand and throughput**

From Lesson 015:

\\[ U=\frac{XD}{m} \\]

Rearrange:

\\[ \boxed{X=\frac{mU}{D}} \\]

Where:

- \\(X\\): throughput.
- \\(D\\): CPU-seconds per operation.
- \\(m\\): equivalent CPU capacity units.
- \\(U\\): target utilization.

Suppose an API consumes 8 ms CPU time per request.

For eight equivalent processing units:

\\[ X\_{\max}=\frac{8}{0.008}=1000\text{ RPS} \\]

At 70% target utilization:

\\[ X\_{\text{target}}=\frac{8(0.7)}{0.008} \\]

\\[ \boxed{X\_{\text{target}}=700\text{ RPS}} \\]

This model assumes service demand remains stable as concurrency changes.

In reality, increasing concurrency sometimes increases CPU demand because of synchronization, cache misses, memory contention, scheduling and garbage collection.

## **11.5 Amdahl's Law**

Suppose a fraction \\(p\\) of an operation can be parallelized across \\(N\\) processors.

Normalize original execution time to:

\\[ T_1=1 \\]

Parallel execution time:

\\[ T_N=(1-p)+\frac{p}{N} \\]

Therefore:

\\[ \boxed{ S(N)=\frac{1}{(1-p)+p/N} } \\]

If 90% of an operation can be parallelized:

| Processors | Ideal speedup |
| ---------- | ------------- |
| 1          | 1×            |
| 2          | 1.82×         |
| 4          | 3.08×         |
| 8          | 4.71×         |
| 16         | 6.40×         |
| 32         | 7.80×         |
| Infinite   | 10×           |

Add More

510152025303540−5−1051015202530−5

Give feedback

The linear curve represents ideal perfect scaling. The other curves represent workloads with 90%, 95% and 80% parallelizable fractions.

## **11.6 Interactive parallel speedup calculator**

### **Amdahl's Law and parallelization overhead**

Processing units

8

Parallelizable workload

90%

Additional overhead relative to original duration

0%

Modeled parallel speedup

# **4.71×**

Parallel efficiency

# **58.8%**

Serial fraction

## **10%**

Remaining runtime

## **21.25%**

Generalized teaching model with additive parallelization overhead. Actual synchronization and contention overhead usually depend on worker count.

## **11.7 Amdahl's Law and banking services**

A single bank transfer may have:

- Sequential authorization.
- Sequential accounting transaction requirements.
- Database lock dependencies.
- Independent validation operations.
- Parallelizable computations.

Parallelizing a single transfer may provide limited speedup because some steps are inherently ordered.

However, **processing many independent customer requests across cores** can still produce substantial aggregate throughput scaling.

Distinguish:

1. **Intra-request parallelism:** making one request finish faster.
2. **Inter-request parallelism:** making many requests execute concurrently.

For most banking APIs, inter-request parallelism is the more important initial CPU scaling strategy.

# **12. CPU Correctness, Architectural Invariants and Financial Computation**

## **12.1 Architectural correctness**

A processor may optimize internal execution through:

- Pipelining.
- Out-of-order scheduling.
- Register renaming.
- Speculation.
- Instruction fusion.

But these optimizations must preserve architectural semantics.

For a single instruction stream, a simplified requirement is:

\\[ S\_{\text{optimized}} = S\_{\text{architecturally permitted}} \\]

This includes the architecture's rules for exceptions and observable memory behavior.

In multithreaded execution, the ISA and language memory model also define which cross-thread observations are permitted.

## **12.2 Race conditions at the machine-instruction level**

Consider:

```csharp
counter++;
```

Conceptually, this may require:

```plaintext
Read counter
Add one
Write counter
```

These steps are not necessarily one atomic operation.

Two threads can interleave:

| Step | Thread A      | Thread B      | Counter |
| ---- | ------------- | ------------- | ------- |
| 1    | Read 100      |               | 100     |
| 2    |               | Read 100      | 100     |
| 3    | Calculate 101 |               | 100     |
| 4    |               | Calculate 101 | 100     |
| 5    | Write 101     |               | 101     |
| 6    |               | Write 101     | 101     |

The expected result is 102, but the actual result is 101.

This is a lost update.

C# provides atomic synchronization APIs such as:

```csharp
Interlocked.Increment(ref counter);
```

However, making one counter increment atomic does not make an entire financial transaction atomic.

## **12.3 Financial arithmetic**

Consider amounts represented in integer cents.

```csharp
long sourceBalance = 200_000;
long destinationBalance = 10_000;
long amount = 100_000;

checked
{
    sourceBalance -= amount;
    destinationBalance += amount;
}
```

Accounting invariant:

\\[ B\_{\text{source}}'+B\_{\text{destination}}' = B\_{\text{source}}+B\_{\text{destination}} \\]

The implementation must also prevent:

- Integer overflow.
- Invalid currency combinations.
- Negative transfer amounts.
- Invalid overdrafts.
- Concurrent lost updates.
- Duplicate transaction effects.

Integer cents are appropriate only when they match the currency and required precision. Some financial operations also require additional decimal precision and explicit rounding rules.

## **12.4 Floating-point operations**

Binary floating-point cannot exactly represent every decimal fraction.

For example:

```python
print(0.1 + 0.2)
```

Often produces:

```plaintext
0.30000000000000004
```

Financial systems should select representations according to domain requirements:

| Representation        | Suitable application                               |
| --------------------- | -------------------------------------------------- |
| Scaled integers       | Fixed-precision monetary amounts                   |
| C# `decimal`          | Decimal financial calculations                     |
| Binary floating-point | Approximate numerical computation, where permitted |
| Arbitrary precision   | Specialized high-precision requirements            |

CPU performance optimization must remain subordinate to business correctness.

## **12.5 Vectorized numerical correctness**

Floating-point addition is not generally associative due to rounding:

\\[ (a+b)+c\ne a+(b+c) \\]

for some representable values.

Parallel reduction and vectorization can change summation order, potentially changing the result.

For financial computations, validate:

- Overflow behavior.
- Precision.
- Rounding.
- Currency rules.
- Numerical reproducibility where required.

A faster incorrect implementation is not an optimization.

# **13. Failures, Reliability and Security**

## **13.1 CPU resource exhaustion**

A CPU-bound workload can saturate all available processor capacity.

Symptoms include:

- Increased runnable-thread queues.
- Increased scheduling delays.
- Higher request latency.
- Lower successful goodput.
- Timeout and retry amplification.
- Reduced responsiveness of health checks.
- Delayed garbage collection and background processing.

An application may have low database utilization yet high latency simply because requests are waiting for CPU execution.

## **13.2 CPU throttling and container limits**

Consider a container with access to eight logical CPUs but a quota equivalent to two CPU-seconds per second.

Its sustained CPU budget may be approximately two processors' worth of scheduling time, not eight.

Important distinctions:

- CPU affinity determines where work can execute.
- CPU quota determines how much scheduled CPU time can be consumed over quota periods.
- CPU shares or weights influence relative allocation under contention.
- Actual delivered computational throughput also depends on the underlying processors and contention.

A container can therefore show CPU throttling even when the host appears to have available capacity.

## **13.3 Noisy neighbors**

In shared cloud environments, other tenants or workloads may compete for:

- Physical cores or SMT resources.
- Last-level caches.
- Memory bandwidth.
- Power budgets.
- Hypervisor scheduling resources.

Two benchmark runs with identical application code can produce different results because delivered hardware capacity changes.

Production capacity plans should include measured variability and appropriate headroom.

## **13.4 Speculative execution and security**

Speculative execution introduces a distinction between:

- Architectural state, visible according to ISA rules.
- Microarchitectural state, such as caches and predictor structures.

Some microarchitectural effects can become observable indirectly through timing measurements.

Security mitigations may alter performance. This is an important reason to:

- Apply operating-system and microcode security updates.
- Benchmark with the production security configuration.
- Avoid disabling mitigations merely to improve benchmark numbers.
- Account for isolation requirements when sharing hardware.

## **13.5 Cryptographic computation**

Banking APIs execute authentication and cryptography through operations such as:

- Hashing.
- HMAC.
- Digital signature verification.
- TLS encryption and decryption.
- Token validation.

Some processors provide dedicated instructions supporting particular cryptographic primitives.

Hardware support can reduce CPU service demand when the selected cryptographic library actually uses it.

Do not invent shortcuts that weaken signature verification, authentication or cryptographic security to obtain higher throughput.

# **14. Hardware Performance Counters and Implementation Investigation**

## **14.1 Performance monitoring unit (PMU)**

Modern processors frequently provide hardware performance monitoring facilities.

These allow software to investigate events occurring inside the CPU without manually instrumenting every machine instruction.

Common performance events include:

| Counter              | Meaning                                                     |
| -------------------- | ----------------------------------------------------------- |
| CPU cycles           | Processor cycles in the selected event domain               |
| Instructions retired | Architecturally retired instructions                        |
| Branch instructions  | Counted branch instructions                                 |
| Branch misses        | Counted branch mispredictions                               |
| Cache references     | Cache-related events under the processor's event definition |
| Cache misses         | Cache misses under the selected event definition            |
| Stalled cycles       | Cycles associated with certain pipeline stalls              |
| Micro-operations     | Selected internal operation events                          |

Other Linux performance events include software counters, such as context switches and page faults. These are useful but should not be confused with hardware PMU events.

Event availability and exact definitions vary by processor, operating system and virtualization configuration.

## **14.2 Derived performance metrics**

### **Instructions per cycle**

\\[ IPC= \frac{\text{instructions retired}} {\text{CPU cycles}} \\]

### **Branch misprediction rate**

\\[ \boxed{ BMR= \frac{\text{branch misses}} {\text{branch instructions}} } \\]

### **Misses per thousand instructions (MPKI)**

\\[ \boxed{ MPKI= 1000\times \frac{\text{misses}} {\text{instructions retired}} } \\]

### **Illustrative counter measurements**

| Counter               | Example value |
| --------------------- | ------------- |
| CPU cycles            | 300,000,000   |
| Instructions retired  | 450,000,000   |
| Branch instructions   | 60,000,000    |
| Branch misses         | 3,000,000     |
| Selected cache misses | 900,000       |

Calculate:

\\[ IPC=\frac{450000000}{300000000}=1.5 \\]

\\[ BMR=\frac{3000000}{60000000}=5\\% \\]

\\[ MPKI\_{\text{cache}}= 1000\frac{900000}{450000000}=2 \\]

These values are an example of how to analyze counters, not measurements from our execution environment.

## **14.3 Linux&#x20;**`perf`

On a supported Linux machine with the relevant tooling and permissions:

```bash
perf stat \
  -e cycles,instructions,branches,branch-misses \
  ./cpu_benchmark
```

Additional events:

```bash
perf stat \
  -e task-clock,context-switches,cpu-migrations,page-faults \
  ./cpu_benchmark
```

Repeated measurements:

```bash
perf stat -r 7 \
  -e cycles,instructions,branches,branch-misses \
  ./cpu_benchmark
```

Profile hot functions:

```bash
perf record -g ./cpu_benchmark
perf report
```

Hardware counters may be restricted by OS security settings or unavailable in a virtualized machine. Linux documents access restrictions through settings such as `perf_event_paranoid`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://origin.kernel.org\&sz=32)

The Linux Kernel documentation



## **14.4 Actual investigation of our execution environment**

I inspected the environment used for this lesson.

| Property                       | Actual observation                                          |
| ------------------------------ | ----------------------------------------------------------- |
| Python version                 | 3.12.16                                                     |
| GCC version                    | 14.2.0                                                      |
| Reported CPU model             | AMD EPYC 9V74                                               |
| Reported architecture          | x86-64                                                      |
| Logical CPUs visible to Python | 9                                                           |
| Allowed logical CPU IDs        | 0–8                                                         |
| Reported hardware capabilities | SSE, AVX, AVX2, AVX-512 and AES-related flags, among others |
| Virtualization flag            | Present                                                     |
| `lscpu` topology inspection    | Could not complete                                          |
| `perf` executable              | Not installed                                               |
| `perf_event_paranoid`          | 2                                                           |
| .NET SDK                       | Not installed                                               |

I also compiled a native C program that attempted to open a processor-cycle hardware counter directly through the Linux `perf_event_open` system call.

Actual result:

```plaintext
perf_event_open: No such file or directory (errno=2)
```

Therefore, hardware cycle counters were not available through this attempted interface.

**We cannot report actual IPC, branch miss rates, actual pipeline stall counts or verified physical-core/SMT topology from this environment.**

The timing experiments below are real measurements, but explanations about internal CPU causes are interpretations consistent with the experiments—not direct PMU measurements.

## **14.5 CPU bottleneck investigation methodology**

A useful decomposition of CPU performance problems:

CPU performance problemMeasure elapsed and CPUtimeIdentify hot codeHardware counters available?Inspect cycles and retiredinstructionsTiming, profiling anddisassemblyInvestigate front-endlimitationsInvestigate executiondependenciesInvestigate memory stallsControlled alternativeimplementationsVerify correctnessRepeat benchmarkYesNo

A low measured IPC by itself does not prove a branch or cache problem.

Investigate relevant counters and source-code behavior together.

## **14.6 .NET diagnostic tools**

For managed applications:

```bash
dotnet tool install --global dotnet-counters
```

Monitor a running process:

```bash
dotnet-counters monitor --process-id 1234
```

Collect runtime metrics:

```bash
dotnet-counters collect \
  --process-id 1234 \
  --format json \
  -o diagnostics.json
```

Modern .NET exposes process CPU-time metrics together with garbage collection, JIT compilation, thread pool and other runtime measurements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



These runtime metrics are complementary to hardware PMU counters:

| Measurement source  | Main visibility                            |
| ------------------- | ------------------------------------------ |
| Runtime metrics     | Managed-runtime behavior                   |
| OS metrics          | Scheduling, CPU time and resource pressure |
| PMU counters        | Processor execution events                 |
| Application metrics | Business operations and request outcomes   |

# **15. Standalone Implementations and Controlled CPU Experiments**

## **15.1 C# — CPU execution, parallelism and correctness**

The following standalone program compares a sequential CPU workload with bounded parallel execution.

```bash
dotnet new console -n CpuArchitectureLab
cd CpuArchitectureLab
```

Replace `Program.cs`:

```csharp
using System;
using System.Diagnostics;
using System.Linq;
using System.Threading.Tasks;

const int WorkItems = 8;
const int Iterations = 5_000_000;

// Explicit modulo-2^32 arithmetic for this synthetic workload.
static uint Compute(uint seed, int iterations)
{
    uint value = seed;

    for (int i = 0; i < iterations; i++)
    {
        value = unchecked(
            1664525u * value + 1013904223u
        );
    }

    return value;
}

uint[] Sequential()
{
    var result = new uint[WorkItems];

    for (int i = 0; i < WorkItems; i++)
    {
        result[i] = Compute((uint)i, Iterations);
    }

    return result;
}

uint[] ParallelWork(int workers)
{
    var result = new uint[WorkItems];

    Parallel.For(
        0,
        WorkItems,
        new ParallelOptions
        {
            MaxDegreeOfParallelism = workers
        },
        i =>
        {
            result[i] = Compute((uint)i, Iterations);
        });

    return result;
}

var expected = Sequential();

static double Median(double[] values)
{
    Array.Sort(values);

    return values[values.Length / 2];
}

double Benchmark(
    string label,
    Func<uint[]> operation)
{
    // Warm-up.
    operation();

    var elapsed = new double[5];
    var cpu = new double[5];

    using var process = Process.GetCurrentProcess();

    for (int i = 0; i < elapsed.Length; i++)
    {
        TimeSpan cpuBefore = process.TotalProcessorTime;

        long start = Stopwatch.GetTimestamp();

        uint[] actual = operation();

        elapsed[i] =
            Stopwatch.GetElapsedTime(start).TotalSeconds;

        cpu[i] =
            (process.TotalProcessorTime - cpuBefore)
            .TotalSeconds;

        if (!actual.SequenceEqual(expected))
        {
            throw new InvalidOperationException(
                "Result mismatch");
        }
    }

    Console.WriteLine(
        $"{label}: " +
        $"wall={Median(elapsed):F4}s, " +
        $"cpu={Median(cpu):F4}s");

    return Median(elapsed);
}

Console.WriteLine(
    $"Reported processors: {Environment.ProcessorCount}");

double baseline = Benchmark(
    "Sequential", Sequential);

foreach (int workers in new[] { 1, 2, 4, 8 })
{
    double duration = Benchmark(
        $"Workers={workers}",
        () => ParallelWork(workers));

    Console.WriteLine(
        $"Speedup={baseline / duration:F2}x");
}
```

Run:

```bash
dotnet run -c Release
```

### **Engineering observations to investigate**

- Sequential and parallel implementations produce identical outputs.
- Parallel execution may decrease elapsed time.
- Total CPU time may remain similar or increase.
- Worker count does not guarantee simultaneous physical execution.
- Parallel execution overhead may dominate small tasks.
- Scaling will eventually be limited by available hardware resources.

This C# implementation is supplied for local execution. It was not compiled or executed here because the .NET SDK is unavailable.

## **15.2 C# — scalar versus SIMD processing**

.NET provides `System.Numerics.Vector<T>` for portable vectorized operations and ISA-specific hardware intrinsics for lower-level control.

`Vector.IsHardwareAccelerated` indicates whether the runtime supports hardware-accelerated vector operations under its current configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Example: calculate post-fee amounts using integer cents.

```csharp
using System;
using System.Numerics;
using System.Diagnostics;
using System.Linq;

const int Count = 1_000_000;

long[] amounts = Enumerable.Range(0, Count)
    .Select(i => 100_000L + i)
    .ToArray();

long[] scalarResult = new long[Count];
long[] vectorResult = new long[Count];

const long Fee = 100L;

void Scalar()
{
    for (int i = 0; i < Count; i++)
    {
        scalarResult[i] = amounts[i] - Fee;
    }
}

void Vectorized()
{
    int i = 0;
    int width = Vector<long>.Count;

    var fees = new Vector<long>(Fee);

    for (; i <= Count - width; i += width)
    {
        var source = new Vector<long>(amounts, i);

        (source - fees).CopyTo(vectorResult, i);
    }

    // Process elements not covered by complete vectors.
    for (; i < Count; i++)
    {
        vectorResult[i] = amounts[i] - Fee;
    }
}

double Measure(Action action)
{
    action();

    var values = new double[9];

    for (int i = 0; i < values.Length; i++)
    {
        long start = Stopwatch.GetTimestamp();

        action();

        values[i] = Stopwatch
            .GetElapsedTime(start)
            .TotalMilliseconds;
    }

    Array.Sort(values);

    return values[values.Length / 2];
}

double scalarMs = Measure(Scalar);
double vectorMs = Measure(Vectorized);

if (!scalarResult.SequenceEqual(vectorResult))
    throw new Exception("Incorrect vectorized result");

Console.WriteLine(
    $"Hardware accelerated: {Vector.IsHardwareAccelerated}");

Console.WriteLine(
    $"64-bit lanes: {Vector<long>.Count}");

Console.WriteLine($"Scalar: {scalarMs:F3} ms");
Console.WriteLine($"Vector: {vectorMs:F3} ms");
Console.WriteLine($"Speedup: {scalarMs / vectorMs:F2}x");
```

Both implementations use bounded synthetic amounts for which subtraction is safe. This does not constitute a general production financial fee engine.

A real application must validate amounts, currency, allowed fees and overflow constraints separately.

This experiment is particularly useful in preparation for Lesson 022, because array-processing throughput may become constrained by memory bandwidth rather than computation.

## **15.3 Python — sequential, threading and multiprocessing experiments**

In the standard GIL-enabled CPython runtime, CPU-bound Python bytecode does not generally execute in parallel across multiple threads within the same interpreter. Multiprocessing can use multiple processes instead. Free-threaded builds and native libraries can behave differently.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.python.org\&sz=32)

Python 3.15.3 documentation



The following experiment compares identical deterministic workloads.

```python
import concurrent.futures as futures
import statistics
import time


def work(seed):
    x = seed

    for _ in range(700_000):
        x = (
            1664525 * x + 1013904223
        ) & 0xFFFFFFFF

    return x


def benchmark():
    seeds = list(range(8))

    expected = [work(s) for s in seeds]

    for mode in [
        "serial",
        "threads",
        "processes"
    ]:
        workers = (
            [1] if mode == "serial"
            else [2, 4, 8]
        )

        for n in workers:
            durations = []

            if mode == "serial":
                for _ in range(3):
                    started = time.perf_counter()

                    actual = list(
                        map(work, seeds)
                    )

                    durations.append(
                        time.perf_counter() - started
                    )

                    assert actual == expected

            else:
                executor = (
                    futures.ThreadPoolExecutor
                    if mode == "threads"
                    else futures.ProcessPoolExecutor
                )

                with executor(max_workers=n) as pool:
                    # Warm up workers outside the timed region.
                    list(pool.map(work, seeds))

                    for _ in range(3):
                        started = time.perf_counter()

                        actual = list(
                            pool.map(work, seeds)
                        )

                        durations.append(
                            time.perf_counter()
                            - started
                        )

                        assert actual == expected

            print(
                mode,
                n,
                statistics.median(durations)
            )


if __name__ == "__main__":
    benchmark()
```

The executed harness also collected an unused per-task process-time value. The code above simplifies its reporting to focus on elapsed time.

### **Actual execution results**

The experiment processed eight work items, each performing 700,000 iterations, for a total of 5.6 million iterations per trial.

The worker pools were warmed before the timed trials.

| Execution model  | Workers | Median wall time | Speedup vs. sequential |
| ---------------- | ------- | ---------------- | ---------------------- |
| Sequential       | 1       | 420.6 ms         | 1.00×                  |
| Python threads   | 2       | 435.5 ms         | 0.97×                  |
| Python threads   | 4       | 424.9 ms         | 0.99×                  |
| Python threads   | 8       | 431.3 ms         | 0.98×                  |
| Python processes | 2       | 208.8 ms         | 2.01×                  |
| Python processes | 4       | 104.8 ms         | 4.01×                  |
| Python processes | 8       | 69.1 ms          | 6.09×                  |

Python threads

Python processes

Sequential baseline

0 ms150 ms300 ms450 ms600 ms248

The result demonstrates:

- No substantial CPU-bound speedup from ordinary Python threads in this workload.
- Significant wall-time reduction from multiprocessing.
- Reduced scaling efficiency at eight workers.

Eight-worker efficiency:

\\[ E=\frac{6.09}{8} \\]

\\[ \boxed{E\approx76.1\\%} \\]

The slight apparent superlinear speedups at two and four workers are within the limitations of short, noisy measurements. They do not establish a universal superlinear scaling property.

## **15.4 Native C experiment — branch behavior and instruction dependencies**

Python executes many interpreter instructions around each source-code operation. To isolate processor-level behavior more effectively, I also implemented and executed a native C benchmark.

The experiment compares:

1. Grouped versus pseudorandom branch outcomes.
2. A long arithmetic dependency chain versus four independent chains.

### **Branch experiment implementation**

```c
#include <stdint.h>
#include <stddef.h>

__attribute__((noinline))
uint64_t branch_sum(
    const uint8_t *data,
    size_t count)
{
    uint64_t sum = 0;

    for (size_t i = 0; i < count; i++)
    {
        if (data[i])
            sum += i;
        else
            sum += 3 * i;
    }

    return sum;
}
```

Two arrays contain eight million byte values each:

```plaintext
Grouped:
111111111111...000000000000...

Pseudorandom:
101101000110...011010100101...
```

Both arrays contain the same number of ones and zeros.

Their weighted summation results need not match because the positions of the ones and zeros differ.

The purpose is to compare processing behavior under different branch orders, not to compare two interchangeable implementations of the same input.

### **Dependency-chain experiment implementation**

```c
#include <stdint.h>

__attribute__((noinline))
uint64_t dependency_chain(uint64_t n)
{
    uint64_t a = 1;

    for (uint64_t i = 0; i < n; i++)
    {
        a = a * 1664525 + 1013904223;
    }

    return a;
}

__attribute__((noinline))
uint64_t independent_chains(uint64_t n)
{
    uint64_t a = 1;
    uint64_t b = 2;
    uint64_t c = 3;
    uint64_t d = 4;

    for (uint64_t i = 0; i < n / 4; i++)
    {
        a = a * 1664525 + 1013904223;
        b = b * 1664525 + 1013904223;
        c = c * 1664525 + 1013904223;
        d = d * 1664525 + 1013904223;
    }

    return a + b + c + d;
}
```

Both variants perform the same total number of recurrence updates when \\(n\\) is divisible by four.

However:

- The first has one long true dependency chain.
- The second has four mutually independent recurrence chains.
- Their outputs are different because they calculate different recurrences.
- The second also performs fewer loop-control iterations.

The experiment therefore demonstrates the combined effect of exposing instruction-level parallelism and reducing loop overhead. It is not a pure dependency-latency measurement.

### **Compiler settings**

I compiled the native benchmark using:

```bash
gcc -O2 \
  -fno-tree-vectorize \
  -fno-if-conversion \
  -fno-if-conversion2 \
  cpu_lab.c \
  -o cpu_lab
```

These GCC options were used to reduce vectorization and conditional-to-branchless transformations.

I then examined the compiled program using:

```bash
objdump -d cpu_lab
```

The actual disassembly of the executed branch function contained this sequence:

```asm
cmpb   $0x0,(%rdi,%rax,1)
jne    ...
```

This confirmed that the measured branch kernel contained a genuine conditional jump.

### **Actual native benchmark results**

Seven timing trials were executed for each variant.

| Workload                     | Median    | Minimum   | Maximum   |
| ---------------------------- | --------- | --------- | --------- |
| Grouped branch outcomes      | 3.342 ms  | 3.317 ms  | 3.537 ms  |
| Pseudorandom branch outcomes | 26.852 ms | 26.476 ms | 28.171 ms |
| Single dependency chain      | 44.917 ms | 44.187 ms | 49.720 ms |
| Four independent chains      | 11.121 ms | 11.035 ms | 15.473 ms |

0 ms15 ms30 ms45 ms60 msGrouped branchRandom branchSingle chainFour chains

For the branch experiment:

\\[ \frac{26.852}{3.342}\approx8.03 \\]

The pseudorandom branch workload took approximately eight times as long.

For the dependency experiment:

\\[ \frac{44.917}{11.121}\approx4.04 \\]

The four-independent-chain kernel completed approximately four times faster.

### **Engineering interpretation**

The results are consistent with:

- Predictable versus difficult-to-predict control flow.
- Different opportunities for instruction-level parallelism.
- Differences in loop-control overhead.
- Efficient use of independently executable arithmetic operations.

They do not establish the actual branch misprediction counts, CPI or execution-port utilization, because those hardware counters could not be collected.

Do not expect the same ratios on different CPUs, compilers or production workloads.

# **16. Complete Enterprise Banking CPU Capacity Case Study**

## **16.1 Existing architecture and workload**

Continue using our banking architecture from Phase 02.

Banking ClientsAPI GatewayLoad BalancerApplication Instance 1Application Instance 2Application Instance 3Validation and AuthenticationFinancial Business LogicFraud and Risk ServiceBanking DatabaseFinancial JournalTransactional OutboxMessaging

Our reference workload:

| Request class | Rate      | Mean application CPU demand | Mean end-to-end latency |
| ------------- | --------- | --------------------------- | ----------------------- |
| Balance       | 1,400 RPS | 2 ms                        | 20 ms                   |
| Transfer      | 400 RPS   | 8 ms                        | 100 ms                  |
| Statement     | 200 RPS   | 12 ms                       | 200 ms                  |

The CPU service demands remain illustrative inputs carried forward from earlier lessons.

## **16.2 Transfer CPU demand decomposition**

Suppose one banking transfer requires the following amount of application CPU time.

| Application activity                      | CPU demand |
| ----------------------------------------- | ---------- |
| HTTP handling and JSON parsing            | 0.8 ms     |
| Authentication and cryptography           | 1.2 ms     |
| Request validation                        | 0.6 ms     |
| Financial calculations and business rules | 2.0 ms     |
| Data-access command preparation           | 1.5 ms     |
| Object handling and response processing   | 1.3 ms     |
| Logging and telemetry                     | 0.6 ms     |
| **Total**                                 | **8.0 ms** |

0 ms0.55 ms1.1 ms1.65 ms2.2 msHTTP / JSONAuth / cryptoValidationBusiness rulesData preparationResponse processingTelemetry

These are not measured per-stage CPU times. They illustrate how architects can budget and later measure CPU demand.

Database CPU is counted separately.

## **16.3 Transfer CPU instruction budget**

Suppose the transfer executes 12 million architectural instructions at:

- Effective frequency: 3 GHz.
- CPI: 2.

Then:

\\[ D=\frac{12\times10^6(2)}{3\times10^9} \\]

\\[ D=8\text{ ms} \\]

At 400 transfers per second:

\\[ I\_{\text{transfer}}= 400(12\times10^6) \\]

\\[ \boxed{ I\_{\text{transfer}}=4.8\times10^9 \text{ instructions/s} } \\]

Corresponding cycles:

\\[ C=4.8\times10^9(2) \\]

\\[ =9.6\times10^9\text{ cycles/s} \\]

At 3 GHz per equivalent core:

\\[ \frac{9.6\times10^9}{3\times10^9}=3.2 \\]

The transfer workload requires 3.2 core-equivalents in this model.

## **16.4 Multiclass application CPU demand**

\\[ D\_{\text{weighted}}= 0.7(2)+0.2(8)+0.1(12) \\]

\\[ \boxed{D\_{\text{weighted}}=4.2\text{ ms/request}} \\]

Normal workload:

\\[ C\_{\text{required}}=2000(0.0042)=8.4 \\]

Therefore, the application tier consumes 8.4 CPU-seconds per second.

## **16.5 Physical versus logical capacity planning**

Assume three application instances, each providing eight equivalent units of sustained CPU execution capacity.

\\[ m=3(8)=24 \\]

Normal utilization:

\\[ U=\frac{8.4}{24}=35\\% \\]

At peak workload of 2,625 RPS:

\\[ C\_{\text{required}}=2625(0.0042)=11.025 \\]

\\[ U\_{\text{peak}}=\frac{11.025}{24}=45.94\\% \\]

### **Single-instance failure**

Available capacity:

\\[ m\_{N-1}=2(8)=16 \\]

Normal utilization:

\\[ U\_{N-1}=\frac{8.4}{16}=52.5\\% \\]

Peak utilization:

\\[ U\_{N-1,\text{peak}}=\frac{11.025}{16}=68.91\\% \\]

Under these assumptions, the application CPU tier remains within a 70% peak utilization planning target with one failed instance.

However, the eight CPU units must represent measured equivalent capacity. Eight cloud vCPUs are not necessarily eight physical cores.

## **16.6 SMT capacity modeling**

A hypothetical machine contains eight physical cores and exposes 16 logical processors.

Suppose workload testing establishes that enabling the second SMT context increases total useful CPU throughput by 25%.

Then a simplified equivalent-capacity model is:

\\[ m\_{\text{effective}} = 8(1+0.25)=10 \\]

At the reference 4.2 ms demand:

\\[ X\_{\max}\approx\frac{10}{0.0042} \\]

\\[ \boxed{X\_{\max}\approx2381\text{ RPS}} \\]

Compare:

| Configuration                                                | Equivalent modeled capacity | CPU-limited throughput |
| ------------------------------------------------------------ | --------------------------- | ---------------------- |
| Eight cores, SMT disabled                                    | 8                           | 1,905 RPS              |
| Eight cores, 25% SMT benefit                                 | 10                          | 2,381 RPS              |
| Incorrectly treating 16 SMT contexts as 16 independent cores | 16                          | 3,810 RPS              |

The third estimate would substantially overstate CPU capacity under the assumed measured SMT benefit.

The 25% value is illustrative. Actual SMT benefit must be measured for the intended workload.

## **16.7 Interactive banking CPU infrastructure planner**

### **Banking application CPU capacity planner**

Incoming API traffic

2,625 RPS

Application instances

3

Physical cores per instance

8

Assumed SMT throughput gain

0%

Transfer CPU demand

8.0 ms

Normal operation

45.9%

Single-instance failure (N−1)

68.9%

Weighted CPU demand

## **4.20 ms/request**

Required equivalent capacity

## **11.03 cores**

CPU-limited capacity at 70%

## **3,999 RPS**

N−1 capacity at 70%

## **2,666 RPS**

SMT gain represents a workload-specific equivalent-capacity assumption, not the utilization of actual hardware threads. Database, storage, networking and external provider constraints are excluded.

## **16.8 CPU saturation and bottleneck migration**

Application CPU theoretical capacity:

\\[ X\_{\max,\text{CPU}}=\frac{24}{0.0042} \\]

\\[ \boxed{X\_{\max,\text{CPU}}\approx5714\text{ RPS}} \\]

At 70% utilization:

\\[ X\_{\text{target}}=\frac{24(0.7)}{0.0042} =4000\text{ RPS} \\]

With one failed instance:

\\[ X\_{\text{target,N-1}} = \frac{16(0.7)}{0.0042} \\]

\\[ \boxed{ X\_{\text{target,N-1}}\approx2667\text{ RPS} } \\]

Retaining our storage model from Lesson 020:

| Resource                                       | Theoretical API throughput limit |
| ---------------------------------------------- | -------------------------------- |
| Application CPU                                | 5,714 RPS                        |
| Database CPU                                   | 5,517 RPS                        |
| Storage IOPS                                   | 3,750 RPS                        |
| Messaging                                      | 5,000 RPS                        |
| Fraud provider, if required for every transfer | 2,500 RPS without retries        |

A CPU upgrade alone cannot resolve these other bottlenecks.

This illustrates **bottleneck migration**: once one resource is improved, another resource may become limiting.

## **16.9 Evaluate a CPU optimization**

Suppose profiling identifies 2 ms of CPU demand in transfer business processing.

An improved implementation reduces this stage by 25%, saving:

\\[ 2(0.25)=0.5\text{ ms} \\]

New transfer CPU demand:

\\[ D_T'=8-0.5=7.5\text{ ms} \\]

New weighted demand:

\\[ D'=0.7(2)+0.2(7.5)+0.1(12) \\]

\\[ D'=4.1\text{ ms} \\]

| Metric                             | Baseline  | Optimized |
| ---------------------------------- | --------- | --------- |
| Transfer CPU demand                | 8 ms      | 7.5 ms    |
| Weighted CPU demand                | 4.2 ms    | 4.1 ms    |
| Normal application CPU utilization | 35%       | 34.17%    |
| CPU theoretical capacity           | 5,714 RPS | 5,854 RPS |
| CPU capacity improvement           | —         | 2.44%     |

Optimizing a prominent individual code path does not necessarily produce a large system-wide improvement.

Workload weighting matters.

## **16.10 Actual synthetic banking CPU microbenchmark**

I also executed a small Python computation containing:

- JSON parsing.
- HMAC-SHA256 signature validation.
- Basic transfer validation.
- Integer-cent balance calculations.
- Financial conservation verification.
- JSON response serialization.

### **Implementation**

```python
import hashlib
import hmac
import json
import statistics
import time

# Deliberately synthetic key and payload.
key = b"only-a-synthetic-benchmark-key"

payload = (
    b'{"source":"A","destination":"B",'
    b'"amount_cents":100000}'
)

signature = hmac.digest(
    key,
    payload,
    "sha256"
)


def process_transfer():
    actual_signature = hmac.digest(
        key,
        payload,
        "sha256"
    )

    if not hmac.compare_digest(
        actual_signature,
        signature
    ):
        raise ValueError("Invalid signature")

    request = json.loads(payload)

    amount = request["amount_cents"]

    if not 0 < amount <= 500_000:
        raise ValueError("Invalid amount")

    if request["source"] == request["destination"]:
        raise ValueError("Invalid destination")

    source_before = 200_000
    destination_before = 10_000

    if amount > source_before:
        raise ValueError("Insufficient balance")

    source_after = source_before - amount
    destination_after = destination_before + amount

    assert (
        source_after + destination_after
        == source_before + destination_before
    )

    return json.dumps(
        {
            "source_balance": source_after,
            "destination_balance": destination_after
        },
        separators=(",", ":")
    )


expected = {
    "source_balance": 100_000,
    "destination_balance": 110_000
}

assert json.loads(process_transfer()) == expected

# Warm-up.
for _ in range(1000):
    process_transfer()

cpu_samples = []
wall_samples = []

for _ in range(7):
    wall_start = time.perf_counter_ns()
    cpu_start = time.process_time_ns()

    for _ in range(20_000):
        process_transfer()

    cpu_samples.append(
        (time.process_time_ns() - cpu_start)
        / 20_000
        / 1000
    )

    wall_samples.append(
        (time.perf_counter_ns() - wall_start)
        / 20_000
        / 1000
    )

print(
    "CPU us/op:",
    statistics.median(cpu_samples)
)

print(
    "Wall us/op:",
    statistics.median(wall_samples)
)
```

The executed benchmark used an assertion for signature validation and did not include the explicit insufficient-balance check shown in this expanded teaching version. Accordingly, the timings apply to the executed, slightly smaller synthetic kernel.

### **Actual results**

Median CPU demand

# **5.261 µs**

Per synthetic operation

Median elapsed duration

# **5.261 µs**

Per synthetic operation

Seven trials of 20,000 operations were measured.

Trial-average CPU durations ranged from approximately 5.102 to 5.354 microseconds per operation.

The mathematical single-core-equivalent operation capacity is:

\\[ X\_{\text{microkernel}} \approx\frac{1}{5.261\times10^{-6}} \\]

\\[ \approx190000\text{ operations/s} \\]

**This is not 190,000 banking transfers per second.**

The benchmark did not perform:

- Network communication.
- TLS handshakes.
- Real customer authentication.
- Database transactions.
- Persistent double-entry journal writes.
- Concurrency-safe balance updates.
- External fraud checks.
- Transaction durability.
- Idempotency storage.
- Production observability.

It measures a small synthetic CPU kernel only.

# **17. Practical Laboratories**

## **Laboratory 021.1 — Inspect CPU information**

### **Linux**

```bash
lscpu
cat /proc/cpuinfo
nproc
```

Inspect container constraints where available:

```bash
cat /sys/fs/cgroup/cpu.max
cat /sys/fs/cgroup/cpu.stat
```

Determine:

| Property           | Investigation                       |
| ------------------ | ----------------------------------- |
| ISA                | x86-64, ARM64, etc.                 |
| Physical cores     | Available topology                  |
| Logical processors | OS-visible processors               |
| SMT                | Hardware contexts per core          |
| CPU flags          | SIMD and cryptographic support      |
| CPU quota          | Sustainable scheduled CPU allowance |
| CPU affinity       | Eligible logical processors         |

In virtual environments, some topology information may be unavailable or virtualized.

## **Laboratory 021.2 — Inspect machine instructions**

Create:

```c
int add(int a, int b)
{
    return a + b;
}
```

Compile to assembly:

```bash
gcc -O0 -S add.c -o add_O0.s
gcc -O2 -S add.c -o add_O2.s
```

Compare:

- Register selection.
- Stack accesses.
- Function prologue.
- Function epilogue.
- Number of instructions.
- Optimized arithmetic.

The compiler may implement an addition using a suitable address-calculation instruction such as `LEA`, depending on context.

## **Laboratory 021.3 — Simulate a two-bit branch predictor**

```python
class TwoBitPredictor:
    def __init__(self):
        self.state = 2

    def predict(self):
        return self.state >= 2

    def update(self, taken):
        if taken:
            self.state = min(
                3, self.state + 1
            )
        else:
            self.state = max(
                0, self.state - 1
            )


def simulate(outcomes):
    predictor = TwoBitPredictor()
    misses = 0

    for actual in outcomes:
        predicted = predictor.predict()

        if predicted != actual:
            misses += 1

        predictor.update(actual)

    return {
        "branches": len(outcomes),
        "misses": misses,
        "miss_rate": misses / len(outcomes)
    }


patterns = {
    "always_taken": [True] * 100,
    "always_not_taken": [False] * 100,
    "alternating": [True, False] * 50,
    "grouped": [True] * 50 + [False] * 50,
}

for name, outcomes in patterns.items():
    print(name, simulate(outcomes))
```

This simulator demonstrates a simple predictor state machine, not the predictor implemented in a modern commercial CPU.

## **Laboratory 021.4 — CPU affinity and parallel scaling**

Run the Python multiprocessing benchmark with different affinity masks:

```bash
taskset -c 0 python cpu_benchmark.py
taskset -c 0,1 python cpu_benchmark.py
taskset -c 0,1,2,3 python cpu_benchmark.py
```

Ensure the listed CPUs are available to your process.

Compare:

- Wall-clock time.
- CPU time.
- Parallel efficiency.
- Observed scheduling behavior.

Where hardware topology is available, compare:

- Two threads on the same physical core.
- Two threads on separate physical cores.

## **Laboratory 021.5 — Branch behavior**

Construct the native branch experiment using:

- All zeros.
- All ones.
- Grouped outcomes.
- Alternating outcomes.
- Random outcomes.

Compile with and without branch-conversion optimizations.

Inspect disassembly to determine whether a conditional branch remains.

Where supported, collect:

```bash
perf stat \
  -e cycles,instructions,branches,branch-misses \
  ./cpu_lab
```

Do not infer hardware branch miss rates from source code or timing alone.

## **Laboratory 021.6 — Dependency chain versus independent arithmetic**

Extend the native recurrence benchmark to:

| Independent chains |
| ------------------ |
| 1                  |
| 2                  |
| 4                  |
| 8                  |
| 16                 |

Keep total arithmetic updates equivalent.

Measure the point at which adding independent chains stops improving throughput.

Potential explanations include:

- Execution-unit throughput.
- Register pressure.
- Compiler spilling.
- Loop overhead.
- Front-end limits.

## **Laboratory 021.7 — Managed CPU diagnostics**

Run the C# parallel benchmark.

Compare:

- Sequential versus `Parallel.For`.
- 1, 2, 4 and 8 workers.
- Hardware acceleration enabled versus scalar implementations.
- Small versus large workloads.
- CPU time versus elapsed time.

Use BenchmarkDotNet for more rigorous managed-code microbenchmarks when available.

## **Laboratory 021.8 — Banking CPU capacity planning**

Using the banking reference model, evaluate:

| Scenario        | Balance share | Transfer share | Statement share |
| --------------- | ------------- | -------------- | --------------- |
| Normal          | 70%           | 20%            | 10%             |
| Payday          | 40%           | 50%            | 10%             |
| Statement-heavy | 50%           | 20%            | 30%             |

Calculate weighted CPU demand:

\\[ D=\sum_k w_kD_k \\]

Result:

| Scenario        | Weighted CPU demand | Capacity at 24 cores and 70% target |
| --------------- | ------------------- | ----------------------------------- |
| Normal          | 4.2 ms              | 4,000 RPS                           |
| Payday          | 6.0 ms              | 2,800 RPS                           |
| Statement-heavy | 6.2 ms              | 2,710 RPS                           |

This demonstrates that CPU capacity is fundamentally workload-dependent.

# **18. Software Testing and Experimental Result Analysis**

## **18.1 CPU model software tests**

```python
import math
import unittest


def cpu_time_seconds(
    instruction_count,
    cpi,
    frequency_hz
):
    if instruction_count < 0:
        raise ValueError("Negative instruction count")

    if cpi <= 0 or frequency_hz <= 0:
        raise ValueError("Invalid CPU parameters")

    return (
        instruction_count
        * cpi
        / frequency_hz
    )


def cpu_capacity(cores, demand, utilization):
    if cores <= 0 or demand <= 0:
        raise ValueError("Invalid capacity input")

    if not 0 <= utilization <= 1:
        raise ValueError("Invalid utilization")

    return cores * utilization / demand


class CpuModelTests(unittest.TestCase):

    def test_execution_time(self):
        time_s = cpu_time_seconds(
            12_000_000, 2, 3_000_000_000
        )

        self.assertAlmostEqual(time_s, 0.008)

    def test_capacity(self):
        result = cpu_capacity(
            24, 0.0042, 0.7
        )

        self.assertTrue(
            math.isclose(result, 4000)
        )

    def test_invalid_frequency(self):
        with self.assertRaises(ValueError):
            cpu_time_seconds(100, 1, 0)

    def test_invalid_utilization(self):
        with self.assertRaises(ValueError):
            cpu_capacity(8, 0.008, 1.5)

    def test_zero_operations(self):
        self.assertEqual(
            cpu_time_seconds(0, 1, 3e9),
            0
        )


if __name__ == "__main__":
    unittest.main()
```

This is a proposed local software verification suite, rather than a knowledge assessment.

## **18.2 Actual experimental verification**

| Experiment                                   | Actual execution                     |
| -------------------------------------------- | ------------------------------------ |
| Inspect reported CPU model and flags         | Executed                             |
| Inspect Python processor availability        | Executed                             |
| Compile native C benchmark                   | Successful                           |
| Inspect native branch assembly               | Executed; conditional jump confirmed |
| Grouped versus pseudorandom branch timing    | Seven trials executed                |
| One versus four arithmetic dependency chains | Seven trials executed                |
| Sequential Python workload                   | Three measured trials executed       |
| Python thread-pool comparisons               | Executed at 2, 4 and 8 workers       |
| Python process-pool comparisons              | Executed at 2, 4 and 8 workers       |
| Equivalent Python computation assertions     | Passed                               |
| Synthetic banking CPU kernel                 | Seven measured trials executed       |
| Synthetic financial conservation assertions  | Passed                               |
| Hardware cycle counter access                | Attempted; unavailable               |
| C# parallel benchmark                        | Supplied; not executed               |
| C# SIMD benchmark                            | Supplied; not executed               |
| Expanded CPU model unit tests                | Supplied; not executed               |
| Full banking application benchmark           | Not performed                        |

## **18.3 Interpretation of measured performance**

| Observation                                     | Supported conclusion                                                        | Unsupported conclusion                              |
| ----------------------------------------------- | --------------------------------------------------------------------------- | --------------------------------------------------- |
| Randomized branch kernel took \~8× longer       | Branch-input patterns significantly affected native kernel timing           | Exactly eight times as many branch misses           |
| Four arithmetic chains took \~¼ as long         | Independent chains and reduced loop overhead improved kernel execution time | Exactly four physical ALUs were used                |
| Eight Python processes achieved \~6.09× speedup | The workload benefited from process-based parallelism                       | The host has exactly eight dedicated physical cores |
| Synthetic transfer kernel used \~5.26 µs CPU    | That small benchmark is computationally inexpensive                         | Real transfers can complete in 5.26 µs              |

This distinction is an essential continuation of Lesson 020: explain measurements without overstating what they prove.

# **19. CPU Engineering Best Practices and Limitations**

## **19.1 Optimize CPU performance in the correct order**

A recommended methodology:

1. Establish business performance requirements.
2. Measure request throughput and latency.
3. Measure application CPU service demand.
4. Confirm whether CPU is the actual bottleneck.
5. Profile CPU-intensive code paths.
6. Investigate allocations and runtime behavior.
7. Choose more efficient algorithms and data structures.
8. Remove unnecessary computation.
9. Improve memory access and locality.
10. Examine instruction dependencies and branches where relevant.
11. Introduce vectorization when suitable.
12. Apply bounded parallel execution.
13. Verify correctness.
14. Repeat the benchmark.
15. Validate degraded-operation and peak-load capacity.

## **19.2 When adding CPU cores helps**

Additional cores can help when:

- Existing processors are genuinely CPU-saturated.
- Workloads contain independent tasks.
- Shared resources have sufficient capacity.
- Locks and synchronization are not dominant.
- Memory bandwidth is sufficient.
- The workload can be distributed effectively.

Adding cores may provide little benefit when:

- The bottleneck is storage.
- A single serialized resource limits throughput.
- The application waits on an external service.
- Memory bandwidth is already saturated.
- A runtime serializes CPU-bound execution.
- Database locking prevents concurrency.
- The workload is inherently sequential.

## **19.3 Common CPU architecture misconceptions**

| Misconception                                        | Correct interpretation                                            |
| ---------------------------------------------------- | ----------------------------------------------------------------- |
| 3 GHz means three billion instructions per second    | It describes clock frequency, not instruction throughput          |
| Every instruction takes one cycle                    | Instruction latencies differ                                      |
| IPC cannot exceed one                                | Superscalar processors can retire multiple instructions per cycle |
| 16 logical processors means 16 physical cores        | Logical contexts may share physical cores                         |
| More software threads always increase throughput     | Oversubscription and contention may decrease performance          |
| `async` makes CPU computation execute faster         | Asynchrony primarily helps avoid blocking during waiting          |
| Out-of-order execution changes program semantics     | Architectural correctness must be preserved                       |
| A CPU at 100% is always performing useful work       | Speculation, stalls and overhead can reduce useful throughput     |
| SIMD always gives speedup equal to lane count        | Memory and execution resource limits intervene                    |
| Branchless code is always faster                     | It depends on prediction behavior and work performed              |
| CPU utilization fully describes CPU capacity         | Frequency, throughput, contention and quotas also matter          |
| A fast microbenchmark establishes system scalability | End-to-end verification is still required                         |

## **19.4 Questions a solution architect should answer during design**

CPU infrastructure specifications alone are insufficient.

A credible capacity estimate should establish:

- CPU demand per business operation.
- Expected request mixture.
- Sustained processor throughput.
- Physical and logical topology where available.
- Cloud CPU quota and allocation.
- Failure-domain capacity.
- Impact of cryptography.
- Garbage collection and allocation pressure.
- External dependency demand.
- CPU-saturation behavior.
- SLO-constrained sustainable throughput.

Architecture decisions should be driven by measured business performance, not processor marketing specifications.

# **20. Summary, Formula Reference and Next Lesson**

## **20.1 CPU engineering formula reference**

| Concept                                | Formula                                        |
| -------------------------------------- | ---------------------------------------------- |
| Clock period                           | \\(T=1/f\\)                                    |
| Cycles per instruction                 | \\(CPI=C/I\\)                                  |
| Instructions per cycle                 | \\(IPC=I/C\\)                                  |
| CPU execution time                     | \\(T=I\times CPI/f\\)                          |
| Ideal instruction processing rate      | \\(IPC\times f\\)                              |
| Ideal pipeline cycles                  | \\(C=k+n-1\\)                                  |
| CPU utilization                        | \\(U=T\_{\text{CPU}}/(mT)\\)                   |
| CPU demand                             | \\(D=T\_{\text{CPU}}/N\\)                      |
| CPU capacity                           | \\(X\_{\max}=m/D\\)                            |
| Capacity at target utilization         | \\(X=mU/D\\)                                   |
| Weighted service demand                | \\(D=\sum_iw_iD_i\\)                           |
| Speedup                                | \\(S=T_1/T_N\\)                                |
| Parallel efficiency                    | \\(E=S/N\\)                                    |
| Branch misprediction rate              | \\(BMR=M/B\\)                                  |
| Cache misses per thousand instructions | \\(MPKI=1000M/I\\)                             |
| SIMD lane count                        | \\(N=W\_{\text{vector}}/W\_{\text{element}}\\) |

### **CPU performance equation**

\\[ \boxed{ T\_{\text{CPU}}= \frac{\text{Instruction count}\times CPI} {\text{Clock frequency}} } \\]

### **Amdahl's Law**

\\[ \boxed{ S(N)=\frac{1}{(1-p)+p/N} } \\]

### **Multiclass CPU utilization**

\\[ \boxed{ U=\frac{\sum_iX_iD_i}{m} } \\]

### **Approximate branch penalty model**

\\[ \boxed{ CPI\_{\text{effective}} \approx CPI\_{\text{base}}+ f_b p_m P_m } \\]

Each formula must be applied within its assumptions and measurement domain.

## **20.2 Integrated mental model**

Business requestSoftware algorithmCompiler or runtimeArchitectural instructionsFetch and decodePrediction and schedulingExecution unitsRegisters and memoryhierarchyInstruction retirementCycles, CPI and IPCCPU service demandResource utilizationThroughput and capacityScheduling and queueingdelaysSystem design decisions

The most important relationship from this lesson is:

> Software algorithms, compiler decisions and hardware execution behavior determine CPU service demand. CPU service demand, workload arrival rate and available processing capacity determine whether a system can scale.

## **20.3 Recommended reference books**

| Book                                                  | Author(s)                          | Relevant topics                                                             |
| ----------------------------------------------------- | ---------------------------------- | --------------------------------------------------------------------------- |
| *Computer Organization and Design*                    | David Patterson and John Hennessy  | ISA, datapaths, arithmetic, processor pipelines                             |
| *Computer Architecture: A Quantitative Approach*      | John Hennessy and David Patterson  | Instruction-level parallelism, superscalar execution, multicore performance |
| *Computer Systems: A Programmer's Perspective*        | Randal Bryant and David O'Hallaron | Machine code, processor architecture and program optimization               |
| *Systems Performance, 2nd Edition*                    | Brendan Gregg                      | CPU performance, profiling, hardware counters and benchmarking              |
| *Modern Operating Systems*                            | Andrew Tanenbaum and Herbert Bos   | Processor scheduling and hardware/OS interactions                           |
| *Operating Systems: Three Easy Pieces*                | Remzi and Andrea Arpaci-Dusseau    | CPU virtualization, processes, concurrency                                  |
| *Structured Computer Organization*                    | Andrew Tanenbaum and Todd Austin   | Computer architecture and machine-level organization                        |
| *Performance Modeling and Design of Computer Systems* | Mor Harchol-Balter                 | Quantitative resource and capacity modeling                                 |

### **Technical references**

- [Intel Software Developer Manuals and Optimization Resources](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html?utm_source=chatgpt.com)
- [AMD Developer Resources](https://www.amd.com/en/developer.html?utm_source=chatgpt.com)
- [Arm Architecture Documentation](https://developer.arm.com/documentation?utm_source=chatgpt.com)
- [Microsoft .NET hardware acceleration documentation](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.vector.ishardwareaccelerated?utm_source=chatgpt.com)
- [Microsoft .NET runtime metrics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/built-in-metrics-runtime?utm_source=chatgpt.com)
- [Python threading documentation](https://docs.python.org/3/library/threading.html?utm_source=chatgpt.com)
- [Linux kernel performance-event access documentation](https://www.kernel.org/doc/html/latest/admin-guide/sysctl/kernel.html?utm_source=chatgpt.com#perf-event-paranoid)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com)
- [Brendan Gregg — Systems Performance](https://www.brendangregg.com/systems-performance-2nd-edition-book.html?utm_source=chatgpt.com)

## **20.4 Next lesson**

# **Lesson 022 — Memory Hierarchy, Caches, NUMA and Locality**

In Lesson 021, we investigated how CPUs execute instructions.

However, an execution engine cannot process an instruction efficiently if its required data is unavailable.

A CPU may be capable of completing several instructions per cycle, yet spend many cycles waiting for memory.

Lesson 022 will investigate this fundamental performance problem.

### **Next lesson prompt**

```plaintext
Start Lesson 022 — Memory Hierarchy, Caches, NUMA
and Locality.

Continue Phase 03 — Computer Architecture, OS and
Runtime of our System Design Engineering Master
Roadmap and follow our established 20-section
learning standard.

Teach me in full technical detail, including memory
hierarchy fundamentals, CPU registers, SRAM, DRAM,
memory latency, memory bandwidth, memory access
patterns, temporal locality, spatial locality,
instruction caches, data caches, L1, L2 and L3
caches, cache lines, cache blocks, cache hits,
cache misses, cache mapping, direct-mapped caches,
fully associative caches, set-associative caches,
cache tags, index bits, offset bits, cache
associativity, replacement policies, compulsory
misses, capacity misses, conflict misses, coherence
misses, cache pollution, cache thrashing, inclusive,
exclusive and non-inclusive caches, write-through,
write-back, write-allocate, no-write-allocate,
dirty cache lines, store buffers, hardware
prefetching, software prefetching, average memory
access time (AMAT), memory-level parallelism,
memory bandwidth saturation, memory wall,
pointer chasing, data layout, array of structures,
structure of arrays, row-major and column-major
access, cache alignment, cache coherence, MESI,
MOESI, cache invalidation, false sharing, true
sharing, multicore cache behavior, memory
consistency versus coherence, NUMA architecture,
NUMA nodes, local and remote memory, memory
controllers, first-touch allocation, CPU and
memory affinity, NUMA imbalance, memory locality
optimization and hardware performance counter
investigation.

Include detailed mathematical derivations, internal
cache architecture diagrams, memory access
timelines, interactive cache-mapping, AMAT and
NUMA performance calculators, standalone C#/.NET
and Python implementations, native controlled
memory-performance experiments where supported,
sequential versus random memory access experiments,
cache-size sweeps, cache-line stride experiments,
false-sharing demonstrations, enterprise banking
scenarios and practical laboratories.

Include a complete enterprise banking memory
performance case study covering account caches,
transaction objects, financial journal processing,
JSON serialization, database buffer pools,
in-memory data structures, memory bandwidth,
CPU cache efficiency, false sharing, NUMA
placement, multicore scalability and combined
CPU-memory capacity planning.

Distinguish actual execution results from theoretical
models and illustrative assumptions.

No introductory metadata card, cumulative engineering
project, ZIP files or knowledge assessment.
```
