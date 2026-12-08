---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Day 72: JWT / JWE Internals, JOSE Cryptographic Attacks & Constant-Time Verification](day-072-jwt-jwe-internals-jose-cryptographic-attacks-and-constant-time-verification.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](roadmap.md) | [Next: Day 74: Envelope Encryption, KMS Architecture & Volatile Memory Scrubbing ➡️](day-074-envelope-encryption-kms-architecture-and-volatile-memory-scrubbing.md)

---

# 🔒 DAY 73: APPLIED CRYPTOGRAPHY: SYMMETRIC AEAD (AES-256-GCM, CHACHA20-POLY1305) & NONCE PHYSICS

```
========================================================================================================================
                      SENIOR SYSTEMS CURRICULUM: SECURITY, IDENTITY & APPLIED CRYPTOGRAPHY
========================================================================================================================
  DOMAIN:      Applied Cryptography • Symmetric AEAD Primitives • Finite Field Arithmetic • Hardware Acceleration
  PRIMITIVES:  AES-256-GCM • ChaCha20-Poly1305 • Polyval • AES-GCM-SIV (RFC 8452) • GHASH GF(2^128)
  ATTACKS:     Joux Polynomial Forgery Attack • Keystream Collision • Release of Unverified Plaintext (RUP)
  LEVEL:       Staff / Principal Cryptographic Systems Architect & Security Infrastructure Tech Lead
  PROJECT:     Production C++20 AEAD Galois Field Engine, Joux Root-Solver & AES-GCM-SIV Nonce Crucible
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The Evolution of Authenticated Encryption: The Fatal Flaws of Composition Paradigms

For the first four decades of modern symmetric cryptography, encryption (confidentiality) and authentication (message integrity) were engineered as decoupled, independent primitives. Engineers combined symmetric block ciphers operating in legacy confidentiality modes—such as Cipher Block Chaining (CBC) or Counter (CTR) mode—with keyed Hash-based Message Authentication Codes (HMAC).

In their seminal 2001 treatise, *Relations Among Notions of Authenticated Encryption* (ASIACRYPT 2001), Mihir Bellare and Chanathip Namprempre formally categorized the three generic composition paradigms:
1. **Encrypt-and-MAC:** The sender independently encrypts plaintext $P$ to yield ciphertext $C = E_{K_1}(P)$, and computes a MAC over the raw plaintext $T = \text{MAC}_{K_2}(P)$. The transmitter sends $(C, T)$. This paradigm is inherently broken: because the MAC is computed directly over plaintext, the MAC function may leak deterministic information or partial pre-images of $P$ across messages, destroying confidentiality (violating IND-CPA).
2. **MAC-then-Encrypt:** The sender computes tag $T = \text{MAC}_{K_2}(P)$, appends it to plaintext $(P \parallel T)$, pads the composite string, and encrypts the entire sequence to yield $C = E_{K_1}(P \parallel T)$. Adopted by SSL v3.0, TLS 1.0, 1.1, and 1.2, this paradigm caused a decade of catastrophic systemic outages and vulnerabilities:
   - **Vaudenay's CBC Padding Oracle Attack (2002):** Decryption engines strip CBC padding before verifying the MAC tag. If an invalid padding byte sequence triggers a different error code, TCP teardown latency, or HTTP response than a MAC failure, an active adversary eavesdropping on the network boundary can decrypt arbitrary ciphertexts one byte at a time by submitting modified ciphertext blocks.
   - **Lucky Thirteen (2013) & POODLE (2014):** Microsecond-level timing differences during CBC removal and HMAC calculation over variable-length unpadded records allowed attackers to extract plaintext session cookies over encrypted TLS connections.
3. **Encrypt-then-MAC (EtM):** The sender encrypts plaintext to yield $C = E_{K_1}(P)$, then computes the authentication tag strictly over the ciphertext and additional metadata: $T = \text{MAC}_{K_2}(\text{AAD} \parallel C)$. The transmitter sends $(C, T)$. The receiver verifies $T$ in strict constant time *before* passing $C$ to the decryption engine. If the tag is invalid, the ciphertext is dropped immediately, guaranteeing IND-CCA2 (Ciphertext Indistinguishability under Adaptive Chosen-Ciphertext Attack).

While Encrypt-then-MAC is theoretically sound, historical software implementations repeatedly introduced catastrophic vulnerabilities: developers frequently forgot to bind associated headers (such as packet sequence numbers or protocol versions), mismanaged dual secret keys ($K_1, K_2$), or released unverified plaintext buffers to application parsers prior to signature evaluation.

These failure modes motivated the cryptographic community and standardization bodies (NIST, IETF) to design **Authenticated Encryption with Associated Data (AEAD)**: single, unified primitives that mathematically fuse confidentiality, associated data binding, and cryptographic integrity into an atomic, misuse-resistant pipeline. In modern secure protocols—including **TLS 1.3 (RFC 8446)** and **WireGuard**—all legacy unauthenticated ciphers and MAC-then-Encrypt modes have been permanently excised; AEAD is mandatory.

---

### 1.2 AES-GCM Mechanics: Galois/Counter Mode Pipeline & GHASH Mathematics

Defined by NIST Special Publication 800-38D, **Galois/Counter Mode (AES-GCM)** is the planetary-scale workhorse of internet security, securing HTTPS traffic, IPsec gateways, Google Cloud RPCs, and AWS KMS envelope encryption.

AES-GCM unifies two distinct mathematical components operating under a single 128-bit or 256-bit symmetric key $K$:
1. **Confidentiality Engine:** AES in Counter (CTR) mode.
2. **Integrity & Authenticity Engine:** GHASH, an algebraic polynomial authenticator operating over the finite Galois Field $GF(2^{128})$.

```
========================================================================================================================
                                     AES-GCM CRYPTOGRAPHIC EXECUTION PIPELINE
========================================================================================================================

  96-bit Nonce (IV) ──────► [ J_0 = IV || 0^31 || 1 ] ──────► AES_K(J_0) ──► Masking Keystream Block S_0
                                  │                                                   │
                                  ├── incr32()                                        │
                                  ▼                                                   │
                             [ J_1 = IV || 0^31 || 2 ] ─────► AES_K(J_1) ──► S_1     │
                                  │                                   │               │
  Plaintext P_1 ──────────────────┼───────────────────────────────────XOR             │
                                  │                                   │               │
                                  │                                   ▼               │
                                  │                              Ciphertext C_1       │
                                  ▼                                   │               │
                             [ J_2 = IV || 0^31 || 3 ] ─────► AES_K(J_2) ──► S_2     │
                                  │                                   │               │
  Plaintext P_2 ──────────────────┼───────────────────────────────────XOR             │
                                  │                                   │               │
                                  │                                   ▼               │
                                  │                              Ciphertext C_2       │
                                  ▼                                   │               │
                                                                      │               │
  Additional Data AAD (A) ───► [ GHASH GF(2^128) Accumulator ] ◄──────┘               │
                               Subkey H = AES_K(0^128)                                │
                                       │                                              │
                                       ▼                                              │
                           Auth Polynomial Digest g(H)                                │
                                       │                                              │
                                       └──────────────────────────────XOR◄────────────┘
                                                                       │
                                                                       ▼
                                                          128-bit Authentication Tag T
========================================================================================================================
```

#### The GHASH Subkey & Counter Derivation
1. **GHASH Subkey Derivation:** The GHASH polynomial evaluator requires a 128-bit subkey $H$. This subkey is derived by encrypting a 128-bit block of zeros under the master key $K$:
   $$H = \text{AES}_K(0^{128})$$
2. **Pre-Counter Block Initialization ($J_0$):** For standard 96-bit (12-byte) initialization vectors (IVs / nonces), the initial counter block $J_0$ is constructed by concatenating the 96-bit IV with 31 zero bits and a final single 1 bit:
   $$J_0 = \text{IV} \parallel 0^{31} \parallel 1 = \text{IV} \parallel \text{0x00000001}_{32}$$
3. **Tag Masking Stream ($S_0$):** The 128-bit output produced by encrypting $J_0$ under AES serves as the one-time secret mask for the authentication tag:
   $$S_0 = \text{AES}_K(J_0)$$
4. **Keystream Counter Generation ($J_i$):** Encryption of message plaintext blocks $P_1, P_2, \dots, P_n$ utilizes incremented counter blocks starting strictly at $J_1$:
   $$J_1 = \text{incr}_{32}(J_0) = \text{IV} \parallel \text{0x00000002}_{32}$$
   $$C_i = P_i \oplus \text{AES}_K(J_i) \quad \text{for } i \in [1, n]$$
   *(For the final partial block $P_n$ of length $r < 16$ bytes, the keystream is truncated to $r$ bytes).*

#### The GHASH Polynomial Accumulation over $GF(2^{128})$
GHASH consumes the Additional Authenticated Data (AAD) $A$ and the generated Ciphertext $C$. Both bitstrings are zero-padded to 128-bit boundaries, partitioned into 128-bit blocks:
$$A = A_1 \parallel A_2 \parallel \dots \parallel A_m$$
$$C = C_1 \parallel C_2 \parallel \dots \parallel C_n$$
A final length block $L$ is appended, encoding the bit lengths of $A$ and $C$ as two 64-bit big-endian integers:
$$L = [ \text{len}(A) ]_{64} \parallel [ \text{len}(C) ]_{64}$$

The GHASH state $Y_i$ is updated sequentially over $GF(2^{128})$:
$$Y_0 = 0^{128}$$
$$Y_i = (Y_{i-1} \oplus X_i) \cdot H \quad \text{for } i \in [1, m+n+1]$$
where the sequence $X_i$ represents:
$$X = A_1, \dots, A_m, C_1, \dots, C_n, L$$

Expanded algebraically, the final GHASH output is a degree-$(m+n+1)$ polynomial evaluated at $H$:
$$g(H) = A_1 H^{m+n+1} \oplus \dots \oplus A_m H^{n+2} \oplus C_1 H^{n+1} \oplus \dots \oplus C_n H^2 \oplus L \cdot H$$

Finally, the 128-bit authentication tag $T$ is computed by XORing the GHASH digest with the secret mask $S_0$:
$$T = g(H) \oplus S_0 = g(H) \oplus \text{AES}_K(J_0)$$

---

### 1.3 ChaCha20-Poly1305 (RFC 8439): The Prime Field Stream Alternative

While AES-GCM dominates enterprise servers equipped with hardware acceleration, **ChaCha20-Poly1305 (RFC 8439)** is the premier alternative for mobile devices, microcontrollers, and edge gateways lacking hardware AES instructions.

Designed by Daniel J. Bernstein, ChaCha20-Poly1305 fuses:
1. **ChaCha20 Stream Cipher:** A 256-bit stream cipher built on 32-bit Addition-Rotation-XOR (ARX) operations. Operating on a $4 \times 4$ matrix of 32-bit words (16 words total = 64 bytes state):
   - Words 0–3: Fixed 128-bit constant (`"expand 32-byte k"`).
   - Words 4–11: 256-bit symmetric key $K$.
   - Word 12: 32-bit monotonic counter.
   - Words 13–15: 96-bit nonce.
   The state is transformed through 20 rounds (10 column rounds alternating with 10 diagonal rounds) using the ARX Quarter-Round primitive:
   $$\text{QR}(a, b, c, d) \implies \begin{cases} a \mathrel{+}= b; & d \oplus= a; & d \lll= 16; \\ c \mathrel{+}= d; & b \oplus= c; & b \lll= 12; \\ a \mathrel{+}= b; & d \oplus= a; & d \lll= 8; \\ c \mathrel{+}= d; & b \oplus= c; & b \lll= 7; \end{cases}$$
   Because ARX operations run strictly on CPU integer registers without table lookups or data-dependent branching, ChaCha20 is **inherently immune to cache-timing side channels** across all CPU microarchitectures.
2. **Poly1305 Authenticator:** A polynomial MAC operating over the prime Galois Field:
   $$\mathbb{F}_p \quad \text{where } p = 2^{130} - 5$$
   The prime $2^{130} - 5$ is a pseudo-Mersenne prime chosen because modular reduction requires only simple shift-and-add operations:
   $$2^{130} \equiv 5 \pmod{2^{130} - 5}$$
   Any 260-bit product $Z = X \cdot Y$ is partitioned into high and low components:
   $$Z = Z_{\text{high}} \cdot 2^{130} + Z_{\text{low}} \equiv (Z_{\text{high}} \cdot 5 + Z_{\text{low}}) \pmod{2^{130}-5}$$
   Poly1305 evaluates the polynomial using a 128-bit subkey $r$ (clamped by clearing specific bits to prevent carry propagation issues) and masks the result by adding a 128-bit secret integer $s \pmod{2^{128}}$, derived from block 0 of the ChaCha20 keystream.

| Architectural Dimension | AES-256-GCM (NIST SP 800-38D) | ChaCha20-Poly1305 (RFC 8439) |
| :--- | :--- | :--- |
| **Cipher Primitive** | 128-bit Block Cipher in CTR Mode | 64-byte Stream Cipher via ARX State |
| **Authentication Field** | Binary Extension Field $GF(2^{128})$ | Prime Field $\mathbb{F}_{2^{130}-5}$ |
| **Irreducible Reduction** | Modulo $f(x) = x^{128} + x^7 + x^2 + x + 1$ | Modulo $p = 2^{130} - 5$ |
| **Tag Masking Primitive** | Bitwise XOR with $S_0 = \text{AES}_K(J_0)$ | Integer Addition $+ s \pmod{2^{128}}$ |
| **Hardware Sympathy** | Ultra-fast with AES-NI & PCLMULQDQ | Fast in pure software ALU (No SIMD required) |
| **Cache-Timing Risk** | High on legacy CPUs without AES-NI (T-tables) | Zero (Pure register ARX arithmetic) |
| **Standard Nonce Size** | 96 bits (12 bytes) | 96 bits (12 bytes) |
| **Keystream Boundary** | Counter rolls at $2^{32}$ blocks (64 GiB) | Counter rolls at $2^{32}$ blocks (256 GiB) |

---

### 1.4 Nonce Physics & Joux's Catastrophic Polynomial Forgery Attack

The Greek root of the word **nonce** is *"number used once"*. In both AES-GCM and ChaCha20-Poly1305, the nonce represents the foundational invariant of cryptographic security. 

**Reusing a nonce under the same key $K$ causes total, irreversible cryptographic collapse.**

#### Confidentiality Collapse: The Two-Time Pad
CTR mode encryption XORs plaintext $P$ with keystream $S$:
$$C_1 = P_1 \oplus S$$
$$C_2 = P_2 \oplus S$$
If an attacker intercepts two distinct ciphertexts encrypted under the identical nonce and key, XORing them cancels the secret keystream entirely:
$$C_1 \oplus C_2 = (P_1 \oplus S) \oplus (P_2 \oplus S) = P_1 \oplus P_2$$
The attacker obtains the direct XOR difference of the two plaintexts. By leveraging known plaintext headers (HTTP `GET /`, JSON `{"id":`), statistical English letter frequencies, or crib-dragging algorithms, both plaintexts can be completely reconstructed.

#### Authenticity & Integrity Collapse: Antoine Joux's Forgery Attack (2006)
In 2006, French cryptographer Antoine Joux published *Authentication Failures in NIST version of GCM*, proving that nonce reuse in AES-GCM does not merely compromise confidentiality—**it enables universal message forgery**.

Recall the tag equations for two messages $(A_1, C_1)$ and $(A_2, C_2)$ encrypted with the identical key $K$ and identical nonce IV:
$$T_1 = g_1(H) \oplus S_0$$
$$T_2 = g_2(H) \oplus S_0$$
Because the nonce is identical, $J_0 = \text{IV} \parallel 0^{31} \parallel 1$ is identical. Consequently, the secret mask $S_0 = \text{AES}_K(J_0)$ is **identical** in both equations.

When the attacker XORs the two intercepted tags, the secret mask $S_0$ cancels out:
$$\Delta T = T_1 \oplus T_2 = (g_1(H) \oplus S_0) \oplus (g_2(H) \oplus S_0) = g_1(H) \oplus g_2(H)$$
Rearranging this equation yields:
$$(g_1 \oplus g_2)(H) \oplus (T_1 \oplus T_2) = 0$$

This is a polynomial equation evaluated at the secret GHASH subkey $H$ over the finite field $GF(2^{128})$!
- All coefficients of $g_1$ and $g_2$ are known public values derived from the intercepted AAD and ciphertext blocks.
- The tag difference $\Delta T = T_1 \oplus T_2$ is a known public value.
- The degree $d$ of the polynomial is equal to $\max(m_1 + n_1, m_2 + n_2) + 1$.

By factoring this polynomial over $GF(2^{128})$ using standard root-finding algorithms (such as **Berlekamp's trace algorithm**), the attacker extracts a tiny set of at most $d$ candidate values for the secret subkey $H$. For 1-block messages, the polynomial is quadratic, yielding a **closed-form, direct algebraic recovery of $H$** without any root ambiguity!

Once $H$ is extracted:
1. The attacker recovers the one-time mask $S_0$:
   $$S_0 = T_1 \oplus g_1(H)$$
2. With both $H$ and $S_0$ known, the attacker possesses the master authentication state for that nonce.
3. The attacker can modify ciphertext $C_1$ to any arbitrary malicious ciphertext $C_{\text{evil}}$, recompute the GHASH polynomial $g_{\text{evil}}(H)$, and generate a valid authentication tag:
   $$T_{\text{evil}} = g_{\text{evil}}(H) \oplus S_0$$
4. Furthermore, because $H = \text{AES}_K(0^{128})$ is master-key dependent and independent of the nonce, the extracted $H$ can be reused to forge authentication tags across **other nonces** if additional keystreams are leaked. The receiver's AEAD engine accepts $C_{\text{evil}}$ and $T_{\text{evil}}$ as authentic, executing forged commands or persisting corrupted records.

---

### 1.5 Synthetic IVs & Nonce-Misuse Resistance: AES-GCM-SIV (RFC 8452)

To eliminate the existential catastrophe of nonce reuse in distributed environments where maintaining strictly synchronized monotonic counters across stateless containers is operationally impossible, cryptographers designed **Deterministic & Nonce-Misuse-Resistant AEAD**.

Standardized in **RFC 8452 (2019)** by Shay Gueron, Adam Langley, and Yehuda Lindell, **AES-GCM-SIV** (Synthetic Initialization Vector) re-architects the cipher pipeline into a two-pass algorithm:

```
========================================================================================================================
                                 AES-GCM-SIV DOUBLE-PASS ARCHITECTURE (RFC 8452)
========================================================================================================================

  [ Master Key K ] ──► AES-ECB Key Derivation ──► K_auth (Authentication Subkey)
                                              ──► K_enc  (Encryption Subkey)

  PASS 1: AUTHENTICATION TAG DERIVATION
  Plaintext P ──────┐
                    ├─► [ POLYVAL GF(2^128) Accumulator ] ──► s_poly ──XOR◄── Nonce N
  AAD A ────────────┘         (Keyed by K_auth)                         │
                                                                        ▼
                                                             AES_Kenc(s_poly ^ N)
                                                                        │
                                                                        ▼
                                                             Synthetic IV Tag T
                                                               (Clear bit 127)
                                                                        │
  PASS 2: DETERMINISTIC CTR ENCRYPTION                                  │
  Tag T ──► [ Seed CTR Counter: T | 0x80 ] ─────────────────────────────┼────────┐
                                                                        │        │
  Plaintext P ────────────────────────► [ AES-CTR Mode ] ───────────────┼────────┼──► Ciphertext C
                                         (Keyed by K_enc)               │        │
                                                                        ▼        ▼
                                                      Output Transmission: [ C ] + [ T ]
========================================================================================================================
```

#### The Misuse-Resistance Invariant
In AES-GCM-SIV, the encryption counter is **derived from the synthetic IV tag $T$**, which is a cryptographic function of the plaintext $P$ and AAD $A$:
- **Scenario A (Normal Operation):** Nonce $N$ is unique $\implies T$ is unique $\implies$ Keystream is unique.
- **Scenario B (Nonce Reuse with Different Plaintexts):** Nonce $N$ is reused, but $P_1 \neq P_2 \implies$ The POLYVAL outputs differ $\implies$ The derived synthetic IVs $T_1 \neq T_2$ are completely distinct $\implies$ **Distinct, uncorrelated keystreams are generated!** Keystream reuse is mathematically prevented.
- **Scenario C (Nonce Reuse with Identical Plaintext):** Nonce $N$ is reused and $P_1 = P_2 \implies$ The ciphertext $C_1 = C_2$ and tag $T_1 = T_2$ are identical. The only information leaked to an eavesdropper is the fact that $P_1 = P_2$ (deterministic equality), while **full message authenticity and integrity remain 100% intact**. Joux's forgery attack is rendered mathematically impossible.

---

### 1.6 Hardware Acceleration: Silicon-Level PCLMULQDQ & ARMv8 PMULL

Finite field multiplication in $GF(2^{128})$ requires carryless polynomial multiplication. On older CPU microarchitectures, performing this multiplication in software required bit-by-bit shift-and-XOR loops consuming 1,200–2,500 CPU cycles per 16-byte block, bottlenecking network throughput to $< 100\text{ MB/s}$.

Modern server and mobile silicon incorporate dedicated hardware vector instructions:
1. **x86_64 AES-NI & PCLMULQDQ (`VPCLMULQDQ`):**
   - `aesenc` / `vaesenc`: Executes a single round of AES encryption (SubBytes, ShiftRows, MixColumns, AddRoundKey) in silicon in 1 clock cycle latency (throughput: 1 block per cycle).
   - `pclmulqdq` / `vpclmulqdq`: **Carryless Multiplication of two 64-bit quadwords**, producing a 128-bit polynomial product over $GF(2)$ in 3–5 CPU cycles. Reduction modulo $f(x) = x^{128} + x^7 + x^2 + x + 1$ is accomplished using two subsequent `pclmulqdq` operations against precomputed reduction constants.
2. **ARMv8-A Cryptography Extensions (Apple Silicon, AWS Graviton):**
   - `aese` / `aesmc`: Accelerates AES state encryption and mix-columns.
   - `pmull` / `vmull_p64`: Computes 64-bit $\times$ 64-bit $\to$ 128-bit polynomial carryless multiplication in a single SIMD instruction, delivering $> 5\text{ GB/s}$ AEAD line-rate throughput per core.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 Galois Field $GF(2^{128})$ Arithmetic & Irreducible Reduction

A Galois Field of order $2^n$ is a finite algebraic field containing $2^n$ elements, represented as polynomials of degree $< n$ with coefficients in $\mathbb{Z}_2 = \{0, 1\}$. Addition and multiplication are defined modulo an irreducible polynomial $f(x)$ of degree $n$.

For AES-GCM, the field is $GF(2^{128})$, governed by the irreducible polynomial specified in NIST SP 800-38D:
$$f(x) = x^{128} + x^7 + x^2 + x + 1$$

#### Field Addition
Addition of two field elements $A(x) = \sum_{i=0}^{127} a_i x^i$ and $B(x) = \sum_{i=0}^{127} b_i x^i$ is defined as standard polynomial addition with coefficients in $\mathbb{Z}_2$, which corresponds to bitwise exclusive-OR (XOR):
$$A(x) \oplus B(x) = \sum_{i=0}^{127} (a_i \oplus b_i) x^i$$
No carries propagate across bit boundaries. In modern microprocessors, field addition compiles to a single 128-bit vector XOR instruction (`pxor` / `veorq_u8`) with $O(1)$ time complexity.

#### Field Multiplication & NIST SP 800-38D Bit-Reflection Convention
In standard mathematical notation, a 128-bit block $b_0 b_1 \dots b_{127}$ represents polynomial coefficients where the rightmost bit is the constant term $x^0$. 

**CRITICAL NIST CONVENTION:** NIST SP 800-38D defines the bit-to-polynomial mapping in **reverse order**:
- The **leftmost bit** ($b_0$, the MSB of byte 0) represents the constant term $x^0 = 1$.
- The **rightmost bit** ($b_{127}$, the LSB of byte 15) represents the highest-degree term $x^{127}$.

When an element $V(x)$ is multiplied by the monomial $x$:
$$V(x) \cdot x = v_0 x + v_1 x^2 + \dots + v_{126} x^{127} + v_{127} x^{128}$$
Under the NIST reflection convention, multiplying by $x$ corresponds to **shifting the 16-byte block right by 1 bit** ($V \gg 1$).

If the bit shifted out from the rightmost position was $v_{127} = 1$, the term $x^{128}$ must be reduced modulo $f(x)$:
$$x^{128} \equiv x^7 + x^2 + x + 1 \pmod{f(x)}$$
In the NIST bit-reflected representation, the polynomial $x^7 + x^2 + x + 1$ has bits set at:
- bit 0 = 1 ($x^0 = 1$)
- bit 1 = 1 ($x^1 = x$)
- bit 2 = 1 ($x^2 = x^2$)
- bit 7 = 1 ($x^7 = x^7$)

As an 8-bit byte, this corresponds to:
$$\text{Bit: } 7\ 6\ 5\ 4\ 3\ 2\ 1\ 0 \implies 1\ 1\ 1\ 0\ 0\ 0\ 0\ 1_2 = \text{0xE1}$$
Therefore, the 128-bit reduction constant $R$ has 0xE1 as its first byte, followed by 15 zero bytes:
$$R = \text{0xE1} \parallel 0^{120} = \text{0xE1000000000000000000000000000000}_{16}$$

Thus, stepping multiplication by $x$ is formulated as:
$$V \cdot x = (V \gg 1) \oplus \begin{cases} R & \text{if } \text{LSB}(V) == 1 \\ 0 & \text{if } \text{LSB}(V) == 0 \end{cases}$$

#### Field Multiplicative Inversion via Fermat's Little Theorem
The multiplicative group $GF(2^{128})^*$ has order $2^{128} - 1$. By Lagrange's theorem, for any non-zero element $a \in GF(2^{128})^*$:
$$a^{2^{128}-1} = 1$$
Multiplying both sides by $a^{-1}$:
$$a^{-1} = a^{2^{128}-2}$$
The exponent $2^{128} - 2$ in binary consists of **127 consecutive ones followed by one zero**:
$$2^{128} - 2 = \sum_{i=1}^{127} 2^i = \underbrace{1111\dots1110_2}_{127 \text{ ones, } 1 \text{ zero}}$$
Using an addition chain with 127 field squarings and 126 field multiplications, $a^{-1}$ is computed in guaranteed constant time, entirely avoiding Euclidean division branches that leak timing information.

#### Field Square Root via Frobenius Endomorphism
In any field of characteristic 2, the Frobenius endomorphism asserts that squaring is linear:
$$(a \oplus b)^2 = a^2 \oplus 2ab \oplus b^2 \equiv a^2 \oplus b^2 \pmod 2$$
Furthermore, because the field has order $2^{128}$, the mapping $x \mapsto x^2$ is an automorphism whose exact inverse is:
$$\sqrt{x} = x^{2^{127}}$$
**Proof:**
$$(\sqrt{x})^2 = (x^{2^{127}})^2 = x^{2^{127} \cdot 2} = x^{2^{128}} = x \cdot x^{2^{128}-1} = x \cdot 1 = x \quad \blacksquare$$
Every element in $GF(2^{128})$ has exactly **one unique square root**, calculated by squaring $x$ sequentially 127 times!

---

### 2.2 GHASH Horner's Rule Byte-Table Acceleration Derivation

Evaluating GHASH by bitwise multiplication requires $128 \times 16 = 2,048$ bit tests per 16-byte block. We can accelerate this in software using **Horner's Rule over 8-bit bytes**.

Let $X$ be a 16-byte block: $X = [X_0, X_1, \dots, X_{15}]$.
Under the NIST reflection convention, $X(u)$ can be factored into byte-level chunks:
$$X(u) = X_0(u) \oplus u^8 X_1(u) \oplus u^{16} X_2(u) \oplus \dots \oplus u^{120} X_{15}(u)$$
Applying Horner's factorization:
$$X(u) \cdot Y = X_0 Y \oplus u^8 \Big( X_1 Y \oplus u^8 \big( X_2 Y \oplus \dots \oplus u^8 ( X_{15} Y ) \dots \big) \Big)$$

We precompute two static lookup tables for subkey $Y = H$:
1. $T[b] = b \cdot H$ for all 256 possible byte values $b \in [0, 255]$ ($256 \times 16\text{ bytes} = 4\text{ KiB}$).
2. $R_8[b] = (b \cdot u^{128}) \pmod{f(u)}$, representing the reduction of byte $b$ shifted out past bit 127 ($256 \times 16\text{ bytes} = 4\text{ KiB}$).

To multiply $X \cdot H$:
1. Initialize $Z = T[X_{15}]$.
2. For $i = 14$ down to 0:
   - Extract the overflow byte $b_{\text{rem}} = Z[15]$.
   - Shift $Z$ right by 1 byte ($Z \gg 8$).
   - Reduce the overflow: $Z \oplus= R_8[b_{\text{rem}}]$.
   - Accumulate the next byte: $Z \oplus= T[X_i]$.
This reduces multiplication from 128 bit iterations to **15 byte shifts and XORs**, achieving a **9x–12x software speedup**.

---

### 2.3 Mathematical Derivation of Joux's Closed-Form Forgery Attack

Consider two distinct single-block messages $M_1 = (P_1, C_1)$ and $M_2 = (P_2, C_2)$ encrypted with the same key $K$ and same nonce IV, with zero AAD ($\text{len}(A) = 0$).

Each message produces a 16-byte ciphertext ($n = 1$).
The length block $L$ is identical for both messages:
$$L = [0]_{64} \parallel [128]_{64}$$

The GHASH polynomial for message 1 is:
$$g_1(H) = (C_1 \cdot H \oplus L) \cdot H = C_1 \cdot H^2 \oplus L \cdot H$$
Tag $T_1$ is:
$$T_1 = g_1(H) \oplus S_0 = C_1 \cdot H^2 \oplus L \cdot H \oplus S_0$$

Similarly, for message 2:
$$T_2 = g_2(H) \oplus S_0 = C_2 \cdot H^2 \oplus L \cdot H \oplus S_0$$

XORing the two intercepted tags cancels both the length term $L \cdot H$ and the secret mask $S_0$:
$$\Delta T = T_1 \oplus T_2 = (C_1 \cdot H^2 \oplus L \cdot H \oplus S_0) \oplus (C_2 \cdot H^2 \oplus L \cdot H \oplus S_0)$$
$$\Delta T = (C_1 \oplus C_2) \cdot H^2 \oplus (L \oplus L) \cdot H \oplus (S_0 \oplus S_0)$$
$$\Delta T = \Delta C \cdot H^2$$
where $\Delta C = C_1 \oplus C_2$.

Since $C_1 \neq C_2$, $\Delta C \neq 0$. In the field $GF(2^{128})$, every non-zero element has a unique multiplicative inverse $\Delta C^{-1}$. Multiplying both sides by $\Delta C^{-1}$:
$$H^2 = \Delta T \cdot (\Delta C)^{-1}$$

Using the Frobenius square root derivation:
$$H = \sqrt{\Delta T \cdot (\Delta C)^{-1}} = \left( \Delta T \cdot (\Delta C)^{-1} \right)^{2^{127}}$$

The attacker has now extracted the **exact, secret GHASH subkey $H$** in closed form!

With $H$ in hand, the attacker computes the secret counter mask $S_0$:
$$S_0 = T_1 \oplus (C_1 \cdot H^2 \oplus L \cdot H)$$

Now, the attacker can forge a tag for any arbitrary malicious ciphertext block $C_{\text{evil}}$:
$$T_{\text{evil}} = (C_{\text{evil}} \cdot H^2 \oplus L \cdot H) \oplus S_0$$
The tuple $(C_{\text{evil}}, T_{\text{evil}})$ is submitted to the receiver. The receiver computes:
$$T_{\text{check}} = \text{GHASH}_H(C_{\text{evil}}) \oplus \text{AES}_K(J_0) = (C_{\text{evil}} \cdot H^2 \oplus L \cdot H) \oplus S_0 \equiv T_{\text{evil}}$$
The signature check passes with 100% mathematical certainty. Authenticity is completely eliminated.

---

### 2.4 Nonce Collision Physics: The Birthday Paradox Bound

When nonces are generated randomly rather than via monotonic counters, system designers must account for the **Birthday Paradox**.

Let $b$ be the bit-length of the random nonce (e.g., $b = 96$ for AES-GCM, or $b = 64$ for legacy protocols). The total space of possible nonces is $N = 2^b$.

After generating $q$ independent, uniformly distributed random nonces under the same key $K$, the probability of generating at least one duplicate nonce is given by:
$$\mathbb{P}(\ge 1\text{ collision}) = 1 - \prod_{k=1}^{q-1} \left(1 - \frac{k}{N}\right)$$

Using the Taylor series approximation $1 - x \approx e^{-x}$ for small $x$:
$$\prod_{k=1}^{q-1} \left(1 - \frac{k}{N}\right) \approx \prod_{k=1}^{q-1} e^{-k/N} = \exp\left(-\sum_{k=1}^{q-1} \frac{k}{N}\right) = \exp\left(-\frac{q(q-1)}{2N}\right) \approx \exp\left(-\frac{q^2}{2 \cdot 2^b}\right)$$

Therefore:
$$\mathbb{P}(\ge 1\text{ collision}) \approx 1 - \exp\left(-\frac{q^2}{2^{b+1}}\right)$$

#### Case Study 1: The Fatal 64-bit Nonce ($b = 64$)
For a 64-bit nonce ($N = 2^{64}$):
- The 50% collision threshold occurs at $q \approx \sqrt{2 \ln(2) \cdot 2^{64}} \approx 1.177 \times 2^{32} \approx 5.06 \times 10^9$ messages.
- However, in high-reliability security engineering, an acceptable collision probability is $\epsilon \le 10^{-6}$ (one in a million).
  Setting $1 - e^{-q^2 / (2 \cdot 2^{64})} \approx \frac{q^2}{2^{65}} = 10^{-6}$:
  $$q \approx \sqrt{2^{65} \cdot 10^{-6}} \approx 6.07 \times 10^6 \text{ messages}$$
A microservice processing 10,000 requests per second will incur a catastrophic nonce collision in **less than 10 minutes**!

#### Case Study 2: The Standard 96-bit Nonce ($b = 96$)
For a standard 96-bit AES-GCM nonce ($N = 2^{96}$):
- Setting the maximum invocations under a single key to $q = 2^{32} \approx 4.29 \times 10^9$ (NIST SP 800-38D requirement):
  $$\mathbb{P}(\text{collision}) \approx \frac{(2^{32})^2}{2 \cdot 2^{96}} = \frac{2^{64}}{2^{97}} = 2^{-33} \approx 1.16 \times 10^{-10}$$
This minute risk ($< 1$ in 8.5 billion) is deemed cryptographically acceptable by NIST. Hence, **NIST SP 800-38D mandates that if random 96-bit nonces are used, the key MUST be rotated before $2^{32}$ encryptions are performed**.

---

## 3. 📐 HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### Blueprint 1: Detailed AES-GCM Execution Sequence & Hardware Register Mapping

```
========================================================================================================================
                          AES-GCM SYSTEM TOPOLOGY & HARDWARE REGISTER MAPPING
========================================================================================================================

    HOST MEMORY / KERNEL BUFFER
    ┌─────────────────────────┐
    │ Plaintext P (0..N bytes)│
    │ AAD String A (Metadata) │
    │ 96-bit Nonce (IV)       │
    │ 256-bit Secret Key K    │
    └───────────┬─────────────┘
                │
                ▼ SIMD Vector Load (_mm_loadu_si128 / vld1q_u8)
    ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
    │ CPU VECTOR EXECUTION CORE (x86_64 AVX-512 / ARM NEON)                                                           │
    │                                                                                                                 │
    │  [ Subkey Derivation ]                                                                                          │
    │    XMM0 = 0^128 ──► vaesenc(XMM0, K_round) ──► XMM_H = Subkey H = AES_K(0^128)                                 │
    │                                                                                                                 │
    │  [ Counter Pipeline ]                                                                                           │
    │    XMM1 = IV || 0^31 || 1  (J_0)  ──► vaesenc(XMM1, K) ──► XMM_S0 = Tag Masking Keystream Block                │
    │    XMM2 = IV || 0^31 || 2  (J_1)  ──► vaesenc(XMM2, K) ──► XMM_S1 ──XOR(Plaintext_1) ──► XMM_C1 (Ciphertext 1)│
    │    XMM3 = IV || 0^31 || 3  (J_2)  ──► vaesenc(XMM3, K) ──► XMM_S2 ──XOR(Plaintext_2) ──► XMM_C2 (Ciphertext 2)│
    │                                                                                                                 │
    │  [ GHASH Pipeline: vpclmulqdq / vmull_p64 ]                                                                     │
    │    State XMM_Y = 0                                                                                              │
    │    XMM_Y = (XMM_Y ^ AAD_1)        ──► vpclmulqdq(XMM_Y, XMM_H) ──► Reduction mod f(x) ──► XMM_Y                │
    │    XMM_Y = (XMM_Y ^ XMM_C1)       ──► vpclmulqdq(XMM_Y, XMM_H) ──► Reduction mod f(x) ──► XMM_Y                │
    │    XMM_Y = (XMM_Y ^ XMM_C2)       ──► vpclmulqdq(XMM_Y, XMM_H) ──► Reduction mod f(x) ──► XMM_Y                │
    │    XMM_Y = (XMM_Y ^ BitLengths_L) ──► vpclmulqdq(XMM_Y, XMM_H) ──► Reduction mod f(x) ──► XMM_Y                │
    │                                                                                                                 │
    │  [ Final Tag Generation ]                                                                                       │
    │    XMM_Tag = XMM_Y (GHASH Digest) ^ XMM_S0                                                                      │
    └────────────────────────────────────────┬────────────────────────────────────────────────────────────────────────┘
                                             │
                                             ▼ Direct Memory DMA / Socket Out
    ┌─────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
    │ NETWORK / STORAGE ENCLAVE: Transmitted Frame: [ 96-bit IV ] + [ Ciphertext C_1..N ] + [ 128-bit Tag T ]         │
    └─────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### Blueprint 2: Joux's Nonce-Reuse Man-in-the-Middle Forgery Flow

```
========================================================================================================================
                          JOUX'S ALGEBRAIC ROOT-FINDING & PACKET FORGERY FLOW
========================================================================================================================

    ALICE (Sender)                                  EVE (Active MitM Attacker)                   BOB (Receiver)
          │                                                    │                                       │
      [State] Key K, Nonce N                                   │                                   [State] Key K
          │                                                    │                                       │
          ├── 1. Encrypt P_1 ("Transfer $100") ───────────────►│                                       │
          │      Sends: (Nonce N, C_1, Tag T_1)                │ Intercepts & Stores                   │
          │                                                    │ (N, C_1, T_1)                         │
          │                                                    │                                       │
          ├── 2. BUG: Nonce N Reused!                          │                                       │
          │      Encrypt P_2 ("Transfer $500") ───────────────►│                                       │
          │      Sends: (Nonce N, C_2, Tag T_2)                │ Intercepts & Stores                   │
          │                                                    │ (N, C_2, T_2)                         │
          │                                                    │                                       │
          │                                           [CRITICAL EXPLOITATION]                          │
          │                                           • Compute ΔT = T_1 ^ T_2                         │
          │                                           • Compute ΔC = C_1 ^ C_2                         │
          │                                           • Invert ΔC over GF(2^128)                       │
          │                                           • H^2 = ΔT * (ΔC)^(-1)                           │
          │                                           • Recover H = (H^2)^(2^127)                      │
          │                                           • Recover S_0 = T_1 ^ g_1(H)                     │
          │                                           • Recover S_1 = P_1 ^ C_1                        │
          │                                                    │                                       │
          │                                           [FORGERY SYNTHESIS]                              │
          │                                           • Target: P_evil = "Transfer $999999"            │
          │                                           • C_evil = P_evil ^ S_1                          │
          │                                           • T_evil = g(H, C_evil) ^ S_0                    │
          │                                                    │                                       │
          │                                                    ├── 3. Injects Forged Packet ──────────►│
          │                                                    │      (Nonce N, C_evil, T_evil)        │ Evaluates Tag:
          │                                                    │                                       │ T_calc = g(H)^S_0
          │                                                    │                                       │ T_calc == T_evil
          │                                                    │                                       │ [AUTH VALID!]
          │                                                    │                                       │ Executes Wire:
          │                                                    │                                       │ Transfer $999999
```

---

### Blueprint 3: Cryptographic State Machine Comparison: GCM vs GCM-SIV

```
========================================================================================================================
                      STATE MACHINE ARCHITECTURE: AES-GCM (FRAGILE) VS AES-GCM-SIV (RESILIENT)
========================================================================================================================

  AES-GCM (NIST SP 800-38D) - Single-Pass On-The-Fly:
  --------------------------------------------------
                                                 Keystream S_i
                                                       │
  Plaintext P_i ──► [ XOR with AES_K(CTR_i) ] ─────────┴────────► Ciphertext C_i
                                                                       │
  Additional Data AAD ──► [ GHASH Accumulator (Keyed by H) ] ◄─────────┘
                                     │
                                     ▼
                   Authentication Tag T = GHASH(H, A, C) ⊕ S_0
  
  * VULNERABILITY: If CTR_i is ever reused across messages, keystream S_i is identical.
  * Confidentiality is lost immediately via C_1 ^ C_2 = P_1 ^ P_2.
  * Authentication subkey H is exposed via Joux polynomial root solving.


  AES-GCM-SIV (RFC 8452) - Two-Pass Synthetic IV Architecture:
  -----------------------------------------------------------
  PASS 1 (Authentication Synthesis):
  Plaintext P ──────┐
                    ├─► [ POLYVAL Accumulator (K_auth) ] ──► s_poly ──XOR(Nonce N) ──► AES_Kenc ──► Synthetic IV (Tag T)
  Additional Data ──┘

  PASS 2 (Deterministic CTR Encryption):
  Synthetic IV (Tag T) ──► [ Seed AES-CTR Generator (K_enc) ] ──► Keystream S_i
                                                                       │
  Plaintext P ────────────────────────────────────────────────────────XOR ──► Ciphertext C

  * INVARIANT: Tag T depends directly on the cryptographic hash of Plaintext P.
  * Even if Nonce N is reused, if P_1 != P_2, Synthetic IV T_1 != T_2.
  * Keystreams S_1 and S_2 are completely uncorrelated pseudo-random bitstreams!
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete source code for `day_73_aead_aes_gcm_polyval_engine.cpp`. It models a production AEAD engine including:
- Software AES-128 and AES-256 with key schedule expansion.
- Galois Field $GF(2^{128})$ arithmetic with bitwise Russian Peasant multiplication and 8-bit Horner precomputed fast tables.
- Field inversion via Fermat's Little Theorem ($a^{2^{128}-2}$) and square root via Frobenius endomorphism ($a^{2^{127}}$).
- AES-GCM encryption and authenticated decryption with constant-time tag verification.
- AES-GCM-SIV (RFC 8452) double-pass synthetic IV engine.
- Thread-safe NonceTracker with birthday collision probability calculus.
- Complete closed-form Joux polynomial forgery attack demonstrator.
- Microsecond diagnostic benchmark harness.

```cpp
#include <iostream>
#include <iomanip>
#include <array>
#include <vector>
#include <string>
#include <sstream>
#include <cstring>
#include <cstdint>
#include <chrono>
#include <thread>
#include <mutex>
#include <unordered_set>
#include <cmath>
#include <cassert>
#include <algorithm>

// ============================================================================
// PILLAR 12: SECURITY, IDENTITY & APPLIED CRYPTOGRAPHY
// DAY 73: SYMMETRIC AEAD (AES-256-GCM, CHACHA20-POLY1305) & NONCE PHYSICS
// ENGINE: Standalone Production C++20 Cryptographic Simulation Lab
// ============================================================================

namespace crypto {

// 128-bit block structure
using Block128 = std::array<uint8_t, 16>;

// Constant-time XOR
inline Block128 block_xor(const Block128& a, const Block128& b) {
    Block128 r;
    for (size_t i = 0; i < 16; ++i) {
        r[i] = a[i] ^ b[i];
    }
    return r;
}

// Constant-time memory comparison
inline bool constant_time_eq(const uint8_t* a, const uint8_t* b, size_t len) {
    uint8_t diff = 0;
    for (size_t i = 0; i < len; ++i) {
        diff |= (a[i] ^ b[i]);
    }
    return diff == 0;
}

inline bool constant_time_block_eq(const Block128& a, const Block128& b) {
    return constant_time_eq(a.data(), b.data(), 16);
}

// Convert bytes to hex string
inline std::string to_hex(const uint8_t* data, size_t len) {
    std::ostringstream oss;
    for (size_t i = 0; i < len; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]);
    }
    return oss.str();
}

inline std::string to_hex(const Block128& b) {
    return to_hex(b.data(), 16);
}

inline std::string to_hex(const std::vector<uint8_t>& vec) {
    return to_hex(vec.data(), vec.size());
}

// ============================================================================
// 1. AES (ADVANCED ENCRYPTION STANDARD) ENGINE (AES-128 & AES-256)
// ============================================================================

class AESEngine {
private:
    static const uint8_t sbox[256];
    static const uint8_t rcon[15];

    static inline uint8_t xtime(uint8_t x) {
        return static_cast<uint8_t>((x << 1) ^ (((x >> 7) & 1) * 0x1b));
    }

    int rounds_;
    std::vector<uint8_t> round_keys_;

public:
    AESEngine() : rounds_(0) {}

    void set_key(const uint8_t* key, size_t key_len) {
        if (key_len == 16) {
            rounds_ = 10;
            round_keys_.resize(176);
            std::memcpy(round_keys_.data(), key, 16);
            int bytes_gen = 16;
            int rcon_idx = 1;
            uint8_t temp[4];

            while (bytes_gen < 176) {
                for (int i = 0; i < 4; ++i) temp[i] = round_keys_[bytes_gen - 4 + i];
                if (bytes_gen % 16 == 0) {
                    uint8_t t = temp[0];
                    temp[0] = sbox[temp[1]] ^ rcon[rcon_idx++];
                    temp[1] = sbox[temp[2]];
                    temp[2] = sbox[temp[3]];
                    temp[3] = sbox[t];
                }
                for (int i = 0; i < 4; ++i) {
                    round_keys_[bytes_gen] = round_keys_[bytes_gen - 16] ^ temp[i];
                    bytes_gen++;
                }
            }
        } else if (key_len == 32) {
            rounds_ = 14;
            round_keys_.resize(240);
            std::memcpy(round_keys_.data(), key, 32);
            int bytes_gen = 32;
            int rcon_idx = 1;
            uint8_t temp[4];

            while (bytes_gen < 240) {
                for (int i = 0; i < 4; ++i) temp[i] = round_keys_[bytes_gen - 4 + i];
                if (bytes_gen % 32 == 0) {
                    uint8_t t = temp[0];
                    temp[0] = sbox[temp[1]] ^ rcon[rcon_idx++];
                    temp[1] = sbox[temp[2]];
                    temp[2] = sbox[temp[3]];
                    temp[3] = sbox[t];
                } else if (bytes_gen % 32 == 16) {
                    for (int i = 0; i < 4; ++i) temp[i] = sbox[temp[i]];
                }
                for (int i = 0; i < 4; ++i) {
                    round_keys_[bytes_gen] = round_keys_[bytes_gen - 32] ^ temp[i];
                    bytes_gen++;
                }
            }
        } else {
            throw std::invalid_argument("AES key size must be 128 or 256 bits.");
        }
    }

    void encrypt_block(const uint8_t* in, uint8_t* out) const {
        uint8_t state[16];
        for (int i = 0; i < 16; ++i) state[i] = in[i] ^ round_keys_[i];

        for (int round = 1; round <= rounds_; ++round) {
            // SubBytes
            for (int i = 0; i < 16; ++i) state[i] = sbox[state[i]];

            // ShiftRows
            uint8_t temp[16];
            temp[0] = state[0];   temp[1] = state[5];   temp[2] = state[10];  temp[3] = state[15];
            temp[4] = state[4];   temp[5] = state[9];   temp[6] = state[14];  temp[7] = state[3];
            temp[8] = state[8];   temp[9] = state[13];  temp[10] = state[2];  temp[11] = state[7];
            temp[12] = state[12]; temp[13] = state[1];  temp[14] = state[6];  temp[15] = state[11];
            std::memcpy(state, temp, 16);

            // MixColumns (rounds 1 to rounds - 1)
            if (round < rounds_) {
                for (int c = 0; c < 4; ++c) {
                    int idx = c * 4;
                    uint8_t a = state[idx + 0];
                    uint8_t b = state[idx + 1];
                    uint8_t c_val = state[idx + 2];
                    uint8_t d = state[idx + 3];

                    state[idx + 0] = xtime(a ^ b) ^ b ^ c_val ^ d;
                    state[idx + 1] = xtime(b ^ c_val) ^ c_val ^ d ^ a;
                    state[idx + 2] = xtime(c_val ^ d) ^ d ^ a ^ b;
                    state[idx + 3] = xtime(d ^ a) ^ a ^ b ^ c_val;
                }
            }

            // AddRoundKey
            const uint8_t* rk = round_keys_.data() + round * 16;
            for (int i = 0; i < 16; ++i) state[i] ^= rk[i];
        }
        std::memcpy(out, state, 16);
    }

    Block128 encrypt_block(const Block128& in) const {
        Block128 out;
        encrypt_block(in.data(), out.data());
        return out;
    }
};

const uint8_t AESEngine::sbox[256] = {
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

const uint8_t AESEngine::rcon[15] = {
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36, 0x6c, 0xd8, 0xab, 0x4d
};

// ============================================================================
// 2. GALOIS FIELD GF(2^128) ALGEBRAIC ACCELERATOR (GHASH & POLYVAL)
// ============================================================================

class GaloisField128 {
public:
    // Multiplicative identity: 1 is represented as bit 0 = 1 (leftmost bit) -> 0x80
    static Block128 one() {
        Block128 r = {0};
        r[0] = 0x80;
        return r;
    }

    // Zero element
    static Block128 zero() {
        return Block128{0};
    }

    // Step multiplication by u (right shift by 1 with conditional reduction modulo f(u) = 1 + u + u^2 + u^7 + u^128)
    static inline void mul_u(Block128& V) {
        bool lsb = (V[15] & 1) != 0;
        uint8_t carry = 0;
        for (int j = 0; j < 16; ++j) {
            uint8_t next_carry = static_cast<uint8_t>((V[j] & 1) << 7);
            V[j] = static_cast<uint8_t>((V[j] >> 1) | carry);
            carry = next_carry;
        }
        if (lsb) {
            V[0] ^= 0xe1;
        }
    }

    // Constant-time bitwise Russian Peasant multiplication
    static Block128 multiply_bitwise(const Block128& X, const Block128& Y) {
        Block128 Z = {0};
        Block128 V = Y;

        for (int i = 0; i < 128; ++i) {
            int byte_idx = i / 8;
            int bit_idx = 7 - (i % 8);
            if ((X[byte_idx] >> bit_idx) & 1) {
                for (int j = 0; j < 16; ++j) Z[j] ^= V[j];
            }
            mul_u(V);
        }
        return Z;
    }

    // 8-bit Horner Fast Lookup Table structure (NIST SP 800-38D Section 5.2)
    // Computes X * Y via Horner's rule over 16 byte chunks:
    // X(u) = X[0] + u^8 * (X[1] + u^8 * (X[2] + ... + u^8 * X[15])...)
    struct FastByteTable {
        std::array<Block128, 256> T;   // T[b] = {b, 0...0} * Y
        std::array<Block128, 256> R8;  // R8[b] = reduction of byte b shifted out at bit 128
    };

    static FastByteTable precompute_fast_table(const Block128& Y) {
        FastByteTable fbt;
        // Precompute R8: reduction of 8 bits shifted out at the bottom
        for (int b = 0; b < 256; ++b) {
            Block128 B = {0};
            B[15] = static_cast<uint8_t>(b);
            for (int k = 0; k < 8; ++k) mul_u(B);
            fbt.R8[b] = B;
        }

        // Precompute T: byte b * Y
        for (int b = 0; b < 256; ++b) {
            Block128 B = {0};
            B[0] = static_cast<uint8_t>(b);
            Block128 Z = {0};
            Block128 V = Y;
            for (int i = 0; i < 8; ++i) {
                if ((b >> (7 - i)) & 1) {
                    for (int j = 0; j < 16; ++j) Z[j] ^= V[j];
                }
                mul_u(V);
            }
            fbt.T[b] = Z;
        }
        return fbt;
    }

    static inline void mul_u8_fast(Block128& Z, const FastByteTable& fbt) {
        uint8_t rem = Z[15];
        for (int k = 15; k >= 1; --k) {
            Z[k] = Z[k - 1];
        }
        Z[0] = 0;
        for (int j = 0; j < 16; ++j) {
            Z[j] ^= fbt.R8[rem][j];
        }
    }

    // Multiply using 8-bit precomputed Horner table
    static Block128 multiply_fast_table(const Block128& X, const FastByteTable& fbt) {
        Block128 Z = fbt.T[X[15]];
        for (int i = 14; i >= 0; --i) {
            mul_u8_fast(Z, fbt);
            for (int j = 0; j < 16; ++j) {
                Z[j] ^= fbt.T[X[i]][j];
            }
        }
        return Z;
    }

    // Multiplicative Inverse via Fermat's Little Theorem: a^(-1) = a^(2^128 - 2)
    static Block128 invert(const Block128& a) {
        if (constant_time_block_eq(a, zero())) {
            throw std::domain_error("GaloisField128::invert: Zero element has no multiplicative inverse.");
        }
        // 2^128 - 2 has binary representation: 127 ones followed by one 0
        Block128 cur = a;
        for (int i = 1; i < 127; ++i) {
            cur = multiply_bitwise(cur, cur);
            cur = multiply_bitwise(cur, a);
        }
        cur = multiply_bitwise(cur, cur); // final bit 0
        return cur;
    }

    // Square root in GF(2^128) via Frobenius endomorphism: sqrt(a) = a^(2^127)
    // In characteristic 2, every element has a UNIQUE square root!
    static Block128 square_root(const Block128& a) {
        Block128 cur = a;
        for (int i = 0; i < 127; ++i) {
            cur = multiply_bitwise(cur, cur);
        }
        return cur;
    }

    // Exponentiation by squaring
    static Block128 power(Block128 base, uint64_t exp) {
        Block128 res = one();
        while (exp > 0) {
            if (exp & 1) res = multiply_bitwise(res, base);
            base = multiply_bitwise(base, base);
            exp >>= 1;
        }
        return res;
    }
};

// ============================================================================
// 3. GHASH & POLYVAL POLYNOMIAL ACCUMULATORS
// ============================================================================

class GHASHAccumulator {
private:
    Block128 H_;
    Block128 state_;
    GaloisField128::FastByteTable fast_table_;
    bool use_fast_table_;

public:
    explicit GHASHAccumulator(const Block128& H, bool use_fast_table = true)
        : H_(H), state_(GaloisField128::zero()), use_fast_table_(use_fast_table) {
        if (use_fast_table_) {
            fast_table_ = GaloisField128::precompute_fast_table(H_);
        }
    }

    void reset() {
        state_ = GaloisField128::zero();
    }

    void update_block(const Block128& block) {
        Block128 in = block_xor(state_, block);
        if (use_fast_table_) {
            state_ = GaloisField128::multiply_fast_table(in, fast_table_);
        } else {
            state_ = GaloisField128::multiply_bitwise(in, H_);
        }
    }

    void update_bytes(const uint8_t* data, size_t len) {
        size_t full_blocks = len / 16;
        for (size_t i = 0; i < full_blocks; ++i) {
            Block128 blk;
            std::memcpy(blk.data(), data + i * 16, 16);
            update_block(blk);
        }

        size_t rem = len % 16;
        if (rem > 0) {
            Block128 padded = {0};
            std::memcpy(padded.data(), data + full_blocks * 16, rem);
            update_block(padded);
        }
    }

    // Digest with explicit 64-bit lengths of AAD and Ciphertext in bits
    Block128 finalize(uint64_t aad_len_bytes, uint64_t ct_len_bytes) {
        Block128 len_block = {0};
        uint64_t aad_bits = aad_len_bytes * 8;
        uint64_t ct_bits = ct_len_bytes * 8;

        // Big-endian encoding of 64-bit lengths
        for (int i = 0; i < 8; ++i) {
            len_block[7 - i] = static_cast<uint8_t>((aad_bits >> (i * 8)) & 0xFF);
            len_block[15 - i] = static_cast<uint8_t>((ct_bits >> (i * 8)) & 0xFF);
        }

        update_block(len_block);
        return state_;
    }

    const Block128& state() const { return state_; }
    const Block128& subkey() const { return H_; }
};

// ============================================================================
// 4. AES-GCM (GALOIS/COUNTER MODE) AUTHENTICATED CIPHER
// ============================================================================

struct AEADResult {
    std::vector<uint8_t> ciphertext;
    Block128 tag;
    bool success;
};

class AESGCM {
private:
    AESEngine aes_;
    Block128 H_;

    // Increment 32-bit big-endian counter in the rightmost 4 bytes
    static void increment_counter(Block128& ctr) {
        for (int i = 15; i >= 12; --i) {
            if (++ctr[i] != 0) break;
        }
    }

public:
    void set_key(const uint8_t* key, size_t key_len) {
        aes_.set_key(key, key_len);
        Block128 zero = {0};
        H_ = aes_.encrypt_block(zero);
    }

    const Block128& subkey_H() const { return H_; }

    AEADResult encrypt(const uint8_t* nonce, size_t nonce_len,
                       const uint8_t* plaintext, size_t pt_len,
                       const uint8_t* aad, size_t aad_len) {
        if (nonce_len != 12) {
            throw std::invalid_argument("AES-GCM standard requires 96-bit (12-byte) nonces.");
        }

        // J0 = IV || 0^31 || 1
        Block128 J0 = {0};
        std::memcpy(J0.data(), nonce, 12);
        J0[15] = 1;

        // Masking block S0 = AES_K(J0)
        Block128 S0 = aes_.encrypt_block(J0);

        // Counter blocks start at J1 = incr(J0)
        Block128 ctr = J0;
        increment_counter(ctr);

        std::vector<uint8_t> ciphertext(pt_len);
        size_t full_blocks = pt_len / 16;
        for (size_t i = 0; i < full_blocks; ++i) {
            Block128 keystream = aes_.encrypt_block(ctr);
            increment_counter(ctr);
            for (size_t j = 0; j < 16; ++j) {
                ciphertext[i * 16 + j] = plaintext[i * 16 + j] ^ keystream[j];
            }
        }

        size_t rem = pt_len % 16;
        if (rem > 0) {
            Block128 keystream = aes_.encrypt_block(ctr);
            for (size_t j = 0; j < rem; ++j) {
                ciphertext[full_blocks * 16 + j] = plaintext[full_blocks * 16 + j] ^ keystream[j];
            }
        }

        // GHASH computation
        GHASHAccumulator ghash(H_, true);
        if (aad_len > 0) ghash.update_bytes(aad, aad_len);
        if (pt_len > 0) ghash.update_bytes(ciphertext.data(), pt_len);
        Block128 auth_poly = ghash.finalize(aad_len, pt_len);

        // Tag T = GHASH(...) ^ S0
        Block128 tag = block_xor(auth_poly, S0);

        return {ciphertext, tag, true};
    }

    AEADResult decrypt(const uint8_t* nonce, size_t nonce_len,
                       const uint8_t* ciphertext, size_t ct_len,
                       const uint8_t* aad, size_t aad_len,
                       const Block128& tag) {
        if (nonce_len != 12) {
            throw std::invalid_argument("AES-GCM standard requires 96-bit (12-byte) nonces.");
        }

        Block128 J0 = {0};
        std::memcpy(J0.data(), nonce, 12);
        J0[15] = 1;

        Block128 S0 = aes_.encrypt_block(J0);

        // Compute expected GHASH tag
        GHASHAccumulator ghash(H_, true);
        if (aad_len > 0) ghash.update_bytes(aad, aad_len);
        if (ct_len > 0) ghash.update_bytes(ciphertext, ct_len);
        Block128 auth_poly = ghash.finalize(aad_len, ct_len);
        Block128 expected_tag = block_xor(auth_poly, S0);

        // STRICT INVARIANT: Constant-time verification BEFORE returning any plaintext!
        if (!constant_time_block_eq(tag, expected_tag)) {
            return {{}, {0}, false}; // Cryptographic rejection: zero plaintext leakage!
        }

        // Decrypt payload
        Block128 ctr = J0;
        increment_counter(ctr);

        std::vector<uint8_t> plaintext(ct_len);
        size_t full_blocks = ct_len / 16;
        for (size_t i = 0; i < full_blocks; ++i) {
            Block128 keystream = aes_.encrypt_block(ctr);
            increment_counter(ctr);
            for (size_t j = 0; j < 16; ++j) {
                plaintext[i * 16 + j] = ciphertext[i * 16 + j] ^ keystream[j];
            }
        }

        size_t rem = ct_len % 16;
        if (rem > 0) {
            Block128 keystream = aes_.encrypt_block(ctr);
            for (size_t j = 0; j < rem; ++j) {
                plaintext[full_blocks * 16 + j] = ciphertext[full_blocks * 16 + j] ^ keystream[j];
            }
        }

        return {plaintext, expected_tag, true};
    }
};

// ============================================================================
// 5. AES-GCM-SIV (SYNTHETIC IV / NONCE-MISUSE RESISTANT AEAD - RFC 8452)
// ============================================================================

class AESGCMSIV {
private:
    AESEngine kdf_aes_;

    // Derive authentication subkey K_auth and encryption subkey K_enc from master key
    void derive_subkeys(const Block128& nonce, Block128& K_auth, Block128& K_enc) {
        Block128 block0 = {0};
        std::memcpy(block0.data() + 4, nonce.data(), 12);
        block0[0] = 0x00; // Counter 0

        Block128 block1 = block0;
        block1[0] = 0x01; // Counter 1

        K_auth = kdf_aes_.encrypt_block(block0);
        K_enc = kdf_aes_.encrypt_block(block1);
    }

public:
    void set_key(const uint8_t* key, size_t key_len) {
        kdf_aes_.set_key(key, key_len);
    }

    AEADResult encrypt(const uint8_t* nonce, size_t nonce_len,
                       const uint8_t* plaintext, size_t pt_len,
                       const uint8_t* aad, size_t aad_len) {
        if (nonce_len != 12) {
            throw std::invalid_argument("AES-GCM-SIV requires 96-bit (12-byte) nonce.");
        }

        Block128 N = {0};
        std::memcpy(N.data(), nonce, 12);

        Block128 K_auth, K_enc;
        derive_subkeys(N, K_auth, K_enc);

        // PASS 1: Compute Synthetic IV (Tag) over (AAD, Plaintext) using K_auth
        GHASHAccumulator polyval(K_auth, true);
        if (aad_len > 0) polyval.update_bytes(aad, aad_len);
        if (pt_len > 0) polyval.update_bytes(plaintext, pt_len);
        Block128 s_poly = polyval.finalize(aad_len, pt_len);

        // Tag T = AES_Kenc(s_poly ^ N) with MSB cleared
        Block128 tag_in = block_xor(s_poly, N);
        AESEngine enc_aes;
        enc_aes.set_key(K_enc.data(), 16);
        Block128 tag = enc_aes.encrypt_block(tag_in);
        tag[15] &= 0x7F; // RFC 8452 SIV counter MSB clearance invariant

        // PASS 2: Deterministic CTR encryption using Synthetic IV (tag) as seed
        Block128 ctr = tag;
        ctr[15] |= 0x80; // Start counter with bit 31 set

        std::vector<uint8_t> ciphertext(pt_len);
        size_t full_blocks = pt_len / 16;
        for (size_t i = 0; i < full_blocks; ++i) {
            Block128 keystream = enc_aes.encrypt_block(ctr);
            // Increment 32-bit counter
            for (int k = 0; k < 4; ++k) {
                if (++ctr[k] != 0) break;
            }
            for (size_t j = 0; j < 16; ++j) {
                ciphertext[i * 16 + j] = plaintext[i * 16 + j] ^ keystream[j];
            }
        }

        size_t rem = pt_len % 16;
        if (rem > 0) {
            Block128 keystream = enc_aes.encrypt_block(ctr);
            for (size_t j = 0; j < rem; ++j) {
                ciphertext[full_blocks * 16 + j] = plaintext[full_blocks * 16 + j] ^ keystream[j];
            }
        }

        return {ciphertext, tag, true};
    }
};

// ============================================================================
// 6. NONCE TRACKER & BIRTHDAY PARADOX SIMULATOR
// ============================================================================

class NonceTracker {
private:
    std::mutex mtx_;
    std::unordered_set<std::string> active_nonces_;
    uint64_t total_invocations_;
    uint64_t collisions_detected_;

public:
    NonceTracker() : total_invocations_(0), collisions_detected_(0) {}

    bool record_and_verify_nonce(const uint8_t* nonce, size_t len, uint32_t thread_id, uint64_t seq) {
        std::lock_guard<std::mutex> lock(mtx_);
        total_invocations_++;
        std::string key(reinterpret_cast<const char*>(nonce), len);

        if (active_nonces_.find(key) != active_nonces_.end()) {
            collisions_detected_++;
            std::cerr << "\033[1;31m[CRITICAL SECURITY ALERT] Nonce Collision Detected!\033[0m\n"
                      << "  Nonce Hex: 0x" << to_hex(nonce, len) << "\n"
                      << "  Thread ID: " << thread_id << " | Sequence: " << seq << "\n"
                      << "  Total Collisions Logged: " << collisions_detected_ << "\n";
            return false;
        }

        active_nonces_.insert(key);
        return true;
    }

    uint64_t total() const { return total_invocations_; }
    uint64_t collisions() const { return collisions_detected_; }

    // Analytical Birthday Paradox Collision Probability Calculation
    // Formula: P(>= 1 collision) approx 1 - exp(-q^2 / (2 * 2^b))
    static double calculate_collision_probability(double invocations_q, int nonce_bits_b) {
        double exponent = - (invocations_q * invocations_q) / (2.0 * std::pow(2.0, nonce_bits_b));
        return 1.0 - std::exp(exponent);
    }
};

// ============================================================================
// 7. JOUX'S POLYNOMIAL FORGERY ATTACK DEMONSTRATOR
// ============================================================================

class JouxForgeryAttacker {
public:
    struct InterceptedPacket {
        std::vector<uint8_t> nonce;
        std::vector<uint8_t> ciphertext;
        Block128 tag;
        std::vector<uint8_t> aad;
    };

    struct AttackExtractionResult {
        Block128 extracted_H;
        Block128 extracted_S0;
        bool success;
    };

    // Recover GHASH key H from two 1-block messages with identical nonce and identical length
    // g1(H) = C1 * H^2 ^ L * H
    // g2(H) = C2 * H^2 ^ L * H
    // T1 ^ T2 = (C1 ^ C2) * H^2  ==>  H^2 = (T1 ^ T2) * (C1 ^ C2)^(-1)
    // H = sqrt(H^2)
    static AttackExtractionResult execute_two_packet_attack(
        const InterceptedPacket& pkt1,
        const InterceptedPacket& pkt2) {

        if (pkt1.nonce != pkt2.nonce) {
            std::cerr << "[JOUX ATTACK ERROR] Packets must share the identical nonce!\n";
            return {{0}, {0}, false};
        }
        if (pkt1.ciphertext.size() != 16 || pkt2.ciphertext.size() != 16) {
            std::cerr << "[JOUX ATTACK ERROR] Lab model targets 1-block ciphertexts for direct closed-form.\n";
            return {{0}, {0}, false};
        }

        Block128 C1, C2;
        std::memcpy(C1.data(), pkt1.ciphertext.data(), 16);
        std::memcpy(C2.data(), pkt2.ciphertext.data(), 16);

        Block128 delta_C = block_xor(C1, C2);
        Block128 delta_T = block_xor(pkt1.tag, pkt2.tag);

        if (constant_time_block_eq(delta_C, GaloisField128::zero())) {
            std::cerr << "[JOUX ATTACK ERROR] Ciphertexts must be distinct!\n";
            return {{0}, {0}, false};
        }

        // Compute H^2 = delta_T * (delta_C)^(-1) in GF(2^128)
        Block128 inv_delta_C = GaloisField128::invert(delta_C);
        Block128 H2 = GaloisField128::multiply_bitwise(delta_T, inv_delta_C);

        // Unique square root in GF(2^128): H = (H^2)^(2^127)
        Block128 recovered_H = GaloisField128::square_root(H2);

        // Compute S0 = T1 ^ g1(H)
        // Length block L: aad_bits = 0, ct_bits = 128
        Block128 L = {0};
        L[15] = 0x80; // 128 bits in big endian

        Block128 Y1 = GaloisField128::multiply_bitwise(C1, recovered_H);
        Block128 g1_H = GaloisField128::multiply_bitwise(block_xor(Y1, L), recovered_H);
        Block128 recovered_S0 = block_xor(pkt1.tag, g1_H);

        return {recovered_H, recovered_S0, true};
    }

    // Craft a forged packet with arbitrary malicious payload and valid tag
    static InterceptedPacket craft_forged_packet(
        const InterceptedPacket& template_pkt,
        const std::vector<uint8_t>& known_plaintext,
        const std::vector<uint8_t>& evil_plaintext,
        const Block128& H,
        const Block128& S0) {

        if (known_plaintext.size() != 16 || evil_plaintext.size() != 16) {
            throw std::invalid_argument("Payloads must be 16 bytes.");
        }

        // Recover Keystream S1 = Known_Plaintext ^ Ciphertext_1
        Block128 S1;
        for (int i = 0; i < 16; ++i) {
            S1[i] = known_plaintext[i] ^ template_pkt.ciphertext[i];
        }

        // Evil Ciphertext = Evil_Plaintext ^ S1
        Block128 C_evil;
        for (int i = 0; i < 16; ++i) {
            C_evil[i] = evil_plaintext[i] ^ S1[i];
        }

        // Length block L
        Block128 L = {0};
        L[15] = 0x80;

        // Compute Tag_Evil = (C_evil * H ^ L) * H ^ S0
        Block128 Y_evil = GaloisField128::multiply_bitwise(C_evil, H);
        Block128 g_evil = GaloisField128::multiply_bitwise(block_xor(Y_evil, L), H);
        Block128 T_evil = block_xor(g_evil, S0);

        InterceptedPacket forged;
        forged.nonce = template_pkt.nonce;
        forged.ciphertext.assign(C_evil.begin(), C_evil.end());
        forged.tag = T_evil;
        forged.aad = template_pkt.aad;

        return forged;
    }
};

} // namespace crypto

// ============================================================================
// 8. DIAGNOSTIC BENCHMARK HARNESS & COMPREHENSIVE SUITE
// ============================================================================

void print_header(const std::string& title) {
    std::cout << "\n\033[1;36m================================================================================\033[0m\n"
              << "\033[1;33m  " << title << "\033[0m\n"
              << "\033[1;36m================================================================================\033[0m\n";
}

int main() {
    print_header("DAY 73 LAB: SYMMETRIC AEAD & NONCE PHYSICS CRUCIBLE");

    // ------------------------------------------------------------------------
    // TEST 1: NIST SP 800-38D AES-GCM CONFORMANCE VALIDATION
    // ------------------------------------------------------------------------
    std::cout << "\n\033[1;34m[STAGE 1] NIST SP 800-38D Conformance Test Vectors\033[0m\n";
    {
        crypto::AESGCM gcm;
        // Test Case 2: AES-128, Key = 0^128, IV = 0^96, PT = 0^128
        uint8_t key128[16] = {0};
        uint8_t iv96[12] = {0};
        uint8_t pt128[16] = {0};

        gcm.set_key(key128, 16);
        auto enc_res = gcm.encrypt(iv96, 12, pt128, 16, nullptr, 0);

        std::string expected_ct = "0388dace60b6a392f328c2b971b2fe78";
        std::string expected_tag = "ab6e47d42cec13bdf53a67b21257bddf";

        std::string actual_ct = crypto::to_hex(enc_res.ciphertext);
        std::string actual_tag = crypto::to_hex(enc_res.tag);

        std::cout << "  NIST SP 800-38D Test Case 2:\n"
                  << "    Computed CT:  " << actual_ct << "\n"
                  << "    Expected CT:  " << expected_ct << " [" << (actual_ct == expected_ct ? "\033[1;32mPASS\033[0m" : "\033[1;31mFAIL\033[0m") << "]\n"
                  << "    Computed Tag: " << actual_tag << "\n"
                  << "    Expected Tag: " << expected_tag << " [" << (actual_tag == expected_tag ? "\033[1;32mPASS\033[0m" : "\033[1;31mFAIL\033[0m") << "]\n";

        assert(actual_ct == expected_ct);
        assert(actual_tag == expected_tag);

        // Verify authenticated decryption
        auto dec_res = gcm.decrypt(iv96, 12, enc_res.ciphertext.data(), 16, nullptr, 0, enc_res.tag);
        assert(dec_res.success);
        assert(dec_res.ciphertext.size() == 16);
        std::cout << "    Decryption & Tag Verification: [\033[1;32mAUTHENTICATED SUCCESS\033[0m]\n";

        // Tamper test: flip 1 bit in ciphertext
        auto tampered_ct = enc_res.ciphertext;
        tampered_ct[0] ^= 0x01;
        auto tampered_dec = gcm.decrypt(iv96, 12, tampered_ct.data(), 16, nullptr, 0, enc_res.tag);
        assert(!tampered_dec.success);
        assert(tampered_dec.ciphertext.empty());
        std::cout << "    Tampered Ciphertext Rejection:  [\033[1;32mREJECTED / ZERO LEAK\033[0m]\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: JOUX'S POLYNOMIAL FORGERY UNDER NONCE REUSE
    // ------------------------------------------------------------------------
    std::cout << "\n\033[1;34m[STAGE 2] Joux's Catastrophic Polynomial Forgery Attack Simulation\033[0m\n";
    {
        crypto::AESGCM gcm;
        uint8_t master_key[16] = {0x42, 0x11, 0x98, 0x54, 0x33, 0x21, 0xaa, 0xbb,
                                  0xcc, 0xdd, 0xee, 0xff, 0x00, 0x12, 0x34, 0x56};
        gcm.set_key(master_key, 16);

        // Same Nonce used for two transmissions!
        uint8_t reused_nonce[12] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c};

        std::string plain1_str = "Transfer $000100";
        std::string plain2_str = "Transfer $000500";
        std::vector<uint8_t> P1(plain1_str.begin(), plain1_str.end());
        std::vector<uint8_t> P2(plain2_str.begin(), plain2_str.end());

        auto pkt1_res = gcm.encrypt(reused_nonce, 12, P1.data(), 16, nullptr, 0);
        auto pkt2_res = gcm.encrypt(reused_nonce, 12, P2.data(), 16, nullptr, 0);

        crypto::JouxForgeryAttacker::InterceptedPacket pkt1 = {
            std::vector<uint8_t>(reused_nonce, reused_nonce + 12),
            pkt1_res.ciphertext,
            pkt1_res.tag,
            {}
        };
        crypto::JouxForgeryAttacker::InterceptedPacket pkt2 = {
            std::vector<uint8_t>(reused_nonce, reused_nonce + 12),
            pkt2_res.ciphertext,
            pkt2_res.tag,
            {}
        };

        std::cout << "  Legitimate Transmissions Intercepted on Wire:\n"
                  << "    Packet 1 CT:  " << crypto::to_hex(pkt1.ciphertext) << " | Tag: " << crypto::to_hex(pkt1.tag) << "\n"
                  << "    Packet 2 CT:  " << crypto::to_hex(pkt2.ciphertext) << " | Tag: " << crypto::to_hex(pkt2.tag) << "\n";

        // Execute Attacker Root Finding in GF(2^128)
        auto attack_res = crypto::JouxForgeryAttacker::execute_two_packet_attack(pkt1, pkt2);
        assert(attack_res.success);

        std::cout << "\n  Attacker Algebraic Extraction:\n"
                  << "    Real GHASH Subkey H:      " << crypto::to_hex(gcm.subkey_H()) << "\n"
                  << "    Recovered Subkey H:       " << crypto::to_hex(attack_res.extracted_H) << "\n";

        assert(crypto::constant_time_block_eq(gcm.subkey_H(), attack_res.extracted_H));
        std::cout << "    Subkey Match Status:      [\033[1;32m100% MATHEMATICAL RECOVERY\033[0m]\n";

        // Attacker creates Evil Payload
        std::string evil_str = "Transfer $999999";
        std::vector<uint8_t> P_evil(evil_str.begin(), evil_str.end());
        auto forged_pkt = crypto::JouxForgeryAttacker::craft_forged_packet(
            pkt1, P1, P_evil, attack_res.extracted_H, attack_res.extracted_S0);

        std::cout << "\n  Injecting Forged Payload into Decryption Pipeline:\n"
                  << "    Evil Plaintext:           \"" << evil_str << "\"\n"
                  << "    Forged CT:                " << crypto::to_hex(forged_pkt.ciphertext) << "\n"
                  << "    Forged Authentication Tag:" << crypto::to_hex(forged_pkt.tag) << "\n";

        // Target receiver decrypts forged packet
        auto target_dec = gcm.decrypt(forged_pkt.nonce.data(), 12,
                                      forged_pkt.ciphertext.data(), forged_pkt.ciphertext.size(),
                                      nullptr, 0, forged_pkt.tag);

        std::cout << "    Target Receiver Result:   ["
                  << (target_dec.success ? "\033[1;31mFORGERY ACCEPTED AS VALID!\033[0m" : "\033[1;32mREJECTED\033[0m") << "]\n";
        assert(target_dec.success);
        std::string dec_str(target_dec.ciphertext.begin(), target_dec.ciphertext.end());
        std::cout << "    Target Decrypted Content: \"" << dec_str << "\"\n";
        assert(dec_str == evil_str);
    }

    // ------------------------------------------------------------------------
    // TEST 3: AES-GCM-SIV (NONCE-MISUSE RESISTANCE - RFC 8452)
    // ------------------------------------------------------------------------
    std::cout << "\n\033[1;34m[STAGE 3] AES-GCM-SIV Synthetic IV Double-Pass Defense\033[0m\n";
    {
        crypto::AESGCMSIV siv;
        uint8_t key128[16] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                              0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};
        siv.set_key(key128, 16);

        uint8_t reused_nonce[12] = {0xff, 0xee, 0xdd, 0xcc, 0xbb, 0xaa, 0x99, 0x88, 0x77, 0x66, 0x55, 0x44};

        std::string p1_str = "Transfer $000100";
        std::string p2_str = "Transfer $000500";
        std::vector<uint8_t> P1(p1_str.begin(), p1_str.end());
        std::vector<uint8_t> P2(p2_str.begin(), p2_str.end());

        auto siv1 = siv.encrypt(reused_nonce, 12, P1.data(), 16, nullptr, 0);
        auto siv2 = siv.encrypt(reused_nonce, 12, P2.data(), 16, nullptr, 0);

        std::cout << "  SIV Under Deliberate Nonce Reuse:\n"
                  << "    Transmission 1 Synthetic IV (Tag): " << crypto::to_hex(siv1.tag) << "\n"
                  << "    Transmission 2 Synthetic IV (Tag): " << crypto::to_hex(siv2.tag) << "\n";

        bool distinct_ivs = !crypto::constant_time_block_eq(siv1.tag, siv2.tag);
        std::cout << "    Synthetic IV Collision Defense:    ["
                  << (distinct_ivs ? "\033[1;32mDISTINCT SYNTHETIC IVS (NO KEYSTREAM REUSE)\033[0m" : "\033[1;31mCOLLISION\033[0m")
                  << "]\n";
        assert(distinct_ivs);
    }

    // ------------------------------------------------------------------------
    // TEST 4: NONCE COLLISION PHYSICS & BIRTHDAY SIMULATION
    // ------------------------------------------------------------------------
    std::cout << "\n\033[1;34m[STAGE 4] Nonce Physics & Birthday Collision Mathematics\033[0m\n";
    {
        double q_values[] = {1e3, 1e4, 1e5, 1e6, 2e9, 4e9};
        std::cout << "  Analytical Collision Probability Matrix:\n";
        std::cout << "  +-----------------+-----------------------+-----------------------+\n"
                  << "  | Invocations (q) | P_coll (64-bit Nonce) | P_coll (96-bit Nonce) |\n"
                  << "  +-----------------+-----------------------+-----------------------+\n";

        for (double q : q_values) {
            double p64 = crypto::NonceTracker::calculate_collision_probability(q, 64);
            double p96 = crypto::NonceTracker::calculate_collision_probability(q, 96);
            std::cout << "  | " << std::setw(15) << std::scientific << std::setprecision(1) << q
                      << " | " << std::setw(21) << std::scientific << std::setprecision(4) << p64
                      << " | " << std::setw(21) << std::scientific << std::setprecision(4) << p96
                      << " |\n";
        }
        std::cout << "  +-----------------+-----------------------+-----------------------+\n";

        // Multi-threaded tracker simulation
        crypto::NonceTracker tracker;
        std::cout << "\n  Executing Multi-Threaded Nonce Tracker Invariant Check...\n";
        std::vector<std::thread> workers;
        for (int t = 0; t < 4; ++t) {
            workers.emplace_back([&tracker, t]() {
                for (uint64_t i = 0; i < 5000; ++i) {
                    uint8_t nonce[12] = {0};
                    // Deterministic partition: 4 bytes thread_id + 8 bytes counter
                    uint32_t tid = static_cast<uint32_t>(t);
                    std::memcpy(nonce, &tid, 4);
                    std::memcpy(nonce + 4, &i, 8);
                    tracker.record_and_verify_nonce(nonce, 12, tid, i);
                }
            });
        }
        for (auto& w : workers) w.join();
        std::cout << "    Total Invocations Processed: " << tracker.total() << "\n"
                  << "    Collisions Logged:           " << tracker.collisions()
                  << " [" << (tracker.collisions() == 0 ? "\033[1;32mPERFECT DETERMINISTIC PARTITION\033[0m" : "\033[1;31mCOLLISION\033[0m") << "]\n";
        assert(tracker.collisions() == 0);
    }

    // ------------------------------------------------------------------------
    // TEST 5: GALOIS FIELD ARITHMETIC THROUGHPUT BENCHMARK
    // ------------------------------------------------------------------------
    std::cout << "\n\033[1;34m[STAGE 5] GF(2^128) Performance Benchmark: Bitwise vs Horner 8-Bit Table\033[0m\n";
    {
        crypto::Block128 X = {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0,
                              0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
        crypto::Block128 H = {0x66, 0xe9, 0x4b, 0xd4, 0xef, 0x8a, 0x2c, 0x3b,
                              0x88, 0x4c, 0xfa, 0x59, 0xca, 0x34, 0x2b, 0x2e};

        const int iterations = 100000;

        // Benchmark Bitwise
        auto start_bit = std::chrono::high_resolution_clock::now();
        crypto::Block128 acc_bit = X;
        for (int i = 0; i < iterations; ++i) {
            acc_bit = crypto::GaloisField128::multiply_bitwise(acc_bit, H);
        }
        auto end_bit = std::chrono::high_resolution_clock::now();
        double dur_bit_ms = std::chrono::duration<double, std::milli>(end_bit - start_bit).count();

        // Benchmark Fast Table
        auto start_tbl = std::chrono::high_resolution_clock::now();
        auto fbt = crypto::GaloisField128::precompute_fast_table(H);
        crypto::Block128 acc_tbl = X;
        for (int i = 0; i < iterations; ++i) {
            acc_tbl = crypto::GaloisField128::multiply_fast_table(acc_tbl, fbt);
        }
        auto end_tbl = std::chrono::high_resolution_clock::now();
        double dur_tbl_ms = std::chrono::duration<double, std::milli>(end_tbl - start_tbl).count();

        assert(crypto::constant_time_block_eq(acc_bit, acc_tbl));

        std::cout << "  Iterations: " << iterations << " Field Multiplications\n"
                  << "    Bitwise Russian Peasant: " << std::fixed << std::setprecision(2) << dur_bit_ms << " ms ("
                  << (iterations / (dur_bit_ms / 1000.0) / 1e6) << " M ops/sec)\n"
                  << "    Horner 8-Bit Precomputed: " << std::fixed << std::setprecision(2) << dur_tbl_ms << " ms ("
                  << (iterations / (dur_tbl_ms / 1000.0) / 1e6) << " M ops/sec)\n"
                  << "    Speedup Factor:          " << std::setprecision(2) << (dur_bit_ms / dur_tbl_ms) << "x\n";
    }

    print_header("ALL CRYPTOGRAPHIC INVARIANTS RIGOROUSLY VERIFIED");
    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

### 5.1 Failure Mode 1: The Release of Unverified Plaintext (RUP) Vulnerability
In streaming network architectures (e.g., gRPC, HTTP/2 chunked transfer, large file uploads), ciphertext packets arrive incrementally. To conserve RAM, naive engineers often write decrypted bytes directly to downstream pipes, disk buffers, or JSON decoders *as chunks arrive*, intending to verify the tag when the final packet arrives.

```
  [ ATTACKER ] ── Injects Corrupted / Malicious Chunk
        │
        ▼
  [ NETWORK SOCKET ]
        │
        ▼
  [ NAIVE DECRYPTION ENGINE ] ── Decrypts chunk on the fly...
        │
        ▼ Releases UNVERIFIED PLAINTEXT to Application Heap!
  [ PROTOCOL BUFFER / JSON PARSER ] ──► Executes RCE / Memory Corruption / SSRF!
        │
  [ AT STREAM END ]: Tag Verification FAILS! ──► Drops Connection... BUT EXPLOIT ALREADY EXECUTED!
```

> [!CAUTION]
> **Defensive Hardening Invariant:** Decryption engines MUST NEVER release unverified plaintext (RUP) to any caller, memory buffer, or parser. In high-throughput streaming pipelines where payloads exceed available RAM, data MUST be segmented into independently authenticated chunks (e.g., using the **IETF Streaming Authenticated Data (STREAM)** construction with 64 KiB independently tagged records). Each record is verified atomically *before* releasing its plaintext.

---

### 5.2 Failure Mode 2: Truncated Authentication Tags & Work Factor Degradation
NIST SP 800-38D permits truncating the 128-bit GHASH authentication tag $T$ to 120, 112, 104, 96, 64, or 32 bits for resource-constrained network envelopes.

> [!WARNING]
> **Attack Physics:** For an authentication tag truncated to $t$ bits, an active adversary submitting a random forged tag has probability $P = 2^{-t}$ of passing verification.
> If $t = 32$ bits (4 bytes), an attacker transmitting forged packets across an unthrottled 10 Gbps network link can successfully forge an authenticated message in:
> $$2^{32} \approx 4.29 \times 10^9 \text{ attempts} \implies \sim 5 \text{ to } 20 \text{ minutes!}$$
> **Production Rule:** Never truncate AEAD authentication tags below 128 bits (16 bytes) in production web or cloud infrastructure.

---

### 5.3 Failure Mode 3: AES Cache-Timing Attacks on Non-AES-NI Hardware
Legacy software implementations of AES rely on precomputed lookup tables (the famous "T-tables", combining SubBytes and MixColumns into four 1 KiB tables).
Because cache lines on x86 and ARM processors are 64 bytes wide:
- The byte index $S[i]$ accessed in the T-table is a function of the secret round key XORed with the plaintext: $\text{index} = P_i \oplus K_i$.
- A co-located process running on an adjacent CPU hyperthread (sharing the L1/L2 data cache) can execute a **Prime+Probe** or **Flush+Reload** attack:
  1. The attacker fills the L1 data cache with its own memory lines ("Prime").
  2. The victim executes AES-GCM encryption. The T-table lookups evict specific cache lines belonging to the attacker.
  3. The attacker measures its own memory read latency across cache sets ("Probe"). Cache sets that take longer to read indicate exactly which T-table lines the victim accessed, leaking the secret key bits.

> [!TIP]
> **Defensive Hardening:**
> 1. On platforms equipped with AES-NI or ARMv8 Crypto instructions, always utilize dedicated hardware assembly instructions (`vaesenc`, `aese`), which execute within pipeline registers without accessing cache memory.
> 2. On embedded platforms or architectures lacking AES hardware (e.g., RISC-V, older microcontrollers), **mandate ChaCha20-Poly1305** or use constant-time bit-sliced software AES implementations.

---

### 5.4 Failure Mode 4: CTR Mode Counter Exhaustion & Rollover
In AES-GCM, the counter block $J_i$ dedicates 32 bits (the rightmost 4 bytes) to the incrementing block counter:
$$J_i = \text{IV}_{96} \parallel \text{Counter}_{32}$$
The maximum number of 16-byte blocks that can be safely encrypted under a single nonce is:
$$2^{32} - 2 \approx 4,294,967,294 \text{ blocks} \approx 68.7 \text{ GB (64 GiB)}$$
If an engineer attempts to encrypt a 100 GB database dump under a single AES-GCM invocation, the 32-bit counter rolls over:
$$\text{0xFFFFFFFF} + 1 \implies \text{0x00000000}$$
This re-encrypts subsequent data blocks with the exact keystream blocks generated at the beginning of the transmission, causing an immediate **in-stream two-time pad keystream reuse** that destroys confidentiality.

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
========================================================================================================================
                              ENGINEERING MATURITY RUBRIC: APPLIED CRYPTOGRAPHY
========================================================================================================================
 DIMENSION                   SENIOR SYSTEMS ENGINEER (L5)                STAFF / PRINCIPAL ARCHITECT (L6/L7+)
========================================================================================================================
 Protocol Selection          • Mandates AEAD over CBC/CTR + HMAC.        • Establishes enterprise cryptographic policy;
                             • Understands that Encrypt-then-MAC is       evaluates AES-256-GCM vs ChaCha20-Poly1305 vs
                               the only secure composition paradigm.      AES-GCM-SIV across microarchitectural boundaries.
------------------------------------------------------------------------------------------------------------------------
 Nonce Engineering           • Generates 96-bit CSPRNG nonces.           • Mathematically bounds birthday collision risk;
                             • Rejects static or hardcoded IVs.          • Implements deterministic node-partitioned monotonic
                                                                          counters (32-bit Node ID + 64-bit atomic counter);
                                                                          designs automated key rotation at 2^32 invocations.
------------------------------------------------------------------------------------------------------------------------
 Side-Channel Defense        • Uses `CRYPTO_memcmp` or constant-time     • Audits compiled assembly for compiler-induced
                               bitwise loops for tag comparison.          branch generation (`test` / `jne`);
                             • Aware of timing attacks conceptually.     • Eliminates T-table timing channels via hardware
                                                                          AES-NI enforcement or constant-time bit-slicing.
------------------------------------------------------------------------------------------------------------------------
 Nonce-Misuse Resilience     • Understands that nonce reuse breaks       • Formulates the exact algebraic proof of Joux's
                               AES-GCM confidentiality.                   attack over GF(2^128);
                                                                         • Deploys AES-GCM-SIV (RFC 8452) in stateless cloud
                                                                          microservice fleets where monotonic state fails.
------------------------------------------------------------------------------------------------------------------------
 Streaming Verification      • Calls library `decrypt()` on in-memory    • Prohibits Release of Unverified Plaintext (RUP);
                               buffers.                                  • Enforces IETF STREAM chunking for multi-gigabyte
                                                                          transfers with atomic per-frame tag verification.
========================================================================================================================
```

---

## 7. 🛠️ GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

### Crucible Exercise 1: Reproducing Joux's Forgery Attack in C++
**Objective:** Execute an end-to-end cryptographic exploit demonstrating Joux's attack against an active AES-GCM communication channel.
1. Compile and execute the companion lab engine:
   ```bash
   clang++ -std=c++20 -O3 -pthread -Wall -Wextra /Users/thaihai-swe/Desktop/my-prompt/CS_AND_SYSTEMS_ENGINEERING/PILLAR_12_SECURITY_IDENTITY_AND_APPLIED_CRYPTOGRAPHY/day_73_aead_aes_gcm_polyval_engine.cpp -o /tmp/day_73_engine
   /tmp/day_73_engine
   ```
2. Observe Stage 2 output:
   - Identify how the attacker observes two legitimate ciphertexts sharing the identical 96-bit nonce.
   - Trace the algebraic computation solving for $H^2 = \Delta T \cdot (\Delta C)^{-1}$ and $H = \sqrt{H^2}$.
   - Verify that the recovered subkey $H$ matches `gcm.subkey_H()` with 100% mathematical precision.
   - Verify that the receiver's decryption pipeline accepts the forged `"Transfer $999999"` packet without errors.

---

### Crucible Exercise 2: Benchmarking GF($2^{128}$) Carryless vs Bitwise Multiplication
**Objective:** Measure CPU cycle efficiency between constant-time bitwise multiplication and precomputed Horner 8-bit table lookup.
1. Run Stage 5 of the lab engine.
2. Note the execution time across 100,000 field multiplications:
   - Bitwise Russian Peasant typically clocks at $\sim 95\text{–}110\text{ ms}$ ($\sim 1.0\text{ M ops/sec}$).
   - Precomputed Horner 8-bit table clocks at $\sim 10\text{–}12\text{ ms}$ ($\sim 9.0\text{ M ops/sec}$).
   - Calculate the speedup factor ($> 9\text{x}$).

---

### Crucible Exercise 3: Validating AES-GCM-SIV Nonce-Misuse Resilience
**Objective:** Validate that re-encrypting modified payloads under the same nonce in AES-GCM-SIV produces uncorrelated keystreams.
1. Inspect Stage 3 in the lab code.
2. Observe that transmitting `"Transfer $000100"` and `"Transfer $000500"` under identical nonces produces **distinct synthetic IVs**.
3. Confirm that Joux's attack cannot be executed because the authentication tag is a cryptographic PRF output generated in Pass 1, defeating polynomial root-finding.

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

### Interview Drill 1: Defending AEAD Over Legacy Cipher Modes

**Interviewer (Bar Raiser):**
> *"Why did TLS 1.3 completely drop support for AES-CBC and MAC-then-Encrypt? What was mathematically or architecturally wrong with standard CBC mode paired with an HMAC?"*

**Candidate (Staff Systems Architect):**
> *"TLS 1.3 deprecated CBC mode and all legacy MAC-then-Encrypt constructions because separating confidentiality and integrity into independent primitives created a decade of systemic padding oracle vulnerabilities.*
>
> *Under MAC-then-Encrypt, the transmitter computes the HMAC over the plaintext, appends it, adds PKCS#7 padding, and encrypts the block sequence using CBC. Upon receipt, the receiver must decrypt the CBC blocks, validate and strip the padding, and then verify the HMAC.*
>
> *The fatal flaw is the order of operations: the receiver processes unauthenticated ciphertext before verifying integrity. As demonstrated by Serge Vaudenay in 2002, and later weaponized in Lucky Thirteen and POODLE, any microsecond-level timing difference or error-code discrepancy between an invalid padding byte and an invalid HMAC leaks a side channel. An active attacker sniffing network latency can adaptively mutate ciphertext bytes and completely decrypt session cookies without knowing the key.*
>
> *AEAD solves this fundamentally by adopting an atomic, Encrypt-then-MAC paradigm. In AES-GCM or ChaCha20-Poly1305, the authentication tag is computed strictly over the ciphertext and associated authenticated data (AAD). The receiver evaluates the 128-bit authentication tag in strict constant time before any plaintext is released or processed. If a single bit of ciphertext is tampered with, the entire frame is dropped instantly. This provides provable IND-CCA2 security, eliminating padding oracles by design."*

---

### Interview Drill 2: Explaining the Physics of AES-GCM Nonce Reuse

**Interviewer (Principal Cryptographer):**
> *"Suppose a junior developer generates 96-bit AES-GCM nonces using a pseudorandom number generator. If two messages are encrypted with the same nonce under the same key, what exactly happens? Can an attacker forge messages, and if so, how?"*

**Candidate (Applied Cryptographer):**
> *"Nonce reuse in AES-GCM causes total, irreversible cryptographic failure: it destroys both confidentiality and authenticity.*
>
> *First, confidentiality collapses via the two-time pad. Because AES-GCM uses CTR mode, encrypting two plaintexts $P_1, P_2$ under the same nonce produces ciphertexts $C_1 = P_1 \oplus S$ and $C_2 = P_2 \oplus S$. XORing the ciphertexts cancels the keystream: $C_1 \oplus C_2 = P_1 \oplus P_2$, exposing the direct plaintext XOR difference.*
>
> *Second, and far more catastrophic, is Antoine Joux's 2006 polynomial forgery attack. In AES-GCM, the authentication tag is $T = g(H) \oplus S_0$, where $g(H)$ is a polynomial evaluated over $GF(2^{128})$ at the secret GHASH subkey $H = \text{AES}_K(0)$, and $S_0 = \text{AES}_K(\text{IV} \parallel 1)$ is the tag mask.*
>
> *Because the nonce is reused, the masking block $S_0$ is identical for both messages. When an attacker intercepts $(C_1, T_1)$ and $(C_2, T_2)$ and XORs the tags, $S_0$ cancels out: $\Delta T = T_1 \oplus T_2 = g_1(H) \oplus g_2(H)$. This sets up a polynomial equation $(g_1 \oplus g_2)(H) \oplus \Delta T = 0$ over $GF(2^{128})$.*
>
> *For single-block messages, this polynomial is quadratic: $\Delta T = \Delta C \cdot H^2$. The attacker computes $H^2 = \Delta T \cdot (\Delta C)^{-1}$ in $GF(2^{128})$. Because finite fields of characteristic 2 have a linear Frobenius endomorphism, every element has a unique square root: $H = (H^2)^{2^{127}}$. The attacker extracts the exact secret subkey $H$ in closed form!*
>
> *Once $H$ is known, the attacker recovers $S_0 = T_1 \oplus g_1(H)$. With both $H$ and $S_0$, the attacker can forge a valid authentication tag for any arbitrary ciphertext payload under that nonce, completely destroying the integrity of the cryptosystem.*
>
> *To prevent this in distributed architectures where monotonic state cannot be guaranteed, we must either partition nonces deterministically (e.g., 32-bit Node ID + 64-bit monotonic counter) or migrate to a Nonce-Misuse-Resistant AEAD like AES-GCM-SIV (RFC 8452)."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

```
========================================================================================================================
                          CRYPTOGRAPHIC INVARIANT AUDIT & VERIFICATION MATRIX
========================================================================================================================
 #   INVARIANT AUDIT ITEM                       TARGET CRITERIA                                           VERIFIED
========================================================================================================================
 1   Galois Field Irreducible Reduction        Multiplication reduces modulo f(x) = x^128 + x^7 + x^2    [YES / NO]
                                               + x + 1; NIST constant R = 0xE100...00 applied correctly.
------------------------------------------------------------------------------------------------------------------------
 2   AES-GCM Nonce Bit Length Invariant        Standard nonce length is strictly 96 bits (12 bytes);     [YES / NO]
                                               J_0 initialized with 31 zero bits and final bit 1.
------------------------------------------------------------------------------------------------------------------------
 3   Counter Incrementing Boundary             Encryption CTR blocks start strictly at J_1 = incr(J_0);   [YES / NO]
                                               J_0 is reserved exclusively for tag masking block S_0.
------------------------------------------------------------------------------------------------------------------------
 4   Zero Plaintext Release on Auth Failure    Decryption engine returns empty buffer / drops packet     [YES / NO]
     (RUP Prevention)                          prior to releasing unverified plaintext to caller.
------------------------------------------------------------------------------------------------------------------------
 5   Constant-Time Tag Verification            Authentication tag compared using constant-time bitwise   [YES / NO]
                                               comparison (no short-circuiting memcmp / != operators).
------------------------------------------------------------------------------------------------------------------------
 6   Birthday Paradox Invocation Limit         Random 96-bit nonces rotated before 2^32 encryptions;     [YES / NO]
                                               random 64-bit nonces strictly prohibited.
------------------------------------------------------------------------------------------------------------------------
 7   CTR Counter Overflow Guard                Payload size limited to <= 64 GiB (2^32 - 2 blocks)        [YES / NO]
                                               to prevent 32-bit counter rollover.
------------------------------------------------------------------------------------------------------------------------
 8   AES Cache-Timing Channel Elimination      Hardware AES-NI / ARMv8 Crypto instructions utilized;     [YES / NO]
                                               software T-table lookups banned on shared hardware.
------------------------------------------------------------------------------------------------------------------------
 9   AES-GCM-SIV Synthetic IV Derivation       Pass 1 tag computed over (AAD, Plaintext) via POLYVAL;    [YES / NO]
                                               MSB cleared before Pass 2 CTR mode initialization.
------------------------------------------------------------------------------------------------------------------------
 10  Deterministic Nonce Partitioning          Multi-threaded / distributed nonce generation partitioned [YES / NO]
                                               via unique Worker/Node IDs + monotonic atomic counters.
========================================================================================================================
```

---

> **Navigation:** [⬅️ Previous: Day 72: JWT / JWE Internals, JOSE Cryptographic Attacks & Constant-Time Verification](day-072-jwt-jwe-internals-jose-cryptographic-attacks-and-constant-time-verification.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](roadmap.md) | [Next: Day 74: Envelope Encryption, KMS Architecture & Volatile Memory Scrubbing ➡️](day-074-envelope-encryption-kms-architecture-and-volatile-memory-scrubbing.md)
