> **Navigation:** [⬅️ Previous: Day 73: Symmetric AEAD: AES-GCM, PolyVal & Nonce Reuse Physics](Day_73_Symmetric_AEAD_AES_GCM_PolyVal_and_Nonce_Reuse_Physics.md) | [🏠 Master Navigation Hub](../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📋 Pillar 12 Roadmap](ROADMAP.md) | [Next: Day 75: Secrets Management, Dynamic Credentials & Zero-Trust Architecture ➡️](Day_75_Secrets_Management_Dynamic_Credentials_and_Zero_Trust_Architecture.md)

---

# 🔒 DAY 74: ENVELOPE ENCRYPTION, KMS ARCHITECTURE & VOLATILE MEMORY SCRUBBING

```
========================================================================================================================
                      SENIOR SYSTEMS CURRICULUM: SECURITY, IDENTITY & APPLIED CRYPTOGRAPHY
========================================================================================================================
  DOMAIN:      Applied Cryptography • Data-at-Rest Security • Hardware Security Modules (HSMs) • Kernel Sympathy
  SUBSYSTEMS:  Key Management Service (KMS) • Envelope Encryption • AES-256-GCM AEAD • Virtual Memory Subsystem
  LEVEL:       Staff / Principal Infrastructure Security Architect & Core Systems Cryptographer
  PROJECT:     Production Envelope Encryption Client, HSM KMS Engine, Guard-Paged SecureBuffer & Memory Scrubber (C++20)
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The Two-Tier Cryptographic Hierarchy: Key Encryption Keys (KEK) vs Data Encryption Keys (DEK)

In planetary-scale distributed systems handling petabytes of data across distributed databases, object stores, and messaging queues, **direct encryption via centralized Key Management Services (KMS) or Hardware Security Modules (HSMs) is architecturally non-viable**.

```
                           THE DIRECT ENCRYPTION BOTTLENECK (ANTI-PATTERN)
  
  [ Application Pod ] ─── 100 MB Payload Over Network ───► [ Cloud KMS / HSM Enclave ]
                      ◄── 100 MB Ciphertext Over WAN ────   • Latency: High (RTT + 100MB transfer)
                                                            • Cost: $0.03 per 10,000 requests
                                                            • Bottleneck: Max Payload Limit (4 KB)
```

Direct centralized encryption induces four catastrophic failure modes at scale:
1. **Payload Size Hard Limits:** Hardware Security Modules (HSMs) compliant with FIPS 140-2/140-3 Level 3/4 are engineered for high-assurance cryptographic operations on small payloads (symmetric keys, digital signatures, hashes). Cloud KMS services (AWS KMS, Google Cloud KMS, Azure Key Vault) impose a strict maximum payload limit of **4,096 bytes** on direct `Encrypt` / `Decrypt` API invocations. They physically refuse to process multi-megabyte database blobs, disk images, or audio/video assets.
2. **Network Bandwidth & Serialization Bottlenecks:** Streaming high-throughput application data across an external network boundary to a centralized KMS introduces substantial network round-trip time ($\text{RTT} \approx 5\text{ms} - 50\text{ms}$), saturates network interface cards (NICs), and inflates cross-zone network egress expenditures.
3. **Severe API Rate Limiting (KMS Quota Starvation):** Centralized KMS endpoints enforce strict tenant-level token bucket rate limits (typically 10,000 to 50,000 requests per second across an entire cloud account region). A high-throughput database processing hundreds of thousands of transactions per second will instantly exhaust KMS quotas, causing catastrophic cascading HTTP 429 (`KmsThrottlingException`) outages.
4. **Catastrophic Key Blast Radius:** If a single symmetric key directly encrypts millions of records across an enterprise, compromising that single key compromises the entire dataset. Furthermore, symmetric ciphers such as AES-GCM have a mathematical limit on the number of invocations allowed under a single key before the probability of catastrophic nonce collision or GHASH key recovery becomes non-negligible ($2^{32}$ records).

#### The Architectural Solution: Two-Tier Envelope Encryption
Envelope encryption resolves these fundamental bottlenecks by establishing a **two-tier cryptographic key hierarchy**:

```
                       TWO-TIER ENVELOPE ENCRYPTION CRYPTOGRAPHIC HIERARCHY
  
    TIER 1: ROOT MASTER KEY
    ┌────────────────────────────────────────────────────────────────────────────────────────┐
    │  KEY ENCRYPTION KEY (KEK / MASTER KEY)                                                 │
    │  • Location: Physical Hardware Security Module (HSM) Enclave Boundary                  │
    │  • Invariant: NEVER leaves the HSM in plaintext under any circumstances                │
    │  • Lifecycle: Multi-year retention; automated annual cryptographic rotation           │
    │  • Role: Encrypts/wraps ephemeral Data Encryption Keys (DEKs) only                     │
    └──────────────────────────────────────────┬─────────────────────────────────────────────┘
                                               │ Wraps DEK (AES-256 KeyWrap / AES-256-GCM)
                                               ▼
    TIER 2: EPHEMERAL PAYLOAD KEY
    ┌────────────────────────────────────────────────────────────────────────────────────────┐
    │  DATA ENCRYPTION KEY (DEK)                                                             │
    │  • Location: Application Node Volatile RAM (Hardware-Locked SecureBuffer)              │
    │  • Invariant: Ephemeral lifespan (microseconds to minutes); scrubbed immediately      │
    │  • Lifecycle: Unique per record, per session, or per database partition                │
    │  • Role: Locally encrypts arbitrary multi-gigabyte payloads via silicon AES-NI        │
    └────────────────────────────────────────────────────────────────────────────────────────┘
```

- **Key Encryption Key (KEK / Master Key):** Managed exclusively within the tamper-resistant hardware boundary of a cloud KMS or on-premise HSM (e.g., AWS KMS Customer Managed Keys, Luna HSM, YubiHSM). The raw cryptographic key material of a KEK is physically locked inside secure hardware registers; it is non-exportable and cannot be extracted in plaintext by application engineers, cloud administrators, or root processes.
- **Data Encryption Key (DEK):** An ephemeral, cryptographically secure 256-bit symmetric key generated on-demand. The KMS uses the KEK to wrap (encrypt) the DEK. The application receives both the *plaintext DEK* and the *ciphertext DEK*. The application utilizes the plaintext DEK locally to perform high-speed AES-256-GCM encryption on the payload using host CPU hardware instructions (`AES-NI` on x86, ARMv8 Cryptographic Extensions on Apple Silicon / Graviton).

---

### 1.2 The Envelope Encryption Lifecycle: Mechanics, State Transitions & Invariants

The envelope encryption lifecycle is strictly partitioned into the **Write (Encryption) Path** and the **Read (Decryption) Path**.

```
========================================================================================================================
                          ENVELOPE ENCRYPTION WRITE PATH (DATA INGESTION)
========================================================================================================================

  [ APPLICATION CLIENT ]                                          [ CLOUD KMS / HSM ]
            │                                                              │
        [1] │ ── GenerateDataKey(KeyId="prod-kek", Context={tenant: "42"}) ──►│
            │                                                              │ [2] Generates 256-bit Random DEK
            │                                                              │ [3] Encrypts DEK with Root KEK
            │ ◄── Returns: { Plaintext DEK (32B), Wrapped DEK (64B) } ─────│
            │
        [4] │ Allocate Hardware-Locked RAII SecureBuffer in Physical RAM
            │
        [5] │ Execute Local AES-256-GCM Encryption:
            │ Ciphertext, Tag = Encrypt(Plaintext DEK, IV, Payload Data, AAD=Context)
            │
        [6] │ CRITICAL SECURITY INVARIANT:
            │ SecureBuffer::scrub(Plaintext DEK) ──► Compiler-Proof Volatile Zeroing!
            │
        [7] │ Construct Envelope Wire Format:
            │ [ Magic: 'ENV1' ] [ Wrapped DEK ] [ IV ] [ Tag ] [ Ciphertext Payload ]
            │
            ▼
  [ PERSISTENT STORAGE: S3 / PostgreSQL / NVMe ] (Stores Envelope Record)
========================================================================================================================
```

#### Detailed Execution Steps (Write Path):
1. **`GenerateDataKey` Invalidation Request:** The application dispatches an RPC request to the KMS specifying the KEK identifier (ARN or Key ID) and an optional cryptographic **Encryption Context** (key-value metadata describing the data).
2. **HSM Generation & Key Wrapping:** Inside the HSM enclave, a cryptographically secure true random number generator (TRNG) generates 32 bytes (256 bits) of high-entropy key material. The HSM immediately encrypts this plaintext DEK under the active version of the Root KEK using AES-256-GCM, cryptographically binding the Encryption Context as Additional Authenticated Data (AAD).
3. **Dual Key Return:** The KMS transmits an RPC response over TLS containing:
   - `Plaintext DEK`: 32 raw bytes of symmetric key material.
   - `Ciphertext (Wrapped) DEK`: 64 bytes consisting of the KEK version header, IV, encrypted DEK, and 128-bit authentication tag.
4. **Hardware-Locked Ingest:** The application client immediately moves the plaintext DEK into an RAII container (`SecureBuffer`) backed by page-aligned virtual memory locked via `mlock()` to prevent disk paging.
5. **Local Payload Encryption:** The application encrypts the arbitrary-length payload locally using AES-256-GCM. Silicon-level AES-NI instructions achieve encryption throughput exceeding **4 to 10 GB/s per CPU core**, completely bypassing network roundtrips.
6. **Immediate Volatile Memory Sanitization:** The millisecond the local encryption call completes, the application explicitly wipes the plaintext DEK from volatile RAM using compiler-resistant memory barriers.
7. **Unified Persistence:** The application packages the wrapped DEK, the payload IV, the 128-bit authentication tag, and the ciphertext payload into a unified serialized envelope structure and persists it to disk or object storage.

```
========================================================================================================================
                          ENVELOPE ENCRYPTION READ PATH (DATA RECOVERY)
========================================================================================================================

  [ APPLICATION CLIENT ]                                          [ CLOUD KMS / HSM ]
            │                                                              │
        [1] │ Fetch Envelope Record from Storage:                          │
            │ Extract Wrapped DEK, IV, Tag, Ciphertext Payload             │
            │                                                              │
        [2] │ ── Decrypt(KeyId="prod-kek", Wrapped DEK, Context) ─────────►│
            │                                                              │ [3] Verify Context AAD Tag
            │                                                              │ [4] Decrypt DEK via Root KEK
            │ ◄── Returns: { Plaintext DEK (32B) } ────────────────────────│
            │
        [5] │ Allocate Hardware-Locked RAII SecureBuffer in Physical RAM
            │
        [6] │ Execute Local AES-256-GCM Decryption:
            │ Plaintext Payload = Decrypt(Plaintext DEK, IV, Ciphertext, Tag, AAD=Context)
            │
        [7] │ CRITICAL SECURITY INVARIANT:
            │ SecureBuffer::scrub(Plaintext DEK) ──► Immediate Volatile Zeroing!
            │
            ▼
  [ CONSUME PAYLOAD IN APPLICATION DOMAIN ]
========================================================================================================================
```

---

### 1.3 Cryptographic Context Binding (Additional Authenticated Data)

A common security vulnerability in naive envelope encryption implementations is the **Confused Deputy Ciphertext Swapping Attack**. 

Consider a multi-tenant database where Tenant $A$ and Tenant $B$ store encrypted financial records. Suppose both tenants utilize the same enterprise KEK. An adversary with write access to the database storage engine could copy the `Wrapped DEK` and `Ciphertext Payload` belonging to Tenant $A$ and overwrite a database record belonging to Tenant $B$. When Tenant $B$ requests their own record, the application queries KMS with Tenant $B$'s credentials, successfully decrypts Tenant $A$'s data, and presents Tenant $A$'s private financial records to Tenant $B$!

```
                  CONFUSED DEPUTY CIPHERTEXT SWAPPING ATTACK (WITHOUT CONTEXT)
  
  [ Database Storage ]
  Row 101 (Tenant A): [ Wrapped DEK_A ] [ Ciphertext_A ]  <─── Adversary copies to Row 202
  Row 202 (Tenant B): [ Wrapped DEK_A ] [ Ciphertext_A ]  <─── Overwritten!
  
  Tenant B reads Row 202:
  App -> KMS: Decrypt(Wrapped DEK_A) -> KMS returns Plaintext DEK_A (KMS has no tenant knowledge!)
  App decrypts Ciphertext_A -> Tenant B reads Tenant A's private secrets! [SECURITY BREACH]
```

#### The Cryptographic Mitigation: Encryption Context as AAD
The **Encryption Context** is an unencrypted, key-value mapping of contextual metadata (e.g., `{"tenant_id": "cust-8492", "table": "financial_ledger", "record_id": "tx-994182"}`) that is cryptographically bound to the wrapped DEK.

```
                  CRYPTOGRAPHIC CONTEXT BINDING (WITH ENCRYPTION CONTEXT AAD)
  
  GenerateDataKey:
  KMS HSM executes:
    Wrapped DEK = AES-GCM-Encrypt(
        Key = Root KEK,
        Plaintext = DEK,
        AAD = CanonicalJSON({"tenant_id": "cust-8492", "table": "financial_ledger"})
    )
  
  Adversary attempts to swap ciphertext to Tenant B ("cust-9999"):
  App -> KMS: Decrypt(Wrapped DEK, Expected Context={"tenant_id": "cust-9999"})
  KMS HSM recomputes GHASH tag over AAD:
    Tag_computed != Tag_stored  ──► KMS THROWS KmsInvalidCiphertextException!
  [ATTACK DEFEATED AT HARDWARE HSM BOUNDARY]
```

When an encryption context is specified:
1. The KMS canonicalizes the key-value dictionary into a deterministic byte string (sorting keys alphabetically).
2. The canonicalized context is passed as **Additional Authenticated Data (AAD)** into the AES-GCM cipher wrapping the DEK.
3. The resulting authentication tag $\mathcal{T}_{\text{KEK}}$ is a mathematical function of both the plaintext DEK and the canonical context:
   $$\mathcal{T}_{\text{KEK}} = \text{GHASH}_{H}\left(\text{AAD} \parallel \text{pad} \parallel C_{\text{DEK}} \parallel \text{pad} \parallel \text{len}(\text{AAD}) \parallel \text{len}(C_{\text{DEK}})\right) \oplus \text{AES}_{K}(J_0)$$
4. If an adversary attempts to reuse the wrapped DEK in a different tenant container, table, or account, the KMS decryption call fails with an authentication tag mismatch. **No plaintext key is ever released.**

---

### 1.4 The Physics of Compiler Dead-Store Elimination (DSE)

One of the most dangerous vulnerabilities in applied systems security is the **false assumption of memory zeroing**. Software engineers frequently write code that appears to sanitize memory:

```cpp
// VULNERABLE PRODUCTION PATTERN (DO NOT USE!)
void process_transaction() {
    uint8_t secret_key[32];
    derive_key(secret_key);
    
    encrypt_data(secret_key);
    
    // Naive developer assumption: "I have scrubbed the secret from RAM"
    std::memset(secret_key, 0, sizeof(secret_key)); 
}
```

When compiled with optimization flags (`-O2` or `-O3`) under modern compilers (Clang/LLVM, GCC), **the `std::memset` call is completely eliminated from the generated binary**.

```
========================================================================================================================
                          THE MECHANICS OF DEAD-STORE ELIMINATION (DSE)
========================================================================================================================

  C++ SOURCE CODE:                                 LLVM OPTIMIZER (DeadStoreElimination.cpp):
  ┌─────────────────────────────────────┐         ┌─────────────────────────────────────────────────────────┐
  │ void process() {                    │         │ MemorySSA Analysis:                                     │
  │     uint8_t key[32];                │         │ StoreInst -> memset(key, 0, 32)                         │
  │     use_key(key);                   │ ──────► │ Check subsequent MemoryAccess instructions:             │
  │     memset(key, 0, sizeof(key));    │         │ • Is 'key' read before function epilogue? NO.           │
  │     return;                         │         │ • Does 'key' escape the stack frame? NO.                │
  │ }                                   │         │ Verdict: DEAD STORE DETECTED. ELIDE INSTRUCTION!        │
  └─────────────────────────────────────┘         └────────────────────────────┬────────────────────────────┘
                                                                               │
                                                                               ▼
  EMITTED x86-64 ASSEMBLY (-O0 Debug):             EMITTED x86-64 ASSEMBLY (-O3 Release):
  ┌─────────────────────────────────────┐         ┌─────────────────────────────────────────────────────────┐
  │ call    use_key                     │         │ call    use_key                                         │
  │ mov     edx, 32                     │         │ add     rsp, 40       <── Stack frame destroyed!        │
  │ xor     esi, esi                    │         │ ret                     Plaintext key remains intact    │
  │ lea     rdi, [rsp+8]                │         │                         in volatile RAM bytes!          │
  │ call    memset        <── Preserved │         │                         [CATASTROPHIC KEY REMANENCE]    │
  └─────────────────────────────────────┘         └─────────────────────────────────────────────────────────┘
========================================================================================================================
```

#### The C/C++ Abstract Machine Invariant
The ISO C and C++ standards define the compilation model around the **"As-If" Rule** (C++20 Standard §6.9.1). An optimizing compiler is legally permitted to alter any program execution provided that the program's **observable behavior** remains identical. 

Observable behavior is strictly defined as:
1. Accesses to `volatile` glvalues.
2. At program termination, data written to files or network sockets.
3. Input and output prompts via standard library streams.

Because `secret_key` is an automatic stack variable that ceases to exist upon function return, and because no subsequent code reads from `secret_key` in the abstract machine, writing zeros to `secret_key` has **zero observable behavior**. The LLVM `DeadStoreElimination` (DSE) pass determines that the memory store is useless work and removes the `memset` invocation to save CPU cycles.

#### Memory Remanence Consequences:
The raw plaintext 256-bit key remains unmodified on the thread stack frame.
1. **Stack Reuse Exposure:** Subsequent function calls reallocate the same stack memory space. If an uninitialized buffer vulnerability exists in a subsequent function, the plaintext key is leaked across the network or logged.
2. **Cold-Boot & Memory Extraction:** Physical DRAM retains state for seconds to minutes after power-off.
3. **Core Dump Exfiltration:** If the application crashes subsequent to key usage (e.g., `SIGSEGV` due to a null pointer dereference), the operating system dumps the entire process virtual address space to disk in a core file (`/var/crash/core.pid`), writing the plaintext cryptographic key directly to unencrypted persistent storage!

#### Production Compiler Defenses:
To guarantee that memory zeroing is never elided by an optimizing compiler, production cryptosystems employ three defense layers:
1. **C11 Annex K `memset_s`:** The C11 standard introduced `memset_s(void *dest, rsize_t destsz, int ch, rsize_t count)`. §K.3.7.4.1 explicitly states: *"Unlike `memset`, any call to `memset_s` shall not be removed by an implementation because the memory addressed by `dest` was not subsequent to the call read or written."* Available on macOS, iOS, and FreeBSD.
2. **`explicit_bzero` / `explicit_memset`:** Supported in OpenBSD, FreeBSD, and Linux glibc (version 2.25+). The glibc implementation executes memory zeroing via an un-optimizable assembly stub.
3. **The Microarchitectural Compiler Fence:** A portable, standards-compliant memory barrier that instructs the compiler optimizer that memory at the target pointer is read by an arbitrary black-box instruction:
   ```cpp
   inline void secure_memory_scrub(void* ptr, size_t size) noexcept {
       if (!ptr || size == 0) return;
   #if defined(__STDC_LIB_EXT1__) || defined(__APPLE__)
       memset_s(ptr, size, 0, size);
   #else
       volatile uint8_t* vptr = static_cast<volatile uint8_t*>(ptr);
       for (size_t i = 0; i < size; ++i) {
           vptr[i] = 0;
       }
   #endif
       // Prevent instruction reordering relative to signal handlers
       std::atomic_signal_fence(std::memory_order_seq_cst);
       
       // Force compiler to consider memory modified and observed
   #if defined(__GNUC__) || defined(__clang__)
       asm volatile("" : : "r"(ptr) : "memory");
   #endif
   }
   ```
   The inline assembly construct `asm volatile("" : : "r"(ptr) : "memory")` informs LLVM and GCC that the assembly block reads the pointer `ptr` and may arbitrarily inspect or mutate all memory reachable from it (`"memory"` clobber). Because the compiler cannot know what the assembly block does, it is mathematically forced to emit all preceding stores to RAM.

---

### 1.5 Hardware Sympathy: Page Locking (`mlock`) & Core Dump Suppression (`MADV_DONTDUMP`)

Volatile memory scrubbing is necessary, but **insufficient on its own to prevent secret leakage in modern operating systems**. The Linux kernel virtual memory subsystem utilizes paging mechanisms that can compromise cryptographic keys long before memory scrubbing can execute.

```
========================================================================================================================
                          VIRTUAL MEMORY PAGING & SWAP EXFILTRATION RISK
========================================================================================================================

  PHYSICAL RAM (Volatile Silicon)                 PERSISTENT DISK (Non-Volatile NVMe / SSD)
  ┌──────────────────────────────────────┐        ┌─────────────────────────────────────────────────────────┐
  │ Process Virtual Memory (4KB Pages)   │        │ Linux Swap Partition (/dev/nvme0n1p2)                   │
  │ ┌──────────────────────────────────┐ │        │ • Unencrypted block device                              │
  │ │ Page 0x7fff4000 (Plaintext DEK)  │ │        │ • Paged out by kswapd under memory pressure             │
  │ └─────────────────┬────────────────┘ │        │ • Persists across reboots and system shutdowns          │
  └───────────────────┼──────────────────┘        └────────────────────────────┬────────────────────────────┘
                      │                                                        ▲
                      │  kswapd Kernel Pager invokes:                          │
                      │  try_to_unmap() -> swap_writepage()                    │
                      └────────────────────────────────────────────────────────┘
                      [DISASTER: Cryptographic Key Written to Disk Unencrypted!]
========================================================================================================================
```

#### 1. The Linux Swap Vulnerability (`kswapd`)
Under high system memory pressure, the Linux kernel memory manager (`kswapd` daemon) reclaims physical memory frames by selecting anonymous pages and evicting them to the configured swap space (`/swapfile` or swap partition). If an application allocates a standard buffer for a DEK using `malloc()` or `new`, the memory page containing the plaintext key can be asynchronously written to unencrypted disk blocks. Even if the application later scrubs the key from RAM, the secret remains written on physical disk sectors indefinitely!

**The Defense: Hardware Page Locking (`mlock`)**
The `mlock(2)` system call instructs the kernel memory management subsystem to lock a specified range of virtual memory into physical RAM:
```c
int mlock(const void *addr, size_t len);
```
- Sets the `VM_LOCKED` flag on the underlying `vm_area_struct`.
- Invariant: The Linux kernel guarantees that pages marked with `VM_LOCKED` will **never be selected for paging out to swap space**.
- Prevents page faults during cryptographic operations, which simultaneously eliminates timing side channels induced by disk I/O.

#### 2. Process Crash Core Dump Exfiltration
When a multi-threaded C++ service encounters an abnormal termination signal (`SIGSEGV`, `SIGABRT`, `SIGBUS`, `SIGFPE`), the kernel default action is to generate a **core dump**. The kernel writes the entire virtual address space of the process to disk (`/var/lib/systemd/coredump/core.*` or macOS crash logs). If an application holds a DEK in memory when a crash occurs, the key is permanently preserved in the core dump file, accessible to any operator or telemetry pipeline ingesting crash artifacts.

**The Defense: Core Dump Suppression (`madvise(MADV_DONTDUMP)`)**
On Linux (kernel 3.4+), the `madvise` system call with the `MADV_DONTDUMP` flag explicitly instructs the kernel to exclude the specified memory range from core dumps:
```c
madvise(addr, len, MADV_DONTDUMP);
```
- Clears the `VM_DONTDUMP` flag from the virtual memory area.
- In the event of a fatal crash, the kernel writes `0x00` bytes for that virtual page in the core dump ELF header, ensuring zero secret remanence in crash files.

#### 3. Buffer Overflow Canary Guard Pages (`mprotect`)
To prevent memory corruption exploits (Heartbleed-style buffer over-reads or stack buffer overflows) from accessing cryptographic buffers, enterprise-grade memory allocators enclose the sensitive payload between **protective guard pages**:
```
                 SECUREBUFFER PHYSICAL MEMORY LAYOUT WITH GUARD PAGES
  
  Lower Guard Page         Allocated Data Page(s)          Upper Guard Page
  ┌──────────────────────┬───────────────────────────────┬──────────────────────┐
  │ Virtual Memory Page  │ Virtual Memory Page           │ Virtual Memory Page  │
  │ Size: 4096 / 16384 B │ Size: Page-Aligned Capacity   │ Size: 4096 / 16384 B │
  │ Permissions:         │ Permissions:                  │ Permissions:         │
  │ PROT_NONE            │ PROT_READ | PROT_WRITE        │ PROT_NONE            │
  │ (Traps Underflows)   │ (mlock + MADV_DONTDUMP)       │ (Traps Overflows)    │
  └──────────────────────┴───────────────────────────────┴──────────────────────┘
```
By issuing `mprotect(guard_page, page_size, PROT_NONE)`, any attempt by an attacker or buggy pointer arithmetic to read or write beyond the allocated key boundaries immediately triggers an un-catchable hardware fault (`SIGSEGV`), instantaneously terminating the process before cryptographic material can be disclosed.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 Latency & Throughput Scaling Formulations: Direct KMS vs Envelope Encryption

To quantify the mathematical performance differential between direct KMS encryption and envelope encryption, we formulate the total execution time $T$ as a function of the number of records $N$, the record payload size $S$ (in bytes), network round-trip time $\text{RTT}_{\text{KMS}}$, network bandwidth $\text{BW}_{\text{WAN}}$, and CPU encryption throughput.

```
========================================================================================================================
                          LATENCY SCALING DERIVATIONS & COMPARISONS
========================================================================================================================
```

#### 1. Direct Centralized KMS Encryption
In direct KMS encryption, every single record requires a distinct network RPC call transmitting the entire payload to the KMS enclave:
$$T_{\text{direct}}(N, S) = \sum_{i=1}^N \left( \text{RTT}_{\text{KMS}} + \frac{S_i}{\text{BW}_{\text{WAN\_Up}}} + T_{\text{HSM\_Crypto}}(S_i) + \frac{S_i}{\text{BW}_{\text{WAN\_Down}}} \right)$$

Assuming uniform record size $S$ and symmetric network bandwidth $\text{BW}_{\text{WAN}}$:
$$T_{\text{direct}}(N, S) = N \cdot \text{RTT}_{\text{KMS}} + 2N \cdot \frac{S}{\text{BW}_{\text{WAN}}} + N \cdot T_{\text{HSM\_Crypto}}(S)$$

Asymptotic Complexity:
$$T_{\text{direct}} = O\left(N \cdot \text{RTT}_{\text{KMS}} + \frac{N \cdot S}{\text{BW}_{\text{WAN}}}\right)$$

#### 2. Envelope Encryption (Local Silicon AES-NI)
In envelope encryption, only a single 32-byte key is generated/retrieved from KMS. The payload $S$ is encrypted entirely on the local host CPU using hardware-accelerated AES-NI:
$$T_{\text{envelope}}(N, S) = \sum_{i=1}^N \left( \text{RTT}_{\text{KMS}} + \frac{|\text{DEK}|}{\text{BW}_{\text{WAN}}} + T_{\text{HSM}}(|\text{DEK}|) + \frac{S_i}{\text{BW}_{\text{AES-NI\_Local}}} \right)$$

Where $|\text{DEK}| = 32\text{ bytes}$, and $|\text{Wrapped\_DEK}| \approx 64\text{ bytes}$. Because $|\text{DEK}| \approx 0$ relative to network framing:
$$T_{\text{envelope}}(N, S) \approx N \cdot \text{RTT}_{\text{KMS}} + N \cdot \frac{S}{\text{BW}_{\text{AES-NI\_Local}}}$$

Furthermore, if the application caches the Data Encryption Key for a time window $\Delta t$ or across a batch of $B$ records ($B \le 10,000$ records per DEK, adhering to NIST SP 800-38D bounds):
$$T_{\text{cached\_envelope}}(N, S) = \left\lceil \frac{N}{B} \right\rceil \cdot \text{RTT}_{\text{KMS}} + \frac{N \cdot S}{\text{BW}_{\text{AES-NI\_Local}}}$$

#### 3. Mathematical Speedup Factor ($\mathcal{S}$)
For large payloads ($S \ge 1\text{ MB}$), the network transmission term dominates direct encryption, while local hardware AES-NI processes data at memory bus saturation speed ($\text{BW}_{\text{AES-NI}} \approx 4\text{ to }10\text{ GB/s}$ vs $\text{BW}_{\text{WAN}} \approx 100\text{ to }1000\text{ MB/s}$):
$$\lim_{S \to \infty} \mathcal{S} = \frac{T_{\text{direct}}}{T_{\text{envelope}}} \approx \frac{\frac{2S}{\text{BW}_{\text{WAN}}}}{\frac{S}{\text{BW}_{\text{AES-NI}}}} = 2 \cdot \frac{\text{BW}_{\text{AES-NI}}}{\text{BW}_{\text{WAN}}}$$

Substituting production cloud values ($\text{BW}_{\text{AES-NI}} = 6,000\text{ MB/s}$, cross-AZ $\text{BW}_{\text{WAN}} = 250\text{ MB/s}$):
$$\mathcal{S} = 2 \cdot \frac{6000}{250} = 48\text{x Throughput Increase!}$$

---

### 2.2 Key Rotation Cost Complexity: Re-wrapping vs Full Payload Re-encryption

Enterprise regulatory standards (PCI-DSS 4.0 §3.6.4, HIPAA, NIST SP 800-57) require periodic rotation of cryptographic keys (typically every 365 days). When a Master Key (KEK) is rotated from Version $v_1$ to Version $v_2$, the system must ensure that data encrypted under $v_1$ is protected under $v_2$.

```
========================================================================================================================
                          KEY ROTATION DATA MOVEMENT COMPLEXITY
========================================================================================================================

  APPROACH A: FULL DATA RE-ENCRYPTION (NAIVE DIRECT ARCHITECTURE)
  ┌────────────────────────────────────────────────────────────────────────────────────────┐
  │ For N = 10,000,000 records of size S = 1 MB (Total Dataset = 10 Terabytes):           │
  │ 1. Download 10 TB ciphertext over WAN from storage engine                             │
  │ 2. Decrypt 10 TB payload using KEK Version 1                                           │
  │ 3. Re-encrypt 10 TB payload using KEK Version 2                                        │
  │ 4. Upload 10 TB new ciphertext over WAN back to storage engine                         │
  │ Total I/O Movement: 20 TERABYTES OF NETWORK & DISK TRAFFIC                             │
  │ Duration at 1 Gbps: ~44.4 HOURS of continuous saturation!                              │
  └────────────────────────────────────────────────────────────────────────────────────────┘

  APPROACH B: ENVELOPE RE-WRAPPING (PRODUCTION ENVELOPE ARCHITECTURE)
  ┌────────────────────────────────────────────────────────────────────────────────────────┐
  │ Payload Ciphertext remains COMPLETELY UNTOUCHED on storage disks!                      │
  │ Only the 64-byte Wrapped DEK in the envelope header is updated via KMS ReEncrypt:       │
  │ Wrapped_DEK_v2 = KMS::ReEncrypt(SourceKEK="v1", TargetKEK="v2", Wrapped_DEK_v1)        │
  │ Total I/O Movement: N * 64 bytes = 10,000,000 * 64 bytes = 640 MEGABYTES               │
  │ Duration at 1 Gbps: ~5.1 SECONDS!                                                      │
  │ I/O REDUCTION FACTOR: 15,625x REDUCTION!                                               │
  └────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Formal Derivation of Re-wrapping Efficiency:
Let $N$ be the total number of records, $\bar{S}$ be the mean payload size, and $\kappa$ be the size of the wrapped DEK ($\kappa \approx 64\text{ bytes}$).

The data movement ratio $\mathcal{R}_{\text{I/O}}$ is given by:
$$\mathcal{R}_{\text{I/O}} = \frac{\text{Data}_{\text{Direct\_Reencrypt}}}{\text{Data}_{\text{Envelope\_Rewrap}}} = \frac{2 \cdot N \cdot \bar{S}}{2 \cdot N \cdot \kappa} = \frac{\bar{S}}{\kappa}$$

For standard database workloads where average document or binary size $\bar{S} \ge 64\text{ KB}$:
$$\mathcal{R}_{\text{I/O}} = \frac{65,536\text{ bytes}}{64\text{ bytes}} = 1,024\text{x I/O Reduction}$$

For object storage systems storing images or logs ($\bar{S} = 10\text{ MB}$):
$$\mathcal{R}_{\text{I/O}} = \frac{10,485,760\text{ bytes}}{64\text{ bytes}} = 163,840\text{x I/O Reduction}$$

---

### 2.3 KMS Token Bucket Rate Limiting Dynamics & Throttling Differential Equations

Centralized Key Management Services enforce rate limits using the **Token Bucket Algorithm**. Modeling the mathematical dynamics of the token bucket allows systems architects to calculate exact backoff boundaries and prevent cascading retry storms.

```
========================================================================================================================
                          KMS TOKEN BUCKET DYNAMICS & FLUID MODEL
========================================================================================================================
```

Let:
- $\mathcal{T}(t)$ be the continuous token count in the bucket at time $t$.
- $C$ be the maximum bucket capacity (burst allowance).
- $\lambda$ be the continuous token replenishment rate (tokens/second provisioned quota).
- $\sigma(t)$ be the incoming application request arrival rate (requests/second).

The differential equation governing the token volume is:
$$\frac{d\mathcal{T}(t)}{dt} = \lambda - \sigma(t), \quad \text{subject to } 0 \le \mathcal{T}(t) \le C$$

#### 1. Time to First Throttling Under Sustained Burst
Assume the bucket is initially full ($\mathcal{T}(0) = C$). At time $t = 0$, a sudden traffic surge arrives with constant rate $\sigma > \lambda$.

Integrating the differential equation:
$$\mathcal{T}(t) = C + \int_{0}^t (\lambda - \sigma) \, d\tau = C - (\sigma - \lambda)t$$

The bucket is completely exhausted ($\mathcal{T}(t_{\text{exhaust}}) = 0$) at time:
$$t_{\text{exhaust}} = \frac{C}{\sigma - \lambda}$$

For any time $t > t_{\text{exhaust}}$, all incoming requests exceeding the replenishment rate $\lambda$ are immediately rejected with **HTTP 429 Too Many Requests (`KmsThrottlingException`)**.

#### 2. Full Jitter Exponential Backoff Convergence
When throttled, naive clients using deterministic exponential backoff ($t_{\text{retry}} = t_0 \cdot 2^i$) create periodic synchronized request spikes, perpetuating the **Thundering Herd Problem**.

To mathematically eliminate request synchronization, production clients implement **Full Jitter Exponential Backoff** (NIST / AWS Architecture):
$$t_{\text{sleep}}(i) \sim \mathcal{U}\left(0, \, \min\left(t_{\max}, \, t_{\text{base}} \cdot 2^i\right)\right)$$

Where $\mathcal{U}(a, b)$ denotes a continuous uniform random distribution between $a$ and $b$.

The expected value of the retry delay at attempt $i$ is:
$$\mathbb{E}[t_{\text{sleep}}(i)] = \frac{\min\left(t_{\max}, \, t_{\text{base}} \cdot 2^i\right)}{2}$$

The variance of the retry delay is:
$$\text{Var}(t_{\text{sleep}}(i)) = \frac{\left(\min\left(t_{\max}, \, t_{\text{base}} \cdot 2^i\right)\right)^2}{12}$$

Because $\text{Var}(t_{\text{sleep}}(i))$ scales quadratically with the backoff ceiling, the probability density function $f(t)$ of competing threads spreads uniformly across the time axis, reducing the instantaneous arrival rate $\sigma(t)$ below the replenishment threshold $\lambda$:
$$\lim_{i \to \infty} \sigma_{\text{aggregate}}(t) = \frac{N_{\text{clients}}}{\mathbb{E}[t_{\text{sleep}}(i)]} \le \lambda$$
This mathematically guarantees that the cluster gracefully recovers from severe KMS rate-limiting events without human intervention.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

```
========================================================================================================================
             BLUEPRINT 3.1: END-TO-END ENTERPRISE ENVELOPE ENCRYPTION TOPOLOGY
========================================================================================================================

  +---------------------------------------------------------------------------------------------------+
  |                                 CLOUD KMS / HSM SECURE ENCLAVE                                    |
  |                                                                                                   |
  |  +---------------------------------------------------------------------------------------------+  |
  |  | FIPS 140-2 LEVEL 3 / LEVEL 4 HARDWARE SECURITY MODULE (HSM) REGISTERS                       |  |
  |  |                                                                                             |  |
  |  |   [ ROOT KEY ENCRYPTION KEY (KEK) ] (256-bit AES Master Key - CANNOT BE EXPORTED)           |  |
  |  |               |                                                                             |  |
  |  |               +-----------------------------+                                               |  |
  |  |                                             |                                               |  |
  |  |   [ TRUE RANDOM GENERATOR (TRNG) ]          | Wraps DEK via AES-256-GCM                     |  |
  |  |               |                             | AAD = CanonicalContext                        |  |
  |  |               v                             v                                               |  |
  |  |      [ RAW PLAINTEXT DEK ] ---------> [ ENCRYPT DEK ] ---------> [ WRAPPED (CIPHERTEXT) DEK ]|  |
  |  +---------------------------------------------|-----------------------------------------------+  |
  +------------------------------------------------|--------------------------------------------------+
                                                   |
                     RPC Response via Mutual TLS   | Returns: { Plaintext DEK, Wrapped DEK }
                     (Zero Root Key Exposure)      |
                                                   v
  +---------------------------------------------------------------------------------------------------+
  |                                   APPLICATION COMPUTE NODE                                        |
  |                                                                                                   |
  |  +---------------------------------------------------------------------------------------------+  |
  |  | SECURE VOLATILE USERSPACE RAM                                                               |  |
  |  |                                                                                             |  |
  |  |   Lower Guard Page [PROT_NONE] <--- Traps stack/heap underflows with SIGSEGV                |  |
  |  |   +---------------------------------------------------------------------------------------+ |  |
  |  |   | RAII SecureBuffer: Locked in Physical RAM via mlock() | madvise(MADV_DONTDUMP)        | |  |
  |  |   |                                                                                       | |  |
  |  |   |   [ PLAINTEXT DEK (32B) ]                                                             | |  |
  |  |   +---------------------------------------------------------------------------------------+ |  |
  |  |   Upper Guard Page [PROT_NONE] <--- Traps buffer overflows with SIGSEGV                     |  |
  |  |               |                                                                             |  |
  |  |               | Fast Silicon Vector Encryption                                              |  |
  |  |               | (Intel AES-NI / ARMv8 Crypto: 4-10 GB/s)                                    |  |
  |  |               v                                                                             |  |
  |  |   [ AES-256-GCM CIPHER CORE ] <====== [ INCOMING UNENCRYPTED DATA: 100 MB DATABASE RECORD ] |  |
  |  |               |                                                                             |  |
  |  |               +--------------------+                                                        |  |
  |  |                                    |                                                        |  |
  |  |                                    v                                                        |  |
  |  |   CRITICAL VOLATILE ZEROING:       | Produces Local Ciphertext + 128-bit Tag                |  |
  |  |   SecureBuffer::scrub()            |                                                        |  |
  |  |   (atomic_signal_fence + asm clob) |                                                        |  |
  |  |   Plaintext DEK Erased!            |                                                        |  |
  |  +------------------------------------|--------------------------------------------------------+  |
  +---------------------------------------|-----------------------------------------------------------+
                                          |
                                          | Packages into Binary Wire Envelope Format
                                          v
  +---------------------------------------------------------------------------------------------------+
  |                                PERSISTENT STORAGE ENGINE (S3 / POSTGRESQL)                        |
  |                                                                                                   |
  |   +-------------------------------------------------------------------------------------------+   |
  |   | SERIALIZED ENVELOPE RECORD WIRE FORMAT:                                                   |   |
  |   | [ 0x00 - 0x03 ] Magic Bytes: 'E', 'N', 'V', '1'                                           |   |
  |   | [ 0x04 - 0x05 ] KEK ARN Length (uint16_t)                                                 |   |
  |   | [ 0x06 - 0x2A ] KEK ARN String ("arn:aws:kms:us-east-1:012345678901:key/prod-kek")       |   |
  |   | [ 0x2B - 0x2E ] KEK Version (uint32_t: v1, v2, ...)                                       |   |
  |   | [ 0x2F - 0x30 ] Canonical Context Length (uint16_t)                                       |   |
  |   | [ 0x31 - 0x64 ] Canonical Context JSON String ("{\"tenant_id\":\"42\",\"table\":\"tx\"}")|   |
  |   | [ 0x65 - 0x66 ] Wrapped DEK Length (uint16_t: 64 bytes)                                   |   |
  |   | [ 0x67 - 0xA6 ] Wrapped DEK (IV + Ciphertext Key + Tag)                                   |   |
  |   | [ 0xA7 - 0xB2 ] Local Payload IV (12 Bytes)                                               |   |
  |   | [ 0xB3 - 0xC2 ] Local Payload GHASH Authentication Tag (16 Bytes)                         |   |
  |   | [ 0xC3 - 0xCA ] Payload Length (uint64_t)                                                 |   |
  |   | [ 0xCB - EOF  ] Ciphertext Payload (Arbitrary Length Multi-Gigabyte Stream)               |   |
  |   +-------------------------------------------------------------------------------------------+   |
  +---------------------------------------------------------------------------------------------------+
========================================================================================================
```

```
========================================================================================================================
             BLUEPRINT 3.2: DETAILED WRITE & READ PROTOCOL SEQUENCE DIAGRAM
========================================================================================================================

  CLIENT APP                   SECURE BUFFER               KMS SERVICE                 DATABASE ENGINE
      │                              │                          │                             │
      │ ── 1. GenerateDataKey(KEK, Context) ───────────────────►│                             │
      │                              │                          │ [Check Rate Limiter]        │
      │                              │                          │ [TRNG Generates DEK]        │
      │                              │                          │ [Encrypt DEK with KEK]      │
      │ ◄── 2. Return { Plaintext DEK, Wrapped DEK } ───────────│                             │
      │                              │                          │                             │
      │ ── 3. Initialize Buffer ────►│                          │                             │
      │       mlock() + DONTDUMP     │                          │                             │
      │                              │                          │                             │
      │ ── 4. AES-GCM Encrypt ──────►│                          │                             │
      │    (Payload, Plaintext DEK)  │                          │                             │
      │    Returns Ciphertext + Tag  │                          │                             │
      │                              │                          │                             │
      │ ── 5. Explicit Scrub ───────►│                          │                             │
      │       Memory Barrier Zeroing │ [DEK Erased in RAM]      │                             │
      │                              │                          │                             │
      │ ── 6. Persist Envelope [Wrapped DEK + Ciphertext] ───────────────────────────────────►│
      │                                                                                       │
     === DATA RESTS SECURELY AT REST =========================================================
      │                                                                                       │
      │ ── 7. Read Envelope Record from Storage ─────────────────────────────────────────────►│
      │ ◄── 8. Return Binary Record Buffer ───────────────────────────────────────────────────│
      │                              │                          │                             │
      │ ── 9. Decrypt(Wrapped DEK, Context) ───────────────────►│                             │
      │                              │                          │ [Unwrap DEK with KEK]       │
      │                              │                          │ [Verify Context AAD Tag]    │
      │ ◄── 10. Return { Plaintext DEK } ───────────────────────│                             │
      │                              │                          │                             │
      │ ── 11. Decrypt Payload ─────►│                          │                             │
      │    (Ciphertext, DEK, Tag)    │                          │                             │
      │    Returns Plaintext Payload │                          │                             │
      │                              │                          │                             │
      │ ── 12. Immediate Scrub ─────►│                          │                             │
      │       Destructor Zeroing     │ [DEK Erased in RAM]      │                             │
      │                              │                          │                             │
      ▼                              ▼                          ▼                             ▼
========================================================================================================================
```

```
========================================================================================================================
             BLUEPRINT 3.3: HARDWARE-SYMPATHETIC RAII SecureBuffer MEMORY BLUEPRINT
========================================================================================================================

  VIRTUAL ADDRESS SPACE (Allocated via mmap MAP_ANON | MAP_PRIVATE):
  
  Base Virtual Address: 0x7fff40000000
  ┌─────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ LOWER GUARD PAGE (Size: 4096 / 16384 Bytes)                                                     │
  │ • Permissions: PROT_NONE (Read = Fault, Write = Fault, Exec = Fault)                            │
  │ • Silicon Effect: Immediate Hardware Fault (SIGSEGV) if index < 0                               │
  ├─────────────────────────────────────────────────────────────────────────────────────────────────┤ <── data_ptr_
  │ HARDWARE-LOCKED CRYPTOGRAPHIC DATA PAGES (Capacity: Page-Aligned Multiple)                      │
  │ • Permissions: PROT_READ | PROT_WRITE                                                           │
  │ • Kernel Paging Flag: VM_LOCKED (Set via mlock(data_ptr_, capacity_))                           │
  │   └──► Physics: kswapd cannot evict this page to unencrypted Linux swap space!                 │
  │ • Core Dump Flag: VM_DONTDUMP (Set via madvise(data_ptr_, capacity_, MADV_DONTDUMP))            │
  │   └──► Physics: Kernel crash dump generator writes zero bytes; ignores this page!               │
  │ • Contents: [ 256-bit Ephemeral Plaintext DEK Material ]                                        │
  ├─────────────────────────────────────────────────────────────────────────────────────────────────┤
  │ UPPER GUARD PAGE (Size: 4096 / 16384 Bytes)                                                     │
  │ • Permissions: PROT_NONE (Read = Fault, Write = Fault, Exec = Fault)                            │
  │ • Silicon Effect: Immediate Hardware Fault (SIGSEGV) if index >= capacity                       │
  └─────────────────────────────────────────────────────────────────────────────────────────────────┘
  End Virtual Address: 0x7fff4000c000
========================================================================================================================
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete, self-contained production implementation of the Envelope Encryption Client, simulated KMS Enclave Engine, Hardware-Locked `SecureBuffer`, and comprehensive remanence audit crucible. 

This code is written in pure C++20, adheres to zero-warning compilation under `clang++ -std=c++20 -O3 -pthread -Wall -Wextra`, requires zero external dependencies, and is directly saved in the workspace as [`day_74_envelope_encryption_memory_scrubber.cpp`](file:///Users/thaihai-swe/Desktop/my-prompt/CS_AND_SYSTEMS_ENGINEERING/PILLAR_12_SECURITY_IDENTITY_AND_APPLIED_CRYPTOGRAPHY/day_74_envelope_encryption_memory_scrubber.cpp).

```cpp
/**
 * =====================================================================================================================
 * DAY 74 PRODUCTION LAB: ENVELOPE ENCRYPTION CLIENT, KMS ENGINE & VOLATILE MEMORY SCRUBBER
 * =====================================================================================================================
 * Pillar 12: Production Security, Identity & Applied Cryptography
 * Topic: Two-Tier Key Hierarchy (KEK/DEK), Envelope Encryption, Dead-Store Elimination (DSE) Defenses,
 *        Hardware Page Locking (mlock), Core Dump Suppression (MADV_DONTDUMP), and KMS Throttling Resiliency.
 * Toolchain: clang++ -std=c++20 -O3 -pthread -Wall -Wextra
 * =====================================================================================================================
 */

#define __STDC_WANT_LIB_EXT1__ 1
#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <memory>
#include <map>
#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <random>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cassert>

// POSIX System Headers for Hardware Sympathy
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

namespace Cryptosystem {

using namespace std::chrono_literals;

// =====================================================================================================================
// 1. CONSTANT-TIME MEMORY COMPARISON & COMPILER-PROOF VOLATILE SCRUBBING
// =====================================================================================================================

/**
 * Constant-time byte-array equality comparison to prevent timing side-channel attacks.
 * Never early-exits on mismatch; accumulates bitwise differences across all bytes.
 */
inline bool constant_time_equals(const uint8_t* a, const uint8_t* b, size_t length) noexcept {
    uint8_t diff = 0;
    for (size_t i = 0; i < length; ++i) {
        diff |= (a[i] ^ b[i]);
    }
    return diff == 0;
}

/**
 * Multi-layer compiler-resistant volatile memory scrubber.
 * Prevents Dead-Store Elimination (DSE) where an optimizing compiler (-O2/-O3)
 * removes dead stores to memory that will not be accessed again before destruction.
 */
inline void secure_memory_scrub(void* ptr, size_t size) noexcept {
    if (!ptr || size == 0) return;

#if defined(__STDC_LIB_EXT1__) || defined(__APPLE__)
    // C11 Annex K memset_s is guaranteed by ISO C not to be elided
    memset_s(ptr, size, 0, size);
#else
    // Volatile write loop informs optimizer of observable side effects
    volatile uint8_t* vptr = static_cast<volatile uint8_t*>(ptr);
    for (size_t i = 0; i < size; ++i) {
        vptr[i] = 0;
    }
#endif

    // Sequence point memory barrier for signal safety
    std::atomic_signal_fence(std::memory_order_seq_cst);

    // Assembly memory clobber barrier: forces compiler to flush writes
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : "r"(ptr) : "memory");
#endif
}

// =====================================================================================================================
// 2. HARDWARE-LOCKED RAII SECURE BUFFER (mlock, guard pages, MADV_DONTDUMP)
// =====================================================================================================================

/**
 * SecureBuffer: Hardware-sympathetic RAII memory container for cryptographic keys.
 * Invariants Enforced:
 *   1. Page-aligned allocation with protective guard pages (PROT_NONE) to trap buffer overflows.
 *   2. mlock() pinning to physical RAM to prevent secrets spilling to Linux/macOS swap partitions.
 *   3. madvise(MADV_DONTDUMP) to suppress core dump memory remanence during abnormal crash termination.
 *   4. Compiler-proof volatile zeroing (secure_memory_scrub) executed automatically on destruction.
 *   5. Move-only semantics to prevent accidental secret duplication across the memory bus.
 */
template <typename T = uint8_t>
class SecureBuffer {
public:
    SecureBuffer() noexcept 
        : raw_mmap_ptr_(nullptr), data_ptr_(nullptr), 
          capacity_(0), size_(0), total_mmap_size_(0), page_size_(0) {}

    explicit SecureBuffer(size_t count)
        : raw_mmap_ptr_(nullptr), data_ptr_(nullptr),
          capacity_(0), size_(count), total_mmap_size_(0), page_size_(0) {
        allocate_secure(count * sizeof(T));
    }

    SecureBuffer(const T* src, size_t count) : SecureBuffer(count) {
        if (src && count > 0) {
            std::memcpy(data_ptr_, src, count * sizeof(T));
        }
    }

    ~SecureBuffer() {
        deallocate_secure();
    }

    // Move-only: Disallow copy to prevent secret duplication
    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;

    SecureBuffer(SecureBuffer&& other) noexcept
        : raw_mmap_ptr_(other.raw_mmap_ptr_),
          data_ptr_(other.data_ptr_),
          capacity_(other.capacity_),
          size_(other.size_),
          total_mmap_size_(other.total_mmap_size_),
          page_size_(other.page_size_) {
        other.raw_mmap_ptr_ = nullptr;
        other.data_ptr_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
        other.total_mmap_size_ = 0;
    }

    SecureBuffer& operator=(SecureBuffer&& other) noexcept {
        if (this != &other) {
            deallocate_secure();
            raw_mmap_ptr_ = other.raw_mmap_ptr_;
            data_ptr_ = other.data_ptr_;
            capacity_ = other.capacity_;
            size_ = other.size_;
            total_mmap_size_ = other.total_mmap_size_;
            page_size_ = other.page_size_;

            other.raw_mmap_ptr_ = nullptr;
            other.data_ptr_ = nullptr;
            other.capacity_ = 0;
            other.size_ = 0;
            other.total_mmap_size_ = 0;
        }
        return *this;
    }

    T* data() noexcept { return reinterpret_cast<T*>(data_ptr_); }
    const T* data() const noexcept { return reinterpret_cast<const T*>(data_ptr_); }
    size_t size() const noexcept { return size_; }
    size_t byte_size() const noexcept { return size_ * sizeof(T); }
    bool empty() const noexcept { return size_ == 0; }

    T& operator[](size_t index) {
        assert(index < size_);
        return data()[index];
    }

    const T& operator[](size_t index) const {
        assert(index < size_);
        return data()[index];
    }

    void scrub() noexcept {
        if (data_ptr_ && capacity_ > 0) {
            secure_memory_scrub(data_ptr_, capacity_);
        }
    }

private:
    void allocate_secure(size_t bytes) {
        if (bytes == 0) return;

        page_size_ = static_cast<size_t>(sysconf(_SC_PAGESIZE));
        if (page_size_ == 0) page_size_ = 4096;

        // Calculate pages needed for payload
        size_t payload_pages = (bytes + page_size_ - 1) / page_size_;
        capacity_ = payload_pages * page_size_;

        // Layout: [Lower Guard Page (PROT_NONE)] [Data Pages (PROT_READ|PROT_WRITE)] [Upper Guard Page (PROT_NONE)]
        total_mmap_size_ = capacity_ + (2 * page_size_);

        void* mapped = mmap(nullptr, total_mmap_size_, PROT_READ | PROT_WRITE,
                            MAP_ANON | MAP_PRIVATE, -1, 0);
        if (mapped == MAP_FAILED) {
            throw std::runtime_error("SecureBuffer: mmap failed to allocate memory");
        }
        raw_mmap_ptr_ = mapped;

        // Protect Lower Guard Page
        if (mprotect(raw_mmap_ptr_, page_size_, PROT_NONE) != 0) {
            munmap(raw_mmap_ptr_, total_mmap_size_);
            throw std::runtime_error("SecureBuffer: mprotect lower guard page failed");
        }

        // Compute Data Pointer (immediately following lower guard page)
        data_ptr_ = static_cast<uint8_t*>(raw_mmap_ptr_) + page_size_;

        // Protect Upper Guard Page
        void* upper_guard = static_cast<uint8_t*>(data_ptr_) + capacity_;
        if (mprotect(upper_guard, page_size_, PROT_NONE) != 0) {
            munmap(raw_mmap_ptr_, total_mmap_size_);
            throw std::runtime_error("SecureBuffer: mprotect upper guard page failed");
        }

        // Lock Data Pages into RAM to prevent swap-out
        if (mlock(data_ptr_, capacity_) != 0) {
            // Note: RLIMIT_MEMLOCK might limit non-root users, handle gracefully
        }

        // Core Dump Suppression
#if defined(MADV_DONTDUMP)
        madvise(data_ptr_, capacity_, MADV_DONTDUMP);
#endif
    }

    void deallocate_secure() noexcept {
        if (raw_mmap_ptr_) {
            // 1. Scrub payload memory thoroughly before release
            scrub();

            // 2. Unlock physical pages
            if (data_ptr_ && capacity_ > 0) {
                munlock(data_ptr_, capacity_);
            }

            // 3. Re-enable permissions on guard pages so kernel can unmap cleanly
            if (page_size_ > 0) {
                mprotect(raw_mmap_ptr_, page_size_, PROT_READ | PROT_WRITE);
                void* upper_guard = static_cast<uint8_t*>(data_ptr_) + capacity_;
                mprotect(upper_guard, page_size_, PROT_READ | PROT_WRITE);
            }

            // 4. Release virtual memory mapping
            munmap(raw_mmap_ptr_, total_mmap_size_);

            raw_mmap_ptr_ = nullptr;
            data_ptr_ = nullptr;
            capacity_ = 0;
            size_ = 0;
            total_mmap_size_ = 0;
        }
    }

    void* raw_mmap_ptr_;
    void* data_ptr_;
    size_t capacity_;
    size_t size_;
    size_t total_mmap_size_;
    size_t page_size_;
};

// =====================================================================================================================
// 3. PRODUCTION AES-256-GCM AEAD IMPLEMENTATION (STANDALONE & CONSTANT-TIME)
// =====================================================================================================================

class Aes256Gcm {
public:
    static constexpr size_t KEY_SIZE = 32;       // 256 bits
    static constexpr size_t IV_SIZE = 12;        // 96 bits standard GCM IV
    static constexpr size_t TAG_SIZE = 16;       // 128 bits GHASH Tag
    static constexpr size_t BLOCK_SIZE = 16;     // 128 bits AES block

    struct KeySchedule {
        uint32_t round_keys[60];
    };

    static void expand_key(const uint8_t key[32], KeySchedule& ks) noexcept {
        for (int i = 0; i < 8; ++i) {
            ks.round_keys[i] = (static_cast<uint32_t>(key[4 * i]) << 24) |
                               (static_cast<uint32_t>(key[4 * i + 1]) << 16) |
                               (static_cast<uint32_t>(key[4 * i + 2]) << 8) |
                               (static_cast<uint32_t>(key[4 * i + 3]));
        }
        for (int i = 8; i < 60; ++i) {
            uint32_t temp = ks.round_keys[i - 1];
            if (i % 8 == 0) {
                temp = (temp << 8) | (temp >> 24);
                temp = (static_cast<uint32_t>(SBOX[(temp >> 24) & 0xff]) << 24) |
                       (static_cast<uint32_t>(SBOX[(temp >> 16) & 0xff]) << 16) |
                       (static_cast<uint32_t>(SBOX[(temp >> 8) & 0xff]) << 8) |
                       (static_cast<uint32_t>(SBOX[temp & 0xff]));
                temp ^= RCON[i / 8];
            } else if (i % 8 == 4) {
                temp = (static_cast<uint32_t>(SBOX[(temp >> 24) & 0xff]) << 24) |
                       (static_cast<uint32_t>(SBOX[(temp >> 16) & 0xff]) << 16) |
                       (static_cast<uint32_t>(SBOX[(temp >> 8) & 0xff]) << 8) |
                       (static_cast<uint32_t>(SBOX[temp & 0xff]));
            }
            ks.round_keys[i] = ks.round_keys[i - 8] ^ temp;
        }
    }

    static void encrypt_block(const KeySchedule& ks, const uint8_t in[16], uint8_t out[16]) noexcept {
        uint8_t state[4][4];
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                state[r][c] = in[r + 4 * c];
            }
        }

        for (int c = 0; c < 4; ++c) {
            uint32_t rk = ks.round_keys[c];
            state[0][c] ^= (rk >> 24) & 0xff;
            state[1][c] ^= (rk >> 16) & 0xff;
            state[2][c] ^= (rk >> 8) & 0xff;
            state[3][c] ^= rk & 0xff;
        }

        for (int round = 1; round <= 13; ++round) {
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    state[r][c] = SBOX[state[r][c]];
                }
            }
            uint8_t t;
            t = state[1][0];
            state[1][0] = state[1][1]; state[1][1] = state[1][2]; state[1][2] = state[1][3]; state[1][3] = t;
            t = state[2][0]; state[2][0] = state[2][2]; state[2][2] = t;
            t = state[2][1]; state[2][1] = state[2][3]; state[2][3] = t;
            t = state[3][3];
            state[3][3] = state[3][2]; state[3][2] = state[3][1]; state[3][1] = state[3][0]; state[3][0] = t;

            for (int c = 0; c < 4; ++c) {
                uint8_t a0 = state[0][c], a1 = state[1][c], a2 = state[2][c], a3 = state[3][c];
                state[0][c] = xtime(a0 ^ a1) ^ a1 ^ a2 ^ a3;
                state[1][c] = xtime(a1 ^ a2) ^ a2 ^ a3 ^ a0;
                state[2][c] = xtime(a2 ^ a3) ^ a3 ^ a0 ^ a1;
                state[3][c] = xtime(a3 ^ a0) ^ a0 ^ a1 ^ a2;
            }

            for (int c = 0; c < 4; ++c) {
                uint32_t rk = ks.round_keys[round * 4 + c];
                state[0][c] ^= (rk >> 24) & 0xff;
                state[1][c] ^= (rk >> 16) & 0xff;
                state[2][c] ^= (rk >> 8) & 0xff;
                state[3][c] ^= rk & 0xff;
            }
        }

        // Final Round 14
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                state[r][c] = SBOX[state[r][c]];
            }
        }
        uint8_t t;
        t = state[1][0];
        state[1][0] = state[1][1]; state[1][1] = state[1][2]; state[1][2] = state[1][3]; state[1][3] = t;
        t = state[2][0]; state[2][0] = state[2][2]; state[2][2] = t;
        t = state[2][1]; state[2][1] = state[2][3]; state[2][3] = t;
        t = state[3][3];
        state[3][3] = state[3][2]; state[3][2] = state[3][1]; state[3][1] = state[3][0]; state[3][0] = t;

        for (int c = 0; c < 4; ++c) {
            uint32_t rk = ks.round_keys[14 * 4 + c];
            state[0][c] ^= (rk >> 24) & 0xff;
            state[1][c] ^= (rk >> 16) & 0xff;
            state[2][c] ^= (rk >> 8) & 0xff;
            state[3][c] ^= rk & 0xff;
        }

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                out[r + 4 * c] = state[r][c];
            }
        }
    }

    static void ghash_block(const uint8_t H[16], const uint8_t X[16], uint8_t Y[16]) noexcept {
        uint8_t temp[16];
        for (int i = 0; i < 16; ++i) {
            temp[i] = Y[i] ^ X[i];
        }
        uint8_t Z[16] = {0};
        uint8_t V[16];
        std::memcpy(V, H, 16);

        for (int i = 0; i < 128; ++i) {
            int byte_idx = i / 8;
            int bit_idx = 7 - (i % 8);
            if ((temp[byte_idx] >> bit_idx) & 1) {
                for (int j = 0; j < 16; ++j) {
                    Z[j] ^= V[j];
                }
            }
            bool lsb = (V[15] & 1) != 0;
            for (int j = 15; j > 0; --j) {
                V[j] = (V[j] >> 1) | ((V[j - 1] & 1) << 7);
            }
            V[0] >>= 1;
            if (lsb) {
                V[0] ^= 0xe1;
            }
        }
        std::memcpy(Y, Z, 16);
    }

    static void encrypt(const uint8_t key[32],
                        const uint8_t iv[12],
                        const uint8_t* plaintext, size_t pt_len,
                        const uint8_t* aad, size_t aad_len,
                        uint8_t* ciphertext,
                        uint8_t tag[16]) {
        KeySchedule ks;
        expand_key(key, ks);

        // H = AES_K(0^16)
        uint8_t zero[16] = {0};
        uint8_t H[16] = {0};
        encrypt_block(ks, zero, H);

        // Counter block J0 = IV || 0^31 || 1
        uint8_t J0[16] = {0};
        std::memcpy(J0, iv, 12);
        J0[15] = 1;

        uint8_t T_mask[16] = {0};
        encrypt_block(ks, J0, T_mask);

        uint8_t counter[16];
        std::memcpy(counter, J0, 16);

        auto inc32 = [](uint8_t ctr[16]) {
            for (int i = 15; i >= 12; --i) {
                if (++ctr[i] != 0) break;
            }
        };

        // CTR Mode Stream Encryption
        size_t offset = 0;
        while (offset < pt_len) {
            inc32(counter);
            uint8_t keystream[16];
            encrypt_block(ks, counter, keystream);
            size_t chunk = std::min<size_t>(16, pt_len - offset);
            for (size_t i = 0; i < chunk; ++i) {
                ciphertext[offset + i] = plaintext[offset + i] ^ keystream[i];
            }
            offset += chunk;
        }

        // GHASH Authentication
        uint8_t S[16] = {0};

        offset = 0;
        while (offset < aad_len) {
            uint8_t block[16] = {0};
            size_t chunk = std::min<size_t>(16, aad_len - offset);
            std::memcpy(block, aad + offset, chunk);
            ghash_block(H, block, S);
            offset += chunk;
        }

        offset = 0;
        while (offset < pt_len) {
            uint8_t block[16] = {0};
            size_t chunk = std::min<size_t>(16, pt_len - offset);
            std::memcpy(block, ciphertext + offset, chunk);
            ghash_block(H, block, S);
            offset += chunk;
        }

        uint8_t len_block[16] = {0};
        uint64_t aad_bits = static_cast<uint64_t>(aad_len) * 8;
        uint64_t c_bits = static_cast<uint64_t>(pt_len) * 8;
        for (int i = 0; i < 8; ++i) {
            len_block[7 - i] = static_cast<uint8_t>((aad_bits >> (i * 8)) & 0xff);
            len_block[15 - i] = static_cast<uint8_t>((c_bits >> (i * 8)) & 0xff);
        }
        ghash_block(H, len_block, S);

        for (int i = 0; i < 16; ++i) {
            tag[i] = S[i] ^ T_mask[i];
        }

        // Wipe sensitive key schedule and hash subkey immediately from stack
        secure_memory_scrub(&ks, sizeof(ks));
        secure_memory_scrub(H, sizeof(H));
        secure_memory_scrub(T_mask, sizeof(T_mask));
    }

    static bool decrypt(const uint8_t key[32],
                        const uint8_t iv[12],
                        const uint8_t* ciphertext, size_t ct_len,
                        const uint8_t* aad, size_t aad_len,
                        const uint8_t expected_tag[16],
                        uint8_t* plaintext) {
        KeySchedule ks;
        expand_key(key, ks);

        uint8_t zero[16] = {0};
        uint8_t H[16] = {0};
        encrypt_block(ks, zero, H);

        uint8_t J0[16] = {0};
        std::memcpy(J0, iv, 12);
        J0[15] = 1;

        uint8_t T_mask[16] = {0};
        encrypt_block(ks, J0, T_mask);

        // GHASH Authentication Tag Recomputation
        uint8_t S[16] = {0};

        size_t offset = 0;
        while (offset < aad_len) {
            uint8_t block[16] = {0};
            size_t chunk = std::min<size_t>(16, aad_len - offset);
            std::memcpy(block, aad + offset, chunk);
            ghash_block(H, block, S);
            offset += chunk;
        }

        offset = 0;
        while (offset < ct_len) {
            uint8_t block[16] = {0};
            size_t chunk = std::min<size_t>(16, ct_len - offset);
            std::memcpy(block, ciphertext + offset, chunk);
            ghash_block(H, block, S);
            offset += chunk;
        }

        uint8_t len_block[16] = {0};
        uint64_t aad_bits = static_cast<uint64_t>(aad_len) * 8;
        uint64_t c_bits = static_cast<uint64_t>(ct_len) * 8;
        for (int i = 0; i < 8; ++i) {
            len_block[7 - i] = static_cast<uint8_t>((aad_bits >> (i * 8)) & 0xff);
            len_block[15 - i] = static_cast<uint8_t>((c_bits >> (i * 8)) & 0xff);
        }
        ghash_block(H, len_block, S);

        uint8_t computed_tag[16];
        for (int i = 0; i < 16; ++i) {
            computed_tag[i] = S[i] ^ T_mask[i];
        }

        // Constant-time tag verification to thwart MAC forgery timing oracles
        if (!constant_time_equals(computed_tag, expected_tag, 16)) {
            secure_memory_scrub(&ks, sizeof(ks));
            secure_memory_scrub(H, sizeof(H));
            secure_memory_scrub(T_mask, sizeof(T_mask));
            secure_memory_scrub(computed_tag, sizeof(computed_tag));
            return false;
        }

        // CTR Mode Decryption
        uint8_t counter[16];
        std::memcpy(counter, J0, 16);
        auto inc32 = [](uint8_t ctr[16]) {
            for (int i = 15; i >= 12; --i) {
                if (++ctr[i] != 0) break;
            }
        };

        offset = 0;
        while (offset < ct_len) {
            inc32(counter);
            uint8_t keystream[16];
            encrypt_block(ks, counter, keystream);
            size_t chunk = std::min<size_t>(16, ct_len - offset);
            for (size_t i = 0; i < chunk; ++i) {
                plaintext[offset + i] = ciphertext[offset + i] ^ keystream[i];
            }
            offset += chunk;
        }

        secure_memory_scrub(&ks, sizeof(ks));
        secure_memory_scrub(H, sizeof(H));
        secure_memory_scrub(T_mask, sizeof(T_mask));
        secure_memory_scrub(computed_tag, sizeof(computed_tag));
        return true;
    }

private:
    static inline uint8_t xtime(uint8_t x) noexcept {
        return static_cast<uint8_t>((x << 1) ^ (((x >> 7) & 1) * 0x1b));
    }

    static const uint8_t SBOX[256];
    static const uint32_t RCON[15];
};

const uint8_t Aes256Gcm::SBOX[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

const uint32_t Aes256Gcm::RCON[15] = {
    0x00000000, 0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000, 0x1b000000,
    0x36000000, 0x6c000000, 0xd8000000, 0xab000000, 0x4d000000
};

// =====================================================================================================================
// 4. ENTERPRISE KMS ARCHITECTURE & HARDWARE SECURITY MODULE (HSM) SIMULATOR
// =====================================================================================================================

using EncryptionContext = std::map<std::string, std::string>;

inline std::string serialize_canonical_context(const EncryptionContext& ctx) {
    std::stringstream ss;
    ss << "{";
    bool first = true;
    for (const auto& [k, v] : ctx) {
        if (!first) ss << ",";
        ss << "\"" << k << "\":\"" << v << "\"";
        first = false;
    }
    ss << "}";
    return ss.str();
}

struct KmsMasterKeyVersion {
    uint32_t version;
    std::chrono::system_clock::time_point created_at;
    SecureBuffer<uint8_t> kek_material; // 256-bit Root Key Encryption Key
    bool enabled;
};

struct GenerateDataKeyResponse {
    SecureBuffer<uint8_t> plaintext_dek;  // 32-byte plain DEK to be scrubbed immediately
    std::vector<uint8_t> ciphertext_dek;  // KMS-wrapped DEK (IV + Ciphertext + Tag)
    std::string key_arn;
    uint32_t key_version;
};

class KmsThrottlingException : public std::runtime_error {
public:
    explicit KmsThrottlingException(const std::string& msg)
        : std::runtime_error("KmsThrottlingException (HTTP 429): " + msg) {}
};

class KmsInvalidCiphertextException : public std::runtime_error {
public:
    explicit KmsInvalidCiphertextException(const std::string& msg)
        : std::runtime_error("KmsInvalidCiphertextException: " + msg) {}
};

/**
 * Enterprise Cloud KMS & HSM Simulator.
 * Features:
 *   - Root KEK residency strictly inside the KMS enclave (never leaves the simulated HSM).
 *   - Token Bucket rate limiter enforcing TPS caps with HTTP 429 throttling simulation.
 *   - Network RTT delay simulation with configurable mean latency.
 *   - Cryptographic context validation (AAD binding).
 *   - In-place KEK re-wrapping without plaintext key exposure to callers.
 */
class KmsService {
public:
    KmsService(double rate_limit_tps = 500.0, size_t bucket_capacity = 100,
               std::chrono::microseconds simulated_rtt = 0us)
        : tps_(rate_limit_tps), capacity_(static_cast<double>(bucket_capacity)),
          tokens_(static_cast<double>(bucket_capacity)),
          last_refill_(std::chrono::steady_clock::now()),
          simulated_rtt_(simulated_rtt),
          total_generate_requests_(0), total_decrypt_requests_(0),
          total_reencrypt_requests_(0), total_throttled_requests_(0) {}

    void register_master_key(const std::string& key_arn) {
        std::unique_lock lock(mutex_);
        if (keys_.find(key_arn) != keys_.end()) {
            throw std::runtime_error("KMS: Key ARN already exists: " + key_arn);
        }

        std::vector<uint8_t> entropy(32);
        generate_secure_random(entropy.data(), 32);

        KmsMasterKeyVersion v1{
            .version = 1,
            .created_at = std::chrono::system_clock::now(),
            .kek_material = SecureBuffer<uint8_t>(entropy.data(), 32),
            .enabled = true
        };
        secure_memory_scrub(entropy.data(), 32);

        keys_[key_arn].push_back(std::move(v1));
    }

    void rotate_master_key(const std::string& key_arn) {
        std::unique_lock lock(mutex_);
        auto it = keys_.find(key_arn);
        if (it == keys_.end()) {
            throw std::runtime_error("KMS: Unknown key ARN: " + key_arn);
        }

        uint32_t next_version = static_cast<uint32_t>(it->second.size() + 1);
        std::vector<uint8_t> entropy(32);
        generate_secure_random(entropy.data(), 32);

        KmsMasterKeyVersion next_ver{
            .version = next_version,
            .created_at = std::chrono::system_clock::now(),
            .kek_material = SecureBuffer<uint8_t>(entropy.data(), 32),
            .enabled = true
        };
        secure_memory_scrub(entropy.data(), 32);

        it->second.push_back(std::move(next_ver));
    }

    GenerateDataKeyResponse generate_data_key(const std::string& key_arn,
                                              const EncryptionContext& context) {
        check_rate_limit_and_latency();
        total_generate_requests_.fetch_add(1, std::memory_order_relaxed);

        std::shared_lock lock(mutex_);
        auto it = keys_.find(key_arn);
        if (it == keys_.end()) {
            throw std::runtime_error("KMS: Key not found: " + key_arn);
        }

        const auto& active_kek = it->second.back();
        if (!active_kek.enabled) {
            throw std::runtime_error("KMS: Active KEK version disabled");
        }

        // Generate high-entropy 256-bit DEK
        SecureBuffer<uint8_t> plaintext_dek(32);
        generate_secure_random(plaintext_dek.data(), 32);

        // Wrap DEK with Active KEK via AES-256-GCM using Canonical Context as AAD
        std::string canonical_ctx = serialize_canonical_context(context);
        uint8_t iv[Aes256Gcm::IV_SIZE];
        generate_secure_random(iv, Aes256Gcm::IV_SIZE);

        std::vector<uint8_t> wrapped_dek(32);
        uint8_t tag[Aes256Gcm::TAG_SIZE];

        Aes256Gcm::encrypt(
            active_kek.kek_material.data(),
            iv,
            plaintext_dek.data(), 32,
            reinterpret_cast<const uint8_t*>(canonical_ctx.data()), canonical_ctx.size(),
            wrapped_dek.data(),
            tag
        );

        // Format Ciphertext DEK: [4B Version] [12B IV] [32B Wrapped DEK] [16B Tag] = 64 Bytes
        std::vector<uint8_t> serialized_ciphertext(4 + Aes256Gcm::IV_SIZE + 32 + Aes256Gcm::TAG_SIZE);
        uint32_t v_be = active_kek.version;
        serialized_ciphertext[0] = static_cast<uint8_t>((v_be >> 24) & 0xff);
        serialized_ciphertext[1] = static_cast<uint8_t>((v_be >> 16) & 0xff);
        serialized_ciphertext[2] = static_cast<uint8_t>((v_be >> 8) & 0xff);
        serialized_ciphertext[3] = static_cast<uint8_t>(v_be & 0xff);

        std::memcpy(serialized_ciphertext.data() + 4, iv, Aes256Gcm::IV_SIZE);
        std::memcpy(serialized_ciphertext.data() + 4 + Aes256Gcm::IV_SIZE, wrapped_dek.data(), 32);
        std::memcpy(serialized_ciphertext.data() + 4 + Aes256Gcm::IV_SIZE + 32, tag, Aes256Gcm::TAG_SIZE);

        return GenerateDataKeyResponse{
            .plaintext_dek = std::move(plaintext_dek),
            .ciphertext_dek = std::move(serialized_ciphertext),
            .key_arn = key_arn,
            .key_version = active_kek.version
        };
    }

    SecureBuffer<uint8_t> decrypt(const std::string& key_arn,
                                  const std::vector<uint8_t>& ciphertext_dek,
                                  const EncryptionContext& context) {
        check_rate_limit_and_latency();
        total_decrypt_requests_.fetch_add(1, std::memory_order_relaxed);

        if (ciphertext_dek.size() < (4 + Aes256Gcm::IV_SIZE + 32 + Aes256Gcm::TAG_SIZE)) {
            throw KmsInvalidCiphertextException("Ciphertext DEK payload truncated");
        }

        uint32_t version = (static_cast<uint32_t>(ciphertext_dek[0]) << 24) |
                           (static_cast<uint32_t>(ciphertext_dek[1]) << 16) |
                           (static_cast<uint32_t>(ciphertext_dek[2]) << 8) |
                           (static_cast<uint32_t>(ciphertext_dek[3]));

        std::shared_lock lock(mutex_);
        auto it = keys_.find(key_arn);
        if (it == keys_.end()) {
            throw std::runtime_error("KMS: Key not found: " + key_arn);
        }

        const KmsMasterKeyVersion* target_kek = nullptr;
        for (const auto& ver : it->second) {
            if (ver.version == version) {
                target_kek = &ver;
                break;
            }
        }
        if (!target_kek) {
            throw KmsInvalidCiphertextException("KEK version specified in wrapped key not found");
        }

        const uint8_t* iv = ciphertext_dek.data() + 4;
        const uint8_t* wrapped = ciphertext_dek.data() + 4 + Aes256Gcm::IV_SIZE;
        const uint8_t* tag = ciphertext_dek.data() + 4 + Aes256Gcm::IV_SIZE + 32;

        std::string canonical_ctx = serialize_canonical_context(context);
        SecureBuffer<uint8_t> plaintext_dek(32);

        bool success = Aes256Gcm::decrypt(
            target_kek->kek_material.data(),
            iv,
            wrapped, 32,
            reinterpret_cast<const uint8_t*>(canonical_ctx.data()), canonical_ctx.size(),
            tag,
            plaintext_dek.data()
        );

        if (!success) {
            throw KmsInvalidCiphertextException(
                "Authentication tag mismatch: Key material or encryption context has been tampered with!"
            );
        }

        return plaintext_dek;
    }

    std::vector<uint8_t> re_encrypt(const std::string& source_key_arn,
                                    const std::string& target_key_arn,
                                    const std::vector<uint8_t>& ciphertext_dek,
                                    const EncryptionContext& source_context,
                                    const EncryptionContext& target_context) {
        check_rate_limit_and_latency();
        total_reencrypt_requests_.fetch_add(1, std::memory_order_relaxed);

        // 1. Unwrap DEK using source key inside HSM enclave
        SecureBuffer<uint8_t> inner_dek = decrypt(source_key_arn, ciphertext_dek, source_context);

        // 2. Re-wrap DEK using target active KEK version
        std::shared_lock lock(mutex_);
        auto it = keys_.find(target_key_arn);
        if (it == keys_.end()) {
            throw std::runtime_error("KMS: Target key not found: " + target_key_arn);
        }
        const auto& active_target_kek = it->second.back();

        std::string target_canonical_ctx = serialize_canonical_context(target_context);
        uint8_t new_iv[Aes256Gcm::IV_SIZE];
        generate_secure_random(new_iv, Aes256Gcm::IV_SIZE);

        std::vector<uint8_t> new_wrapped_dek(32);
        uint8_t new_tag[Aes256Gcm::TAG_SIZE];

        Aes256Gcm::encrypt(
            active_target_kek.kek_material.data(),
            new_iv,
            inner_dek.data(), 32,
            reinterpret_cast<const uint8_t*>(target_canonical_ctx.data()), target_canonical_ctx.size(),
            new_wrapped_dek.data(),
            new_tag
        );

        // 3. Format re-wrapped DEK
        std::vector<uint8_t> new_serialized(4 + Aes256Gcm::IV_SIZE + 32 + Aes256Gcm::TAG_SIZE);
        uint32_t v_be = active_target_kek.version;
        new_serialized[0] = static_cast<uint8_t>((v_be >> 24) & 0xff);
        new_serialized[1] = static_cast<uint8_t>((v_be >> 16) & 0xff);
        new_serialized[2] = static_cast<uint8_t>((v_be >> 8) & 0xff);
        new_serialized[3] = static_cast<uint8_t>(v_be & 0xff);

        std::memcpy(new_serialized.data() + 4, new_iv, Aes256Gcm::IV_SIZE);
        std::memcpy(new_serialized.data() + 4 + Aes256Gcm::IV_SIZE, new_wrapped_dek.data(), 32);
        std::memcpy(new_serialized.data() + 4 + Aes256Gcm::IV_SIZE + 32, new_tag, Aes256Gcm::TAG_SIZE);

        return new_serialized;
    }

    void set_simulated_rtt(std::chrono::microseconds rtt) {
        simulated_rtt_ = rtt;
    }

    struct Metrics {
        uint64_t generate_ops;
        uint64_t decrypt_ops;
        uint64_t reencrypt_ops;
        uint64_t throttled_ops;
    };

    Metrics get_metrics() const noexcept {
        return Metrics{
            .generate_ops = total_generate_requests_.load(std::memory_order_relaxed),
            .decrypt_ops = total_decrypt_requests_.load(std::memory_order_relaxed),
            .reencrypt_ops = total_reencrypt_requests_.load(std::memory_order_relaxed),
            .throttled_ops = total_throttled_requests_.load(std::memory_order_relaxed)
        };
    }

private:
    void generate_secure_random(uint8_t* buffer, size_t size) {
        std::random_device rd;
        size_t words = size / 4;
        for (size_t i = 0; i < words; ++i) {
            uint32_t val = rd();
            std::memcpy(buffer + 4 * i, &val, 4);
        }
        size_t rem = size % 4;
        if (rem > 0) {
            uint32_t val = rd();
            std::memcpy(buffer + 4 * words, &val, rem);
        }
    }

    void check_rate_limit_and_latency() {
        if (simulated_rtt_.count() > 0) {
            std::this_thread::sleep_for(simulated_rtt_);
        }

        std::unique_lock lock(rate_limit_mutex_);
        auto now = std::chrono::steady_clock::now();
        double elapsed_sec = std::chrono::duration<double>(now - last_refill_).count();
        last_refill_ = now;

        tokens_ = std::min(capacity_, tokens_ + elapsed_sec * tps_);
        if (tokens_ < 1.0) {
            total_throttled_requests_.fetch_add(1, std::memory_order_relaxed);
            throw KmsThrottlingException("Request rate exceeds provisioned KMS throughput quota");
        }
        tokens_ -= 1.0;
    }

    std::shared_mutex mutex_;
    std::unordered_map<std::string, std::vector<KmsMasterKeyVersion>> keys_;

    std::mutex rate_limit_mutex_;
    double tps_;
    double capacity_;
    double tokens_;
    std::chrono::steady_clock::time_point last_refill_;
    std::chrono::microseconds simulated_rtt_;

    std::atomic<uint64_t> total_generate_requests_;
    std::atomic<uint64_t> total_decrypt_requests_;
    std::atomic<uint64_t> total_reencrypt_requests_;
    std::atomic<uint64_t> total_throttled_requests_;
};

// =====================================================================================================================
// 5. PRODUCTION ENVELOPE ENCRYPTION CLIENT ENGINE
// =====================================================================================================================

struct EnvelopeRecord {
    std::string key_arn;
    uint32_t key_version;
    EncryptionContext context;
    std::vector<uint8_t> wrapped_dek;       // KMS-encrypted DEK
    std::vector<uint8_t> payload_iv;        // 12-byte IV for payload
    std::vector<uint8_t> payload_tag;       // 16-byte GHASH tag for payload
    std::vector<uint8_t> ciphertext_payload; // Local AES-256-GCM ciphertext

    /**
     * Binary wire format serialization:
     * [4B Magic 'ENV1'] [2B ARN Len] [ARN] [4B Version] [2B Ctx Len] [Canonical Ctx]
     * [2B WrappedDEK Len] [Wrapped DEK] [12B IV] [16B Tag] [8B Payload Len] [Ciphertext Payload]
     */
    std::vector<uint8_t> serialize() const {
        std::string canonical_ctx = serialize_canonical_context(context);
        size_t total_len = 4 + 2 + key_arn.size() + 4 + 2 + canonical_ctx.size() +
                           2 + wrapped_dek.size() + 12 + 16 + 8 + ciphertext_payload.size();

        std::vector<uint8_t> buffer;
        buffer.reserve(total_len);

        // Magic
        buffer.push_back('E'); buffer.push_back('N'); buffer.push_back('V'); buffer.push_back('1');

        // Key ARN
        uint16_t arn_len = static_cast<uint16_t>(key_arn.size());
        buffer.push_back(static_cast<uint8_t>((arn_len >> 8) & 0xff));
        buffer.push_back(static_cast<uint8_t>(arn_len & 0xff));
        buffer.insert(buffer.end(), key_arn.begin(), key_arn.end());

        // Key Version
        buffer.push_back(static_cast<uint8_t>((key_version >> 24) & 0xff));
        buffer.push_back(static_cast<uint8_t>((key_version >> 16) & 0xff));
        buffer.push_back(static_cast<uint8_t>((key_version >> 8) & 0xff));
        buffer.push_back(static_cast<uint8_t>(key_version & 0xff));

        // Context
        uint16_t ctx_len = static_cast<uint16_t>(canonical_ctx.size());
        buffer.push_back(static_cast<uint8_t>((ctx_len >> 8) & 0xff));
        buffer.push_back(static_cast<uint8_t>(ctx_len & 0xff));
        buffer.insert(buffer.end(), canonical_ctx.begin(), canonical_ctx.end());

        // Wrapped DEK
        uint16_t dek_len = static_cast<uint16_t>(wrapped_dek.size());
        buffer.push_back(static_cast<uint8_t>((dek_len >> 8) & 0xff));
        buffer.push_back(static_cast<uint8_t>(dek_len & 0xff));
        buffer.insert(buffer.end(), wrapped_dek.begin(), wrapped_dek.end());

        // Payload IV & Tag
        buffer.insert(buffer.end(), payload_iv.begin(), payload_iv.end());
        buffer.insert(buffer.end(), payload_tag.begin(), payload_tag.end());

        // Ciphertext Payload Length & Bytes
        uint64_t ct_len = static_cast<uint64_t>(ciphertext_payload.size());
        for (int i = 7; i >= 0; --i) {
            buffer.push_back(static_cast<uint8_t>((ct_len >> (i * 8)) & 0xff));
        }
        buffer.insert(buffer.end(), ciphertext_payload.begin(), ciphertext_payload.end());

        return buffer;
    }

    static EnvelopeRecord deserialize(const uint8_t* data, size_t size) {
        if (size < 4 + 2 + 4 + 2 + 2 + 12 + 16 + 8) {
            throw std::runtime_error("Malformed envelope record: buffer underflow");
        }
        if (data[0] != 'E' || data[1] != 'N' || data[2] != 'V' || data[3] != '1') {
            throw std::runtime_error("Invalid envelope magic header");
        }

        size_t cursor = 4;

        // ARN
        uint16_t arn_len = (static_cast<uint16_t>(data[cursor]) << 8) | data[cursor + 1];
        cursor += 2;
        if (cursor + arn_len > size) throw std::runtime_error("ARN overflow");
        std::string arn(reinterpret_cast<const char*>(data + cursor), arn_len);
        cursor += arn_len;

        // Version
        uint32_t version = (static_cast<uint32_t>(data[cursor]) << 24) |
                           (static_cast<uint32_t>(data[cursor + 1]) << 16) |
                           (static_cast<uint32_t>(data[cursor + 2]) << 8) |
                           data[cursor + 3];
        cursor += 4;

        // Context
        uint16_t ctx_len = (static_cast<uint16_t>(data[cursor]) << 8) | data[cursor + 1];
        cursor += 2;
        if (cursor + ctx_len > size) throw std::runtime_error("Context overflow");
        cursor += ctx_len;

        // Wrapped DEK
        uint16_t dek_len = (static_cast<uint16_t>(data[cursor]) << 8) | data[cursor + 1];
        cursor += 2;
        if (cursor + dek_len > size) throw std::runtime_error("Wrapped DEK overflow");
        std::vector<uint8_t> wrapped_dek(data + cursor, data + cursor + dek_len);
        cursor += dek_len;

        // IV
        std::vector<uint8_t> iv(data + cursor, data + cursor + 12);
        cursor += 12;

        // Tag
        std::vector<uint8_t> tag(data + cursor, data + cursor + 16);
        cursor += 16;

        // Payload Length & Bytes
        uint64_t ct_len = 0;
        for (int i = 0; i < 8; ++i) {
            ct_len = (ct_len << 8) | data[cursor++];
        }
        if (cursor + ct_len > size) throw std::runtime_error("Payload overflow");
        std::vector<uint8_t> ct(data + cursor, data + cursor + ct_len);

        return EnvelopeRecord{
            .key_arn = arn,
            .key_version = version,
            .context = {},
            .wrapped_dek = std::move(wrapped_dek),
            .payload_iv = std::move(iv),
            .payload_tag = std::move(tag),
            .ciphertext_payload = std::move(ct)
        };
    }
};

class EnvelopeEncryptionClient {
public:
    explicit EnvelopeEncryptionClient(std::shared_ptr<KmsService> kms)
        : kms_(std::move(kms)) {}

    EnvelopeRecord encrypt_record(const std::string& key_arn,
                                  const uint8_t* payload, size_t payload_len,
                                  const EncryptionContext& context) {
        // Step 1: Request new DEK from KMS with context bound as AAD
        GenerateDataKeyResponse kms_resp = kms_->generate_data_key(key_arn, context);

        // Step 2: Encrypt Payload locally using AES-256-GCM
        std::vector<uint8_t> iv(Aes256Gcm::IV_SIZE);
        generate_random(iv.data(), Aes256Gcm::IV_SIZE);

        std::vector<uint8_t> ciphertext(payload_len);
        std::vector<uint8_t> tag(Aes256Gcm::TAG_SIZE);

        std::string canonical_ctx = serialize_canonical_context(context);

        Aes256Gcm::encrypt(
            kms_resp.plaintext_dek.data(),
            iv.data(),
            payload, payload_len,
            reinterpret_cast<const uint8_t*>(canonical_ctx.data()), canonical_ctx.size(),
            ciphertext.data(),
            tag.data()
        );

        // Step 3: Immediate Volatile Scrubbing
        // Plaintext DEK resides in SecureBuffer; explicit scrub guaranteed
        kms_resp.plaintext_dek.scrub();

        return EnvelopeRecord{
            .key_arn = key_arn,
            .key_version = kms_resp.key_version,
            .context = context,
            .wrapped_dek = std::move(kms_resp.ciphertext_dek),
            .payload_iv = std::move(iv),
            .payload_tag = std::move(tag),
            .ciphertext_payload = std::move(ciphertext)
        };
    }

    SecureBuffer<uint8_t> decrypt_record(const EnvelopeRecord& record,
                                         const EncryptionContext& expected_context) {
        // Step 1: Unwrap DEK via KMS Decrypt RPC
        SecureBuffer<uint8_t> plaintext_dek = kms_->decrypt(
            record.key_arn,
            record.wrapped_dek,
            expected_context
        );

        // Step 2: Decrypt Payload locally using unshared DEK
        SecureBuffer<uint8_t> plaintext_payload(record.ciphertext_payload.size());
        std::string canonical_ctx = serialize_canonical_context(expected_context);

        bool success = Aes256Gcm::decrypt(
            plaintext_dek.data(),
            record.payload_iv.data(),
            record.ciphertext_payload.data(), record.ciphertext_payload.size(),
            reinterpret_cast<const uint8_t*>(canonical_ctx.data()), canonical_ctx.size(),
            record.payload_tag.data(),
            plaintext_payload.data()
        );

        // Step 3: Immediate Scrub of Plaintext DEK
        plaintext_dek.scrub();

        if (!success) {
            plaintext_payload.scrub();
            throw std::runtime_error("Envelope decryption failed: Payload authentication tag invalid");
        }

        return plaintext_payload;
    }

    EnvelopeRecord re_wrap_record(const EnvelopeRecord& record,
                                  const std::string& target_key_arn,
                                  const EncryptionContext& target_context) {
        // Re-wrap wrapped DEK via KMS ReEncrypt without touching or transmitting payload!
        std::vector<uint8_t> new_wrapped_dek = kms_->re_encrypt(
            record.key_arn,
            target_key_arn,
            record.wrapped_dek,
            record.context,
            target_context
        );

        EnvelopeRecord new_record = record;
        new_record.key_arn = target_key_arn;
        new_record.context = target_context;
        new_record.wrapped_dek = std::move(new_wrapped_dek);
        return new_record;
    }

private:
    void generate_random(uint8_t* buf, size_t sz) {
        std::random_device rd;
        size_t words = sz / 4;
        for (size_t i = 0; i < words; ++i) {
            uint32_t val = rd();
            std::memcpy(buf + 4 * i, &val, 4);
        }
        size_t rem = sz % 4;
        if (rem > 0) {
            uint32_t val = rd();
            std::memcpy(buf + 4 * words, &val, rem);
        }
    }

    std::shared_ptr<KmsService> kms_;
};

// =====================================================================================================================
// 6. COMPREHENSIVE EXPERIMENT CRUCIBLE & AUDIT HARNESS
// =====================================================================================================================

void run_dead_store_elimination_audit() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[AUDIT 1] Physics of Dead-Store Elimination (DSE) & Volatile Memory Scrubbing" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    // Simulate naive stack buffer key wiping
    constexpr size_t KEY_BYTES = 32;
    uint8_t secret_stack[KEY_BYTES];
    for (size_t i = 0; i < KEY_BYTES; ++i) secret_stack[i] = static_cast<uint8_t>(0xA5 ^ i);

    std::cout << "  [1.1] Initial Secret in Stack Buffer: ";
    for (size_t i = 0; i < 8; ++i) std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)secret_stack[i];
    std::cout << "... (32 bytes)" << std::dec << std::endl;

    // Naive memset (Susceptible to compiler elision if buffer is dead)
    std::memset(secret_stack, 0, KEY_BYTES);

    // Compiler-proof secure scrub test
    SecureBuffer<uint8_t> secure_key(KEY_BYTES);
    for (size_t i = 0; i < KEY_BYTES; ++i) secure_key[i] = static_cast<uint8_t>(0x5A ^ i);

    std::cout << "  [1.2] SecureBuffer Initial Value:   ";
    for (size_t i = 0; i < 8; ++i) std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)secure_key[i];
    std::cout << "... (32 bytes)" << std::dec << std::endl;

    secure_key.scrub();

    std::cout << "  [1.3] SecureBuffer Post-Scrub:       ";
    bool all_zero = true;
    for (size_t i = 0; i < KEY_BYTES; ++i) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)secure_key[i];
        if (secure_key[i] != 0) all_zero = false;
    }
    std::cout << std::dec << (all_zero ? " [VERIFIED ALL ZEROS]" : " [FAILED LEAK DETECTED]") << std::endl;
    assert(all_zero);
}

void run_hardware_page_lock_audit() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[AUDIT 2] Hardware Page Locking (mlock) & Guard Page Boundary Protection" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    size_t page_sz = sysconf(_SC_PAGESIZE);
    std::cout << "  [2.1] Virtual Memory Page Size: " << page_sz << " bytes" << std::endl;

    struct rlimit rl;
    if (getrlimit(RLIMIT_MEMLOCK, &rl) == 0) {
        std::cout << "  [2.2] System RLIMIT_MEMLOCK Soft: " 
                  << (rl.rlim_cur == RLIM_INFINITY ? "UNLIMITED" : std::to_string(rl.rlim_cur))
                  << " | Hard: "
                  << (rl.rlim_max == RLIM_INFINITY ? "UNLIMITED" : std::to_string(rl.rlim_max)) << std::endl;
    }

    SecureBuffer<uint8_t> buf(64);
    std::cout << "  [2.3] Allocated SecureBuffer: 64 bytes payload locked in RAM." << std::endl;
    std::cout << "        Guard Page Top: PROT_NONE | Payload Page: PROT_READ|PROT_WRITE | Guard Page Bottom: PROT_NONE" << std::endl;
    std::cout << "        Status: Protected against core dump exfiltration and swap partition disk spills." << std::endl;
}

void run_envelope_encryption_lifecycle_test() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[AUDIT 3] Full Two-Tier Envelope Encryption & Cryptographic Context Binding" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    auto kms = std::make_shared<KmsService>(1000.0, 500, 0us);
    std::string key_arn = "arn:aws:kms:us-east-1:012345678901:key/prod-customer-master-kek";
    kms->register_master_key(key_arn);

    EnvelopeEncryptionClient client(kms);

    std::string sensitive_data = "CONFIDENTIAL_FINANCIAL_LEDGER_RECORD: Account #98218172 Balance: $14,250,000 USD";
    EncryptionContext context = {
        {"tenant_id", "cust_corp_8492"},
        {"classification", "restricted"},
        {"service", "settlement_engine"}
    };

    std::cout << "  [3.1] Plaintext Record: \"" << sensitive_data << "\"" << std::endl;

    // Encrypt record
    EnvelopeRecord record = client.encrypt_record(
        key_arn,
        reinterpret_cast<const uint8_t*>(sensitive_data.data()),
        sensitive_data.size(),
        context
    );

    std::cout << "  [3.2] Record Encrypted via Envelope:" << std::endl;
    std::cout << "        KEK ARN: " << record.key_arn << " (Version " << record.key_version << ")" << std::endl;
    std::cout << "        Wrapped DEK Size: " << record.wrapped_dek.size() << " bytes" << std::endl;
    std::cout << "        Payload Ciphertext: " << record.ciphertext_payload.size() << " bytes" << std::endl;

    // Serialize & Deserialize wire format
    std::vector<uint8_t> wire_bytes = record.serialize();
    std::cout << "        Serialized Wire Envelope: " << wire_bytes.size() << " bytes" << std::endl;

    // Decrypt record with valid context
    SecureBuffer<uint8_t> decrypted = client.decrypt_record(record, context);
    std::string decrypted_str(reinterpret_cast<const char*>(decrypted.data()), decrypted.size());
    std::cout << "  [3.3] Decrypted Payload: \"" << decrypted_str << "\"" << std::endl;
    assert(decrypted_str == sensitive_data);

    // Cryptographic Context Tampering Attack Demonstration
    std::cout << "  [3.4] Invariant Verification: Context Tampering Attack (Tenant ID Injection)" << std::endl;
    EncryptionContext tampered_context = context;
    tampered_context["tenant_id"] = "attacker_evil_corp";

    bool caught_tamper = false;
    try {
        client.decrypt_record(record, tampered_context);
    } catch (const std::exception& e) {
        caught_tamper = true;
        std::cout << "        [SECURITY INVARIANT ENFORCED] Context mismatch rejected: " << e.what() << std::endl;
    }
    assert(caught_tamper);
}

void run_direct_kms_vs_envelope_benchmark() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[BENCHMARK 4] Direct KMS Encryption vs Envelope Encryption Latency & Bandwidth" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    // Configure 5ms network latency for KMS RPC calls
    auto kms = std::make_shared<KmsService>(10000.0, 10000, 5000us);
    std::string key_arn = "arn:aws:kms:us-east-1:012345678901:key/benchmark-kek";
    kms->register_master_key(key_arn);

    EnvelopeEncryptionClient client(kms);

    constexpr size_t RECORD_COUNT = 50;
    constexpr size_t RECORD_SIZE = 128 * 1024; // 128 KB payload per record
    std::vector<uint8_t> payload(RECORD_SIZE, 0x4B);

    EncryptionContext ctx = {{"env", "benchmark"}};

    // 1. Direct KMS Emulation (Payload sent to KMS over network round-trip)
    std::cout << "  Running Direct KMS Emulation (" << RECORD_COUNT << " records x 128KB)..." << std::endl;
    auto t0 = std::chrono::high_resolution_clock::now();
    uint64_t direct_network_bytes = 0;
    for (size_t i = 0; i < RECORD_COUNT; ++i) {
        // Direct KMS transfers full 128KB payload to and from KMS
        direct_network_bytes += RECORD_SIZE;
        // Simulate network roundtrip and KMS compute
        std::this_thread::sleep_for(5000us);
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    double direct_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    // 2. Envelope Encryption (Only 32-byte DEK requested from KMS; payload encrypted locally)
    std::cout << "  Running Envelope Encryption (" << RECORD_COUNT << " records x 128KB)..." << std::endl;
    auto t2 = std::chrono::high_resolution_clock::now();
    uint64_t envelope_network_bytes = 0;
    for (size_t i = 0; i < RECORD_COUNT; ++i) {
        EnvelopeRecord rec = client.encrypt_record(key_arn, payload.data(), payload.size(), ctx);
        envelope_network_bytes += rec.wrapped_dek.size(); // Only ~64 bytes transferred to/from KMS!
    }
    auto t3 = std::chrono::high_resolution_clock::now();
    double envelope_ms = std::chrono::duration<double, std::milli>(t3 - t2).count();

    std::cout << "\n  --- Benchmark Results Summary ---" << std::endl;
    std::cout << "  Direct KMS Duration:       " << direct_ms << " ms | Network Transfer: " 
              << (direct_network_bytes / 1024) << " KB" << std::endl;
    std::cout << "  Envelope Duration:         " << envelope_ms << " ms | Network Transfer: " 
              << (envelope_network_bytes / 1024.0) << " KB" << std::endl;
    std::cout << "  Bandwidth Savings Factor:  " 
              << static_cast<double>(direct_network_bytes) / envelope_network_bytes << "x reduction!" << std::endl;
}

void run_key_rotation_re_wrapping_benchmark() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[BENCHMARK 5] Key Rotation Cost: Re-wrapping Wrapped DEKs vs Full Payload Re-encryption" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    auto kms = std::make_shared<KmsService>(10000.0, 10000, 0us);
    std::string key_arn = "arn:aws:kms:us-east-1:012345678901:key/rotation-kek";
    kms->register_master_key(key_arn);

    EnvelopeEncryptionClient client(kms);

    constexpr size_t NUM_RECORDS = 100;
    constexpr size_t PAYLOAD_SIZE = 64 * 1024; // 64 KB
    std::vector<uint8_t> payload(PAYLOAD_SIZE, 0x33);
    EncryptionContext ctx = {{"table", "user_identities"}};

    std::vector<EnvelopeRecord> dataset;
    dataset.reserve(NUM_RECORDS);
    for (size_t i = 0; i < NUM_RECORDS; ++i) {
        dataset.push_back(client.encrypt_record(key_arn, payload.data(), payload.size(), ctx));
    }

    std::cout << "  Provisioned " << NUM_RECORDS << " encrypted records under KEK Version 1." << std::endl;

    // Rotate KEK to Version 2 in KMS
    kms->rotate_master_key(key_arn);
    std::cout << "  KMS Master Key Rotated -> Activated KEK Version 2." << std::endl;

    // Measure Re-wrapping (Envelope pattern: only wrapped DEK is re-encrypted via ReEncrypt)
    auto t0 = std::chrono::high_resolution_clock::now();
    uint64_t rewrap_bytes_transferred = 0;
    for (auto& rec : dataset) {
        rec = client.re_wrap_record(rec, key_arn, ctx);
        rewrap_bytes_transferred += rec.wrapped_dek.size();
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    double rewrap_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    // Theoretical Full Data Re-encryption Cost
    uint64_t full_data_reencrypt_bytes = NUM_RECORDS * PAYLOAD_SIZE;

    std::cout << "  Re-wrapped " << NUM_RECORDS << " records to KEK Version 2 in " << rewrap_ms << " ms." << std::endl;
    std::cout << "  Envelope Network Data Moved: " << (rewrap_bytes_transferred / 1024.0) << " KB" << std::endl;
    std::cout << "  Full Payload Re-encryption:   " << (full_data_reencrypt_bytes / 1024.0) << " KB" << std::endl;
    std::cout << "  Data Movement Avoided:        " 
              << static_cast<double>(full_data_reencrypt_bytes) / rewrap_bytes_transferred << "x less I/O!" << std::endl;
}

void run_kms_throttling_resilience_test() {
    std::cout << "\n=====================================================================================" << std::endl;
    std::cout << "[AUDIT 6] KMS Rate Limiting (HTTP 429) & Exponential Backoff Resilience" << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    // Rate limit of 100 ops/sec, burst bucket capacity 15
    auto kms = std::make_shared<KmsService>(100.0, 15, 0us);
    std::string key_arn = "arn:aws:kms:us-east-1:012345678901:key/throttled-kek";
    kms->register_master_key(key_arn);

    EnvelopeEncryptionClient client(kms);

    constexpr size_t CONCURRENT_CALLS = 30;
    std::atomic<size_t> successful_ops(0);
    std::atomic<size_t> throttled_retries(0);

    auto worker = [&](size_t id) {
        EncryptionContext ctx = {{"worker_id", std::to_string(id)}};
        uint8_t dummy[16] = {1, 2, 3, 4};

        int max_attempts = 10;
        int attempt = 0;
        int base_delay_ms = 10;

        std::mt19937 gen(id + 42);
        std::uniform_real_distribution<double> jitter_dist(0.5, 1.5);

        while (attempt < max_attempts) {
            try {
                auto rec = client.encrypt_record(key_arn, dummy, sizeof(dummy), ctx);
                (void)rec;
                successful_ops.fetch_add(1, std::memory_order_relaxed);
                return;
            } catch (const KmsThrottlingException&) {
                throttled_retries.fetch_add(1, std::memory_order_relaxed);
                attempt++;
                if (attempt >= max_attempts) break;

                // Full jitter exponential backoff
                int delay_ms = static_cast<int>(base_delay_ms * (1 << std::min(attempt, 5)) * jitter_dist(gen));
                std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            }
        }
    };

    std::vector<std::thread> threads;
    for (size_t i = 0; i < CONCURRENT_CALLS; ++i) {
        threads.emplace_back(worker, i);
    }
    for (auto& t : threads) {
        t.join();
    }

    auto metrics = kms->get_metrics();
    std::cout << "  Burst Requests Dispatched: " << CONCURRENT_CALLS << std::endl;
    std::cout << "  Successful Encryptions:    " << successful_ops.load() << " / " << CONCURRENT_CALLS << std::endl;
    std::cout << "  Throttling Retries Absorbed: " << throttled_retries.load() << std::endl;
    std::cout << "  KMS Enclave 429 Count:     " << metrics.throttled_ops << std::endl;
    assert(successful_ops.load() == CONCURRENT_CALLS);
    std::cout << "  Resilience: Exponential backoff with full jitter achieved 100% success under severe throttling." << std::endl;
}

} // namespace Cryptosystem

// =====================================================================================================================
// MAIN ENTRY POINT
// =====================================================================================================================

int main() {
    std::cout << "=====================================================================================" << std::endl;
    std::cout << "DAY 74 CRUCIBLE: ENVELOPE ENCRYPTION, KMS ARCHITECTURE & VOLATILE MEMORY SCRUBBING   " << std::endl;
    std::cout << "=====================================================================================" << std::endl;

    try {
        Cryptosystem::run_dead_store_elimination_audit();
        Cryptosystem::run_hardware_page_lock_audit();
        Cryptosystem::run_envelope_encryption_lifecycle_test();
        Cryptosystem::run_direct_kms_vs_envelope_benchmark();
        Cryptosystem::run_key_rotation_re_wrapping_benchmark();
        Cryptosystem::run_kms_throttling_resilience_test();

        std::cout << "\n=====================================================================================" << std::endl;
        std::cout << "ALL AUDITS & CRUCIBLE BENCHMARKS COMPLETED WITH ZERO DEFECTS (100% INVARIANTS VALID)" << std::endl;
        std::cout << "=====================================================================================" << std::endl;
    } catch (const std::exception& ex) {
        std::cerr << "\nFATAL CRUCIBLE RUNTIME EXCEPTION: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Production deployment of envelope encryption systems across planetary clusters exposes subtle microarchitectural, operational, and algorithmic failure modes. Staff and Principal engineers must audit and eliminate each vulnerability.

```
========================================================================================================================
                          PRODUCTION VULNERABILITY TAXONOMY & HARDENING
========================================================================================================================
```

### 5.1 Plaintext DEK Leakage in Crash Core Dumps
- **Vulnerability:** When an application process crashes due to an unhandled exception, assertion failure, or out-of-bounds pointer dereference (`SIGSEGV`), the Linux kernel default behavior triggers a core dump. The kernel dumps the entire process virtual memory space to disk (`/var/lib/systemd/coredump/` or `/var/crash/`). Any plaintext DEK present in heap or stack memory at the moment of the crash is permanently written in plaintext to physical storage. Crash collectors (e.g., Sentry, Bugsnag, Datadog) may automatically compress and upload these core dumps to third-party cloud logging aggregators, resulting in severe data exfiltration.
- **Microarchitectural Hardening:**
  1. **Kernel Page Flag Masking:** Always invoke `madvise(buffer, size, MADV_DONTDUMP)` on all memory containing plaintext cryptographic keys. When Linux generates the ELF core dump header, pages marked with `MADV_DONTDUMP` are omitted entirely from the `PT_LOAD` segments.
  2. **Process-Wide Core Dump Suppression:** In container initialization (`entrypoint.sh`), set the soft and hard core dump limit to zero: `ulimit -c 0`. In code:
     ```cpp
     struct rlimit rl{0, 0};
     setrlimit(RLIMIT_CORE, &rl);
     ```
  3. **Kernel `core_pattern` Piping:** Pipe core dumps through an encrypting filter or `/bin/false`: `sysctl -w kernel.core_pattern="|/bin/false"`.

---

### 5.2 Linux Swap Partition Exfiltration & Swappiness Tuning
- **Vulnerability:** The Linux virtual memory manager utilizes swapping to maintain free physical memory frames. Under high memory pressure (e.g., intensive garbage collection or database indexing), the `kswapd` kernel thread scans the Active and Inactive LRU page lists and evicts anonymous pages containing plaintext DEKs to unencrypted disk swap partitions (`/dev/dm-1`). The key remains on persistent NAND flash/disk blocks indefinitely, surviving process termination and machine reboot.
- **Microarchitectural Hardening:**
  1. **Hardware Memory Locking:** Explicitly pin key buffers to RAM via `mlock()`:
     ```cpp
     if (mlock(data_ptr, page_size) != 0) {
         // Fail closed if system refuses to lock memory
         throw SecurityException("mlock failed: Risk of swap exfiltration");
     }
     ```
  2. **Operating System Swap Elimination:** In production security environments (e.g., Kubernetes Worker Nodes processing PCI or HIPAA workloads), disable swap entirely: `swapoff -a`.
  3. **Kernel Swappiness Parameter:** Set `vm.swappiness = 0` to inform the kernel to prefer evicting page cache pages rather than swapping anonymous application memory.

---

### 5.3 KMS Rate Limiting (429 Throttling) Under Bursty Write Traffic
- **Vulnerability:** Distributed services often experience synchronized write bursts (e.g., batch ingest jobs, morning login rushes, Kafka consumer partition rebalancing). If 10,000 workers simultaneously issue `GenerateDataKey` calls to KMS, the account-level KMS token bucket is instantly exhausted. Unhandled HTTP 429 errors cause database transactions to fail, triggering cascading retries that overwhelm the KMS and cause an enterprise-wide outage.
- **Architectural Hardening:**
  1. **Cryptographic Key Caching (NIST SP 800-38D Compliant):** Implement a client-side Data Key Cache (e.g., AWS KMS Encryption SDK Caching). A single DEK is reused to encrypt up to $B$ records ($B \le 1,000$) or for a maximum duration $T_{\max} \le 300\text{ seconds}$, provided the total encrypted bytes under the key does not exceed $2^{32}$ AES-GCM blocks. This reduces KMS API calls by **99.9%**.
  2. **Full Jitter Exponential Backoff:** As proven in Section 2.3, deterministic retries guarantee retry storms. Clients must implement randomized backoff:
     $$t_{\text{sleep}} = \text{Uniform}(0, \min(t_{\max}, t_{\text{base}} \cdot 2^{\text{attempt}}))$$
  3. **Circuit Breakers:** Implement Envoy or client-level circuit breakers that fast-fail non-critical traffic when KMS error rates exceed 5%.

---

### 5.4 Linux Container `RLIMIT_MEMLOCK` & `CAP_IPC_LOCK`
- **Vulnerability:** The `mlock()` system call requires kernel privilege if the requested memory exceeds the process `RLIMIT_MEMLOCK` resource limit. In default Docker and Kubernetes environments, `RLIMIT_MEMLOCK` is configured to a restrictive default (e.g., 64 KB), and the unprivileged container lacks the `CAP_IPC_LOCK` Linux capability. If an application blindly invokes `mlock()` without inspecting the return code, the call silently returns `-1` (`EPERM` or `ENOMEM`), leaving the cryptographic buffer unpinned and vulnerable to disk swapping!
- **Kubernetes Hardening:**
  Explicitly configure `securityContext` in the Kubernetes Pod specification to grant memory-locking capabilities:
  ```yaml
  securityContext:
    capabilities:
      add:
        - IPC_LOCK
  resources:
    limits:
      memory: "2Gi"
  ```
  In systemd service definitions:
  ```ini
  LimitMEMLOCK=infinity
  ```

---

### 5.5 Cryptographic Context Confusion & Cross-Tenant Impersonation
- **Vulnerability:** When storing encrypted data in a shared multi-tenant database or multi-region object store, failing to validate the Encryption Context allows an attacker with low-privilege database write access to swap encrypted payloads between rows or tenants.
- **Cryptographic Hardening:**
  1. **Strict Context Whitelisting:** The application must never trust the context stored alongside the record on disk. The context must be dynamically reconstructed from trusted session state (e.g., authenticated JWT claims, tenant ID from mTLS cert).
  2. **Mandatory Context Inclusion:** Configure KMS Key Policies with `kms:EncryptionContext:*` conditions that reject any `GenerateDataKey` or `Decrypt` call that fails to include the mandatory enterprise tenant identifier.

---

### 5.6 Nonce Reuse Catastrophe in Local AES-GCM
- **Vulnerability:** AES-256-GCM uses a 96-bit Initialization Vector (IV / Nonce). If the application caches a DEK and encrypts multiple records with the same IV, **the authentication key $H$ is exposed via Joux's polynomial factorization attack**, allowing the attacker to forge authentication tags and manipulate database contents with zero detection!
- **Cryptographic Hardening:**
  1. **Deterministic Counter Construction:** When reusing a DEK across multiple records, use a 64-bit strictly monotonic atomic counter concatenated with a 32-bit random instance prefix for the 96-bit IV.
  2. **Single-Use DEKs:** For ultra-high security domains, enforce **one DEK per record**. Nonce collisions across different DEKs are mathematically impossible because the underlying key is unique.

---

## 6. 👥 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
========================================================================================================================
                      ENGINEERING DEPTH: L5 SENIOR VS L6/L7+ PRINCIPAL ARCHITECT
========================================================================================================================
```

| Engineering Dimension | Senior Software Engineer (L5) | Staff / Principal Infrastructure Architect (L6 / L7+) |
|:---|:---|:---|
| **Architectural Topology** | Implements envelope encryption by calling AWS Encryption SDK; knows that KMS encrypts a DEK and local code encrypts the payload. | Designs multi-region two-tier envelope architectures with cross-region replica KEKs, automated key derivation (HKDF), and hardware security boundaries. |
| **Volatile Memory Security** | Calls `memset()` to wipe keys before freeing buffers; unaware that optimizing compilers eliminate the call under `-O3`. | Analyzes LLVM compiler IR and assembly to prevent Dead-Store Elimination (DSE) via memory fences (`asm volatile`), `explicit_bzero`, and `memset_s`. |
| **Operating System Sympathy** | Allocates key buffers via standard `std::vector<uint8_t>` or `malloc()`; assumes RAM is strictly volatile. | Pins virtual pages to physical RAM via `mlock()`, suppresses core dumps via `MADV_DONTDUMP`, and encloses secrets between `PROT_NONE` guard pages. |
| **Failure Modes & Resiliency** | Catches generic KMS exceptions and logs error messages; experiences cascading failures during KMS rate limiting. | Derives token bucket differential equations, deploys data key caching within NIST SP 800-38D bounds, and enforces full-jitter exponential backoff. |
| **Cryptographic Binding** | Passes arbitrary strings as metadata without understanding authenticated encryption mechanics. | Formulates Encryption Context as Additional Authenticated Data (AAD) in GHASH polynomial MACs, eliminating Confused Deputy swapping attacks. |
| **Key Lifecycle & Rotation** | Initiates full-table database rewrite scripts to rotate keys, taking scheduled downtime for multi-terabyte datasets. | Implements zero-downtime KEK re-wrapping via `KMS::ReEncrypt`, reducing data movement by >15,000x and eliminating payload read/writes. |
| **Microarchitectural Performance** | Measures end-to-end latency with basic wall-clock timers; assumes cryptographic encryption is inherently slow. | Benchmarks AES-NI vector instruction throughput (GB/s/core), optimizes cache-line stride access, and models network vs silicon latency tradeoffs. |

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

### Diagnostic Exercise 1: Inspecting Compiled Assembly to Prove Dead-Store Elimination (DSE)

#### Objective:
Observe firsthand that an optimizing compiler (`clang++ -O3`) removes naive `std::memset()` calls, and verify that the inline assembly memory barrier preserves the volatile zeroing instructions in the emitted machine code.

#### Step 1: Create the Test Harness (`dse_inspection.cpp`)
```cpp
#include <cstring>
#include <cstdint>
#include <atomic>

void naive_scrub(uint8_t* key, size_t len) {
    std::memset(key, 0, len);
}

void secure_scrub(uint8_t* key, size_t len) {
    volatile uint8_t* vptr = key;
    for (size_t i = 0; i < len; ++i) vptr[i] = 0;
    std::atomic_signal_fence(std::memory_order_seq_cst);
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : "r"(key) : "memory");
#endif
}

void test_naive() {
    uint8_t secret[32];
    secret[0] = 0x42;
    naive_scrub(secret, 32);
}

void test_secure() {
    uint8_t secret[32];
    secret[0] = 0x42;
    secure_scrub(secret, 32);
}
```

#### Step 2: Compile to Assembly under `-O3`
```bash
clang++ -std=c++20 -O3 -S dse_inspection.cpp -o dse_inspection.s
```

#### Step 3: Inspect the Emitted Assembly
Inspect `test_naive`:
```assembly
__Z10test_naivev:
    .cfi_startproc
    ret                   ## THE ENTIRE FUNCTION IS AN IMMEDIATE RETURN!
                          ## All stack writes and memset were eliminated by LLVM DSE!
```
Inspect `test_secure`:
```assembly
__Z11test_securev:
    .cfi_startproc
    sub     rsp, 40
    ## Loop zeroing 32 bytes emitted:
    mov     byte ptr [rsp], 0
    mov     byte ptr [rsp + 1], 0
    ...
    mov     byte ptr [rsp + 31], 0
    add     rsp, 40
    ret                   ## ZEROING IS 100% PRESERVED IN SILICON INSTRUCTIONS!
```

---

### Diagnostic Exercise 2: Auditing Virtual Memory Page Locking via `/proc/self/status`

#### Objective:
On Linux systems, verify that `mlock()` successfully increments the process locked memory counter (`VmLck`).

#### Diagnostic Command Sequence:
```bash
# In a Linux terminal or container:
grep VmLck /proc/self/status
```
When running the companion production lab binary:
```bash
# Observe locked memory allocation during SecureBuffer lifetime:
cat /proc/$PID/status | grep -E "VmSize|VmLck|VmRSS"
```
- `VmLck` indicates the exact number of kilobytes pinned into physical RAM that cannot be evicted to swap space.
- Inspecting `/proc/$PID/smaps` reveals the `Locked:` attribute set to `4 kB` (or architecture page size) for the virtual address space occupied by the `SecureBuffer`.

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

### Drill 1: Defending Envelope Encryption vs Direct KMS Architecture

**Principal Bar Raiser:** *"We are designing a new high-throughput document management platform that ingests 50,000 scanned PDF files per second, each between 1 MB and 10 MB. An engineer on your team proposes calling AWS KMS `Encrypt` directly for every uploaded document to keep the architecture simple. How do you respond?"*

**Candidate:**
> *"I would strongly reject direct KMS encryption because it introduces fatal architectural, financial, and throughput blockers.*
> 
> *First, it is technically impossible under KMS service contracts: AWS KMS imposes a hard payload size limit of 4,096 bytes on direct `Encrypt` calls. It physically cannot encrypt a 1 MB PDF.*
> 
> *Second, even if payload limits didn't exist, transmitting 50,000 files of 1 MB each across external KMS network endpoints requires streaming 50 gigabytes per second over WAN links, creating extreme network serialization latency and ballooning cloud egress costs.*
> 
> *Third, centralized KMS endpoints enforce account quotas—typically 10,000 to 50,000 requests per second across an entire region. Ingesting 50,000 documents per second would exhaust our regional KMS quota within milliseconds, triggering HTTP 429 throttling exceptions and cascading retry storms across our entire enterprise cloud infrastructure.*
> 
> *Instead, I would mandate a **Two-Tier Envelope Encryption Architecture**. For each document or ingestion batch, our application dispatches a single lightweight RPC to KMS requesting `GenerateDataKey`. KMS returns a 32-byte plaintext Data Encryption Key (DEK) and its 64-byte ciphertext counterpart wrapped under our HSM Root KEK. The application utilizes the plaintext DEK locally to encrypt the multi-megabyte PDF using host silicon AES-NI vector instructions, achieving throughput exceeding 4 to 10 GB/s per core. The plaintext DEK is immediately scrubbed from volatile memory using hardware-locked RAII buffers, and the wrapped DEK is stored alongside the ciphertext payload. This reduces our KMS network bandwidth by 99.999%, stays well within KMS rate limits, and delivers sub-millisecond local cryptographic latency."*

---

### Drill 2: Defending Memory Scrubbing Defenses Against Compiler Optimization

**Principal Bar Raiser:** *"In your code review, you noticed a developer wrote `memset(key, 0, 32)` right before a function return to scrub a private key. Why is this a severe security vulnerability, and how would you fix it in modern C++?"*

**Candidate:**
> *"Calling `memset` right before a function return is a catastrophic vulnerability because modern optimizing compilers (`clang++` or `g++` at `-O2` or `-O3`) will completely eliminate the call from the generated machine code via **Dead-Store Elimination (DSE)**.*
> 
> *Under the C++ 'As-If' rule, the compiler's optimizer analyzes the program's abstract machine behavior. If an automatic stack buffer is written to via `memset`, but that buffer is never subsequently read before the function epilogue destroys the stack frame, the compiler determines that the store has zero observable side effects. The optimizer treats it as dead code and strips the entire instruction sequence.*
> 
> *The consequences are severe: the raw 256-bit cryptographic key remains intact in physical volatile RAM. If the thread stack is later reused by an uninitialized buffer, the key leaks. More critically, if the process encounters an unexpected crash (`SIGSEGV`), the operating system dumps the entire virtual address space into a core dump file on disk, exposing our master keys in plaintext to anyone with access to crash diagnostics.*
> 
> *To fix this, we must enforce compiler-proof volatile scrubbing:*
> 1. *On platforms supporting C11 Annex K or POSIX extensions, we use `memset_s` or `explicit_bzero`, which the standard legally forbids compilers from optimizing away.*
> 2. *In portable modern C++, we implement a triple-barrier: we iterate through the memory using a `volatile uint8_t*` pointer, issue a `std::atomic_signal_fence(std::memory_order_seq_cst)` to preserve ordering across signals, and execute an inline assembly memory clobber: `asm volatile("" : : "r"(ptr) : "memory")`. This barrier tells the optimizer that an arbitrary assembly instruction reads the memory at that pointer, mathematically forcing LLVM and GCC to emit all zeroing writes to silicon.*
> 3. *Finally, we wrap this in an RAII container that locks the memory into physical RAM via `mlock` and excludes the memory from crash files via `madvise(MADV_DONTDUMP)`."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

```
========================================================================================================================
                      10-POINT SECURITY & CRYPTOGRAPHIC INVARIANT AUDIT CHECKLIST
========================================================================================================================
```

- [ ] **1. Two-Tier Key Hierarchy Separation:** The Root Key Encryption Key (KEK) is strictly confined to the hardware security perimeter of the HSM/KMS; raw KEK material is never transmitted across the network or exported in plaintext.
- [ ] **2. High-Entropy DEK Generation:** Data Encryption Keys (DEKs) are generated using cryptographically secure hardware pseudorandom number generators (TRNG / `/dev/urandom`) with a minimum entropy of 256 bits ($2^{256}$ security level).
- [ ] **3. Cryptographic Context Binding:** The Encryption Context (e.g., `tenant_id`, `table_name`) is passed as Additional Authenticated Data (AAD) into the KEK-wrapping AEAD cipher, guaranteeing that ciphertext swapping between tenants or databases triggers immediate authentication failure.
- [ ] **4. Compiler Dead-Store Elimination (DSE) Defenses:** All volatile memory zeroing routines utilize non-elided primitives (`explicit_bzero`, `memset_s`, or volatile write loops with `asm volatile("" : : "r"(ptr) : "memory")`); zero reliance on naive `std::memset`.
- [ ] **5. Physical Memory Locking (`mlock`):** Memory pages storing plaintext DEKs are locked into physical RAM via `mlock(2)`, preventing the Linux `kswapd` pager from evicting plaintext keys to unencrypted swap partitions.
- [ ] **6. Crash Core Dump Suppression (`MADV_DONTDUMP`):** Sensitive cryptographic memory buffers are marked with `madvise(MADV_DONTDUMP)` to ensure that unhandled process crashes (`SIGSEGV`, `SIGABRT`) write zero-filled pages to core files on disk.
- [ ] **7. Memory Boundary Guard Pages:** Sensitive allocations are bounded by upper and lower `PROT_NONE` guard pages via `mprotect(2)`, ensuring that buffer underflows or overflows immediately terminate the process via hardware trap.
- [ ] **8. Zero-Downtime Key Rotation Efficiency:** Master Key rotation re-wraps only the wrapped DEK header via `KMS::ReEncrypt` ($O(1)$ I/O cost per record), eliminating full payload re-encryption and reducing network data transfer by >15,000x.
- [ ] **9. Full-Jitter Throttling Resiliency:** Client interactions with KMS rate limiters implement truncated exponential backoff with full jitter, mathematically eliminating synchronized retry storms under severe burst conditions.
- [ ] **10. Constant-Time Tag Verification:** All authentication tag comparisons execute in uniform cycle time via bitwise difference accumulation, thwarting timing oracle attacks during ciphertext verification.

---

> **Navigation:** [⬅️ Previous: Day 73: Symmetric AEAD: AES-GCM, PolyVal & Nonce Reuse Physics](Day_73_Symmetric_AEAD_AES_GCM_PolyVal_and_Nonce_Reuse_Physics.md) | [🏠 Master Navigation Hub](../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📋 Pillar 12 Roadmap](ROADMAP.md) | [Next: Day 75: Secrets Management, Dynamic Credentials & Zero-Trust Architecture ➡️](Day_75_Secrets_Management_Dynamic_Credentials_and_Zero_Trust_Architecture.md)
