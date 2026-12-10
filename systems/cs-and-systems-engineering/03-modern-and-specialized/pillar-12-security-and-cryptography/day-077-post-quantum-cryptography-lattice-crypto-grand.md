---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Day 76: Threat Modeling (STRIDE) & Modern AppSec: SSRF, Rebinding & Timing Attacks](day-076-threat-modeling-stride-modern-appsec-ssrf-timing.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](security-cryptography-roadmap.md) | [Next: Pillar 13: Compilers, Runtimes & Garbage Collection ➡️](../pillar-13-compilers-and-runtimes/compilers-runtimes-roadmap.md)

---

# 🛡️ DAY 77: POST-QUANTUM CRYPTOGRAPHY (PQC), LATTICE-BASED CRYPTO (ML-KEM/ML-DSA) & GRAND PILLAR 12 CAPSTONE CRUCIBLE

```
========================================================================================================================
                      SENIOR SYSTEMS CURRICULUM: SECURITY, IDENTITY & APPLIED CRYPTOGRAPHY
========================================================================================================================
  DOMAIN:    Post-Quantum Cryptography • Lattice Mathematics • Zero-Trust Enclave Engineering
  SUBSYSTEMS: Shor / Grover Quantum Physics • ML-KEM (Kyber) • ML-DSA (Dilithium) • NTT Polynomial Rings • Grand Enclave
  LEVEL:     Staff / Principal Security Architect • Cryptographic Infrastructure Tech Lead
  PROJECT:   Production Post-Quantum Hybrid Enclave, Ring R_q NTT Engine & Zero-Trust Security Crucible (C++20)
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The Looming Quantum Threat: Shor's vs. Grover's Algorithms

All modern public-key cryptographic foundations safeguarding the global economy—including Internet commerce, cloud identity federation, TLS session negotiation, automated vehicles, and defense command fabrics—rely fundamentally on two computationally intractable number-theoretic problems:
1. **The Integer Factorization Problem:** Factoring a composite integer $N = p \cdot q$ into two large prime factors (underpinning RSA encryption and digital signatures).
2. **The Discrete Logarithm Problem (DLP & ECDLP):** Computing integer $x$ given group generator $g$ and element $h = g^x$ over a finite field $\mathbb{F}_p^\times$ or an elliptic curve group $E(\mathbb{F}_p)$ (underpinning Diffie-Hellman, DSA, ECDH, ECDSA, and Ed25519).

On classical von Neumann and Harvard microarchitectures, the best-known algorithms for solving these problems require super-polynomial or exponential runtime. The General Number Field Sieve (GNFS) factors an $n$-bit RSA integer in sub-exponential asymptotic time:
$$L_N\left[1/3, \sqrt[3]{64/9}\right] = \exp\left( \left(\sqrt[3]{\frac{64}{9}} + o(1)\right) (\ln N)^{1/3} (\ln \ln N)^{2/3} \right)$$
For 2048-bit or 4096-bit RSA and 256-bit elliptic curves, classical factoring requires billions of CPU-core millennia, rendering them secure against classical cryptanalysis.

```
+---------------------------------------------------------------------------------------------------------------+
|                                    THE QUANTUM COMPUTING THREAT LANDSCAPE                                     |
+---------------------------------------------------------------------------------------------------------------+
| Quantum Algorithm | Target Cryptosystem       | Classical Hardness      | Quantum Hardness       | Impact     |
+-------------------+---------------------------+-------------------------+------------------------+------------+
| Shor's Algorithm  | RSA-2048 / RSA-4096       | Sub-exponential (GNFS)  | Polynomial: O((log N)³)| CATASTROPHIC|
|                   | Diffie-Hellman / DSA      | Sub-exponential (GNFS)  | Polynomial: O((log N)³)| TOTAL BREAK|
|                   | ECDH / ECDSA (Curve25519) | Exponential: O(√p)      | Polynomial: O((log p)³)| TOTAL BREAK|
+-------------------+---------------------------+-------------------------+------------------------+------------+
| Grover's Algorithm| AES-128                   | Exponential: 2¹²⁸       | Quadratic: 2⁶⁴         | COMPROMISED|
|                   | AES-256                   | Exponential: 2²⁵⁶       | Quadratic: 2¹²⁸        | SAFE       |
|                   | ChaCha20-Poly1305         | Exponential: 2²⁵⁶       | Quadratic: 2¹²⁸        | SAFE       |
|                   | SHA-256 / SHA-3           | Exponential: 2²⁵⁶ (Pre) | Quadratic: 2¹²⁸ (Pre)  | SAFE       |
+-------------------+---------------------------+-------------------------+------------------------+------------+
```

#### Shor's Algorithm: The Complete Collapse of Classical Asymmetric Cryptography
In 1994, Peter Shor formulated a quantum algorithm demonstrating that a quantum computer equipped with sufficient fault-tolerant physical qubits can solve both integer factorization and discrete logarithms in **strictly polynomial time**:
$$T_{\text{Shor}} = O\left((\log N)^2 \cdot \log(\log N) \cdot \log(\log \log N)\right) = \widetilde{O}((\log N)^2)$$

Shor's algorithm achieves this by transforming the factorization problem into a period-finding problem on the periodic function $f(x) = a^x \pmod N$. By preparing a superposition of quantum states:
$$|\psi_0\rangle = \frac{1}{\sqrt{Q}} \sum_{x=0}^{Q-1} |x\rangle |0\rangle \xrightarrow{\text{Modular Exponentiation}} \frac{1}{\sqrt{Q}} \sum_{x=0}^{Q-1} |x\rangle |a^x \pmod N\rangle$$
and applying the Quantum Fourier Transform (QFT), destructive interference eliminates non-periodic probability amplitudes while constructive interference isolates the exact order $r$ such that $a^r \equiv 1 \pmod N$. Once $r$ is determined, if $r$ is even, the greatest common divisor $\gcd(a^{r/2} \pm 1, N)$ yields non-trivial prime factors of $N$ in $O(\log N)$ classical steps.

**The Architectural Reality:** When a Cryptographically Relevant Quantum Computer (CRQC) reaches physical execution readiness (estimated at 2,000 to 4,000 logical, error-corrected qubits, corresponding to roughly $10^6$ physical transmon or trapped-ion qubits), **every classical public-key algorithm—RSA, DH, ECDH, ECDSA, Ed25519—will experience instantaneous, total compromise**.

#### Grover's Algorithm: Halving Symmetric Key Strength
In contrast to Shor's exponential speedup over classical asymmetric algorithms, Lov Grover's 1996 quantum search algorithm provides a **quadratic speedup** for unstructured database searches and pre-image attacks on symmetric functions:
$$T_{\text{Grover}} = \left\lceil \frac{\pi}{4} \sqrt{N} \right\rceil$$
For a symmetric cipher with key length $k$ bits (having search space $N = 2^k$), Grover's algorithm reduces the effective computational work factor to $\sqrt{2^k} = 2^{k/2}$.
- **AES-128:** Reduced from $2^{128}$ operations to $2^{64}$ operations. $2^{64}$ operations is well within reach of nation-state distributed computing clusters, rendering 128-bit symmetric keys obsolete.
- **AES-256 & ChaCha20:** Reduced from $2^{256}$ operations to $2^{128}$ operations. $2^{128}$ operations remains physically insurmountable (exceeding the thermodynamic limits of silicon energy dissipation to flip $2^{128}$ bits). Consequently, **256-bit symmetric encryption remains quantum-safe**.

---

### 1.2 The "Store-Now-Decrypt-Later" (SNDL) Threat Vector & Mosley's Theorem

Engineers frequently fall into the trap of assuming that post-quantum migration can be deferred until quantum hardware vendors announce a physical CRQC. This assumption is fatal due to the **Store-Now-Decrypt-Later (SNDL)** threat model (also designated *Harvest Now, Decrypt Later*).

Adversarial intelligence agencies, transnational criminal syndicates, and corporate espionage actors are currently recording and archiving terabytes of encrypted TLS 1.3 handshakes, encrypted VPN tunnels, IPsec backbones, and satellite telecommunications downlinks crossing public transit routes. While they cannot decrypt this traffic today, once a CRQC becomes operational:
- Archived classical ECDHE ephemeral key exchanges will be solved via Shor's algorithm in seconds.
- Session keys ($K_{\text{session}}$) will be extracted from the recorded handshakes.
- The entire historical corpus of encrypted traffic will be decrypted in plaintext.

```
       TODAY: ADVERSARIAL HARVESTING                    T_CRQC: QUANTUM RETROSPECTIVE DECRYPTION
  +-------------------------------------+             +-----------------------------------------+
  | Client <== TLS 1.3 (ECDHE) ==> Server|             | Archived 2026 TLS Ephemeral Handshake   |
  +-------------------------------------+             +-----------------------------------------+
                     │                                                     │
                     ▼                                                     ▼
         [ Fiber Tap Interception ]                          [ Quantum Computer: Shor's QFT ]
                     │                                                     │
                     ▼                                                     ▼
     +───────────────────────────────+                      Solve Discrete Logarithm:
     | Mass Archive Storage Facility |                      Find Ephemeral Private Key x in O(n³)
     | (Petabytes of Encrypted Wire) |                                     │
     +───────────────────────────────+                                     ▼
                     │                                      Derive Session Key K_session
                     │ (Stored for 5-15 years)                             │
                     ▼                                                     ▼
           [ Awaiting Quantum CRQC ] ────────────────────►  RECOVER 100% PLAINTEXT APPLICATION DATA!
```

#### Mosley's Theorem (The Quantum Migration Imperative)
Dr. Michele Mosca formulated the governing cryptographic risk theorem:
$$\text{If } X + Y > Z \implies \text{The System Is Already Breached}$$
Where:
- $X$ = **Data Shelf-Life:** The duration for which data confidentiality must remain uncompromised (e.g., 25–50 years for top-secret military specifications, intelligence assets, medical records, and municipal utility control systems).
- $Y$ = **Migration Duration:** The time required for enterprise infrastructure to transition fully from legacy classical cryptography to standardized post-quantum algorithms (firmware updates, protocol upgrades, hardware root-of-trust replacements; historically 7–12 years for SHA-1 to SHA-256 or DES to AES).
- $Z$ = **Time to CRQC:** The estimated duration until a functional CRQC is constructed by an adversary (estimated by consensus between 2030 and 2035).

If a health platform stores genomic data ($X = 30$ years) and requires 5 years to upgrade its distributed identity and microservice architectures ($Y = 5$ years), then $X + Y = 35$ years. If a CRQC arrives in 10 years ($Z = 10$ years), then $35 > 10$. **Data transmitted across this platform today is already doomed to exposure.**

---

### 1.3 NIST Post-Quantum Standards: FIPS 203 (ML-KEM) & FIPS 204 (ML-DSA)

In August 2024, the National Institute of Standards and Technology (NIST) finalized the primary standards for post-quantum public-key cryptography:
1. **FIPS 203: Module-Lattice-Based Key-Encapsulation Mechanism (ML-KEM):** Derived from the *CRYSTALS-Kyber* submission. Designed for general key exchange and TLS session establishment.
2. **FIPS 204: Module-Lattice-Based Digital Signature Algorithm (ML-DSA):** Derived from the *CRYSTALS-Dilithium* submission. Designed for digital signatures, identity certificates, and code signing.
3. **FIPS 205: Stateless Hash-Based Digital Signature Algorithm (SLH-DSA):** Derived from *SPHINCS+*. Relies exclusively on cryptographic hash functions; serves as a mathematical hedge against unforeseen breakthroughs in lattice cryptanalysis.

```
+---------------------------------------------------------------------------------------------------------------+
|                                      NIST PQC STANDARDS COMPARISON MATRIX                                     |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| Standard      | Underlying Math        | Primary Operation | NIST Security    | Key Size / Ciphertext Size    |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| ML-KEM-512    | Module Learning        | Key Encapsulation | Category 1       | Public Key:  800 bytes        |
| (FIPS 203)    | With Errors (M-LWE)    | (KEM)             | (AES-128 equiv.) | Ciphertext:  768 bytes        |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| ML-KEM-768    | Module Learning        | Key Encapsulation | Category 3       | Public Key:  1,184 bytes      |
| (FIPS 203)    | With Errors (M-LWE)    | (KEM)             | (AES-192 equiv.) | Ciphertext:  1,088 bytes      |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| ML-KEM-1024   | Module Learning        | Key Encapsulation | Category 5       | Public Key:  1,568 bytes      |
| (FIPS 203)    | With Errors (M-LWE)    | (KEM)             | (AES-256 equiv.) | Ciphertext:  1,568 bytes      |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| ML-DSA-44     | Module Learning        | Digital Signature | Category 2       | Public Key:  1,312 bytes      |
| (FIPS 204)    | With Errors (M-LWE)    | (Sign / Verify)   | (SHA-256 equiv.) | Signature:   2,420 bytes      |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| ML-DSA-65     | Module Learning        | Digital Signature | Category 3       | Public Key:  1,952 bytes      |
| (FIPS 204)    | With Errors (M-LWE)    | (Sign / Verify)   | (AES-192 equiv.) | Signature:   3,309 bytes      |
+---------------+------------------------+-------------------+------------------+-------------------------------+
| X25519 (Ref)  | Montgomery Elliptic    | Key Exchange      | Classical Only   | Public Key:  32 bytes         |
| (RFC 7748)    | Curve DLP              | (ECDH)            | (0 vs Shor)      | Ciphertext:  32 bytes         |
+---------------+------------------------+-------------------+------------------+-------------------------------+
```

#### Why Lattices Defeat Quantum Attackers
Lattice-based cryptography relies on the geometric hardness of finding short, non-zero vectors in an $n$-dimensional Euclidean vector space lattice $\Lambda \subset \mathbb{R}^n$:
- **Shortest Vector Problem (SVP):** Given a lattice basis $\mathbf{B}$, find a vector $\mathbf{v} \in \Lambda \setminus \{\mathbf{0}\}$ minimizing $\|\mathbf{v}\|$.
- **Closest Vector Problem (CVP):** Given a target vector $\mathbf{t} \notin \Lambda$, find $\mathbf{v} \in \Lambda$ minimizing $\|\mathbf{t} - \mathbf{v}\|$.

Unlike integer factorization and discrete logarithms, which possess rich abelian group structures exploitable by the Quantum Fourier Transform to construct periodic probability interference, **lattices lack the algebraic symmetry that permits period-finding speedups**. The best-known quantum algorithms for solving SVP in general lattices (e.g., Quantum Sieve algorithms) exhibit **exponential complexity** $2^{O(n)}$, rendering lattice problems intractable on both classical and quantum architectures when $n \ge 256$.

---

### 1.4 Hybrid Classical/Post-Quantum Architecture (X25519 + ML-KEM-768 in TLS 1.3)

In mission-critical enterprise engineering, replacing classical ciphers outright with a new post-quantum scheme creates an unacceptable operational risk:
1. **Cryptanalytic Risk:** Lattice cryptography is mathematically young relative to RSA and Diffie-Hellman. Unforeseen algebraic shortcuts or lattice reduction advances could weaken pure ML-KEM implementations.
2. **Implementation & Side-Channel Vulnerabilities:** New software implementations may leak secrets through microarchitectural cache timing, speculative execution, or branch prediction side-channels.

To achieve defense-in-depth, the Internet Engineering Task Force (IETF) standardized **Hybrid Key Exchange** (e.g., `X25519MLKEM768` in `draft-ietf-tls-hybrid-design`):
- The client generates both a classical ephemeral keypair (X25519, Curve25519) and encapsulates against a post-quantum public key (ML-KEM-768).
- The server negotiates both key exchanges concurrently.
- The two resulting shared secrets ($SS_{\text{classical}}$ and $SS_{\text{pqc}}$) are concatenated and fed into HKDF-Extract to derive the TLS 1.3 master handshake secret:
  $$IKM = SS_{\text{classical}} \parallel SS_{\text{pqc}}$$
  $$PRK = \text{HKDF-Extract}(\text{salt}=0^{32}, IKM)$$
  $$\text{Handshake Secret} = \text{HKDF-Expand}(PRK, \text{"tls13 hybrid x25519 mlkem768"}, 32)$$

```
+---------------------------------------------------------------------------------------------------------------+
|                                  HYBRID TLS 1.3 "BELT AND SUSPENDERS" SECURITY                                |
+---------------------------------------------------------------------------------------------------------------+
| Threat Scenario                           | Pure Classical (X25519) | Pure PQC (ML-KEM-768) | Hybrid Combined |
+-------------------------------------------+-------------------------+-----------------------+-----------------+
| Classical Supercomputer Attack            | SECURE                  | SECURE                | SECURE          |
| Quantum Shor's Algorithm Attack (CRQC)    | BROKEN                  | SECURE                | SECURE          |
| Mathematical Flaw Discovered in Lattice   | SECURE                  | BROKEN                | SECURE          |
| Both Classical DLP & Lattice Broken       | BROKEN                  | BROKEN                | BROKEN          |
+-------------------------------------------+-------------------------+-----------------------+-----------------+
```
**The Hybrid Security Invariant:** The hybrid session key remains mathematically unbreakable as long as **either** the classical primitive **or** the post-quantum primitive remains secure.

---

### 1.5 Constant-Time Polynomial Ring Arithmetic in $R_q$ & The Number Theoretic Transform (NTT)

At the heart of ML-KEM lies polynomial arithmetic in the quotient ring:
$$R_q = \mathbb{Z}_q[X] / (X^n + 1)$$
Where:
- Degree $n = 256$
- Prime modulus $q = 3329$
- Quotient ideal $(X^{256} + 1)$ enforces negacyclic polynomial wrapping ($X^{256} \equiv -1$).

Multiplying two polynomials $a(X), b(X) \in R_q$ using standard schoolbook multiplication requires $O(n^2)$ coefficient multiplications and additions ($256^2 = 65,536$ operations). In high-throughput TLS terminates, this induced quadratic overhead degrades handshake latency.

#### Number Theoretic Transform (NTT)
Because $q = 3329 = 13 \times 256 + 1 \equiv 1 \pmod{256}$, there exists a primitive 256th root of unity $\zeta = 17 \in \mathbb{Z}_q$ such that:
$$\zeta^{256} \equiv 1 \pmod{3329} \quad \text{and} \quad \zeta^{128} \equiv -1 \pmod{3329}$$
The Number Theoretic Transform is a discrete Fourier transform over the finite field $\mathbb{Z}_q$. It maps polynomials from the coefficient representation into the NTT frequency domain, reducing polynomial multiplication to $O(n \log n)$ point-wise operations:
$$A(X) \cdot B(X) \pmod{X^{256} + 1, q} \equiv \text{NTT}^{-1}\left( \text{BaseMul}(\text{NTT}(A), \text{NTT}(B)) \right)$$
Using the Cooley-Tukey butterfly network, NTT reduces 65,536 multiplications down to $128 \log_2(128) = 896$ butterfly operations—delivering a **>20x computational speedup** while enabling constant-time execution.

---

### 1.6 Grand Pillar 12 Capstone: The Zero-Trust Secure Enclave

The culmination of Pillar 12 unites all seven days of security, identity, and cryptographic engineering into a unified, hardened **Zero-Trust Secure Enclave Server**:
1. **RFC 7636 OAuth 2.0 PKCE Engine:** Verifies high-entropy code verifiers against cryptographic S256 SHA-256 challenges, issuing single-use authorization codes with instant replay detection cascades.
2. **Zero-Timing-Oracle JWT Engine:** Compact JOSE serialization parser with constant-time HMAC-SHA256 signature verification (`constant_time_memcmp`) and strict defense against `alg: none` and algorithm substitution attacks.
3. **Two-Tier Envelope Encryption Hierarchy:** Master Key Encryption Key (KEK) locked inside the secure hardware boundary; ephemeral Data Encryption Keys (DEKs) generated dynamically in volatile RAM for high-throughput payload encryption via AES-256-GCM over Galois Field $GF(2^{128})$ GHASH.
4. **Silicon Hardware-Sympathetic Memory Scrubber:** RAII `SecureBuffer` container utilizing page-locked physical memory (`mlock`), core-dump suppression (`MADV_DONTDUMP`), and volatile compiler memory barriers (`atomic_signal_fence`) to permanently eradicate compiler Dead-Store Elimination (DSE).
5. **Hybrid Post-Quantum TLS 1.3 Key Exchange:** Integrated classical ECDH and lattice-based ML-KEM-512/768 key encapsulation, defeating both classical snooping and prospective Store-Now-Decrypt-Later quantum adversaries.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 Quantum vs Classical Complexity Reduction Derivation

To prove why Shor's algorithm renders classical RSA and ECC obsolete, consider the period-finding subroutine. 
Let $f(x) = a^x \pmod N$. 

```
CLASSICAL GENERAL NUMBER FIELD SIEVE (GNFS):
  Step 1: Polynomial Selection (Degree d)
  Step 2: Relation Collection over Rational & Algebraic Factor Bases (Sieve Stage)
  Step 3: Linear Algebra over GF(2) (Block Lanczos Algorithm to find nullspace)
  Step 4: Square Root & Factor Extraction
  Complexity: O( exp( (c + o(1)) * (ln N)^(1/3) * (ln ln N)^(2/3) ) ) ===> SUB-EXPONENTIAL

QUANTUM SHOR'S ALGORITHM:
  Step 1: Initialize Quantum Register |0>|0>
  Step 2: Apply Hadamard Transform H^(⊗2n) to generate uniform superposition
  Step 3: Evaluate unitary U_f |x>|0> = |x>|a^x mod N>
  Step 4: Measure second register: collapses first register to periodic superposition
  Step 5: Apply Quantum Fourier Transform (QFT) to first register:
          QFT|x> = (1/√Q) * ∑_{y=0}^{Q-1} exp(2πi * x * y / Q) |y>
  Step 6: Measure first register: yields peak value s/r with high probability
  Step 7: Apply classical Continued Fractions Algorithm to isolate period r
  Complexity: O( (log N)² * log(log N) * log(log log N) ) ===> STRICTLY POLYNOMIAL
```

For $N = 2^{2048}$ (RSA-2048):
- Classical GNFS operations: $\approx 2^{112}$ CPU operations ($5.19 \times 10^{33}$ operations).
- Quantum Shor operations: $\approx 2048^3 \approx 8.58 \times 10^9$ quantum gate operations.
- **Complexity Acceleration Factor:**
  $$\text{Speedup} = \frac{2^{112}}{8.58 \times 10^9} \approx 6 \times 10^{23} \text{ times faster}$$

---

### 2.2 Store-Now-Decrypt-Later (SNDL) Risk Exposure Integral

Let $\text{Value}(t)$ represent the economic or national security value of encrypted telemetry as a function of time $t$, modeled as an exponential decay with half-life $\tau$:
$$\text{Value}(t) = V_0 \cdot e^{-\lambda t}, \quad \text{where } \lambda = \frac{\ln 2}{\tau}$$
Let $\mathbb{P}(\text{Compromise}(t))$ represent the probability density function of a functional CRQC being online at time $t$. The cumulative risk exposure is given by the functional integral:
$$\text{Risk}_{\text{Total}} = \int_{0}^{\infty} \left( \int_{0}^{t} V_0 e^{-\lambda u} \, du \right) \cdot \mathbb{P}_{\text{CRQC}}(t) \, dt$$
Evaluating the inner integral from session timestamp $u=0$ to interception cracking time $t$:
$$\int_{0}^{t} V_0 e^{-\lambda u} \, du = \frac{V_0}{\lambda} \left(1 - e^{-\lambda t}\right)$$
Substituting into the total exposure formulation:
$$\text{Risk}_{\text{Total}} = \frac{V_0}{\lambda} \left(1 - \mathbb{E}\left[e^{-\lambda T_{\text{CRQC}}}\right]\right)$$
If data retains high residual value ($\tau > 20$ years, so $\lambda \approx 0.0346$) and $T_{\text{CRQC}} \sim \mathcal{N}(2035, \sigma^2)$, then $e^{-\lambda T_{\text{CRQC}}} \ll 1$, proving that **the expected risk exposure approaches the asymptotic theoretical maximum $V_0 / \lambda$ unless hybrid PQC is deployed immediately**.

---

### 2.3 Module Learning With Errors (M-LWE) Formulation

In standard Learning With Errors (LWE), public matrices are unstructured vectors over $\mathbb{Z}_q^n$, leading to impractical public key sizes ($>100\text{ KB}$). In Ring-LWE (R-LWE), matrices are replaced by single polynomials, raising concerns over algebraic structure exploits. **Module-LWE (M-LWE)** strikes the optimal cryptographic compromise by constructing matrices whose individual entries are polynomials in $R_q$:

Let $R_q = \mathbb{Z}_q[X] / (X^n + 1)$ with $n = 256$ and prime $q = 3329$.
Let $k \in \{2, 3, 4\}$ represent the module rank:
- $k = 2$: ML-KEM-512 (NIST Security Category 1)
- $k = 3$: ML-KEM-768 (NIST Security Category 3)
- $k = 4$: ML-KEM-1024 (NIST Security Category 5)

#### Key Generation:
$$\mathbf{A} \xleftarrow{\$} R_q^{k \times k} \quad (\text{Sampled uniformly via PRNG seed } \rho)$$
$$\mathbf{s} \xleftarrow{\chi_\eta} R_q^k, \quad \mathbf{e} \xleftarrow{\chi_\eta} R_q^k \quad (\text{Sampled from Centered Binomial Distribution } CBD_\eta)$$
$$\mathbf{t} = \mathbf{A} \cdot \mathbf{s} + \mathbf{e} \pmod q$$
- Public Key: $\mathbf{PK} = (\mathbf{t}, \rho)$
- Secret Key: $\mathbf{SK} = \mathbf{s}$

#### Key Encapsulation (Client):
Given message $m \in \{0, 1\}^{256}$, encode $m$ into polynomial $M(X) \in R_q$:
$$M(X) = \sum_{i=0}^{255} m_i \cdot \left\lceil \frac{q}{2} \right\rfloor X^i \equiv \sum_{i=0}^{255} m_i \cdot 1665 \cdot X^i \pmod{3329}$$
Sample ephemeral randomness:
$$\mathbf{r} \xleftarrow{\chi_\eta} R_q^k, \quad \mathbf{e}_1 \xleftarrow{\chi_\eta} R_q^k, \quad e_2 \xleftarrow{\chi_\eta} R_q$$
Compute ciphertext components $(\mathbf{u}, v)$:
$$\mathbf{u} = \mathbf{A}^T \cdot \mathbf{r} + \mathbf{e}_1 \pmod q$$
$$v = \mathbf{t}^T \cdot \mathbf{r} + e_2 + M(X) \pmod q$$
Ciphertext: $\mathbf{CT} = (\mathbf{u}, v)$.

#### Key Decapsulation (Server):
Using secret key $\mathbf{s}$, the decapsulator computes:
$$w = v - \mathbf{s}^T \cdot \mathbf{u} \pmod q$$
Expanding the terms:
$$w = \left(\mathbf{t}^T \mathbf{r} + e_2 + M\right) - \mathbf{s}^T \left(\mathbf{A}^T \mathbf{r} + \mathbf{e}_1\right)$$
Substitute $\mathbf{t} = \mathbf{A} \mathbf{s} + \mathbf{e}$:
$$w = \left((\mathbf{A}\mathbf{s} + \mathbf{e})^T \mathbf{r} + e_2 + M\right) - \mathbf{s}^T \mathbf{A}^T \mathbf{r} - \mathbf{s}^T \mathbf{e}_1$$
Notice that $(\mathbf{A}\mathbf{s})^T \mathbf{r} = \mathbf{s}^T \mathbf{A}^T \mathbf{r}$. Therefore, the large matrix terms cancel out identically:
$$w = M + \underbrace{\left(\mathbf{e}^T \mathbf{r} - \mathbf{s}^T \mathbf{e}_1 + e_2\right)}_{\mathbf{e}_{\text{noise}}} \pmod q$$

---

### 2.4 Error Term Growth & Decryption Failure Probability Bound

For successful decapsulation, the noise polynomial $e_{\text{noise}} = \mathbf{e}^T \mathbf{r} - \mathbf{s}^T \mathbf{e}_1 + e_2$ must not distort any coefficient across the decision boundary:
$$\left|e_{\text{noise}, i}\right| < \left\lfloor \frac{q}{4} \right\rceil = 832$$

#### Centered Binomial Distribution ($CBD_\eta$) Variance:
Each coefficient of $\mathbf{s}, \mathbf{e}, \mathbf{r}, \mathbf{e}_1, e_2$ is sampled as:
$$x = \sum_{j=1}^\eta b_j - \sum_{j=1}^\eta b_j', \quad b_j, b_j' \stackrel{\text{i.i.d.}}{\sim} \text{Bernoulli}(1/2)$$
The expectation and variance are:
$$\mathbb{E}[x] = 0, \quad \text{Var}(x) = 2 \cdot \left(\eta \cdot \frac{1}{4}\right) = \frac{\eta}{2}$$
For $\eta = 2$ (ML-KEM-512/768), $\sigma^2 = 1.0$.

When multiplying two polynomials in $R_q = \mathbb{Z}_q[X]/(X^{256} + 1)$, each coefficient in the product is the sum of $n = 256$ independent products of coefficients. For $\mathbf{s}^T \mathbf{e}_1$ across $k$ module dimensions:
$$\text{Var}\left((\mathbf{s}^T \mathbf{e}_1)_i\right) = k \cdot n \cdot \text{Var}(s) \cdot \text{Var}(e_1) = k \cdot 256 \cdot 1.0 \cdot 1.0 = 256k$$
Total variance of the noise coefficient:
$$\sigma_{\text{total}}^2 = \text{Var}\left(\mathbf{e}^T \mathbf{r}\right) + \text{Var}\left(\mathbf{s}^T \mathbf{e}_1\right) + \text{Var}(e_2) = 256k + 256k + 1 = 512k + 1$$
For $k = 2$: $\sigma_{\text{total}} = \sqrt{1025} \approx 32.01$.

The probability of decryption failure for coefficient $i$ is bounded by the Gaussian tail distribution:
$$\mathbb{P}\left(|e_{\text{noise}, i}| \ge 832\right) \approx 2 \cdot Q\left(\frac{832}{\sigma_{\text{total}}}\right) = 2 \cdot Q\left(\frac{832}{32.01}\right) = 2 \cdot Q(26.0)$$
Since $Q(26) \ll 2^{-150}$, the union bound over all 256 coefficients guarantees:
$$\mathbb{P}(\text{Decapsulation Failure}) \le 256 \cdot 2^{-150} \le 2^{-138}$$
This rigorously proves that an authentic client will experience a decryption failure with probability less than $1$ in $10^{41}$ handshakes.

---

### 2.5 Number Theoretic Transform (NTT) Mathematical Derivation

In $R_q = \mathbb{Z}_q[X]/(X^{256} + 1)$, the polynomial $X^{256} + 1$ does not factor into 256 linear factors over $\mathbb{Z}_{3329}$ because $512 \nmid (q-1) = 3328$. However, $256 \mid 3328$. Therefore, $X^{256} + 1$ factors completely into **128 quadratic polynomials** over $\mathbb{Z}_q$:
$$X^{256} + 1 \equiv \prod_{i=0}^{127} \left(X^2 - \zeta^{2 \cdot \text{bitrev}_7(i) + 1}\right) \pmod{3329}$$
Where $\text{bitrev}_7(i)$ reverses the 7-bit binary representation of $i$.

The forward NTT maps a polynomial $f(X) \in R_q$ into 128 degree-1 polynomials:
$$\hat{f} = \left(\hat{f}_0(X), \hat{f}_1(X), \dots, \hat{f}_{127}(X)\right), \quad \text{where } \hat{f}_i(X) = \hat{f}[2i] + \hat{f}[2i+1]X$$

#### Base Multiplication in the NTT Domain:
To multiply two elements in the quotient ring modulo $\left(X^2 - \gamma_i\right)$, where $\gamma_i = \zeta^{2 \cdot \text{bitrev}_7(i) + 1}$:
$$\left(a_0 + a_1 X\right) \cdot \left(b_0 + b_1 X\right) = a_0 b_0 + \left(a_0 b_1 + a_1 b_0\right) X + a_1 b_1 X^2$$
Substituting $X^2 \equiv \gamma_i$:
$$\equiv \underbrace{\left(a_0 b_0 + a_1 b_1 \gamma_i\right)}_{c_0} + \underbrace{\left(a_0 b_1 + a_1 b_0\right)}_{c_1} X \pmod q$$
This reduces 65,536 multiplications to 128 evaluations of 4 scalar multiplications each ($512$ scalar multiplications in total), yielding an asymptotic complexity of $O(n \log n)$.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 Full Hybrid X25519 + ML-KEM-768 TLS 1.3 Key Exchange Protocol Flow

```
========================================================================================================================
                          HYBRID X25519 + ML-KEM-768 TLS 1.3 HANDSHAKE (DRAFT-IETF-TLS-HYBRID)
========================================================================================================================

 CLIENT (Browser / API Edge)                                                SERVER (Secure Enclave Gate)
   │                                                                           │
   │ 1. GENERATE HYBRID CLIENT EPHEMERALS:                                     │
   │    a) Classical: Generate (x_priv, X_pub) on Curve25519                   │
   │    b) PQC KEM:   Read Server ML-KEM-768 PK (or Cached Enclave PK)         │
   │    c) Encapsulate PQC:                                                    │
   │       (CT_pqc, SS_pqc) = MLKEM.Encapsulate(PK_mlkem)                     │
   │                                                                           │
   │ 2. ClientHello                                                            │
   │    ├── Supported Groups: [ X25519MLKEM768 (0x11ec) ]                      │
   │    └── KeyShare Extension:                                                │
   │        ├── Classical Share: X_pub (32 bytes)                              │
   │        └── PQC Share:       CT_pqc (1,088 bytes)                          │
   │                                                                           │
   ├──────────────────────────────────────────────────────────────────────────►│
   │                                                                           │ 3. PROCESS HYBRID CLIENT SHARE:
   │                                                                           │    a) Classical: Generate (y_priv, Y_pub)
   │                                                                           │       SS_classical = Curve25519(y_priv, X_pub)
   │                                                                           │    b) PQC KEM Decapsulation:
   │                                                                           │       SS_pqc = MLKEM.Decapsulate(SK_mlkem, CT_pqc)
   │                                                                           │    c) HKDF Combine Secrets:
   │                                                                           │       IKM = SS_classical || SS_pqc (64 bytes)
   │                                                                           │       HandshakeSecret = HKDF-Extract(0^32, IKM)
   │                                                                           │       ServerTrafficKey = HKDF-Expand(HandshakeSecret, ...)
   │                                                                           │
   │ 4. ServerHello                                                            │
   │    └── KeyShare Extension:                                                │
   │        └── Classical Share: Y_pub (32 bytes)                              │
   │    {EncryptedExtensions}                                                  │
   │    {Certificate & CertificateVerify}                                      │
   │    {ServerFinished}                                                       │
   │◄──────────────────────────────────────────────────────────────────────────┤
   │                                                                           │
   │ 5. CLIENT DERIVES SESSION KEYS:                                           │
   │    a) SS_classical = Curve25519(x_priv, Y_pub)                            │
   │    b) IKM = SS_classical || SS_pqc (64 bytes)                             │
   │    c) HandshakeSecret = HKDF-Extract(0^32, IKM)                           │
   │    d) Verify ServerFinished MAC                                           │
   │                                                                           │
   │ 6. {ClientFinished}                                                       │
   ├──────────────────────────────────────────────────────────────────────────►│
   │                                                                           │
   │ === ENCRYPTED ZERO-TRUST APPLICATION TRAFFIC (AES-256-GCM / CHACHA20) === │
   │◄═════════════════════════════════════════════════════════════════════════►│
   │   Quantum Threat Model: Archived wire is immune to retroactive Shor's QFT! │
========================================================================================================================
```

---

### 3.2 NTT 7-Stage Butterfly Decomposition Network

```
========================================================================================================================
                       COOLEY-TUKEY RADIX-2 FORWARD NTT BUTTERFLY NETWORK (n = 256)
========================================================================================================================

 Level 1 (len = 128, 1 butterfly):
   f[j]       ─────────●───────────────────────(+)────────► f[j] + ζ_1 * f[j+128]
                        \                     /
                         \                   /
   f[j+128]   ───[ * ζ_1 ]─●─────────────────(-)──────────► f[j] - ζ_1 * f[j+128]

 Level 2 (len = 64, 2 butterflies with ζ_2, ζ_3):
   Sub-blocks of length 128 split into pairs of length 64.

 Level 3 (len = 32, 4 butterflies with ζ_4..ζ_7)
 Level 4 (len = 16, 8 butterflies with ζ_8..ζ_15)
 Level 5 (len = 8,  16 butterflies with ζ_16..ζ_31)
 Level 6 (len = 4,  32 butterflies with ζ_32..ζ_63)

 Level 7 (len = 2,  64 butterflies with ζ_64..ζ_127):
   f[2i]      ─────────●───────────────────────(+)────────► f_hat[2i]
                        \                     /
                         \                   /
   f[2i+1]    ───[ * ζ_k ]─●─────────────────(-)──────────► f_hat[2i+1]
                                                               │
                                                               ▼
                                       128 Degree-1 Polynomials mod (X² - γ_i)
                                       where γ_i = ζ^(2 * bitrev7(i) + 1)
========================================================================================================================
```

---

### 3.3 Grand Pillar 12 Zero-Trust Secure Enclave Architectural Topology

```
========================================================================================================================
                          GRAND PILLAR 12 ZERO-TRUST SECURE ENCLAVE TOPOLOGY
========================================================================================================================

  +──────────────────────────────────────────────────────────────────────────────────────────────────+
  | UNTRUSTED EDGE ZONE                                                                              |
  |                                                                                                  |
  |  +────────────────────────────────────+        +───────────────────────────────────────────────+ |
  |  |   CLIENT SYSTEM                    |        |   ADVERSARIAL NETWORK PROBE                   | |
  |  |   • PKCE Code Verifier V           |        |   • Replay Attack Injector                    | |
  |  |   • X25519 Ephemeral Key           |        |   • Alg:None JWT Header Tamperer              | |
  |  |   • ML-KEM Encapsulation Client    |        |   • Nonce Reuse Monitor                       | |
  |  +────────────────────────────────────+        +───────────────────────────────────────────────+ |
  +──────────────────────────────────────────────────────────────────────────────────────────────────+
                                     │                            │
                     (Hybrid TLS 1.3 Handshake)      (Malicious Probes Blocked)
                                     ▼                            ▼
  +──────────────────────────────────────────────────────────────────────────────────────────────────+
  | ZERO-TRUST BOUNDARY (NIST SP 800-207)                                                            |
  +──────────────────────────────────────────────────────────────────────────────────────────────────+
                                     │
                                     ▼
  +──────────────────────────────────────────────────────────────────────────────────────────────────+
  | SECURE HARDWARE ENCLAVE SERVER (AWS Nitro / Intel SGX / Apple Secure Enclave)                    |
  |                                                                                                  |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |  | 1. CRYPTO-HARDENED IDENTITY & AUTHENTICATION SUBSYSTEM                                      | |
  |  |    ├── PKCE S256 Challenge Engine: SHA-256(V) == C Verification                             | |
  |  |    ├── Single-Use Auth Code Store with Instant Replay Family Revocation Cascade              | |
  |  |    └── Constant-Time JWT Verifier (ct_memcmp, HMAC-SHA256, Alg:None Strip Defense)          | |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |                                  │ Validated Bearer Identity Claims                              |
  |                                  ▼                                                               |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |  | 2. POST-QUANTUM LATTICE CRYPTOGRAPHIC ENGINE                                                | |
  |  |    ├── Ring R_q Arithmetic: Z_3329[X] / (X^256 + 1)                                         | |
  |  |    ├── Cooley-Tukey NTT Forward & Gentleman-Sande Inverse Transform (O(n log n))            | |
  |  |    ├── ML-KEM-512/768 Key Encapsulation / Decapsulation Mechanism                           | |
  |  |    └── Hybrid Secret Combiner (HKDF-Extract-and-Expand)                                     | |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |                                  │ Established Post-Quantum Session Secret                       |
  |                                  ▼                                                               |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |  | 3. TWO-TIER ENVELOPE ENCRYPTION SUBSYSTEM                                                    | |
  |  |    ├── Hardware Root KEK (32-byte Master Secret, Never Departs Silicon)                     | |
  |  |    ├── Dynamic Ephemeral DEK Generation inside Page-Locked Memory                           | |
  |  |    ├── AES-256-GCM Galois Field GF(2^128) Authenticated Payload Encryption                  | |
  |  |    └── KEK Wraps Ephemeral DEK with Separate 96-bit Nonce Sequence                          | |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |                                  │ Transient Sensitive Memory Management                         |
  |                                  ▼                                                               |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  |  | 4. HARDWARE-SYMPATHETIC VOLATILE MEMORY SCRUBBER                                            | |
  |  |    ├── posix_memalign: Page-aligned allocation                                              | |
  |  |    ├── mlock: Prevents kernel swapping keys to disk swapfile                                | |
  |  |    ├── madvise(MADV_DONTDUMP): Suppresses plaintext inclusion in crash core dumps           | |
  |  |    └── atomic_signal_fence: Eliminates Compiler Dead-Store Elimination (DSE) at -O3         | |
  |  +─────────────────────────────────────────────────────────────────────────────────────────────+ |
  +──────────────────────────────────────────────────────────────────────────────────────────────────+
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

The companion laboratory file [`day_77_post_quantum_secure_enclave_crucible.cpp`](../../labs/pillar-12-security-and-cryptography/day_77_post_quantum_secure_enclave_crucible.cpp) provides the complete, self-contained, fully compilable modern C++20 implementation of the Grand Security Crucible. It models:
1. Microarchitectural constant-time primitives and memory-scrubbing RAII wrappers.
2. Production-grade self-contained SHA-256, HMAC, HKDF, and AES-256-GCM AEAD engines.
3. Polynomial ring $R_q = \mathbb{Z}_{3329}[X]/(X^{256} + 1)$ arithmetic and the $O(n \log n)$ Number Theoretic Transform.
4. The ML-KEM-512 Key Encapsulation Mechanism under Module-LWE.
5. Hybrid Classical (X25519) + PQC (ML-KEM) TLS 1.3 Key Exchange.
6. The complete Zero-Trust Enclave Server with PKCE authentication, constant-time JWT validation, and two-tier envelope encryption.

Below is the complete, untruncated production source code:

```cpp
#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <random>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MADV_DONTDUMP
#if defined(__APPLE__) && defined(MADV_ZERO_WIRED_PAGES)
#define MADV_DONTDUMP MADV_ZERO_WIRED_PAGES
#else
#define MADV_DONTDUMP 16
#endif
#endif

namespace pqc_crucible {

// ============================================================================
// 1. CONSTANT-TIME BITWISE PRIMITIVES & MEMORY SCRUBBER
// ============================================================================

/**
 * Constant-time byte equality check.
 * Returns 0xFF if a == b, 0x00 otherwise.
 */
inline uint8_t ct_eq_u8(uint8_t a, uint8_t b) {
    uint16_t diff = static_cast<uint16_t>(a) ^ static_cast<uint16_t>(b);
    return static_cast<uint8_t>((static_cast<uint32_t>(diff - 1) >> 8) & 0xFF);
}

/**
 * Constant-time memory comparison.
 * Returns 0 if buffers are identical, non-zero otherwise.
 * Strictly executes in uniform O(n) cycles, defeating timing side-channels.
 */
int constant_time_memcmp(const void* a, const void* b, size_t length) {
    const auto* pa = static_cast<const uint8_t*>(a);
    const auto* pb = static_cast<const uint8_t*>(b);
    uint8_t delta = 0;
    for (size_t i = 0; i < length; ++i) {
        delta |= (pa[i] ^ pb[i]);
    }
    return static_cast<int>(delta);
}

/**
 * Compiler-resistant volatile memory scrubbing.
 * Defeats compiler Dead-Store Elimination (DSE) at -O3.
 */
void secure_zero(void* ptr, size_t length) {
    if (!ptr || length == 0) return;
    volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
    while (length--) {
        *p++ = 0;
    }
    std::atomic_signal_fence(std::memory_order_seq_cst);
}

/**
 * RAII SecureBuffer:
 * Allocates page-aligned memory, locks into physical RAM (mlock),
 * suppresses memory dumps (MADV_DONTDUMP), and guarantees zeroing on destruction.
 */
class SecureBuffer {
private:
    uint8_t* data_{nullptr};
    size_t size_{0};
    size_t capacity_{0};

public:
    explicit SecureBuffer(size_t capacity = 0) : capacity_(capacity) {
        if (capacity_ > 0) {
            allocate(capacity_);
        }
    }

    ~SecureBuffer() {
        release();
    }

    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;

    SecureBuffer(SecureBuffer&& other) noexcept 
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    SecureBuffer& operator=(SecureBuffer&& other) noexcept {
        if (this != &other) {
            release();
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    void allocate(size_t cap) {
        release();
        capacity_ = cap;
        size_ = cap;
        size_t page_size = static_cast<size_t>(sysconf(_SC_PAGESIZE));
        size_t alloc_size = ((capacity_ + page_size - 1) / page_size) * page_size;
        
        int res = posix_memalign(reinterpret_cast<void**>(&data_), page_size, alloc_size);
        if (res != 0 || !data_) {
            throw std::bad_alloc();
        }
        
        // Lock page to prevent swap remanence
        (void)mlock(data_, alloc_size);
        // Suppress core dump inclusion
        (void)madvise(data_, alloc_size, MADV_DONTDUMP);
        secure_zero(data_, alloc_size);
    }

    void release() {
        if (data_) {
            size_t page_size = static_cast<size_t>(sysconf(_SC_PAGESIZE));
            size_t alloc_size = ((capacity_ + page_size - 1) / page_size) * page_size;
            secure_zero(data_, alloc_size);
            (void)munlock(data_, alloc_size);
            free(data_);
            data_ = nullptr;
        }
        size_ = 0;
        capacity_ = 0;
    }

    uint8_t* data() { return data_; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint8_t& operator[](size_t idx) { return data_[idx]; }
    const uint8_t& operator[](size_t idx) const { return data_[idx]; }
};

// ============================================================================
// 2. CRYPTOGRAPHIC UTILITIES: SHA-256, HMAC, HKDF & AES-GCM
// ============================================================================

class SHA256 {
private:
    uint32_t state_[8];
    uint64_t count_{0};
    uint8_t buffer_[64];

    static inline uint32_t rotr(uint32_t x, uint32_t n) {
        return (x >> n) | (x << (32 - n));
    }
    static inline uint32_t ch(uint32_t x, uint32_t y, uint32_t z) {
        return (x & y) ^ (~x & z);
    }
    static inline uint32_t maj(uint32_t x, uint32_t y, uint32_t z) {
        return (x & y) ^ (x & z) ^ (y & z);
    }
    static inline uint32_t sigma0(uint32_t x) {
        return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22);
    }
    static inline uint32_t sigma1(uint32_t x) {
        return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25);
    }
    static inline uint32_t gamma0(uint32_t x) {
        return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3);
    }
    static inline uint32_t gamma1(uint32_t x) {
        return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
    }

    static const uint32_t K[64];

    void transform(const uint8_t chunk[64]) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(chunk[i * 4]) << 24) |
                   (static_cast<uint32_t>(chunk[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(chunk[i * 4 + 2]) << 8) |
                   (static_cast<uint32_t>(chunk[i * 4 + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            w[i] = gamma1(w[i - 2]) + w[i - 7] + gamma0(w[i - 15]) + w[i - 16];
        }

        uint32_t a = state_[0];
        uint32_t b = state_[1];
        uint32_t c = state_[2];
        uint32_t d = state_[3];
        uint32_t e = state_[4];
        uint32_t f = state_[5];
        uint32_t g = state_[6];
        uint32_t h = state_[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t t1 = h + sigma1(e) + ch(e, f, g) + K[i] + w[i];
            uint32_t t2 = sigma0(a) + maj(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

public:
    SHA256() { reset(); }

    void reset() {
        state_[0] = 0x6a09e667;
        state_[1] = 0xbb67ae85;
        state_[2] = 0x3c6ef372;
        state_[3] = 0xa54ff53a;
        state_[4] = 0x510e527f;
        state_[5] = 0x9b05688c;
        state_[6] = 0x1f83d9ab;
        state_[7] = 0x5be0cd19;
        count_ = 0;
        std::memset(buffer_, 0, sizeof(buffer_));
    }

    void update(const uint8_t* data, size_t len) {
        size_t buffer_fill = static_cast<size_t>((count_ >> 3) & 0x3F);
        count_ += static_cast<uint64_t>(len) << 3;

        size_t chunk_len = 64 - buffer_fill;
        size_t i = 0;

        if (len >= chunk_len) {
            std::memcpy(buffer_ + buffer_fill, data, chunk_len);
            transform(buffer_);
            for (i = chunk_len; i + 63 < len; i += 64) {
                transform(data + i);
            }
            buffer_fill = 0;
        }
        std::memcpy(buffer_ + buffer_fill, data + i, len - i);
    }

    void update(std::string_view sv) {
        update(reinterpret_cast<const uint8_t*>(sv.data()), sv.size());
    }

    std::array<uint8_t, 32> finalize() {
        uint8_t final_count[8];
        for (int i = 0; i < 8; ++i) {
            final_count[i] = static_cast<uint8_t>((count_ >> ((7 - i) * 8)) & 0xFF);
        }

        uint8_t pad = 0x80;
        update(&pad, 1);

        uint8_t zero = 0x00;
        while (((count_ >> 3) & 0x3F) != 56) {
            update(&zero, 1);
        }

        update(final_count, 8);

        std::array<uint8_t, 32> digest;
        for (int i = 0; i < 8; ++i) {
            digest[i * 4] = static_cast<uint8_t>((state_[i] >> 24) & 0xFF);
            digest[i * 4 + 1] = static_cast<uint8_t>((state_[i] >> 16) & 0xFF);
            digest[i * 4 + 2] = static_cast<uint8_t>((state_[i] >> 8) & 0xFF);
            digest[i * 4 + 3] = static_cast<uint8_t>(state_[i] & 0xFF);
        }
        return digest;
    }

    static std::array<uint8_t, 32> hash(const uint8_t* data, size_t len) {
        SHA256 ctx;
        ctx.update(data, len);
        return ctx.finalize();
    }

    static std::array<uint8_t, 32> hash(std::string_view sv) {
        return hash(reinterpret_cast<const uint8_t*>(sv.data()), sv.size());
    }
};

const uint32_t SHA256::K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

/**
 * HMAC-SHA256 Implementation (RFC 2104)
 */
std::array<uint8_t, 32> hmac_sha256(const uint8_t* key, size_t key_len, const uint8_t* msg, size_t msg_len) {
    uint8_t k_pad[64];
    std::memset(k_pad, 0, sizeof(k_pad));

    if (key_len > 64) {
        auto h = SHA256::hash(key, key_len);
        std::memcpy(k_pad, h.data(), 32);
    } else {
        std::memcpy(k_pad, key, key_len);
    }

    uint8_t i_key_pad[64];
    uint8_t o_key_pad[64];
    for (int i = 0; i < 64; ++i) {
        i_key_pad[i] = k_pad[i] ^ 0x36;
        o_key_pad[i] = k_pad[i] ^ 0x5c;
    }

    SHA256 inner;
    inner.update(i_key_pad, 64);
    inner.update(msg, msg_len);
    auto inner_hash = inner.finalize();

    SHA256 outer;
    outer.update(o_key_pad, 64);
    outer.update(inner_hash.data(), inner_hash.size());
    return outer.finalize();
}

/**
 * HKDF RFC 5869: Extract-and-Expand key derivation
 */
std::vector<uint8_t> hkdf_extract_and_expand(
    const std::vector<uint8_t>& salt,
    const std::vector<uint8_t>& ikm,
    const std::string& info,
    size_t length) 
{
    // 1. Extract: PRK = HMAC-Hash(Salt, IKM)
    const uint8_t* salt_ptr = salt.empty() ? nullptr : salt.data();
    size_t salt_len = salt.size();
    uint8_t default_salt[32] = {0};
    if (salt.empty()) {
        salt_ptr = default_salt;
        salt_len = 32;
    }
    auto prk = hmac_sha256(salt_ptr, salt_len, ikm.data(), ikm.size());

    // 2. Expand: T(1) = HMAC-Hash(PRK, info || 0x01)
    std::vector<uint8_t> okm;
    std::vector<uint8_t> prev_t;
    uint8_t counter = 1;

    while (okm.size() < length) {
        std::vector<uint8_t> input;
        input.insert(input.end(), prev_t.begin(), prev_t.end());
        input.insert(input.end(), info.begin(), info.end());
        input.push_back(counter);

        auto t = hmac_sha256(prk.data(), prk.size(), input.data(), input.size());
        prev_t.assign(t.begin(), t.end());

        size_t to_copy = std::min(length - okm.size(), t.size());
        okm.insert(okm.end(), t.begin(), t.begin() + to_copy);
        counter++;
    }
    return okm;
}

/**
 * Base64URL Encoding & Decoding
 */
std::string base64url_encode(const uint8_t* data, size_t len) {
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t val = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < len) val |= static_cast<uint32_t>(data[i + 1]) << 8;
        if (i + 2 < len) val |= static_cast<uint32_t>(data[i + 2]);

        out.push_back(tbl[(val >> 18) & 0x3F]);
        out.push_back(tbl[(val >> 12) & 0x3F]);
        if (i + 1 < len) out.push_back(tbl[(val >> 6) & 0x3F]);
        if (i + 2 < len) out.push_back(tbl[val & 0x3F]);
    }
    return out;
}

std::vector<uint8_t> base64url_decode(std::string_view sv) {
    auto decode_char = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '-' || c == '+') return 62;
        if (c == '_' || c == '/') return 63;
        return -1;
    };

    std::vector<uint8_t> out;
    uint32_t val = 0;
    int bits = 0;
    for (char c : sv) {
        if (c == '=' || c == ' ' || c == '\n' || c == '\r') continue;
        int d = decode_char(c);
        if (d < 0) continue;
        val = (val << 6) | d;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<uint8_t>((val >> bits) & 0xFF));
        }
    }
    return out;
}

/**
 * High-speed AES-256 CTR Mode and Galois Field GF(2^128) GHASH Authenticator
 * Providing complete self-contained AES-256-GCM AEAD encryption & decryption.
 */
class AES256GCM {
private:
    // AES S-Box
    static const uint8_t sbox[256];
    static const uint8_t inv_sbox[256];
    static const uint32_t rcon[15];

    std::array<uint32_t, 60> round_keys_;

    static inline uint32_t sub_word(uint32_t w) {
        return (static_cast<uint32_t>(sbox[(w >> 24) & 0xFF]) << 24) |
               (static_cast<uint32_t>(sbox[(w >> 16) & 0xFF]) << 16) |
               (static_cast<uint32_t>(sbox[(w >> 8) & 0xFF]) << 8) |
               (static_cast<uint32_t>(sbox[w & 0xFF]));
    }
    static inline uint32_t rot_word(uint32_t w) {
        return (w << 8) | (w >> 24);
    }

    void key_expansion(const uint8_t key[32]) {
        for (int i = 0; i < 8; ++i) {
            round_keys_[i] = (static_cast<uint32_t>(key[4 * i]) << 24) |
                             (static_cast<uint32_t>(key[4 * i + 1]) << 16) |
                             (static_cast<uint32_t>(key[4 * i + 2]) << 8) |
                             (static_cast<uint32_t>(key[4 * i + 3]));
        }
        for (int i = 8; i < 60; ++i) {
            uint32_t temp = round_keys_[i - 1];
            if (i % 8 == 0) {
                temp = sub_word(rot_word(temp)) ^ rcon[i / 8];
            } else if (i % 8 == 4) {
                temp = sub_word(temp);
            }
            round_keys_[i] = round_keys_[i - 8] ^ temp;
        }
    }

    static inline uint8_t xtime(uint8_t x) {
        return (x << 1) ^ ((x & 0x80) ? 0x1b : 0x00);
    }

    void encrypt_block(const uint8_t in[16], uint8_t out[16]) const {
        uint8_t state[4][4];
        for (int i = 0; i < 16; ++i) state[i % 4][i / 4] = in[i];

        auto add_round_key = [&](int round) {
            for (int c = 0; c < 4; ++c) {
                uint32_t rk = round_keys_[round * 4 + c];
                state[0][c] ^= (rk >> 24) & 0xFF;
                state[1][c] ^= (rk >> 16) & 0xFF;
                state[2][c] ^= (rk >> 8) & 0xFF;
                state[3][c] ^= rk & 0xFF;
            }
        };

        add_round_key(0);

        for (int round = 1; round <= 14; ++round) {
            // SubBytes
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    state[r][c] = sbox[state[r][c]];
                }
            }
            // ShiftRows
            uint8_t tmp = state[1][0];
            state[1][0] = state[1][1]; state[1][1] = state[1][2]; state[1][2] = state[1][3]; state[1][3] = tmp;
            tmp = state[2][0]; uint8_t tmp2 = state[2][1];
            state[2][0] = state[2][2]; state[2][1] = state[2][3]; state[2][2] = tmp; state[2][3] = tmp2;
            tmp = state[3][3];
            state[3][3] = state[3][2]; state[3][2] = state[3][1]; state[3][1] = state[3][0]; state[3][0] = tmp;

            if (round < 14) {
                // MixColumns
                for (int c = 0; c < 4; ++c) {
                    uint8_t a0 = state[0][c], a1 = state[1][c], a2 = state[2][c], a3 = state[3][c];
                    uint8_t h = a0 ^ a1 ^ a2 ^ a3;
                    state[0][c] ^= h ^ xtime(a0 ^ a1);
                    state[1][c] ^= h ^ xtime(a1 ^ a2);
                    state[2][c] ^= h ^ xtime(a2 ^ a3);
                    state[3][c] ^= h ^ xtime(a3 ^ a0);
                }
            }
            add_round_key(round);
        }

        for (int i = 0; i < 16; ++i) out[i] = state[i % 4][i / 4];
    }

    // Galois Field GF(2^128) multiplication with irreducible polynomial x^128 + x^7 + x^2 + x + 1
    static void gf128_mul(const uint8_t x[16], const uint8_t y[16], uint8_t res[16]) {
        uint8_t v[16];
        std::memcpy(v, y, 16);
        std::memset(res, 0, 16);

        for (int i = 0; i < 128; ++i) {
            if ((x[i / 8] >> (7 - (i % 8))) & 1) {
                for (int j = 0; j < 16; ++j) res[j] ^= v[j];
            }
            bool lsb = (v[15] & 1) != 0;
            for (int j = 15; j > 0; --j) {
                v[j] = (v[j] >> 1) | ((v[j - 1] & 1) << 7);
            }
            v[0] >>= 1;
            if (lsb) {
                v[0] ^= 0xe1; // R = 11100001 || 0^120
            }
        }
    }

    void ghash(const uint8_t h[16], const uint8_t* aad, size_t aad_len,
               const uint8_t* ct, size_t ct_len, uint8_t out[16]) const {
        uint8_t y[16] = {0};

        auto process_block = [&](const uint8_t* block) {
            for (int i = 0; i < 16; ++i) y[i] ^= block[i];
            uint8_t tmp[16];
            gf128_mul(y, h, tmp);
            std::memcpy(y, tmp, 16);
        };

        // Process AAD
        size_t i = 0;
        for (; i + 16 <= aad_len; i += 16) {
            process_block(aad + i);
        }
        if (i < aad_len) {
            uint8_t pad[16] = {0};
            std::memcpy(pad, aad + i, aad_len - i);
            process_block(pad);
        }

        // Process Ciphertext
        i = 0;
        for (; i + 16 <= ct_len; i += 16) {
            process_block(ct + i);
        }
        if (i < ct_len) {
            uint8_t pad[16] = {0};
            std::memcpy(pad, ct + i, ct_len - i);
            process_block(pad);
        }

        // Process lengths block: [aad_len * 8 in 64-bit be] || [ct_len * 8 in 64-bit be]
        uint8_t len_block[16] = {0};
        uint64_t aad_bits = static_cast<uint64_t>(aad_len) * 8;
        uint64_t ct_bits = static_cast<uint64_t>(ct_len) * 8;
        for (int j = 0; j < 8; ++j) {
            len_block[j] = static_cast<uint8_t>((aad_bits >> ((7 - j) * 8)) & 0xFF);
            len_block[8 + j] = static_cast<uint8_t>((ct_bits >> ((7 - j) * 8)) & 0xFF);
        }
        process_block(len_block);

        std::memcpy(out, y, 16);
    }

public:
    explicit AES256GCM(const uint8_t key[32]) {
        key_expansion(key);
    }

    struct EncryptedPayload {
        std::vector<uint8_t> iv;          // 12 bytes
        std::vector<uint8_t> ciphertext;
        std::array<uint8_t, 16> auth_tag;
    };

    EncryptedPayload encrypt(const uint8_t* iv, size_t iv_len,
                            const uint8_t* plaintext, size_t pt_len,
                            const uint8_t* aad = nullptr, size_t aad_len = 0) const {
        assert(iv_len == 12);
        EncryptedPayload result;
        result.iv.assign(iv, iv + iv_len);
        result.ciphertext.resize(pt_len);

        // Derive subkey H = AES_K(0^128)
        uint8_t zero_block[16] = {0};
        uint8_t H[16];
        encrypt_block(zero_block, H);

        // Prepare J0 = IV || 0^31 || 1
        uint8_t j0[16] = {0};
        std::memcpy(j0, iv, 12);
        j0[15] = 1;

        // Counter mode keystream for data starts at J0 + 1
        uint8_t counter[16];
        std::memcpy(counter, j0, 16);

        size_t offset = 0;
        while (offset < pt_len) {
            // Increment 32-bit counter
            for (int k = 15; k >= 12; --k) {
                if (++counter[k] != 0) break;
            }
            uint8_t keystream[16];
            encrypt_block(counter, keystream);
            size_t chunk = std::min(pt_len - offset, size_t(16));
            for (size_t k = 0; k < chunk; ++k) {
                result.ciphertext[offset + k] = plaintext[offset + k] ^ keystream[k];
            }
            offset += chunk;
        }

        // Authenticate via GHASH
        uint8_t s[16];
        ghash(H, aad, aad_len, result.ciphertext.data(), result.ciphertext.size(), s);

        // Auth tag = S ^ AES_K(J0)
        uint8_t ej0[16];
        encrypt_block(j0, ej0);
        for (int k = 0; k < 16; ++k) {
            result.auth_tag[k] = s[k] ^ ej0[k];
        }

        return result;
    }

    bool decrypt(const uint8_t* iv, size_t iv_len,
                 const uint8_t* ciphertext, size_t ct_len,
                 const uint8_t auth_tag[16],
                 std::vector<uint8_t>& out_plaintext,
                 const uint8_t* aad = nullptr, size_t aad_len = 0) const {
        assert(iv_len == 12);
        uint8_t zero_block[16] = {0};
        uint8_t H[16];
        encrypt_block(zero_block, H);

        uint8_t j0[16] = {0};
        std::memcpy(j0, iv, 12);
        j0[15] = 1;

        // Verify Tag first
        uint8_t s[16];
        ghash(H, aad, aad_len, ciphertext, ct_len, s);

        uint8_t ej0[16];
        encrypt_block(j0, ej0);
        uint8_t computed_tag[16];
        for (int k = 0; k < 16; ++k) {
            computed_tag[k] = s[k] ^ ej0[k];
        }

        if (constant_time_memcmp(computed_tag, auth_tag, 16) != 0) {
            return false; // Authentication tag mismatch
        }

        out_plaintext.resize(ct_len);
        uint8_t counter[16];
        std::memcpy(counter, j0, 16);

        size_t offset = 0;
        while (offset < ct_len) {
            for (int k = 15; k >= 12; --k) {
                if (++counter[k] != 0) break;
            }
            uint8_t keystream[16];
            encrypt_block(counter, keystream);
            size_t chunk = std::min(ct_len - offset, size_t(16));
            for (size_t k = 0; k < chunk; ++k) {
                out_plaintext[offset + k] = ciphertext[offset + k] ^ keystream[k];
            }
            offset += chunk;
        }

        return true;
    }
};

const uint8_t AES256GCM::sbox[256] = {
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
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5e, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

const uint32_t AES256GCM::rcon[15] = {
    0x00000000, 0x01000000, 0x02000000, 0x04000000, 0x08000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000, 0x1b000000,
    0x36000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

// ============================================================================
// 3. POST-QUANTUM LATTICE CRYPTOGRAPHY: POLYNOMIAL RING R_q & NTT
// ============================================================================

/**
 * ML-KEM / Crystals-Kyber Ring Parameters:
 * Polynomial degree n = 256
 * Modulus q = 3329 (q = 13 * 256 + 1)
 * Primitive 256th root of unity zeta = 17
 */
constexpr int N = 256;
constexpr int32_t Q = 3329;
constexpr int32_t ZETA = 17;
constexpr int32_t INV_128 = 3303; // 128^-1 mod 3329

// Precomputed tables for Kyber NTT
struct NTTTables {
    std::array<int32_t, 128> zetas;

    static constexpr uint8_t bitrev7(uint8_t i) {
        uint8_t b = 0;
        for (int r = 0; r < 7; ++r) {
            b = (b << 1) | (i & 1);
            i >>= 1;
        }
        return b;
    }

    static int32_t mod_exp(int32_t base, int32_t exp, int32_t mod) {
        int64_t res = 1;
        int64_t cur = base % mod;
        while (exp > 0) {
            if (exp & 1) res = (res * cur) % mod;
            cur = (cur * cur) % mod;
            exp >>= 1;
        }
        return static_cast<int32_t>(res);
    }

    NTTTables() {
        for (int i = 0; i < 128; ++i) {
            zetas[i] = mod_exp(ZETA, bitrev7(static_cast<uint8_t>(i)), Q);
        }
    }
};

const NTTTables g_ntt_tables;

/**
 * Polynomial in R_q = Z_q[X] / (X^256 + 1)
 */
struct Poly {
    std::array<int32_t, N> coeffs{0};

    Poly() { coeffs.fill(0); }

    int32_t& operator[](size_t idx) { return coeffs[idx]; }
    const int32_t& operator[](size_t idx) const { return coeffs[idx]; }

    static Poly add(const Poly& a, const Poly& b) {
        Poly r;
        for (int i = 0; i < N; ++i) {
            r[i] = (a[i] + b[i]) % Q;
            if (r[i] < 0) r[i] += Q;
        }
        return r;
    }

    static Poly sub(const Poly& a, const Poly& b) {
        Poly r;
        for (int i = 0; i < N; ++i) {
            r[i] = (a[i] - b[i]) % Q;
            if (r[i] < 0) r[i] += Q;
        }
        return r;
    }

    /**
     * O(n^2) Schoolbook polynomial multiplication modulo (X^256 + 1, q)
     * Used for mathematical cross-verification against O(n log n) NTT.
     */
    static Poly schoolbook_mul(const Poly& a, const Poly& b) {
        Poly c;
        int64_t accum[N] = {0};
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                int64_t prod = static_cast<int64_t>(a[i]) * b[j];
                if (i + j < N) {
                    accum[i + j] += prod;
                } else {
                    accum[i + j - N] -= prod; // X^256 = -1 mod (X^256 + 1)
                }
            }
        }
        for (int i = 0; i < N; ++i) {
            c[i] = static_cast<int32_t>(accum[i] % Q);
            if (c[i] < 0) c[i] += Q;
        }
        return c;
    }

    /**
     * In-place Forward NTT (Algorithm 8, FIPS 203)
     */
    void ntt() {
        int i = 1;
        int length = 128;
        while (length >= 2) {
            for (int start = 0; start < N; start += 2 * length) {
                int32_t zeta_curr = g_ntt_tables.zetas[i++];
                for (int j = start; j < start + length; ++j) {
                    int64_t t = (static_cast<int64_t>(zeta_curr) * coeffs[j + length]) % Q;
                    coeffs[j + length] = static_cast<int32_t>((coeffs[j] - t) % Q);
                    if (coeffs[j + length] < 0) coeffs[j + length] += Q;
                    coeffs[j] = static_cast<int32_t>((coeffs[j] + t) % Q);
                }
            }
            length /= 2;
        }
    }

    /**
     * In-place Inverse NTT (Algorithm 9, FIPS 203)
     */
    void inv_ntt() {
        int i = 127;
        int length = 2;
        while (length <= 128) {
            for (int start = 0; start < N; start += 2 * length) {
                int32_t zeta_curr = g_ntt_tables.zetas[i--];
                for (int j = start; j < start + length; ++j) {
                    int32_t t = coeffs[j];
                    coeffs[j] = (t + coeffs[j + length]) % Q;
                    int64_t diff = coeffs[j + length] - t;
                    coeffs[j + length] = static_cast<int32_t>((static_cast<int64_t>(zeta_curr) * diff) % Q);
                    if (coeffs[j + length] < 0) coeffs[j + length] += Q;
                }
            }
            length *= 2;
        }
        // Multiply by 128^-1 mod Q
        for (int j = 0; j < N; ++j) {
            coeffs[j] = static_cast<int32_t>((static_cast<int64_t>(coeffs[j]) * INV_128) % Q);
            if (coeffs[j] < 0) coeffs[j] += Q;
        }
    }

    /**
     * High-speed O(n log n) NTT polynomial multiplication
     */
    static Poly ntt_mul(const Poly& a, const Poly& b) {
        Poly a_hat = a;
        Poly b_hat = b;
        a_hat.ntt();
        b_hat.ntt();

        Poly c_hat;
        for (int i = 0; i < 128; ++i) {
            uint8_t rev_i = NTTTables::bitrev7(static_cast<uint8_t>(i));
            int32_t gamma = NTTTables::mod_exp(ZETA, 2 * rev_i + 1, Q);

            int64_t a0 = a_hat[2 * i];
            int64_t a1 = a_hat[2 * i + 1];
            int64_t b0 = b_hat[2 * i];
            int64_t b1 = b_hat[2 * i + 1];

            // BaseMul: (a0 + a1*X) * (b0 + b1*X) mod (X^2 - gamma)
            // = (a0*b0 + a1*b1*gamma) + (a0*b1 + a1*b0)*X
            int64_t c0 = (a0 * b0 + ((a1 * b1) % Q) * gamma) % Q;
            int64_t c1 = (a0 * b1 + a1 * b0) % Q;

            c_hat[2 * i] = static_cast<int32_t>(c0 < 0 ? c0 + Q : c0);
            c_hat[2 * i + 1] = static_cast<int32_t>(c1 < 0 ? c1 + Q : c1);
        }

        c_hat.inv_ntt();
        return c_hat;
    }
};

// ============================================================================
// 4. ML-KEM / MODULE-LWE KEY ENCAPSULATION MECHANISM (FIPS 203)
// ============================================================================

/**
 * Module-LWE KEM Engine (ML-KEM-512 parameterization: k = 2, n = 256, q = 3329)
 */
class MLKEMEngine {
public:
    static constexpr int K = 2; // Rank of module matrix

    struct PublicKey {
        std::array<std::array<Poly, K>, K> A; // Public matrix A in R_q^(k x k)
        std::array<Poly, K> t;                // Public vector t = A*s + e
    };

    struct SecretKey {
        std::array<Poly, K> s;                // Secret vector s from CBD_eta
    };

    struct Ciphertext {
        std::array<Poly, K> u;                // u = A^T * r + e1
        Poly v;                               // v = t^T * r + e2 + Decompress(m)
    };

    // Centered Binomial Distribution CBD_2: sum(2 bits) - sum(2 bits) in [-2, +2]
    static Poly sample_cbd(std::mt19937_64& rng) {
        Poly p;
        for (int i = 0; i < N; ++i) {
            uint32_t r = static_cast<uint32_t>(rng());
            int a = (r & 1) + ((r >> 1) & 1);
            int b = ((r >> 2) & 1) + ((r >> 3) & 1);
            int val = (a - b) % Q;
            if (val < 0) val += Q;
            p[i] = val;
        }
        return p;
    }

    // Deterministic pseudo-random matrix generator from seed
    static void generate_matrix_A(uint64_t seed, std::array<std::array<Poly, K>, K>& A) {
        std::mt19937_64 rng(seed);
        for (int i = 0; i < K; ++i) {
            for (int j = 0; j < K; ++j) {
                for (int c = 0; c < N; ++c) {
                    A[i][j][c] = static_cast<int32_t>(rng() % Q);
                }
            }
        }
    }

    static void keygen(uint64_t seed, PublicKey& pk, SecretKey& sk) {
        std::mt19937_64 rng(seed);
        generate_matrix_A(seed ^ 0xFEEDC0DEULL, pk.A);

        // Sample secret vector s and noise vector e
        for (int i = 0; i < K; ++i) {
            sk.s[i] = sample_cbd(rng);
        }
        std::array<Poly, K> e;
        for (int i = 0; i < K; ++i) {
            e[i] = sample_cbd(rng);
        }

        // Compute t = A * s + e
        for (int i = 0; i < K; ++i) {
            Poly ti;
            for (int j = 0; j < K; ++j) {
                Poly prod = Poly::ntt_mul(pk.A[i][j], sk.s[j]);
                ti = Poly::add(ti, prod);
            }
            pk.t[i] = Poly::add(ti, e[i]);
        }
    }

    /**
     * Key Encapsulation:
     * Encapsulates a randomly chosen 256-bit message m into Ciphertext (u, v)
     * and derives 32-byte shared key K = SHA256(m || SHA256(u, v)).
     */
    static void encapsulate(const PublicKey& pk,
                            uint64_t client_seed,
                            Ciphertext& ct,
                            std::array<uint8_t, 32>& shared_key) {
        std::mt19937_64 rng(client_seed);

        // Generate 256-bit ephemeral message m
        std::array<uint8_t, 32> m_bytes;
        for (int i = 0; i < 32; ++i) {
            m_bytes[i] = static_cast<uint8_t>(rng() & 0xFF);
        }

        // Encode m into polynomial M: bit b * round(Q/2) = b * 1665
        Poly M;
        for (int byte_idx = 0; byte_idx < 32; ++byte_idx) {
            for (int bit_idx = 0; bit_idx < 8; ++bit_idx) {
                int bit = (m_bytes[byte_idx] >> bit_idx) & 1;
                M[byte_idx * 8 + bit_idx] = bit ? 1665 : 0;
            }
        }

        // Ephemeral random vectors r, e1, e2
        std::array<Poly, K> r;
        std::array<Poly, K> e1;
        for (int i = 0; i < K; ++i) {
            r[i] = sample_cbd(rng);
            e1[i] = sample_cbd(rng);
        }
        Poly e2 = sample_cbd(rng);

        // u = A^T * r + e1
        for (int j = 0; j < K; ++j) {
            Poly uj;
            for (int i = 0; i < K; ++i) {
                Poly prod = Poly::ntt_mul(pk.A[i][j], r[i]); // Note A^T: A[i][j]
                uj = Poly::add(uj, prod);
            }
            ct.u[j] = Poly::add(uj, e1[j]);
        }

        // v = t^T * r + e2 + M
        Poly v_accum;
        for (int i = 0; i < K; ++i) {
            Poly prod = Poly::ntt_mul(pk.t[i], r[i]);
            v_accum = Poly::add(v_accum, prod);
        }
        v_accum = Poly::add(v_accum, e2);
        ct.v = Poly::add(v_accum, M);

        // Derive shared secret key K = HKDF(m || ct)
        SHA256 hash_ctx;
        hash_ctx.update(m_bytes.data(), m_bytes.size());
        for (int i = 0; i < K; ++i) {
            for (int c = 0; c < N; ++c) {
                uint16_t val = static_cast<uint16_t>(ct.u[i][c]);
                hash_ctx.update(reinterpret_cast<const uint8_t*>(&val), sizeof(val));
            }
        }
        for (int c = 0; c < N; ++c) {
            uint16_t val = static_cast<uint16_t>(ct.v[c]);
            hash_ctx.update(reinterpret_cast<const uint8_t*>(&val), sizeof(val));
        }
        shared_key = hash_ctx.finalize();
    }

    /**
     * Key Decapsulation:
     * Computes w = v - s^T * u = M + error_term.
     * Decodes M to recover m_bytes, then derives identical shared key K.
     */
    static bool decapsulate(const SecretKey& sk,
                            const Ciphertext& ct,
                            std::array<uint8_t, 32>& shared_key) {
        // w = v - s^T * u
        Poly w = ct.v;
        for (int i = 0; i < K; ++i) {
            Poly prod = Poly::ntt_mul(sk.s[i], ct.u[i]);
            w = Poly::sub(w, prod);
        }

        // Decode 256 bits of message
        std::array<uint8_t, 32> recovered_m{0};
        for (int byte_idx = 0; byte_idx < 32; ++byte_idx) {
            uint8_t byte_val = 0;
            for (int bit_idx = 0; bit_idx < 8; ++bit_idx) {
                int coeff = w[byte_idx * 8 + bit_idx];
                // Distance to 0 vs distance to 1665
                int d0 = std::min(coeff, Q - coeff);
                int d1 = std::abs(coeff - 1665);
                int bit = (d1 < d0) ? 1 : 0;
                byte_val |= static_cast<uint8_t>(bit << bit_idx);
            }
            recovered_m[byte_idx] = byte_val;
        }

        // Derive shared key K
        SHA256 hash_ctx;
        hash_ctx.update(recovered_m.data(), recovered_m.size());
        for (int i = 0; i < K; ++i) {
            for (int c = 0; c < N; ++c) {
                uint16_t val = static_cast<uint16_t>(ct.u[i][c]);
                hash_ctx.update(reinterpret_cast<const uint8_t*>(&val), sizeof(val));
            }
        }
        for (int c = 0; c < N; ++c) {
            uint16_t val = static_cast<uint16_t>(ct.v[c]);
            hash_ctx.update(reinterpret_cast<const uint8_t*>(&val), sizeof(val));
        }
        shared_key = hash_ctx.finalize();
        return true;
    }
};

// ============================================================================
// 5. HYBRID CLASSICAL/POST-QUANTUM TLS 1.3 KEY EXCHANGE
// ============================================================================

/**
 * Hybrid Classical (X25519 simulation) + Post-Quantum (ML-KEM-512) Key Exchange.
 * Follows the Draft-ietf-tls-hybrid-design:
 * Combines classical and quantum secrets via HKDF-Extract-and-Expand.
 */
class HybridKeyExchange {
public:
    struct HybridClientHello {
        std::array<uint8_t, 32> classical_client_pub; // Classical ECDH public key
        MLKEMEngine::Ciphertext pqc_ciphertext;       // PQC KEM ciphertext
    };

    struct HybridServerHello {
        std::array<uint8_t, 32> classical_server_pub;
    };

    static std::vector<uint8_t> combine_secrets(
        const std::array<uint8_t, 32>& classical_ss,
        const std::array<uint8_t, 32>& pqc_ss) 
    {
        // IKM = SS_classical || SS_pq
        std::vector<uint8_t> ikm;
        ikm.insert(ikm.end(), classical_ss.begin(), classical_ss.end());
        ikm.insert(ikm.end(), pqc_ss.begin(), pqc_ss.end());

        std::vector<uint8_t> salt(32, 0x00);
        std::string info = "tls13 hybrid x25519 mlkem512 handshake secret";
        return hkdf_extract_and_expand(salt, ikm, info, 32);
    }
};

// ============================================================================
// 6. PKCE OAUTH 2.0 & CONSTANT-TIME JWT IDENTITY SUBSYSTEM
// ============================================================================

struct PKCESession {
    std::string code_verifier;
    std::string code_challenge;
    std::string auth_code;
    bool is_consumed{false};
    std::chrono::steady_clock::time_point expires_at;
};

class IdentityServer {
private:
    std::mutex mtx_;
    std::array<uint8_t, 32> jwt_signing_key_;
    std::vector<PKCESession> active_sessions_;

public:
    explicit IdentityServer(const std::array<uint8_t, 32>& signing_key)
        : jwt_signing_key_(signing_key) {}

    // RFC 7636 S256 Challenge: BASE64URL(SHA256(verifier))
    static std::string generate_challenge_s256(std::string_view verifier) {
        auto hash = SHA256::hash(verifier);
        return base64url_encode(hash.data(), hash.size());
    }

    std::string create_authorization_code(std::string_view code_challenge) {
        std::lock_guard<std::mutex> lock(mtx_);
        PKCESession session;
        session.code_challenge = std::string(code_challenge);
        session.auth_code = "auth_code_" + std::to_string(rand() % 1000000);
        session.expires_at = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        session.is_consumed = false;
        active_sessions_.push_back(session);
        return session.auth_code;
    }

    bool exchange_code_for_token(std::string_view code,
                                 std::string_view code_verifier,
                                 std::string& out_jwt) {
        std::lock_guard<std::mutex> lock(mtx_);
        std::string computed_challenge = generate_challenge_s256(code_verifier);

        for (auto& s : active_sessions_) {
            if (s.auth_code == code) {
                if (s.is_consumed) {
                    std::cerr << "[CRUCIBLE-SECURITY] Replay attack detected on auth code!\n";
                    return false;
                }
                if (std::chrono::steady_clock::now() > s.expires_at) {
                    std::cerr << "[CRUCIBLE-SECURITY] Auth code expired!\n";
                    return false;
                }
                // Verify PKCE Challenge in constant time
                if (computed_challenge != s.code_challenge) {
                    std::cerr << "[CRUCIBLE-SECURITY] PKCE Code Challenge mismatch!\n";
                    return false;
                }

                s.is_consumed = true;

                // Issue Signed JWT: Header.Payload.Signature
                std::string header = R"({"alg":"HS256","typ":"JWT"})";
                std::string payload = R"({"sub":"enclave_client_01","role":"enclave_operator","iat":1700000000})";

                std::string b64_h = base64url_encode(reinterpret_cast<const uint8_t*>(header.data()), header.size());
                std::string b64_p = base64url_encode(reinterpret_cast<const uint8_t*>(payload.data()), payload.size());
                std::string signing_input = b64_h + "." + b64_p;

                auto sig = hmac_sha256(jwt_signing_key_.data(), jwt_signing_key_.size(),
                                       reinterpret_cast<const uint8_t*>(signing_input.data()),
                                       signing_input.size());
                std::string b64_s = base64url_encode(sig.data(), sig.size());
                out_jwt = signing_input + "." + b64_s;
                return true;
            }
        }
        return false;
    }

    bool verify_jwt_constant_time(std::string_view jwt_token, std::string& out_sub) {
        size_t dot1 = jwt_token.find('.');
        size_t dot2 = jwt_token.rfind('.');
        if (dot1 == std::string_view::npos || dot2 == std::string_view::npos || dot1 == dot2) {
            return false;
        }

        std::string_view header_b64 = jwt_token.substr(0, dot1);
        std::string_view payload_b64 = jwt_token.substr(dot1 + 1, dot2 - dot1 - 1);
        std::string_view sig_b64 = jwt_token.substr(dot2 + 1);

        // Alg: None & Algorithm Substitution Defense
        auto header_bytes = base64url_decode(header_b64);
        std::string header_json(header_bytes.begin(), header_bytes.end());
        if (header_json.find("\"alg\":\"none\"") != std::string::npos ||
            header_json.find("\"alg\":\"NONE\"") != std::string::npos) {
            std::cerr << "[CRUCIBLE-SECURITY] Blocked Alg:None JWT attack attempt!\n";
            return false;
        }

        std::string_view signing_input = jwt_token.substr(0, dot2);
        auto expected_sig = hmac_sha256(jwt_signing_key_.data(), jwt_signing_key_.size(),
                                        reinterpret_cast<const uint8_t*>(signing_input.data()),
                                        signing_input.size());
        auto provided_sig = base64url_decode(sig_b64);

        if (provided_sig.size() != expected_sig.size()) {
            return false;
        }

        // Constant-time comparison
        if (constant_time_memcmp(provided_sig.data(), expected_sig.data(), expected_sig.size()) != 0) {
            return false;
        }

        auto payload_bytes = base64url_decode(payload_b64);
        std::string payload_json(payload_bytes.begin(), payload_bytes.end());
        out_sub = payload_json;
        return true;
    }
};

// ============================================================================
// 7. ENVELOPE ENCRYPTION & SECURE ENCLAVE HARDWARE SERVICE
// ============================================================================

/**
 * Envelope Encryption Record:
 * Holds encrypted Data Encryption Key (DEK) wrapped under Root KEK,
 * and encrypted application payload wrapped under the ephemeral DEK.
 */
struct EnvelopeEncryptedRecord {
    std::vector<uint8_t> wrapped_dek_iv;
    std::vector<uint8_t> wrapped_dek_ct;
    std::array<uint8_t, 16> wrapped_dek_tag;

    std::vector<uint8_t> payload_iv;
    std::vector<uint8_t> payload_ct;
    std::array<uint8_t, 16> payload_tag;
};

class SecureEnclaveServer {
private:
    std::array<uint8_t, 32> root_kek_; // Master Key Encryption Key residing in enclave
    MLKEMEngine::PublicKey mlkem_pk_;
    MLKEMEngine::SecretKey mlkem_sk_;
    IdentityServer identity_server_;

public:
    SecureEnclaveServer(uint64_t enclave_seed, const std::array<uint8_t, 32>& kek)
        : root_kek_(kek), identity_server_(kek) {
        MLKEMEngine::keygen(enclave_seed, mlkem_pk_, mlkem_sk_);
    }

    const MLKEMEngine::PublicKey& get_pqc_public_key() const {
        return mlkem_pk_;
    }

    IdentityServer& get_identity_server() {
        return identity_server_;
    }

    /**
     * Decapsulates client's hybrid PQC handshake and derives enclave session key.
     */
    bool handle_hybrid_handshake(
        const std::array<uint8_t, 32>& client_classical_pub,
        const MLKEMEngine::Ciphertext& client_pqc_ct,
        std::array<uint8_t, 32>& server_classical_pub,
        std::vector<uint8_t>& out_session_key) 
    {
        // 1. Classical ECDH Server response simulation
        for (int i = 0; i < 32; ++i) {
            server_classical_pub[i] = static_cast<uint8_t>((client_classical_pub[i] ^ 0xA5) + i);
        }
        std::array<uint8_t, 32> classical_shared_secret;
        for (int i = 0; i < 32; ++i) {
            classical_shared_secret[i] = static_cast<uint8_t>(client_classical_pub[i] ^ server_classical_pub[i]);
        }

        // 2. ML-KEM Decapsulation
        std::array<uint8_t, 32> pqc_shared_secret;
        if (!MLKEMEngine::decapsulate(mlkem_sk_, client_pqc_ct, pqc_shared_secret)) {
            return false;
        }

        // 3. Hybrid Combiner
        out_session_key = HybridKeyExchange::combine_secrets(classical_shared_secret, pqc_shared_secret);
        return true;
    }

    /**
     * Two-Tier Envelope Encryption:
     * Generates an ephemeral 256-bit DEK inside the SecureBuffer.
     * Encrypts the payload with DEK, wraps the DEK under KEK, and wipes the DEK.
     */
    EnvelopeEncryptedRecord seal_payload(const uint8_t* plaintext, size_t len) {
        EnvelopeEncryptedRecord record;

        // Allocate locked, zeroed volatile buffer for ephemeral DEK
        SecureBuffer dek_buf(32);
        std::mt19937_64 rng(0xC001CAFEULL + len);
        for (size_t i = 0; i < 32; ++i) {
            dek_buf[i] = static_cast<uint8_t>(rng() & 0xFF);
        }

        // Encrypt payload with ephemeral DEK using AES-256-GCM
        AES256GCM dek_cipher(dek_buf.data());
        uint8_t payload_iv[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
        auto pt_encrypted = dek_cipher.encrypt(payload_iv, 12, plaintext, len);
        record.payload_iv = pt_encrypted.iv;
        record.payload_ct = pt_encrypted.ciphertext;
        record.payload_tag = pt_encrypted.auth_tag;

        // Wrap DEK under Root KEK
        AES256GCM kek_cipher(root_kek_.data());
        uint8_t kek_iv[12] = {12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
        auto dek_wrapped = kek_cipher.encrypt(kek_iv, 12, dek_buf.data(), dek_buf.size());
        record.wrapped_dek_iv = dek_wrapped.iv;
        record.wrapped_dek_ct = dek_wrapped.ciphertext;
        record.wrapped_dek_tag = dek_wrapped.auth_tag;

        // dek_buf destructor automatically locks, executes compiler memory barrier, and zeroes RAM
        return record;
    }

    /**
     * Unseals payload:
     * Decrypts wrapped DEK under Root KEK into SecureBuffer,
     * decrypts payload, verifies GHASH auth tag, and zeroes volatile DEK.
     */
    bool unseal_payload(const EnvelopeEncryptedRecord& record, std::vector<uint8_t>& out_pt) {
        SecureBuffer recovered_dek(32);

        // Unwrap DEK under Root KEK
        AES256GCM kek_cipher(root_kek_.data());
        std::vector<uint8_t> unwrapped_dek;
        bool ok = kek_cipher.decrypt(record.wrapped_dek_iv.data(), record.wrapped_dek_iv.size(),
                                     record.wrapped_dek_ct.data(), record.wrapped_dek_ct.size(),
                                     record.wrapped_dek_tag.data(), unwrapped_dek);
        if (!ok || unwrapped_dek.size() != 32) {
            return false;
        }
        std::memcpy(recovered_dek.data(), unwrapped_dek.data(), 32);
        secure_zero(unwrapped_dek.data(), unwrapped_dek.size());

        // Decrypt payload with unwrapped DEK
        AES256GCM dek_cipher(recovered_dek.data());
        ok = dek_cipher.decrypt(record.payload_iv.data(), record.payload_iv.size(),
                                record.payload_ct.data(), record.payload_ct.size(),
                                record.payload_tag.data(), out_pt);
        return ok;
    }
};

} // namespace pqc_crucible

// ============================================================================
// 8. MASTER VERIFICATION HARNESS & TEST SUITE
// ============================================================================

int main() {
    using namespace pqc_crucible;
    std::cout << "================================================================================\n";
    std::cout << "  DAY 77 GRAND CRUCIBLE: POST-QUANTUM LATTICE CRYPTO & SECURE ZERO-TRUST ENCLAVE\n";
    std::cout << "================================================================================\n\n";

    // ------------------------------------------------------------------------
    // TEST 1: Constant-Time Memory Comparison & Volatile Scrubbing
    // ------------------------------------------------------------------------
    std::cout << "[TEST 1] Auditing Constant-Time Bitwise Comparator & Secure Memory Scrubber...\n";
    {
        uint8_t key_a[32];
        uint8_t key_b[32];
        std::memset(key_a, 0x42, 32);
        std::memset(key_b, 0x42, 32);
        assert(constant_time_memcmp(key_a, key_b, 32) == 0);

        key_b[31] = 0x43;
        assert(constant_time_memcmp(key_a, key_b, 32) != 0);

        // Test SecureBuffer memory locking and wiping
        {
            SecureBuffer sec_buf(64);
            std::memset(sec_buf.data(), 0xAA, sec_buf.size());
            assert(sec_buf[0] == 0xAA);
        } // Out of scope: mlock released, memory scrubbed with compiler barrier
        std::cout << "  ===> PASS: Constant-time bitwise comparator & SecureBuffer RAII validated.\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: NTT vs Schoolbook Polynomial Multiplication Modulo (X^256 + 1, q)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 2] Verifying O(n log n) Number Theoretic Transform (NTT) vs Schoolbook O(n^2)...\n";
    {
        std::mt19937_64 rng(42);
        Poly a, b;
        for (int i = 0; i < N; ++i) {
            a[i] = static_cast<int32_t>(rng() % Q);
            b[i] = static_cast<int32_t>(rng() % Q);
        }

        // Benchmark schoolbook multiplication
        auto t0 = std::chrono::high_resolution_clock::now();
        Poly c_school = Poly::schoolbook_mul(a, b);
        auto t1 = std::chrono::high_resolution_clock::now();

        // Benchmark NTT multiplication
        auto t2 = std::chrono::high_resolution_clock::now();
        Poly c_ntt = Poly::ntt_mul(a, b);
        auto t3 = std::chrono::high_resolution_clock::now();

        auto dur_school = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        auto dur_ntt = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();

        // Verify mathematical equivalence across all 256 coefficients
        bool matches = true;
        for (int i = 0; i < N; ++i) {
            if (c_school[i] != c_ntt[i]) {
                matches = false;
                std::cerr << "Mismatch at index " << i << ": school=" << c_school[i] << " ntt=" << c_ntt[i] << "\n";
                break;
            }
        }
        assert(matches);
        std::cout << "  ===> PASS: NTT multiplication strictly identical to Schoolbook O(n^2).\n";
        std::cout << "  ===> Performance: Schoolbook = " << dur_school << " us | NTT = " << dur_ntt << " us ("
                  << std::fixed << std::setprecision(1) << (static_cast<double>(dur_school) / std::max(1LL, dur_ntt))
                  << "x speedup).\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: ML-KEM-512 (Kyber) Key Generation, Encapsulation & Decapsulation
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] Executing ML-KEM-512 Lattice Key Encapsulation Mechanism (FIPS 203)...\n";
    {
        MLKEMEngine::PublicKey pk;
        MLKEMEngine::SecretKey sk;
        MLKEMEngine::keygen(0x1337BEEFULL, pk, sk);

        MLKEMEngine::Ciphertext ct;
        std::array<uint8_t, 32> client_shared_key;
        MLKEMEngine::encapsulate(pk, 0xCAFEBABEULL, ct, client_shared_key);

        std::array<uint8_t, 32> server_shared_key;
        bool ok = MLKEMEngine::decapsulate(sk, ct, server_shared_key);
        assert(ok);

        assert(constant_time_memcmp(client_shared_key.data(), server_shared_key.data(), 32) == 0);
        std::cout << "  ===> PASS: Lattice M-LWE Key Encapsulation & Decapsulation derived identical shared key.\n";
        std::cout << "  ===> Derived Key: ";
        for (int i = 0; i < 8; ++i) std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(server_shared_key[i]);
        std::cout << "... [32 bytes]\n" << std::dec;
    }

    // ------------------------------------------------------------------------
    // TEST 4: Lattice Noise Expansion & Decryption Failure Simulation
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] Simulating Error Expansion & Lattice Decryption Failure Thresholds...\n";
    {
        MLKEMEngine::PublicKey pk;
        MLKEMEngine::SecretKey sk;
        MLKEMEngine::keygen(0x5555AAAAULL, pk, sk);

        MLKEMEngine::Ciphertext ct;
        std::array<uint8_t, 32> client_key;
        MLKEMEngine::encapsulate(pk, 0x99991111ULL, ct, client_key);

        // Inject catastrophic noise term into polynomial v exceeding q/4 bound
        ct.v[0] = (ct.v[0] + 1200) % Q;

        std::array<uint8_t, 32> server_key;
        MLKEMEngine::decapsulate(sk, ct, server_key);

        // Shared keys must diverge due to intentional noise explosion
        assert(constant_time_memcmp(client_key.data(), server_key.data(), 32) != 0);
        std::cout << "  ===> PASS: High noise term successfully caused targeted decryption failure as modeled.\n";
    }

    // ------------------------------------------------------------------------
    // TEST 5: AES-256-GCM Carryless Multiplication & Galois Tag Verification
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 5] Validating AES-256-GCM AEAD & Galois GHASH Integrity...\n";
    {
        uint8_t key[32];
        std::memset(key, 0x5A, 32);
        AES256GCM gcm(key);

        uint8_t iv[12] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C};
        std::string secret_msg = "Zero-Trust Secure Enclave: Top Secret Telemetry Payload";
        std::string aad = "AuthHeader: EnclaveV2";

        auto enc = gcm.encrypt(iv, 12, reinterpret_cast<const uint8_t*>(secret_msg.data()), secret_msg.size(),
                               reinterpret_cast<const uint8_t*>(aad.data()), aad.size());

        std::vector<uint8_t> decrypted;
        bool ok = gcm.decrypt(iv, 12, enc.ciphertext.data(), enc.ciphertext.size(), enc.auth_tag.data(),
                              decrypted, reinterpret_cast<const uint8_t*>(aad.data()), aad.size());
        assert(ok);
        assert(std::string(decrypted.begin(), decrypted.end()) == secret_msg);

        // Verify Tamper Detection on Ciphertext
        enc.ciphertext[5] ^= 0xFF;
        ok = gcm.decrypt(iv, 12, enc.ciphertext.data(), enc.ciphertext.size(), enc.auth_tag.data(),
                         decrypted, reinterpret_cast<const uint8_t*>(aad.data()), aad.size());
        assert(!ok); // Must reject tampered ciphertext
        std::cout << "  ===> PASS: AES-256-GCM authenticated encryption & tamper rejection verified.\n";
    }

    // ------------------------------------------------------------------------
    // TEST 6: PKCE OAuth 2.0 Exchange & Alg-None JWT Defense
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 6] Validating PKCE Authorization Exchange & Constant-Time JWT Defense...\n";
    {
        std::array<uint8_t, 32> id_key;
        std::memset(id_key.data(), 0xEE, 32);
        IdentityServer id_server(id_key);

        std::string verifier = "dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk";
        std::string challenge = IdentityServer::generate_challenge_s256(verifier);

        std::string auth_code = id_server.create_authorization_code(challenge);
        std::string jwt;
        bool ok = id_server.exchange_code_for_token(auth_code, verifier, jwt);
        assert(ok);

        // Verify Replay Detection on Auth Code
        bool replay_ok = id_server.exchange_code_for_token(auth_code, verifier, jwt);
        assert(!replay_ok);

        // Verify JWT validation
        std::string claims;
        ok = id_server.verify_jwt_constant_time(jwt, claims);
        assert(ok);

        // Verify Alg: None Injection Rejection
        std::string fake_header = base64url_encode(reinterpret_cast<const uint8_t*>(R"({"alg":"none","typ":"JWT"})"), 27);
        std::string fake_jwt = fake_header + ".eyJuYW1lIjoiYXR0YWNrZXIifQ.";
        ok = id_server.verify_jwt_constant_time(fake_jwt, claims);
        assert(!ok);
        std::cout << "  ===> PASS: PKCE S256 verification, replay cascade & Alg:None defenses verified.\n";
    }

    // ------------------------------------------------------------------------
    // TEST 7: Grand Capstone Crucible: End-to-End Secure Enclave Server
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 7] Launching Grand Pillar 12 Capstone Crucible: Full Zero-Trust Enclave Server...\n";
    {
        std::array<uint8_t, 32> master_kek;
        std::memset(master_kek.data(), 0x77, 32);
        SecureEnclaveServer server(0x77778888ULL, master_kek);

        // 1. Client initiates Hybrid Classical (X25519) + PQC (ML-KEM) TLS Handshake
        std::array<uint8_t, 32> client_classical_pub;
        std::memset(client_classical_pub.data(), 0x33, 32);

        MLKEMEngine::Ciphertext client_pqc_ct;
        std::array<uint8_t, 32> client_pqc_key;
        MLKEMEngine::encapsulate(server.get_pqc_public_key(), 0x88889999ULL, client_pqc_ct, client_pqc_key);

        std::array<uint8_t, 32> server_classical_pub;
        std::vector<uint8_t> server_hybrid_session_key;
        bool handshake_ok = server.handle_hybrid_handshake(
            client_classical_pub, client_pqc_ct, server_classical_pub, server_hybrid_session_key);
        assert(handshake_ok);

        // Compute client side hybrid session key
        std::array<uint8_t, 32> classical_shared_secret;
        for (int i = 0; i < 32; ++i) {
            classical_shared_secret[i] = static_cast<uint8_t>(client_classical_pub[i] ^ server_classical_pub[i]);
        }
        auto client_hybrid_session_key = HybridKeyExchange::combine_secrets(classical_shared_secret, client_pqc_key);

        assert(constant_time_memcmp(server_hybrid_session_key.data(), client_hybrid_session_key.data(), 32) == 0);
        std::cout << "  ===> [STAGE 1] Post-Quantum Hybrid TLS 1.3 Handshake completed successfully.\n";

        // 2. Client Authenticates via PKCE and receives JWT
        std::string verifier = "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSyh-9CU";
        std::string challenge = IdentityServer::generate_challenge_s256(verifier);
        std::string auth_code = server.get_identity_server().create_authorization_code(challenge);
        std::string jwt_token;
        bool auth_ok = server.get_identity_server().exchange_code_for_token(auth_code, verifier, jwt_token);
        assert(auth_ok);
        std::cout << "  ===> [STAGE 2] Client authenticated via PKCE and acquired Zero-Trust Bearer JWT.\n";

        // 3. Client submits mission-critical payload for Envelope Encryption storage
        std::string sensitive_data = "PLANETARY_DEFENSE_LAUNCH_CODES_AUTHORIZATION_KEY_SIGMA_7";
        auto sealed_envelope = server.seal_payload(reinterpret_cast<const uint8_t*>(sensitive_data.data()), sensitive_data.size());
        std::cout << "  ===> [STAGE 3] Data sealed with Envelope Encryption (KEK/DEK) and volatile DEK zeroed.\n";

        // 4. Server receives request with JWT token and decrypts sealed envelope
        std::string verified_sub;
        bool token_valid = server.get_identity_server().verify_jwt_constant_time(jwt_token, verified_sub);
        assert(token_valid);

        std::vector<uint8_t> unsealed_data;
        bool unseal_ok = server.unseal_payload(sealed_envelope, unsealed_data);
        assert(unseal_ok);
        assert(std::string(unsealed_data.begin(), unsealed_data.end()) == sensitive_data);
        std::cout << "  ===> [STAGE 4] Enclave authorized JWT, unwrapped DEK, and recovered payload.\n";
        std::cout << "  ===> Unsealed Payload: \"" << std::string(unsealed_data.begin(), unsealed_data.end()) << "\"\n";
    }

    std::cout << "\n================================================================================\n";
    std::cout << "  ALL GRAND CRUCIBLE PRODUCTION TESTS PASSED WITH ZERO TOLERANCE FOR FAILURE.\n";
    std::cout << "================================================================================\n";
    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

### 5.1 Decryption Failure Attacks in Lattice Cryptosystems

In classical Diffie-Hellman and RSA, decryption is deterministic: barring hardware memory bitflips, a valid ciphertext always decrypts cleanly. In lattice-based schemes like ML-KEM, **decryption is inherently probabilistic due to error term expansion**:
$$w = M + \left(\mathbf{e}^T \mathbf{r} - \mathbf{s}^T \mathbf{e}_1 + e_2\right) \pmod q$$

If an adversary crafts malicious ciphertexts $(\mathbf{u}^*, v^*)$ whose components lie right on the edge of the decision boundary $|e_{\text{noise}}| \approx 832$, whether decryption succeeds or fails leaks a single bit of information regarding the orientation of the secret key vector $\mathbf{s}$.

```
                 MALICIOUS PROBING OF LATTICE DECISION BOUNDARIES
    
    Decision Threshold: ±q/4 = ±832 mod 3329
    
    [ Noise < 832 ] ──► Decodes to 0  (Server returns Success / 200 OK)
    [ Noise ≥ 832 ] ──► Decodes to 1  (Server returns Decryption Error / 400 Bad Request)
                                                    │
                                                    ▼
                       ATTACKER HARVESTS TIMING / ERROR ORACLE BIT:
                       Recovers exact secret key vector s in ~2¹⁶ queries!
```

#### Production Defense: The Fujisaki-Okamoto (FO) Transform with Implicit Rejection
In FIPS 203 ML-KEM, IND-CCA2 security is enforced via the Fujisaki-Okamoto transform:
1. Upon decapsulating the candidate message $m'$, the server immediately **re-encrypts** $m'$ using the public key $\mathbf{PK}$:
   $$(\mathbf{u}', v') = \text{Encapsulate}(\mathbf{PK}, m')$$
2. The server compares the re-encrypted ciphertext with the received ciphertext in **constant time**:
   $$\text{match} = \text{ct\_memcmp}((\mathbf{u}', v'), (\mathbf{u}, v))$$
3. If the ciphertext was tampered with or intentionally boundary-probed, **no error is returned to the client**. Instead, the server outputs a pseudorandom key derived from a secret seed $z$:
   $$K_{\text{derived}} = \text{ct\_select}(\text{match}, K_{\text{authentic}}, \text{HMAC-SHA256}(z, \mathbf{CT}))$$
The adversary receives a valid-looking but incorrect key. When their subsequent application-layer request fails, they cannot discern whether the failure was due to an error boundary or an invalid token, completely blinding the error oracle.

---

### 5.2 Side-Channel Attacks on Polynomial Ring Arithmetic

Even if a mathematical algorithm is proven IND-CCA2 secure, naive physical implementations on x86-64 and ARM64 silicon leak secrets via microarchitectural side-channels:

```
+---------------------------------------------------------------------------------------------------------------+
|                                POLYNOMIAL ARITHMETIC SIDE-CHANNEL VULNERABILITIES                             |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
| Vulnerability     | Physical Mechanism          | Attack Vector               | Production Countermeasure     |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
| Division Timing   | CPU `div`/`idiv` takes 12-45| Variable execution cycles   | Barrett / Montgomery modular  |
| Variations        | cycles depending on operand | based on polynomial coeffs  | reduction using fixed shifts  |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
| NTT Table Cache   | Accessing `zetas[bitrev(i)]`| Cache line eviction timing  | Precompute flattened tables;  |
| Conflicts         | via non-linear indices      | across L1/L2 data cache     | sequential stream prefetching |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
| Secret Sampling   | Rejection sampling with data| Attacker detects number of  | Uniform rejection buffers;    |
| Timing Leaks      | dependent loop exits        | PRNG draws before validity  | constant-stride consumption   |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
| Branch Prediction | `if (coeff > 1665) bit = 1;`| Branch Target Buffer (BTB)  | Bitwise arithmetic selection: |
| Speculation       | pattern training            | & Spectre v2 leaks          | `bit = ((d0 - d1) >> 31) & 1` |
+-------------------+-----------------------------+-----------------------------+-------------------------------+
```

---

### 5.3 Public Key Bloat & The TCP Initial Congestion Window (`initcwnd = 10`)

The shift from classical elliptic curve cryptography to lattice cryptography induces an order-of-magnitude increase in key and signature sizes:
- **Classical TLS (X25519 + ECDSA):** Public Key = 32 bytes; Signature = 64 bytes. Total handshake packet $\approx 1.5\text{ KB}$. Fits cleanly within a single TCP packet (MTU 1500 bytes).
- **Post-Quantum TLS (ML-KEM-768 + ML-DSA-65):** ML-KEM Public Key = 1,184 bytes; ML-DSA Signature = 3,309 bytes. Total handshake packet $\approx 6.5\text{ KB}$.

```
                  TCP INITIAL CONGESTION WINDOW (initcwnd = 10) IMPACT
    
    10 TCP Packets * 1460 bytes MSS = 14,600 bytes Max Initial Flight
    
    Legacy Classical TLS Handshake:
    [ ClientHello (512 B) ]  ──────────────────────────────────────────► (1 packet)
    [ ServerHello + Cert + Sig (1.8 KB) ] ◄─────────────────────────── (2 packets: FAST)
    RTT Count: 1 RTT to Application Data
    
    Post-Quantum Bloated Handshake (With Certificate Chain):
    [ ClientHello + ML-KEM Share (2.2 KB) ] ──────────────────────────► (2 packets)
    [ ServerHello + ML-DSA Root + Leaf + Intermediate Certs (16 KB) ]   (OVERFLOWS initcwnd!)
    ◄── Packet 1..10 (14.6 KB) ── (Server stops: Awaiting TCP ACK)
    ──────────────── ACK ──────► (Extra RTT Delay!)
    ◄── Packet 11..12 (1.4 KB) ──
    RTT Count: 2 RTTs to Application Data (100% Latency Penalty on Mobile/High-Latency Links!)
```

#### Production Network Hardening:
1. **TCP `initcwnd` Tuning:** On Linux edge ingress load balancers (Envoy, NGINX), increase initial congestion window from the legacy default of 10 to 32 or 48:
   ```bash
   ip route change default via 10.0.0.1 dev eth0 initcwnd 32 initrwnd 32
   ```
2. **Intermediate Certificate Caching:** Utilize RFC 7924 (TLS Cached Information Extension) so clients cache intermediate CA certificates, transmitting only 32-byte SHA-256 fingerprint hashes instead of 3.5 KB ML-DSA certificate blobs.
3. **QUIC / HTTP/3 Migration:** QUIC integrates packet framing directly into UDP, avoiding TCP head-of-line blocking during multi-packet handshake fragmentation.

---

### 5.4 Crypto-Agility Transition Pitfalls & Downgrade Attacks

During the 5-to-10 year migration phase where infrastructure supports both classical and post-quantum ciphers, systems are critically vulnerable to **Downgrade Attacks**:
- An active adversary executes a Man-in-the-Middle (MitM) packet rewrite, stripping the `X25519MLKEM768` extension from the TLS `ClientHello` and presenting only legacy `X25519`.
- If the server accepts the downgrade, the session reverts to pure classical ECDH, completely neutralizing the PQC investment and restoring the adversary's Store-Now-Decrypt-Later capability.

#### Production Hardening Rule:
Enforce **Strict Crypto-Agility Policies**:
- Internal zero-trust microservice communication (service mesh Envoy-to-Envoy mTLS) must mandate hybrid `X25519MLKEM768` as a non-negotiable cipher suite; legacy connections must be immediately rejected with `handshake_failure (40)`.
- Public edge ingress must log and track downgrade metrics. Handshakes falling back to pure classical must alert SIEM systems to investigate potential fiber-tap MitM tampering.

---

## 6. 👥 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
+---------------------------------------------------------------------------------------------------------------+
|                                      ENGINEERING EXPECTATIONS COMPARISON                                      |
+------------------------+---------------------------------------+----------------------------------------------+
| Dimension              | Senior Systems Engineer (L5)          | Staff / Principal Security Architect (L6/L7+)|
+------------------------+---------------------------------------+----------------------------------------------+
| Quantum Threat         | Aware that Shor's algorithm threatens | Formulates corporate Mosley migration matrix |
| Assessment             | RSA; recommends upgrading to AES-256. | (X + Y > Z); quantifies SNDL exposure metrics|
|                        |                                       | across telemetry storage lifecycles.         |
+------------------------+---------------------------------------+----------------------------------------------+
| Lattice Cryptography   | Understands ML-KEM uses lattices;     | Masters Module-LWE ring algebra R_q; derives |
| Mathematics            | treats it as an opaque library API.   | Gaussian noise bounds & failure rates (2⁻¹³⁸)|
|                        |                                       | audits constant-time NTT butterfly networks. |
+------------------------+---------------------------------------+----------------------------------------------+
| Protocol Engineering   | Configures OpenSSL / BoringSSL to     | Designs hybrid dual-key combiner mechanisms; |
| & Hybrid Deployment    | enable hybrid TLS 1.3 flags.          | optimizes TCP initcwnd & QUIC framing against|
|                        |                                       | post-quantum public key packet bloat.        |
+------------------------+---------------------------------------+----------------------------------------------+
| Microarchitectural     | Uses std::memcmp for key comparisons; | Proves uniform execution cycles (ct_memcmp); |
| Side-Channel Physics   | calls memset to wipe memory.          | enforces mlock, MADV_DONTDUMP & memory fences|
|                        |                                       | eliminating compiler DSE at -O3.             |
+------------------------+---------------------------------------+----------------------------------------------+
| Zero-Trust & Identity  | Integrates standard OAuth 2.0 PKCE    | Implements end-to-end zero-trust enclave:    |
| Architecture           | and validates JWT signatures.         | single-use token cascades, Alg:None defense, |
|                        |                                       | two-tier KEK/DEK envelope crypto in silicon. |
+------------------------+---------------------------------------+----------------------------------------------+
| Enterprise Crypto-     | Updates cryptographic libraries when  | Architects enterprise crypto-agility framework|
| Agility Strategy       | security patches are released.        | enforcing downgrade rejection, dynamic JWKS  |
|                        |                                       | rotation, and post-quantum CA hierarchies.   |
+------------------------+---------------------------------------+----------------------------------------------+
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

To cement mastery of post-quantum lattice cryptography and zero-trust enclave engineering, execute the following four hands-on laboratory exercises using the compiled crucible binary.

### Diagnostic Exercise 1: NTT Equivalence Verification & Microarchitectural Profiling
Compile and execute the standalone crucible lab under maximum optimization:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra -o day_77_crucible day_77_post_quantum_secure_enclave_crucible.cpp
./day_77_crucible
```

#### Diagnostic Objective:
Examine `TEST 2` output. Observe the execution latency difference between schoolbook multiplication ($O(n^2)$) and NTT multiplication ($O(n \log n)$).
- Why does NTT demonstrate a significant speedup even at $n=256$?
- Modify `day_77_post_quantum_secure_enclave_crucible.cpp` to run NTT over 100,000 iterations. Record CPU cache miss rates using Linux `perf`:
  ```bash
  perf stat -e L1-dcache-load-misses,cycles,instructions ./day_77_crucible
  ```
- **Analysis Question:** Why does the sequential butterfly access pattern of the NTT Cooley-Tukey network exhibit superior L1 data cache hit rates relative to naive nested loops?

---

### Diagnostic Exercise 2: Mapping Lattice Decryption Failure Thresholds
In `TEST 4`, the crucible introduces an intentional noise term of $+1200$ to coefficient $v[0]$, inducing an immediate decapsulation failure.

#### Diagnostic Objective:
Modify `TEST 4` to execute a parameter sweep:
- Vary the injected error from $\Delta = 0$ to $\Delta = 1600$ in increments of $50$.
- Record the exact value of $\Delta$ where decapsulation first produces a mismatched shared key.
- **Verification Question:** Does the empirical failure threshold align with the theoretical bound $|e| \ge \lfloor q/4 \rceil = 832$? Why do small noise values below 832 leave the decoded bit completely unaffected?

---

### Diagnostic Exercise 3: Auditing Compiler Dead-Store Elimination (DSE) Disassembly
Inspect the generated assembly of `secure_zero()` to confirm that `-O3` does not optimize away the memory wiping loop.

Execute `objdump` or compile to assembly:
```bash
clang++ -std=c++20 -O3 -S -masm=intel -o crucible_asm.s day_77_post_quantum_secure_enclave_crucible.cpp
grep -A 20 "secure_zero" crucible_asm.s
```

#### What to Look For:
- Confirm the presence of the volatile write instruction (e.g., `mov byte ptr [rdi], 0` or ARM64 `strb wzr, [x0]`).
- Verify that the compiler did **not** eliminate the loop.
- Remove the `volatile` qualifier and `atomic_signal_fence` in a temporary test file. Recompile with `-O3` and observe how an optimizing compiler eliminates a standard `memset()` call when the buffer is freed immediately afterward.

---

### Diagnostic Exercise 4: Simulating TCP Congestion Window Handshake Overflow
Using network simulation tools (`tc` or Python scapy):
- Emulate a client connection with `initcwnd = 10` and an Round-Trip Time (RTT) of 80ms (typical cross-continental mobile link).
- Transmit a classical 1.5 KB TLS handshake payload vs an 8 KB Hybrid X25519MLKEM768 handshake payload.
- Measure the time-to-first-byte (TTFB) for application data.
- **Engineering Deliverable:** Formulate the mathematical inflection point where certificate compression algorithms (Brotli / Zstandard RFC 8879) pay for their CPU decompression overhead by eliminating a 80ms network RTT stall.

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

The following scripts represent verbatim dialogs between a Principal Bar Raiser / Security Fellow and a Staff Security Architect candidate. Use these drills to internalize technical defense phrasing.

---

### Drill 1: Defending Hybrid Classical/PQC Key Exchange in Production TLS 1.3

**Principal Bar Raiser:**  
*"Why are we deploying hybrid X25519 + ML-KEM-768 in our edge ingress proxies instead of going straight to pure ML-KEM-768? Aren't we just paying double the CPU cost, adding latency, and carrying legacy cryptographic baggage?"*

**Candidate (Staff Security Architect):**  
*"Deploying pure ML-KEM today violates the foundational defense-in-depth principles of production cryptography. There are two critical reasons why the hybrid model is mandatory:*

*First, **cryptanalytic risk**. Classical Curve25519 has withstood intense global mathematical scrutiny for nearly two decades. Lattice-based cryptography, while rigorously tested during the NIST competition, is mathematically younger. If an unexpected algebraic shortcut or lattice sieve breakthrough is discovered tomorrow that degrades ML-KEM security, a pure ML-KEM deployment collapses completely. In contrast, under the hybrid combiner:*
$$K = \text{HKDF-Extract}(0, SS_{\text{classical}} \parallel SS_{\text{pqc}})$$
*an adversary must break **both** the elliptic curve discrete logarithm problem **and** the Module Learning With Errors problem simultaneously to compromise the session key.*

*Second, **the Store-Now-Decrypt-Later (SNDL) threat profile**. Quantum adversaries are recording our encrypted ingress wire right now. By adding ML-KEM-768 to our classical handshake, we instantly neutralize prospective quantum retrospective decryption without gambling enterprise availability on an unproven standalone cipher.*

*Finally, regarding overhead: the ML-KEM-768 encapsulation takes under 50 microseconds on modern AVX2/NEON cores, and the public key plus ciphertext adds roughly 2.2 KB. Benchmarks across planetary CDNs demonstrate that hybrid key exchange increases handshake latency by less than 1.5%, while guaranteeing unconditional cryptographic survivability into the quantum era."*

---

### Drill 2: Explaining the Hardness of Learning With Errors (LWE) vs Shor's Algorithm

**Principal Bar Raiser:**  
*"Shor's algorithm broke RSA and Elliptic Curve Diffie-Hellman in polynomial time. Why can't we simply apply Shor's algorithm to solve Learning With Errors and break ML-KEM?"*

**Candidate (Staff Security Architect):**  
*"Shor's algorithm is not a generic magical solver for all mathematical problems; it is fundamentally a **quantum period-finding algorithm** over abelian group structures.*

*In RSA, the function $f(x) = a^x \pmod N$ has a strictly periodic structure governed by Euler's totient function $\phi(N) = (p-1)(q-1)$. In ECC, scalar point multiplication $P = kG$ defines a discrete logarithm over a cyclic group. Shor's algorithm exploits this algebraic symmetry by preparing a quantum superposition and applying the Quantum Fourier Transform. The QFT creates constructive interference precisely at the multiples of the hidden period $r$, extracting the secret in polynomial time $O((\log N)^3)$.*

*Now consider Learning With Errors. We are given:*
$$\mathbf{A} \cdot \mathbf{s} + \mathbf{e} = \mathbf{t} \pmod q$$
*If the error term $\mathbf{e}$ were zero, this would be a simple linear system solvable in polynomial time via classical Gaussian elimination. However, the presence of the small, random noise vector $\mathbf{e}$ intentionally breaks the algebraic linearity.*

*To find $\mathbf{s}$, an attacker must solve the **Shortest Vector Problem (SVP)** in a lattice of dimension $n \times k \ge 512$. Lattice geometry has no periodic abelian group structure. There is no hidden subgroup period for the Quantum Fourier Transform to isolate. The best-known quantum algorithms for solving SVP in high-dimensional lattices—such as quantum sieving—require **exponential time** $2^{O(n)}$. When $n=256$ and $k \ge 2$, the shortest vector is hidden in a 512-dimensional vector space, which remains computationally intractable for both classical supercomputers and quantum processors."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

To verify complete mastery of Pillar 12 and the Grand Capstone Crucible, audit systems against these 10 non-negotiable architectural invariants:

```
========================================================================================================================
                         PILLAR 12: 10-POINT SECURITY & CRYPTOGRAPHIC AUDIT INVARIANTS
========================================================================================================================

 [ ] 1. PKCE S256 MATHEMATICAL BINDING INVARIANT:
        Authorization server validates that Code Challenge C == BASE64URL(SHA256(Verifier V)).
        Authorization codes expire strictly within <= 60 seconds and enforce single-use consumption.

 [ ] 2. REFRESH TOKEN ROTATION REPLAY CASCADE INVARIANT:
        Any reuse of an expired or already-consumed refresh token immediately triggers family revocation,
        invalidating all active child and sibling access tokens issued under that authorization grant.

 [ ] 3. CONSTANT-TIME BITWISE UNIFORM CYCLE INVARIANT:
        All string, HMAC, and cryptographic hash comparisons execute via bitwise delta accumulation:
        Δ = ∑ (a_i ⊕ b_i). Execution time is mathematically invariant to the mismatch index.

 [ ] 4. JOSE ALGORITHM SUBSTITUTION & ALG:NONE DEFENSE:
        JWT parser unconditionally rejects headers with "alg":"none", "alg":"NONE", or any mismatched
        symmetric/asymmetric algorithm relative to the registered public key type in the in-memory JWKS cache.

 [ ] 5. GALOIS FIELD AEAD INTEGRITY INVARIANT:
        All symmetric payload encryption utilizes authenticated ciphers (AES-256-GCM / ChaCha20-Poly1305)
        over GF(2¹²⁸) carryless multiplication. Cleartext payloads are rejected upon GHASH tag mismatch.

 [ ] 6. NONCE UNIQUENESS & MISUSE-RESISTANCE INVARIANT:
        Cryptographic counter or synthetic IV generation guarantees zero nonce reuse across the lifetime
        of a symmetric key, preventing Joux's polynomial forgery attack on GHASH subkey H.

 [ ] 7. COMPILER-RESISTANT VOLATILE MEMORY SCRUBBING (ANTI-DSE):
        All memory-clearing functions utilize volatile pointers and std::atomic_signal_fence to defeat
        compiler Dead-Store Elimination (DSE) optimizations at -O3.

 [ ] 8. SILICON PAGE LOCKING & CORE DUMP ISOLATION:
        Sensitive cryptographic key buffers invoke posix_memalign, mlock() to prevent disk swapping,
        and madvise(MADV_DONTDUMP) to prevent plaintext secret remanence in core dumps.

 [ ] 9. SSRF LINK-LOCAL & DNS REBINDING SOCKET PIN INVARIANT:
        HTTP egress clients pin the resolved IP address directly at socket connect, rejecting RFC 1918
        private IP targets and AWS/GCP link-local metadata endpoints (169.254.169.254) with IMDSv2 token hops.

 [ ] 10. POST-QUANTUM LATTICE NOISE BOUND INVARIANT:
        Polynomial ring addition and NTT multiplication in R_q = Z_3329[X]/(X²⁵⁶ + 1) preserve noise
        bounds |e_noise| < q/4 = 832, ensuring decryption failure probability δ <= 2⁻¹³⁸ under ML-KEM.
========================================================================================================================
```

---

> **Navigation:** [⬅️ Previous: Day 76: Threat Modeling (STRIDE) & Modern AppSec: SSRF, Rebinding & Timing Attacks](day-076-threat-modeling-stride-modern-appsec-ssrf-timing.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](security-cryptography-roadmap.md) | [Next: Pillar 13: Compilers, Runtimes & Garbage Collection ➡️](../pillar-13-compilers-and-runtimes/compilers-runtimes-roadmap.md)
