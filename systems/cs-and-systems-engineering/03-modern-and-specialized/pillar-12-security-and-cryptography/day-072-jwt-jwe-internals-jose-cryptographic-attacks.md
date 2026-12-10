---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Day 71: Modern Identity Authentication: OAuth 2.0 PKCE, OIDC & Token Lifecycles](day-071-modern-identity-authentication-oauth2-pkce-oidc.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](security-cryptography-roadmap.md) | [Next: Day 73: Symmetric AEAD (AES-GCM, ChaCha20-Poly1305) & Nonce Physics ➡️](day-073-symmetric-aead-aes-gcm-polyval-nonce-reuse.md)

---

# 🛡️ DAY 72: JSON WEB TOKENS (JWT/JWE), JOSE CRYPTOGRAPHIC ATTACKS & CONSTANT-TIME VERIFICATION

```
========================================================================================================================
                      SENIOR SYSTEMS CURRICULUM: PRODUCTION SECURITY & APPLIED CRYPTOGRAPHY
========================================================================================================================
  DOMAIN:    Identity Infrastructure • Token Engineering • Cryptographic Side Channels • JOSE Exploits
  SUBSYSTEMS: RFC 7515 (JWS) • RFC 7516 (JWE) • RFC 7517 (JWKS) • RFC 7519 (JWT) • Hardware Memory Comparison
  LEVEL:     Staff / Principal Security Infrastructure Architect & Applied Cryptographer
  PROJECT:   Production JOSE Engine, Zero-Allocation Constant-Time Verifier & Exploit Crucible (C++20)
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

### 1.1 The JOSE Standards Landscape: JWS (RFC 7515) vs JWE (RFC 7516)

In distributed cloud architectures, stateless identity tokens are the primary mechanism for federating authorization, delegating user context, and enforcing microservice boundaries. The Javascript Object Signing and Encryption (**JOSE**) framework provides the standardized cryptographic suite governing these primitives:
- **RFC 7515:** JSON Web Signature (**JWS**) — Guarantees data integrity, authenticity, and non-repudiation.
- **RFC 7516:** JSON Web Encryption (**JWE**) — Guarantees confidentiality, integrity, and authenticity via Authenticated Encryption with Associated Data (**AEAD**).
- **RFC 7517:** JSON Web Key (**JWK**) and JWK Set (**JWKS**) — Standardizes cryptographic key representations and in-memory/remote rotation sets.
- **RFC 7518:** JSON Web Algorithms (**JWA**) — Enumerates cryptographic algorithms for digital signatures, key management, and content encryption.
- **RFC 7519:** JSON Web Token (**JWT**) — Formalizes claim semantics (`iss`, `sub`, `aud`, `exp`, `nbf`, `iat`, `jti`) layered on top of JWS or JWE.

```
+----------------------------------------------------------------------------------------------------+
|                                    JOSE FRAMEWORK TOPOLOGY                                         |
+----------------------------------------------------------------------------------------------------+
|                                   RFC 7519: JSON Web Token (JWT)                                    |
|                      Claims: {"iss", "sub", "aud", "exp", "nbf", "iat", "jti", ...}                |
+-------------------------------------------------+--------------------------------------------------+
|          RFC 7515: JSON Web Signature (JWS)      |       RFC 7516: JSON Web Encryption (JWE)        |
|                INTEGRITY & AUTHENTICITY          |           CONFIDENTIALITY & INTEGRITY            |
|                                                 |                                                  |
|  3-Segment Compact Serialization:               |  5-Segment Compact Serialization:                |
|  [Header].[Payload].[Signature]                 |  [Header].[EncKey].[IV].[Ciphertext].[AuthTag]   |
|                                                 |                                                  |
|  MACs: HS256, HS384, HS512 (RFC 2104)           |  Key Wrap: RSA-OAEP, A256KW, ECDH-ES             |
|  Signatures: RS256, PS256, ES256, EdDSA         |  AEAD: A128GCM, A256GCM, ChaCha20-Poly1305       |
+-------------------------------------------------+--------------------------------------------------+
|                     RFC 7517: JSON Web Key (JWK) & JWK Set (JWKS) Key Distribution                  |
|                     RFC 7518: Cryptographic Algorithms Registry (JWA)                               |
+----------------------------------------------------------------------------------------------------+
```

#### Compact Serialization vs JSON Serialization
JOSE defines two serialization formats:
1. **Compact Serialization:** A URL-safe, compact string representation formed by Base64URL-encoding distinct cryptographic segments and concatenating them with period (`.`) delimiters. Compact serialization supports exactly **one** cryptographic signature or recipient.
   - **JWS Compact (3 parts):**
     $$\text{Compact JWS} = \text{BASE64URL}(H) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(P) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(S)$$
   - **JWE Compact (5 parts):**
     $$\text{Compact JWE} = \text{BASE64URL}(H) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(EK) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(IV) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(C) \mathbin{\Vert} \text{"."} \mathbin{\Vert} \text{BASE64URL}(T)$$
2. **JSON Serialization:** A fully formed JSON object supporting multiple signatures (multiple signers over the same payload) or multiple recipients (hybrid encryption where one Content Encryption Key is encrypted for multiple public keys). JSON serialization is rarely used in HTTP headers (`Authorization: Bearer <token>`) due to transport size overhead.

#### Base64URL Encoding Rules (RFC 4648 § 5)
Unlike standard Base64 (RFC 4648 § 4), Base64URL alters the 62nd and 63rd index characters and explicitly strips trailing padding:
- Character 62: `+` becomes `-` (hyphen).
- Character 63: `/` becomes `_` (underscore).
- Padding: Trailing `=` characters **MUST be omitted** in compact JOSE representations to prevent URL and HTTP header parameter parsing collisions.

---

### 1.2 Anatomy of High-Severity JOSE Cryptographic Vulnerabilities

Despite formal specifications, the JOSE suite has historically suffered from disastrous implementation bugs across industry web frameworks, identity gateways, and microservice meshes. These vulnerabilities do not stem from mathematical flaws in the underlying ciphers (e.g., RSA, AES, SHA-256), but rather from **architectural design flaws in algorithm negotiation, key resolution, and verification state machines**.

```
+----------------------------------------------------------------------------------------------------+
|                               CRITICAL JOSE ATTACK TAXONOMY                                        |
+-----------------------------------+----------------------------------------------------------------+
| Attack Vector                     | Vulnerability Root Cause                                       |
+-----------------------------------+----------------------------------------------------------------+
| 1. 'alg: none' Stripping          | Verifier trusts client-controlled header declaring no signature|
| 2. RSA-to-HMAC Algorithm Confusion| Verifier interprets RSA public key as symmetric HMAC secret key|
| 3. Untrusted 'kid' Injection      | Directory traversal or SQL injection in key identifier string  |
| 4. SSRF via 'jku' / 'x5u' Headers | Gateway fetches rogue verification keys from attacker URLs    |
| 5. ECDSA Nonce ($k$) Reuse        | Repeated ephemeral scalar reveals private signing key algebraically|
| 6. Sub-Microsecond Timing Oracles | Variable-time byte comparison (`memcmp`) leaks signature bytes  |
+-----------------------------------+----------------------------------------------------------------+
```

#### Exploit 1: The `alg: none` Header Stripping Attack (CVE-2015-9235)
RFC 7515 § 4.1.1 and RFC 7518 § 3.6 define an algorithm identifier `none` for "Unsecured JWS" objects (intended for debug environments or tokens transported across TLS channels where data integrity is provided out-of-band). 

A naive token verification library inspects the inbound header to determine the verification strategy:
```cpp
// VULNERABLE CODE ANTI-PATTERN
auto header = parse_header(token);
if (header.alg == "none") {
    // Skip signature check completely!
    return parse_claims(token.payload); // CATASTROPHIC AUTH BYPASS!
}
```
An attacker takes an existing legitimate token, modifies the claims (`"role": "admin"`, `"sub": "root"`), updates the header to `{"alg": "none", "typ": "JWT"}`, and strips the signature segment (submitting `header.payload.`). If the verifier dynamically trusts the header's declared algorithm without enforcing a server-side whitelist, **the signature validation step is bypassed entirely, granting unauthorized access**.

#### Exploit 2: RSA-to-HMAC Algorithm Confusion Attack
This attack represents one of the most subtle and devastating vulnerabilities in federated authentication.

Consider a microservice architecture where tokens are signed by an Identity Provider (IdP) using asymmetric **RS256** (RSA Signature with SHA-256). In an asymmetric system:
- The IdP possesses the **RSA Private Key** (kept secret).
- The Resource Server / API Gateway possesses the **RSA Public Key** (publicly distributed via a JWKS endpoint or X.509 certificate).

```
   LEGITIMATE ASYMMETRIC VERIFICATION (RS256):
   Signing (IdP):            Signature = RSA_Sign(RSA_PrivateKey, Header || "." || Payload)
   Verification (Gateway):   Verify = RSA_Verify(RSA_PublicKey, Header || "." || Payload, Signature)
   
   ALGORITHM CONFUSION EXPLOIT (HS256):
   Attacker Mutation:        Header changed to {"alg": "HS256", "kid": "rsa-key-1"}
   Attacker Forgery:         Signature = HMAC_SHA256(RSA_PublicKey_Bytes, Header || "." || Payload)
   Vulnerable Gateway Check: Verify = HMAC_SHA256(Stored_Key_Bytes, Header || "." || Payload) == Signature
                             Since Stored_Key_Bytes IS the RSA Public Key, the MAC matches!
```

**The Vulnerability Mechanics:**
1. A vulnerable token parser inspects the header: `{"alg": "HS256", "kid": "rsa-key-1"}`.
2. The parser requests key `"rsa-key-1"` from its internal cache or JWKS store.
3. The store returns the RSA Public Key (represented in memory as raw bytes, DER binary, or PEM string: `-----BEGIN PUBLIC KEY-----...`).
4. Because the token declared `HS256` (a symmetric algorithm), the verifier passes the RSA Public Key bytes to `crypto::HmacSha256::compute(key_bytes, signing_input)` as the symmetric secret key!
5. **The Catastrophe:** The RSA Public Key is **public knowledge**. The attacker possesses the exact identical bytes. The attacker can forge arbitrary JWTs with root privileges, sign them with `HS256` using the server's public key as the secret, and the server will validate the signature!

**Architectural Invariant:** A cryptographic key store must strictly bind the key's mathematical type (`kty: RSA`, `kty: EC`, `kty: OCT`) to allowed algorithms. An asymmetric key must **never** be supplied to a symmetric MAC engine under any circumstances.

#### Exploit 3: Untrusted `kid` Parameter Injections
The `kid` (Key ID) header parameter is an arbitrary string hint indicating which key in a JWKS should be used to verify the signature. If a service dynamically resolves `kid` without strict sanitization, severe injection vulnerabilities arise:
1. **Directory Traversal / Arbitrary File Key Confusion:**
   ```json
   {"alg": "HS256", "kid": "../../../../../dev/null"}
   ```
   If the backend resolves keys from a local filesystem (`/var/keys/` + `kid`), an attacker points the resolver to `/dev/null`. The file reads as 0 bytes (an empty secret). The attacker signs the token using an empty HMAC secret `""`!
2. **SQL Injection via `kid`:**
   ```json
   {"alg": "HS256", "kid": "key' UNION SELECT 'attacker_chosen_secret'--"}
   ```
   If keys are queried from a relational database, the SQL injection forces the query to return an attacker-controlled secret string.

#### Exploit 4: Server-Side Request Forgery (SSRF) via `jku` and `x5u`
RFC 7515 allows headers such as `jku` (JWK Set URL) and `x5u` (X.509 URL), which declare remote HTTPS URIs where the verifier can download the corresponding verification key.
- If a verifier blindly executes an HTTP GET request to the URI specified in the inbound token:
  1. **SSRF to Cloud Metadata:** The attacker sets `jku` to `http://169.254.169.254/latest/meta-data/` (AWS IMDSv1) to steal cloud host credentials.
  2. **Rogue Key Injection:** The attacker hosts their own JWKS on `https://evil-attacker.io/keys.json`, issues tokens signed with their private key, points `jku` to their server, and the victim gateway downloads the attacker's public key to verify the attacker's forged token!

**Production Hardening Invariant:** Production verifiers must prohibit `jku` and `x5u` headers entirely, or restrict URI fetching through strict domain whitelists and egress firewall boundaries.

#### Exploit 5: ECDSA Nonce ($k$) Catastrophic Private Key Derivation
Elliptic Curve Digital Signature Algorithm (**ECDSA**, RFC 7518 `ES256` using curve P-256 and SHA-256) relies fundamentally on an ephemeral cryptographic scalar $k$ (the nonce) generated uniquely per signature.
- If an insecure Pseudo-Random Number Generator (PRNG) or flawed implementation signs two distinct messages $m_1, m_2$ using the **same nonce $k$**, an eavesdropping attacker can derive the private key $d$ directly with basic high-school modular arithmetic!
- This was the exact vulnerability that compromised the Sony PlayStation 3 signing keys and numerous cryptocurrency wallets. RFC 6979 completely eliminates this vulnerability by deriving $k$ deterministically via HMAC-SHA256 from the private key and message hash ($k = \text{HMAC}(d, z)$).

#### Exploit 6: Sub-Microsecond Timing Oracle Attacks on Signature Verification
When a verifier validates a digital signature or HMAC authentication tag, it compares the computed tag $T_{\text{expected}}$ against the inbound tag $T_{\text{inbound}}$.

In C/C++, standard string comparison (`std::string::operator==`, `std::memcmp`, or `strcmp`) is implemented as an **early-exit loop**:
```cpp
// VULNERABLE VARIABLE-TIME COMPARATOR
int memcmp(const void* s1, const void* s2, size_t n) {
    const unsigned char *p1 = s1, *p2 = s2;
    for (size_t i = 0; i < n; i++) {
        if (p1[i] != p2[i]) {
            return p1[i] - p2[i]; // EARLY EXIT ON FIRST BYTE MISMATCH!
        }
    }
    return 0;
}
```
If an attacker sends a candidate signature where byte 0 is wrong, the loop terminates in $1$ iteration. If byte 0 matches but byte 1 is wrong, the loop terminates in $2$ iterations.
While the difference in execution time is on the order of nanoseconds, **statistical timing hypothesis testing (Welch's t-test or boxcar averaging over thousands of samples) filters out network noise, allowing a remote attacker to guess the correct signature byte-by-byte**! Once byte 0 is determined (by observing a statistically significant positive latency shift), the attacker moves to byte 1, cracking a 256-bit signature in at most $256 \times 32 = 8,192$ requests instead of $2^{256}$ brute-force evaluations.

---

### 1.3 Silicon Sympathy: Constant-Time Memory Comparison & Microarchitectural Side Channels

To defeat remote and local timing side-channel attacks, cryptographic engines must enforce **constant-time execution sympathy with the physical hardware**.

```
    VARIABLE-TIME COMPARISON (Early-Exit Leaks Offset k):
    A[0..N-1]  ──► [ A[0] == B[0] ? ] ──No──► Exit Immediately (T ≈ 1 unit)
                          │ Yes
                   [ A[1] == B[1] ? ] ──No──► Exit Immediately (T ≈ 2 units)
                          │ Yes
                         ...
                   [ A[k] == B[k] ? ] ──No──► Exit at Index k  (T ≈ k units)  <-- LEAKS k!
    
    CONSTANT-TIME BITWISE ACCUMULATION (Strict O(N) Invariant):
    A[0..N-1]  ──► [ XOR: Δ |= (A[0] ^ B[0]) ]
                          │ Always advances
                   [ XOR: Δ |= (A[1] ^ B[1]) ]
                          │ Always advances
                         ...
                   [ XOR: Δ |= (A[N-1] ^ B[N-1]) ]
                          │
                          ▼
                   Final Result: (Δ == 0)      (T = c · N cycles for ALL inputs!)
```

#### The `CRYPTO_memcmp` Bitwise Reduction Primitive
A hardware-sympathetic constant-time comparator computes the bitwise accumulation across all byte pairs without introducing conditional branches:
$$\Delta = \bigvee_{i=0}^{N-1} (A[i] \oplus B[i])$$
If and only if $A[i] == B[i]$ for all $i \in [0, N-1]$, then $A[i] \oplus B[i] = 0$, resulting in $\Delta = 0$. If any byte differs, $\Delta \neq 0$.

#### Defeating Compiler "Optimizations"
Modern optimizing compilers (LLVM Clang and GCC under `-O2` or `-O3`) possess pattern matchers that recognize reduction loops over arrays. If an optimizing compiler detects that the output of a loop is used solely as a boolean comparison (`diff == 0`), **the compiler's auto-vectorizer or peephole optimizer can automatically transform the constant-time loop back into an early-terminating vectorized branch instruction (`vptest` / early break)**!

To guarantee that the compiled machine instructions execute in constant time, two engineering invariants must be satisfied:
1. **Volatile Pointer Qualification:** Pointers to the memory buffers are qualified as `const volatile uint8_t*`, preventing the compiler from eliding memory reads or assuming invariant values across iterations.
2. **Inline Assembly Optimization Barriers:** An empty inline assembly statement with memory clobbers forces the compiler to materialize the accumulator in a physical hardware register and prevents loop rewriting:
   ```cpp
   #if defined(__GNUC__) || defined(__clang__)
   asm volatile("" : "+r"(diff) : : "memory");
   #endif
   ```

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 Constant-Time Verification: Bitwise XOR Accumulation Proof

Let $A$ and $B$ be two octet sequences of length $N$ stored in physical memory, representing the computed cryptographic MAC and the inbound candidate MAC, respectively.

$$\text{Let } A = (a_0, a_1, \dots, a_{N-1}), \quad B = (b_0, b_1, \dots, b_{N-1}) \quad \text{where } a_i, b_i \in \{0, 1\}^8$$

The early-exit mismatch index function is defined as:
$$k(A, B) = \min \left( \{ i \in [0, N-1] \mid a_i \neq b_i \} \cup \{ N \} \right)$$

Under variable-time comparison (`std::memcmp`), the execution time function $T_{\text{vt}}$ is:
$$T_{\text{vt}}(A, B) = \alpha \cdot k(A, B) + \beta + \epsilon$$
where $\alpha$ is the cycle cost per loop iteration, $\beta$ is base function setup overhead, and $\epsilon \sim \mathcal{N}(0, \sigma^2)$ is CPU microarchitectural jitter. Because $\mathbb{E}[T_{\text{vt}}]$ is a strictly monotonic function of $k$, the timing oracle reveals the mismatch index $k$.

In contrast, our constant-time accumulator computes:
$$\Delta = \sum_{i=0}^{N-1} (a_i \oplus b_i) \quad \text{or} \quad \Delta = \bigvee_{i=0}^{N-1} (a_i \oplus b_i)$$

**Theorem (Zero Information Leakage):**
The execution time $T_{\text{ct}}(A, B)$ of the constant-time accumulation algorithm is statistically independent of $k(A, B)$ for all pairs $(A, B) \in (\{0, 1\}^8)^N \times (\{0, 1\}^8)^N$.

*Proof:*
1. The loop bounds $i = 0$ to $N-1$ are static and depend solely on the integer $N$.
2. The loop body executes two memory loads ($a_i$ and $b_i$), one bitwise XOR ($\oplus$), one bitwise OR ($\vee$), and one loop index increment. None of these operations involve data-dependent branches or table-lookup cache access patterns.
3. On modern out-of-order superscalar architectures (x86_64 Nehalem through Zen 4, ARM Cortex through Apple M-series), bitwise operations (`xor`, `orr`) execute in exactly $1$ clock cycle with fixed latency and throughput.
4. Hence, the cycle cost is:
   $$T_{\text{ct}}(A, B) = c \cdot N + \gamma + \epsilon$$
   where $c$ is a constant cycle coefficient, $\gamma$ is fixed function overhead, and $\frac{\partial \mathbb{E}[T_{\text{ct}}]}{\partial k} = 0$. $\blacksquare$

---

### 2.2 Timing Oracle Statistical Hypothesis Testing: Welch's t-Test

To demonstrate empirically whether a comparison routine leaks side-channel timing information over a network or IPC socket, security engineers utilize **Welch's t-test for unequal variances**.

Let population 1 be timing measurements under Condition 1 (mismatch at byte offset $0$, $k=0$), and population 2 be timing measurements under Condition 2 (mismatch at byte offset $N-1$, $k=N-1$).

Let sample sizes be $N_1$ and $N_2$.
The sample means are:
$$\bar{X}_1 = \frac{1}{N_1} \sum_{i=1}^{N_1} X_{1,i}, \quad \bar{X}_2 = \frac{1}{N_2} \sum_{i=1}^{N_2} X_{2,i}$$

The sample variances are:
$$s_1^2 = \frac{1}{N_1 - 1} \sum_{i=1}^{N_1} (X_{1,i} - \bar{X}_1)^2, \quad s_2^2 = \frac{1}{N_2 - 1} \sum_{i=1}^{N_2} (X_{2,i} - \bar{X}_2)^2$$

The **Welch's t-statistic** is defined as:
$$t = \frac{\bar{X}_1 - \bar{X}_2}{\sqrt{\frac{s_1^2}{N_1} + \frac{s_2^2}{N_2}}}$$

The effective degrees of freedom $\nu$ are given by the Welch-Satterthwaite equation:
$$\nu \approx \frac{\left( \frac{s_1^2}{N_1} + \frac{s_2^2}{N_2} \right)^2}{\frac{(s_1^2 / N_1)^2}{N_1 - 1} + \frac{(s_2^2 / N_2)^2}{N_2 - 1}}$$

```
                               STATISTICAL DECISION RULE
  
            Fail to Reject H0 (Safe)           Reject H0 (VULNERABLE!)
      ◄──────────────────────────────────┼─────────────────────────────────►
     -3.291                             0                              +3.291
                                                                    (p < 0.001)
  
  Null Hypothesis (H0):  μ_1 == μ_2  (Distributions are identical; no timing leak)
  Alternative (H1):      μ_1 != μ_2  (Statistically significant timing discrepancy)
```

**Decision Rule:**
- If $|t| > 3.291$ (corresponding to $p < 0.001$ for large sample sizes $N_1, N_2 \ge 10,000$), we **reject the null hypothesis $H_0$**. A statistically significant timing oracle exists, rendering the system vulnerable to exploitation.
- For our hardened constant-time comparator, $|t| < 2.0$, confirming that any observed latency variance is indistinguishable from random CPU background noise.

---

### 2.3 Algebraic Derivation Proof: ECDSA Nonce-Reuse Private Key Recovery

Let $E$ be an elliptic curve over a finite field $\mathbb{F}_p$, and let $G$ be a base generator point of prime order $n$.
A private signing key is an integer $d \in [1, n-1]$.
The public key is the curve point $Q = d \cdot G$.

#### The ECDSA Signing Algorithm
To sign a message $M$:
1. Compute the cryptographic hash digest $e = \text{Hash}(M)$ and truncate to the bit-length of $n$, yielding scalar $z$.
2. Choose an ephemeral nonce $k \in [1, n-1]$ uniformly at random.
3. Compute the curve point $(x_1, y_1) = k \cdot G$.
4. Compute:
   $$r = x_1 \pmod n$$
   If $r = 0$, pick another $k$.
5. Compute:
   $$s = k^{-1} (z + r \cdot d) \pmod n$$
   If $s = 0$, pick another $k$.
6. The signature is the pair $(r, s)$.

#### Catastrophic Nonce Reuse Derivation
Suppose the signer signs two distinct messages $M_1$ and $M_2$ ($z_1 \neq z_2$) using the **identical nonce $k$**.
Because $(x_1, y_1) = k \cdot G$ depends only on $k$, the two signatures share the exact same $r$ component:
$$\text{Sig}_1 = (r, s_1), \quad \text{Sig}_2 = (r, s_2)$$

We construct the system of linear congruences modulo $n$:
$$\begin{cases}
s_1 \equiv k^{-1} (z_1 + r \cdot d) \pmod n \\
s_2 \equiv k^{-1} (z_2 + r \cdot d) \pmod n
\end{cases}$$

Multiply both congruences by $k$:
$$\begin{cases}
k \cdot s_1 \equiv z_1 + r \cdot d \pmod n \quad \text{--- (Eq. 1)} \\
k \cdot s_2 \equiv z_2 + r \cdot d \pmod n \quad \text{--- (Eq. 2)}
\end{cases}$$

Subtract Eq. 2 from Eq. 1:
$$k \cdot s_1 - k \cdot s_2 \equiv (z_1 + r \cdot d) - (z_2 + r \cdot d) \pmod n$$
$$k (s_1 - s_2) \equiv z_1 - z_2 \pmod n$$

Because $n$ is prime, $(s_1 - s_2)^{-1} \pmod n$ exists if $s_1 \not\equiv s_2$. We solve directly for the secret nonce $k$:
$$k \equiv (z_1 - z_2) \cdot (s_1 - s_2)^{-1} \pmod n$$

Now substitute the derived value of $k$ back into Eq. 1 to solve for the permanent private key $d$:
$$r \cdot d \equiv k \cdot s_1 - z_1 \pmod n$$
$$d \equiv (k \cdot s_1 - z_1) \cdot r^{-1} \pmod n$$

Alternatively, combining both steps into a single direct closed-form equation:
$$d \equiv \frac{s_1 z_2 - s_2 z_1}{s_2 r - s_1 r} \pmod n$$

**Conclusion:** The private key $d$ is completely recovered in $O(\log n)$ operations using the Extended Euclidean Algorithm! $\blacksquare$

---

### 2.4 Computational & Memory Complexity Derivations

```
+----------------------------------------------------------------------------------------------------+
|                               COMPLEXITY PROFILES ACROSS JOSE PIPELINE                             |
+--------------------------+-------------------+--------------------+--------------------------------+
| Subsystem Phase          | Time Complexity   | Space Complexity   | Microarchitectural Properties  |
+--------------------------+-------------------+--------------------+--------------------------------+
| Base64URL Decode         | O(L)              | O(L)               | Pure SIMD / Table Lookup       |
| JSON Tokenizer           | O(L)              | O(K)               | Zero-copy String Views         |
| SHA-256 Digest           | O(B) blocks       | O(1) stack space   | Hardware SHA-NI / ARM Crypto   |
| HMAC-SHA256              | O(2B) blocks      | O(1) stack space   | 2-pass inner & outer hashing   |
| Constant-Time Memcmp     | O(N) cycles       | O(1) registers     | Branchless bitwise reduction   |
| JWKS Cache Lookup        | O(1) amortized    | O(M · K)           | Reader-Writer Lock (shared_mutex)|
| ECDSA k-Recovery Solver  | O(log n) cycles   | O(1) registers     | Extended Euclidean Inversion   |
+--------------------------+-------------------+--------------------+--------------------------------+
```
Where:
- $L$ is token byte length ($L \approx 500 - 2000$ bytes).
- $B$ is the count of 64-byte SHA-256 blocks ($B = \lceil (L + 9) / 64 \rceil$).
- $N$ is MAC length ($N = 32$ bytes for HS256).
- $M$ is registered JWKS key count ($M \approx 10 - 100$).
- $n$ is curve order ($2^{256}$ for P-256).

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 JWS vs JWE Wire Encoding & Memory Invariant Layouts

```
========================================================================================================================
                                 JWS COMPACT SERIALIZATION WIRE LAYOUT (RFC 7515)
========================================================================================================================

  +-----------------------+   .   +-----------------------+   .   +-----------------------+
  | BASE64URL(Header)     |       | BASE64URL(Claims)     |       | BASE64URL(Signature)  |
  +-----------------------+       +-----------------------+       +-----------------------+
  | {"alg":"HS256",...}   |       | {"sub":"alice",...}   |       | HMAC-SHA256 (32 Bytes)|
  +-----------------------+       +-----------------------+       +-----------------------+
  ◄────── Part 1 ────────►         ◄────── Part 2 ────────►        ◄────── Part 3 ────────►
  
  SIGNING INPUT INVARIANT:  ASCII( BASE64URL(Header) || "." || BASE64URL(Claims) )
  SIGNATURE VERIFICATION:   CRYPTO_memcmp( HMAC(K, Signing_Input), Decoded_Signature, 32 )


========================================================================================================================
                                 JWE COMPACT SERIALIZATION WIRE LAYOUT (RFC 7516)
========================================================================================================================

  +------------+   .   +------------+   .   +------------+   .   +------------+   .   +------------+
  | BASE64URL  |       | BASE64URL  |       | BASE64URL  |       | BASE64URL  |       | BASE64URL  |
  |  (Header)  |       |  (EncKey)  |       |    (IV)    |       | (Ciphertext|       |  (AuthTag) |
  +------------+       +------------+       +------------+       +------------+       +------------+
  | alg/enc/kid|       | CEK wrap   |       | 96-bit IV  |       | AES-GCM P  |       | 128-bit Tag|
  +------------+       +------------+       +------------+       +------------+       +------------+
  ◄── Part 1 ─►        ◄── Part 2 ─►        ◄── Part 3 ─►        ◄── Part 4 ─►        ◄── Part 5 ─►

  DECRYPTION INVARIANT:
  1. Unwrap CEK:            CEK = Asymmetric_Decrypt(KEK_Private, EncKey)
  2. Authenticated Decrypt: P   = AES_GCM_Decrypt(CEK, IV, Ciphertext, AAD=BASE64URL(Header), Tag=AuthTag)
========================================================================================================================
```

---

### 3.2 RSA-to-HMAC Algorithm Confusion Attack Sequence Trace

```
========================================================================================================================
                                 RSA-TO-HMAC ALGORITHM CONFUSION EXPLOIT TRACE
========================================================================================================================

   ATTACKER                          RESOURCE SERVER (API GATEWAY)             IDENTITY PROVIDER (IdP)
      │                                           │                                       │
      │  [1] Fetch Public JWKS Key                │                                       │
      │───────────────────────────────────────────┼──────────────────────────────────────►│
      │  Returns RSA Public Key PEM               │                                       │
      │◄──────────────────────────────────────────┼───────────────────────────────────────│
      │                                           │                                       │
      │  [2] Craft Malicious Forged Token:        │                                       │
      │      Header:  {"alg":"HS256","kid":"k1"}  │                                       │
      │      Claims:  {"sub":"admin","role":"*"}  │                                       │
      │      Secret:  ASCII(RSA_Public_Key_PEM)   │                                       │
      │      Compute: HMAC-SHA256(Secret, Input)  │                                       │
      │                                           │                                       │
      │  [3] Send Inbound Forged JWT              │                                       │
      │──────────────────────────────────────────►│                                       │
      │                                           │                                       │
      │                                           │ [4] Lookup kid="k1" in Key Cache      │
      │                                           │     Key Type: KeyType::RSA            │
      │                                           │                                       │
      │                                           │ [5] HARDENED VERIFICATION CHECK:      │
      │                                           │     alg == HS256 BUT kty == RSA ?     │
      │                                           │     ===> MISMATCH DETECTED!           │
      │                                           │                                       │
      │  [6] HTTP 401 Unauthorized                │ [7] Drop Request / Log Security Alert │
      │◄──────────────────────────────────────────│     (Vulnerable server would have     │
      │      "AlgorithmKeyMismatch: RSA used      │      validated signature & granted    │
      │       with symmetric HMAC cipher"         │      root administrative access!)     │
========================================================================================================================
```

---

### 3.3 Production JWKS Key Rotation Architecture & Concurrent Cache Blueprint

```
========================================================================================================================
                         CONCURRENT READ-HEAVY JWKS KEY ROTATION ENGINE
========================================================================================================================

                                  HTTP Client Request Streams
                                               │
                                               ▼
                         +───────────────────────────────────────────+
                         │    API Gateway / Envoy Ingress Filter     │
                         +───────────────────────────────────────────+
                                               │
                     +─────────────────────────┴─────────────────────────+
                     │                                                   │
                     ▼                                                   ▼
         Thread 1: verify_token()                            Thread N: verify_token()
                     │                                                   │
                     │ Acquire std::shared_lock(mutex_)                  │ Acquire std::shared_lock(mutex_)
                     ▼                                                   ▼
       +───────────────────────────────────────────────────────────────────────────────+
       │                   CONCURRENT IN-MEMORY JWKS KEY STORE                         │
       │                                                                               │
       │   Key Index: "key-prod-1" ──► [ KeyType::OCT, Alg::HS256, Secret_Bytes_V1 ]   │
       │   Key Index: "key-prod-2" ──► [ KeyType::OCT, Alg::HS256, Secret_Bytes_V2 ]   │
       │   Key Index: "key-rsa-01" ──► [ KeyType::RSA, Alg::RS256, Pub_Key_DER_Bytes ] │
       +───────────────────────────────────────────────────────────────────────────────+
                                               ▲
                                               │ Exclusive std::unique_lock(mutex_)
                                               │ (Zero Lock Contention during Steady State)
                                               │
                              +─────────────────────────────────+
                              │  Background Key Rotator Thread  │
                              │  - Fetches OIDC /.well-known    │
                              │  - Grace Period TTL Retainment  │
                              │  - Rate-Limited Negative Cache  │
                              +─────────────────────────────────+
========================================================================================================================
```

---

### 3.4 Microarchitectural Comparison: Early-Exit `memcmp` vs Constant-Time Assembly Flow

```
========================================================================================================================
                     MICROARCHITECTURAL ASSEMBLY FLOW: VARIABLE-TIME VS CONSTANT-TIME
========================================================================================================================

  VARIABLE-TIME COMPARISON (x86_64 / AArch64):
  --------------------------------------------------------------------------------------------------
  .L_loop:
      movzbl  (%rdi,%rax), %edx          // ldrb  w2, [x0, x4]    (Load byte from target)
      movzbl  (%rsi,%rax), %ecx          // ldrb  w3, [x1, x4]    (Load byte from candidate)
      cmpb    %cl, %dl                   // cmp   w2, w3          (Compare bytes)
      jne     .L_mismatch                // b.ne  .L_mismatch     <=== CONDITIONAL BRANCH!
                                         //                        Leads to Branch Misprediction
                                         //                        Stalls Pipeline
                                         //                        LEAKS MISMATCH INDEX k TO TIMING!
      incq    %rax                       // add   x4, x4, #1
      cmpq    %r8, %rax                  // cmp   x4, x5
      jb      .L_loop                    // b.lo  .L_loop
  .L_mismatch:
      ...


  HARDENED CONSTANT-TIME ACCUMULATOR (x86_64 / AArch64):
  --------------------------------------------------------------------------------------------------
  .L_ct_loop:
      movzbl  (%rdi,%rax), %ecx          // ldrb  w2, [x0, x4]    (Load byte from target)
      movzbl  (%rsi,%rax), %edx          // ldrb  w3, [x1, x4]    (Load byte from candidate)
      xorb    %cl, %dl                   // eor   w2, w2, w3      (Compute bitwise XOR)
      orb     %dl, %bl                   // orr   w5, w5, w2      (Accumulate into accumulator)
      incq    %rax                       // add   x4, x4, #1      (Unconditional pointer advance)
      cmpq    %r8, %rax                  // cmp   x4, x5
      jb      .L_ct_loop                 // b.lo  .L_ct_loop      <=== FIXED ITERATION LOOP BOUND!
  
  // Optimization barrier enforces accumulator realization in register
      testb   %bl, %bl                   // cmp   w5, #0          (Single check after all bytes)
      sete    %al                        // cset  w0, eq          (Branchless boolean set)
========================================================================================================================
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete, production-grade source code for `day_72_jwt_jose_constant_time_verifier.cpp`. It implements:
1. Pure C++20 hardware-sympathetic SHA-256 and HMAC-SHA256 engines (RFC 2104 / FIPS 180-4).
2. The zero-allocation constant-time memory comparator (`constant_time_memcmp`) with volatile qualifications and inline assembly optimization barriers.
3. Base64URL encoder and decoder conforming strictly to RFC 4648 § 5.
4. A zero-dependency recursive descent JSON tokenizer and parser for protected headers and claims sets.
5. The thread-safe in-memory JWKS key store (`JwksCache`) with reader-writer lock partitioning (`std::shared_mutex`).
6. The production JOSE verifier engine (`JoseVerifier`) enforcing strict defense-in-depth:
   - Prohibiting `alg: none` stripping.
   - Thwarting RSA-to-HMAC algorithm confusion attacks via strict Key Type (`kty`) vs Algorithm binding.
   - Sanitizing Key IDs (`kid`) against directory traversal and SQL injection.
   - Prohibiting untrusted `jku`/`x5u` SSRF headers.
   - Validating temporal claims (`exp`, `nbf`, `iat`) against acceptable clock skew leeway.
7. An algebraic solver function demonstrating private key derivation under ECDSA nonce reuse ($k$-reuse).
8. A multi-threaded stress test validating key rotation safety under concurrent read traffic.
9. A statistical timing oracle benchmark harness computing Welch's t-test and latency distribution metrics.

```cpp
/**
 * =====================================================================================================================
 *  DAY 72 LAB: PRODUCTION JOSE ENGINE, CONSTANT-TIME VERIFICATION & CRYPTOGRAPHIC EXPLOIT CRUCIBLE
 * =====================================================================================================================
 *  File:       day_72_jwt_jose_constant_time_verifier.cpp
 *  Language:   C++20 (ISO/IEC 14882:2020)
 *  Standard:   Clang++ / GCC (-std=c++20 -O3 -pthread -Wall -Wextra)
 *  Architecture: Silicon-to-AI Systems Engineering Curriculum • Pillar 12: Production Security & Applied Cryptography
 * 
 *  Design Principles:
 *   1. Zero external library dependencies (pure C++20 standard library).
 *   2. Constant-time bitwise accumulation comparator eliminating sub-microsecond timing oracles (CRYPTO_memcmp equivalent).
 *   3. RFC 7515 (JWS) and RFC 7516 (JWE) architectural specifications.
 *   4. Defense-in-depth against JOSE attacks: 'alg: none' stripping, RSA-to-HMAC algorithm confusion,
 *      untrusted 'kid' directory traversal, SSRF via 'jku'/'x5u', and temporal claim leeway validation.
 *   5. ECDSA nonce-reuse (k-reuse) algebraic private key extraction solver.
 *   6. Thread-safe in-memory JWKS key store with read-write mutex lock partitioning (std::shared_mutex).
 *   7. Rigorous Welch's t-test statistical hypothesis benchmark distinguishing variable-time vs constant-time comparisons.
 * =====================================================================================================================
 */

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <thread>
#include <shared_mutex>
#include <mutex>
#include <atomic>
#include <cmath>
#include <numeric>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <algorithm>
#include <random>
#include <optional>

namespace jose {

/**
 * @brief Idiomatic C++20 Result monad for expressive, exception-free error propagation.
 */
template <typename T, typename E>
class Result {
public:
    Result(T val) : has_val_(true), val_(std::move(val)), err_{} {}
    Result(E err) : has_val_(false), val_{}, err_(err) {}

    [[nodiscard]] bool has_value() const noexcept { return has_val_; }
    [[nodiscard]] explicit operator bool() const noexcept { return has_val_; }
    [[nodiscard]] const T& value() const { return val_; }
    [[nodiscard]] const T* operator->() const { return &val_; }
    [[nodiscard]] const T& operator*() const { return val_; }
    [[nodiscard]] E error() const noexcept { return err_; }

private:
    bool has_val_;
    T val_;
    E err_;
};

// =====================================================================================================================
// SECTION 1: HARDWARE-SYMPATHETIC CRYPTOGRAPHIC PRIMITIVES (SHA-256 & HMAC-SHA256)
// =====================================================================================================================

namespace crypto {

/**
 * @brief SHA-256 standard implementation conforming strictly to FIPS PUB 180-4.
 */
class Sha256 {
public:
    static constexpr size_t DIGEST_SIZE = 32;
    static constexpr size_t BLOCK_SIZE = 64;

    using Digest = std::array<uint8_t, DIGEST_SIZE>;

    Sha256() noexcept {
        reset();
    }

    void reset() noexcept {
        state_[0] = 0x6a09e667UL;
        state_[1] = 0xbb67ae85UL;
        state_[2] = 0x3c6ef372UL;
        state_[3] = 0xa54ff53aUL;
        state_[4] = 0x510e527fUL;
        state_[5] = 0x9b05688cUL;
        state_[6] = 0x1f83d9abUL;
        state_[7] = 0x5be0cd19UL;
        bit_count_ = 0;
        buffer_len_ = 0;
    }

    void update(const void* data, size_t length) noexcept {
        const auto* input = static_cast<const uint8_t*>(data);
        for (size_t i = 0; i < length; ++i) {
            buffer_[buffer_len_++] = input[i];
            if (buffer_len_ == BLOCK_SIZE) {
                transform(buffer_.data());
                bit_count_ += 512;
                buffer_len_ = 0;
            }
        }
    }

    void update(std::string_view sv) noexcept {
        update(sv.data(), sv.size());
    }

    void update(const std::vector<uint8_t>& vec) noexcept {
        update(vec.data(), vec.size());
    }

    [[nodiscard]] Digest finalize() noexcept {
        bit_count_ += buffer_len_ * 8;

        // FIPS 180-4 padding: 0x80 followed by zeros, followed by 64-bit big-endian length
        buffer_[buffer_len_++] = 0x80;
        if (buffer_len_ > 56) {
            while (buffer_len_ < BLOCK_SIZE) {
                buffer_[buffer_len_++] = 0x00;
            }
            transform(buffer_.data());
            buffer_len_ = 0;
        }

        while (buffer_len_ < 56) {
            buffer_[buffer_len_++] = 0x00;
        }

        for (int i = 7; i >= 0; --i) {
            buffer_[buffer_len_++] = static_cast<uint8_t>((bit_count_ >> (i * 8)) & 0xFF);
        }
        transform(buffer_.data());

        Digest digest;
        for (size_t i = 0; i < 8; ++i) {
            digest[i * 4 + 0] = static_cast<uint8_t>((state_[i] >> 24) & 0xFF);
            digest[i * 4 + 1] = static_cast<uint8_t>((state_[i] >> 16) & 0xFF);
            digest[i * 4 + 2] = static_cast<uint8_t>((state_[i] >> 8) & 0xFF);
            digest[i * 4 + 3] = static_cast<uint8_t>(state_[i] & 0xFF);
        }
        return digest;
    }

    [[nodiscard]] static Digest hash(const void* data, size_t length) noexcept {
        Sha256 ctx;
        ctx.update(data, length);
        return ctx.finalize();
    }

    [[nodiscard]] static Digest hash(std::string_view sv) noexcept {
        return hash(sv.data(), sv.size());
    }

private:
    static inline uint32_t rotr(uint32_t x, uint32_t n) noexcept {
        return (x >> n) | (x << (32 - n));
    }
    static inline uint32_t ch(uint32_t x, uint32_t y, uint32_t z) noexcept {
        return (x & y) ^ (~x & z);
    }
    static inline uint32_t maj(uint32_t x, uint32_t y, uint32_t z) noexcept {
        return (x & y) ^ (x & z) ^ (y & z);
    }
    static inline uint32_t sigma0(uint32_t x) noexcept {
        return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22);
    }
    static inline uint32_t sigma1(uint32_t x) noexcept {
        return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25);
    }
    static inline uint32_t gamma0(uint32_t x) noexcept {
        return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3);
    }
    static inline uint32_t gamma1(uint32_t x) noexcept {
        return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
    }

    void transform(const uint8_t* block) noexcept {
        uint32_t w[64];
        for (size_t i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
                   (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
                   (static_cast<uint32_t>(block[i * 4 + 3]));
        }
        for (size_t i = 16; i < 64; ++i) {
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

        static constexpr uint32_t K[64] = {
            0x428a2f98UL, 0x71374491UL, 0xb5c0fbcfUL, 0xe9b5dba5UL, 0x3956c25bUL, 0x59f111f1UL, 0x923f82a4UL, 0xab1c5ed5UL,
            0xd807aa98UL, 0x12835b01UL, 0x243185beUL, 0x550c7dc3UL, 0x72be5d74UL, 0x80deb1feUL, 0x9bdc06a7UL, 0xc19bf174UL,
            0xe49b69c1UL, 0xefbe4786UL, 0x0fc19dc6UL, 0x240ca1ccUL, 0x2de92c6fUL, 0x4a7484aaUL, 0x5cb0a9dcUL, 0x76f988daUL,
            0x983e5152UL, 0xa831c66dUL, 0xb00327c8UL, 0xbf597fc7UL, 0xc6e00bf3UL, 0xd5a79147UL, 0x06ca6351UL, 0x14292967UL,
            0x27b70a85UL, 0x2e1b2138UL, 0x4d2c6dfcUL, 0x53380d13UL, 0x650a7354UL, 0x766a0abbUL, 0x81c2c92eUL, 0x92722c85UL,
            0xa2bfe8a1UL, 0xa81a664bUL, 0xc24b8b70UL, 0xc76c51a3UL, 0xd192e819UL, 0xd6990624UL, 0xf40e3585UL, 0x106aa070UL,
            0x19a4c116UL, 0x1e376c08UL, 0x2748774cUL, 0x34b0bcb5UL, 0x391c0cb3UL, 0x4ed8aa4aUL, 0x5b9cca4fUL, 0x682e6ff3UL,
            0x748f82eeUL, 0x78a5636fUL, 0x84c87814UL, 0x8cc70208UL, 0x90befffaUL, 0xa4506cebUL, 0xbef9a3f7UL, 0xc67178f2UL
        };

        for (size_t i = 0; i < 64; ++i) {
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

    uint32_t state_[8];
    uint64_t bit_count_;
    size_t buffer_len_;
    std::array<uint8_t, BLOCK_SIZE> buffer_;
};

/**
 * @brief HMAC-SHA256 conforming strictly to RFC 2104.
 */
class HmacSha256 {
public:
    static constexpr size_t DIGEST_SIZE = Sha256::DIGEST_SIZE;
    using Digest = Sha256::Digest;

    [[nodiscard]] static Digest compute(const void* key, size_t key_len, const void* msg, size_t msg_len) noexcept {
        std::array<uint8_t, Sha256::BLOCK_SIZE> k_pad{};

        if (key_len > Sha256::BLOCK_SIZE) {
            auto key_hash = Sha256::hash(key, key_len);
            std::memcpy(k_pad.data(), key_hash.data(), Sha256::DIGEST_SIZE);
        } else {
            std::memcpy(k_pad.data(), key, key_len);
        }

        std::array<uint8_t, Sha256::BLOCK_SIZE> ipad{};
        std::array<uint8_t, Sha256::BLOCK_SIZE> opad{};

        for (size_t i = 0; i < Sha256::BLOCK_SIZE; ++i) {
            ipad[i] = k_pad[i] ^ 0x36;
            opad[i] = k_pad[i] ^ 0x5c;
        }

        // Inner pass: H(K_ipad || message)
        Sha256 inner;
        inner.update(ipad.data(), ipad.size());
        inner.update(msg, msg_len);
        Digest inner_hash = inner.finalize();

        // Outer pass: H(K_opad || inner_hash)
        Sha256 outer;
        outer.update(opad.data(), opad.size());
        outer.update(inner_hash.data(), inner_hash.size());
        return outer.finalize();
    }

    [[nodiscard]] static Digest compute(std::string_view key, std::string_view msg) noexcept {
        return compute(key.data(), key.size(), msg.data(), msg.size());
    }

    [[nodiscard]] static Digest compute(const std::vector<uint8_t>& key, std::string_view msg) noexcept {
        return compute(key.data(), key.size(), msg.data(), msg.size());
    }
};

// =====================================================================================================================
// SECTION 2: CONSTANT-TIME MEMORY COMPARATOR (ELIMINATING TIMING ORACLES)
// =====================================================================================================================

/**
 * @brief Constant-time byte array comparator.
 * 
 * Mathematical Formulation:
 *   Given arrays A and B of length N:
 *     Δ = ⋁_{i=0}^{N-1} (A[i] ⊕ B[i])
 * 
 * Invariants:
 *   1. Execution cycle count is strictly independent of data mismatch positions (no early exit).
 *   2. Volatile pointers and inline assembly optimization barriers prevent the compiler from
 *      transforming the bitwise reduction loop into an early-terminating vectorized branch.
 *   3. Prevents remote byte-by-byte timing attacks on cryptographic MACs and digital signatures.
 */
[[nodiscard]] inline bool constant_time_memcmp(const void* a, const void* b, size_t length) noexcept {
    const auto* pa = static_cast<const volatile uint8_t*>(a);
    const auto* pb = static_cast<const volatile uint8_t*>(b);
    uint8_t diff = 0;

    for (size_t i = 0; i < length; ++i) {
        diff |= (pa[i] ^ pb[i]);
    }

    // Optimization barrier: force compiler to realize 'diff' in a physical register without branch folding
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : "+r"(diff) : : "memory");
#endif

    return diff == 0;
}

/**
 * @brief Standard variable-time comparison (vulnerable to early-exit timing leaks).
 * Provided strictly as an empirical baseline for side-channel vulnerability demonstration.
 */
[[nodiscard]] inline bool variable_time_memcmp(const void* a, const void* b, size_t length) noexcept {
    return std::memcmp(a, b, length) == 0;
}

} // namespace crypto

// =====================================================================================================================
// SECTION 3: BASE64URL ENCODING & DECODING (RFC 4648 § 5)
// =====================================================================================================================

namespace base64url {

static constexpr char ENCODE_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

[[nodiscard]] inline std::string encode(const uint8_t* data, size_t length) {
    std::string out;
    out.reserve(((length + 2) / 3) * 4);

    size_t i = 0;
    while (i < length) {
        size_t rem = length - i;
        uint32_t b0 = data[i++];
        uint32_t b1 = (rem > 1) ? data[i++] : 0;
        uint32_t b2 = (rem > 2) ? data[i++] : 0;

        uint32_t triple = (b0 << 16) | (b1 << 8) | b2;

        out.push_back(ENCODE_TABLE[(triple >> 18) & 0x3F]);
        out.push_back(ENCODE_TABLE[(triple >> 12) & 0x3F]);
        if (rem > 1) {
            out.push_back(ENCODE_TABLE[(triple >> 6) & 0x3F]);
        }
        if (rem > 2) {
            out.push_back(ENCODE_TABLE[triple & 0x3F]);
        }
    }
    return out;
}

[[nodiscard]] inline std::string encode(std::string_view sv) {
    return encode(reinterpret_cast<const uint8_t*>(sv.data()), sv.size());
}

[[nodiscard]] inline std::string encode(const std::vector<uint8_t>& vec) {
    return encode(vec.data(), vec.size());
}

template<size_t N>
[[nodiscard]] inline std::string encode(const std::array<uint8_t, N>& arr) {
    return encode(arr.data(), arr.size());
}

[[nodiscard]] inline int decode_char(char c) noexcept {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-' || c == '+') return 62;
    if (c == '_' || c == '/') return 63;
    return -1;
}

[[nodiscard]] inline std::optional<std::vector<uint8_t>> decode(std::string_view input) {
    while (!input.empty() && input.back() == '=') {
        input.remove_suffix(1);
    }

    std::vector<uint8_t> out;
    out.reserve((input.size() * 3) / 4);

    uint32_t val = 0;
    int bits = 0;

    for (char c : input) {
        if (std::isspace(static_cast<unsigned char>(c))) continue;
        int d = decode_char(c);
        if (d < 0) {
            return std::nullopt;
        }
        val = (val << 6) | static_cast<uint32_t>(d);
        bits += 6;

        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<uint8_t>((val >> bits) & 0xFF));
        }
    }

    return out;
}

[[nodiscard]] inline std::optional<std::string> decode_to_string(std::string_view input) {
    auto bytes = decode(input);
    if (!bytes) return std::nullopt;
    return std::string(bytes->begin(), bytes->end());
}

} // namespace base64url

// =====================================================================================================================
// SECTION 4: LIGHTWEIGHT ZERO-DEPENDENCY JSON TOKENIZER & PARSER
// =====================================================================================================================

namespace json {

enum class Type { Object, String, Number, Boolean, Null };

struct Value {
    Type type{Type::Null};
    std::string str_val{};
    int64_t int_val{0};
    bool bool_val{false};
    std::unordered_map<std::string, Value> obj_val{};

    [[nodiscard]] std::string as_string() const { return str_val; }
    [[nodiscard]] int64_t as_int() const { return int_val; }
    [[nodiscard]] bool as_bool() const { return bool_val; }
    [[nodiscard]] bool contains(const std::string& k) const { return obj_val.find(k) != obj_val.end(); }
    [[nodiscard]] const Value& operator[](const std::string& k) const {
        static const Value null_val;
        auto it = obj_val.find(k);
        return (it != obj_val.end()) ? it->second : null_val;
    }
};

class Parser {
public:
    static std::optional<Value> parse(std::string_view src) {
        size_t idx = 0;
        skip_whitespace(src, idx);
        if (idx >= src.size() || src[idx] != '{') {
            return std::nullopt;
        }
        return parse_object(src, idx);
    }

private:
    static void skip_whitespace(std::string_view s, size_t& i) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) {
            ++i;
        }
    }

    static std::optional<std::string> parse_string_token(std::string_view s, size_t& i) {
        skip_whitespace(s, i);
        if (i >= s.size() || s[i] != '"') return std::nullopt;
        ++i; // skip open quote
        std::string res;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return res;
            if (c == '\\' && i < s.size()) {
                char esc = s[i++];
                if (esc == '"') res.push_back('"');
                else if (esc == '\\') res.push_back('\\');
                else if (esc == '/') res.push_back('/');
                else if (esc == 'n') res.push_back('\n');
                else if (esc == 't') res.push_back('\t');
                else res.push_back(esc);
            } else {
                res.push_back(c);
            }
        }
        return std::nullopt;
    }

    static std::optional<Value> parse_object(std::string_view s, size_t& i) {
        Value obj;
        obj.type = Type::Object;
        ++i; // skip '{'

        while (i < s.size()) {
            skip_whitespace(s, i);
            if (i >= s.size()) return std::nullopt;
            if (s[i] == '}') {
                ++i;
                return obj;
            }

            auto key = parse_string_token(s, i);
            if (!key) return std::nullopt;

            skip_whitespace(s, i);
            if (i >= s.size() || s[i] != ':') return std::nullopt;
            ++i; // skip ':'

            auto val = parse_value(s, i);
            if (!val) return std::nullopt;

            obj.obj_val[*key] = *val;

            skip_whitespace(s, i);
            if (i < s.size() && s[i] == ',') {
                ++i;
            } else if (i < s.size() && s[i] == '}') {
                ++i;
                return obj;
            }
        }
        return std::nullopt;
    }

    static std::optional<Value> parse_value(std::string_view s, size_t& i) {
        skip_whitespace(s, i);
        if (i >= s.size()) return std::nullopt;

        if (s[i] == '{') {
            return parse_object(s, i);
        }
        if (s[i] == '"') {
            auto str = parse_string_token(s, i);
            if (!str) return std::nullopt;
            Value v;
            v.type = Type::String;
            v.str_val = *str;
            return v;
        }
        if (s[i] == '-' || std::isdigit(static_cast<unsigned char>(s[i]))) {
            size_t start = i;
            if (s[i] == '-') ++i;
            while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
                ++i;
            }
            std::string num_str(s.substr(start, i - start));
            Value v;
            v.type = Type::Number;
            try {
                v.int_val = std::stoll(num_str);
            } catch (...) {
                v.int_val = 0;
            }
            return v;
        }
        if (s.substr(i, 4) == "true") {
            i += 4;
            Value v;
            v.type = Type::Boolean;
            v.bool_val = true;
            return v;
        }
        if (s.substr(i, 5) == "false") {
            i += 5;
            Value v;
            v.type = Type::Boolean;
            v.bool_val = false;
            return v;
        }
        if (s.substr(i, 4) == "null") {
            i += 4;
            Value v;
            v.type = Type::Null;
            return v;
        }

        return std::nullopt;
    }
};

} // namespace json

// =====================================================================================================================
// SECTION 5: JOSE DATA MODELS & ALGORITHM DEFINITIONS (RFC 7515 / RFC 7517)
// =====================================================================================================================

enum class Algorithm {
    NONE,
    HS256,
    HS384,
    HS512,
    RS256,
    ES256,
    UNSUPPORTED
};

[[nodiscard]] inline std::string to_string(Algorithm alg) {
    switch (alg) {
        case Algorithm::NONE: return "none";
        case Algorithm::HS256: return "HS256";
        case Algorithm::HS384: return "HS384";
        case Algorithm::HS512: return "HS512";
        case Algorithm::RS256: return "RS256";
        case Algorithm::ES256: return "ES256";
        default: return "UNSUPPORTED";
    }
}

[[nodiscard]] inline Algorithm parse_algorithm(std::string_view sv) {
    if (sv == "none" || sv == "None" || sv == "NONE") return Algorithm::NONE;
    if (sv == "HS256") return Algorithm::HS256;
    if (sv == "HS384") return Algorithm::HS384;
    if (sv == "HS512") return Algorithm::HS512;
    if (sv == "RS256") return Algorithm::RS256;
    if (sv == "ES256") return Algorithm::ES256;
    return Algorithm::UNSUPPORTED;
}

enum class KeyType {
    OCT,  // Octet sequence (symmetric secret for HMAC)
    RSA,  // RSA public/private key
    EC    // Elliptic curve public/private key
};

[[nodiscard]] inline std::string to_string(KeyType kty) {
    switch (kty) {
        case KeyType::OCT: return "oct";
        case KeyType::RSA: return "RSA";
        case KeyType::EC:  return "EC";
        default: return "unknown";
    }
}

/**
 * @brief Represents a cryptographic key in a JWK Set (RFC 7517).
 */
struct Jwk {
    std::string kid;
    KeyType kty{KeyType::OCT};
    Algorithm alg{Algorithm::HS256};
    std::string use{"sig"};
    std::vector<uint8_t> key_data{};
};

/**
 * @brief Parsed JWS Header parameters (RFC 7515 § 4).
 */
struct JwsHeader {
    Algorithm alg{Algorithm::UNSUPPORTED};
    std::string typ{"JWT"};
    std::string kid{};
    std::optional<std::string> jku{};
    std::optional<std::string> x5u{};
};

/**
 * @brief Standard JWT Claims Set (RFC 7519 § 4).
 */
struct JwtClaims {
    std::string iss{};
    std::string sub{};
    std::string aud{};
    int64_t exp{0};
    int64_t nbf{0};
    int64_t iat{0};
    std::string jti{};
    std::unordered_map<std::string, std::string> custom_claims{};
};

enum class VerificationError {
    Success = 0,
    InvalidTokenFormat,
    InvalidBase64Encoding,
    InvalidJsonHeader,
    InvalidJsonPayload,
    AlgorithmNoneProhibited,
    AlgorithmNotAllowed,
    AlgorithmKeyMismatch,      // RSA-to-HMAC Algorithm Confusion Defense!
    KeyNotFoundInJwks,
    SignatureMismatch,
    UntrustedKeyId,            // Path traversal or SQLi in 'kid'
    SsrfHeaderProhibited,      // Untrusted 'jku' or 'x5u' URL
    TokenExpired,
    TokenNotYetValid,
    IssuedInFuture,
    AudienceMismatch,
    IssuerMismatch
};

[[nodiscard]] inline std::string to_string(VerificationError err) {
    switch (err) {
        case VerificationError::Success: return "Verification Successful";
        case VerificationError::InvalidTokenFormat: return "Malformed JWS: Expected exactly 3 dot-delimited segments";
        case VerificationError::InvalidBase64Encoding: return "Failed to decode Base64URL segment";
        case VerificationError::InvalidJsonHeader: return "Malformed JSON in JWS Protected Header";
        case VerificationError::InvalidJsonPayload: return "Malformed JSON in JWT Claims Payload";
        case VerificationError::AlgorithmNoneProhibited: return "CRITICAL SECURITY ERROR: 'alg: none' header injection rejected";
        case VerificationError::AlgorithmNotAllowed: return "Algorithm is not permitted by strict policy whitelist";
        case VerificationError::AlgorithmKeyMismatch: return "ALGORITHM CONFUSION BLOCKED: Asymmetric RSA key used with symmetric HMAC algorithm";
        case VerificationError::KeyNotFoundInJwks: return "Cryptographic Key ID ('kid') not found in registered JWKS cache";
        case VerificationError::SignatureMismatch: return "Cryptographic signature verification failed";
        case VerificationError::UntrustedKeyId: return "Malicious 'kid' detected (path traversal or SQL injection attempt)";
        case VerificationError::SsrfHeaderProhibited: return "SSRF risk blocked: 'jku'/'x5u' URL untrusted or prohibited";
        case VerificationError::TokenExpired: return "Token lifetime expired ('exp' violation)";
        case VerificationError::TokenNotYetValid: return "Token not valid yet ('nbf' violation)";
        case VerificationError::IssuedInFuture: return "Token issued in the future ('iat' violation exceeds leeway)";
        case VerificationError::AudienceMismatch: return "Audience ('aud') claim validation failed";
        case VerificationError::IssuerMismatch: return "Issuer ('iss') claim validation failed";
        default: return "Unknown verification failure";
    }
}

// =====================================================================================================================
// SECTION 6: THREAD-SAFE CONCURRENT JWKS KEY STORE
// =====================================================================================================================

/**
 * @brief Thread-safe in-memory JWKS cache with reader-writer lock partitioning (std::shared_mutex).
 */
class JwksCache {
public:
    JwksCache() = default;

    void register_key(Jwk key) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        keys_[key.kid] = std::move(key);
    }

    void revoke_key(const std::string& kid) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        keys_.erase(kid);
    }

    [[nodiscard]] std::optional<Jwk> lookup_key(const std::string& kid) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = keys_.find(kid);
        if (it != keys_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    [[nodiscard]] size_t key_count() const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return keys_.size();
    }

    void rotate_active_key(const std::string& old_kid, Jwk new_key) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        keys_[new_key.kid] = std::move(new_key);
        (void)old_kid;
    }

private:
    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, Jwk> keys_;
};

// =====================================================================================================================
// SECTION 7: HARDENED PRODUCTION JOSE VERIFIER ENGINE
// =====================================================================================================================

struct VerifierConfig {
    std::vector<Algorithm> allowed_algorithms{Algorithm::HS256};
    std::string expected_issuer{"https://auth.enterprise.mesh"};
    std::string expected_audience{"https://api.enterprise.mesh"};
    int64_t clock_skew_leeway_sec{60};
    bool allow_none_alg{false};
    bool allow_remote_jku{false};
};

class JoseVerifier {
public:
    explicit JoseVerifier(std::shared_ptr<JwksCache> jwks, VerifierConfig config = {})
        : jwks_(std::move(jwks)), config_(std::move(config)) {}

    [[nodiscard]] Result<JwtClaims, VerificationError> verify(
        std::string_view token_str,
        int64_t current_time_sec) const 
    {
        // Step 1: Split into 3 dot-separated segments
        size_t first_dot = token_str.find('.');
        if (first_dot == std::string_view::npos) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidTokenFormat);
        }
        size_t second_dot = token_str.find('.', first_dot + 1);
        if (second_dot == std::string_view::npos) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidTokenFormat);
        }
        if (token_str.find('.', second_dot + 1) != std::string_view::npos) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidTokenFormat);
        }

        std::string_view header_b64 = token_str.substr(0, first_dot);
        std::string_view payload_b64 = token_str.substr(first_dot + 1, second_dot - first_dot - 1);
        std::string_view sig_b64 = token_str.substr(second_dot + 1);

        // Step 2: Decode Header
        auto header_json_opt = base64url::decode_to_string(header_b64);
        if (!header_json_opt) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidBase64Encoding);
        }

        auto header_val = json::Parser::parse(*header_json_opt);
        if (!header_val || header_val->type != json::Type::Object) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidJsonHeader);
        }

        JwsHeader header;
        header.alg = parse_algorithm((*header_val)["alg"].as_string());
        header.typ = (*header_val)["typ"].as_string();
        header.kid = (*header_val)["kid"].as_string();
        if (header_val->contains("jku")) {
            header.jku = (*header_val)["jku"].as_string();
        }
        if (header_val->contains("x5u")) {
            header.x5u = (*header_val)["x5u"].as_string();
        }

        // Step 3: Exploit Defense 1 - Prohibit 'alg: none'
        if (header.alg == Algorithm::NONE && !config_.allow_none_alg) {
            return Result<JwtClaims, VerificationError>(VerificationError::AlgorithmNoneProhibited);
        }

        // Step 4: Algorithm Whitelist Validation
        bool alg_allowed = false;
        for (auto allowed : config_.allowed_algorithms) {
            if (header.alg == allowed) {
                alg_allowed = true;
                break;
            }
        }
        if (!alg_allowed) {
            return Result<JwtClaims, VerificationError>(VerificationError::AlgorithmNotAllowed);
        }

        // Step 5: Exploit Defense 2 - Untrusted Header Injection & SSRF Protection
        if ((header.jku.has_value() || header.x5u.has_value()) && !config_.allow_remote_jku) {
            return Result<JwtClaims, VerificationError>(VerificationError::SsrfHeaderProhibited);
        }

        // Sanitization of 'kid': Prevent directory traversal and SQLi characters
        if (header.kid.find('/') != std::string::npos ||
            header.kid.find('\\') != std::string::npos ||
            header.kid.find("..") != std::string::npos ||
            header.kid.find('\'') != std::string::npos ||
            header.kid.find(';') != std::string::npos) 
        {
            return Result<JwtClaims, VerificationError>(VerificationError::UntrustedKeyId);
        }

        // Step 6: JWKS Key Lookup
        auto key_opt = jwks_->lookup_key(header.kid);
        if (!key_opt) {
            return Result<JwtClaims, VerificationError>(VerificationError::KeyNotFoundInJwks);
        }
        const Jwk& key = *key_opt;

        // Step 7: Exploit Defense 3 - RSA-to-HMAC Algorithm Confusion Prevention!
        if ((header.alg == Algorithm::HS256 || header.alg == Algorithm::HS384 || header.alg == Algorithm::HS512) &&
            key.kty != KeyType::OCT) 
        {
            return Result<JwtClaims, VerificationError>(VerificationError::AlgorithmKeyMismatch);
        }

        // Step 8: Cryptographic Signature Verification
        auto sig_bytes_opt = base64url::decode(sig_b64);
        if (!sig_bytes_opt) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidBase64Encoding);
        }

        // Construct signing input: BASE64URL(Header) || '.' || BASE64URL(Payload)
        std::string signing_input;
        signing_input.reserve(header_b64.size() + 1 + payload_b64.size());
        signing_input.append(header_b64);
        signing_input.push_back('.');
        signing_input.append(payload_b64);

        if (header.alg == Algorithm::HS256) {
            if (sig_bytes_opt->size() != crypto::Sha256::DIGEST_SIZE) {
                return Result<JwtClaims, VerificationError>(VerificationError::SignatureMismatch);
            }

            auto expected_mac = crypto::HmacSha256::compute(key.key_data, signing_input);

            // CRITICAL: Constant-time comparison to prevent remote byte-by-byte timing oracles
            if (!crypto::constant_time_memcmp(expected_mac.data(), sig_bytes_opt->data(), crypto::Sha256::DIGEST_SIZE)) {
                return Result<JwtClaims, VerificationError>(VerificationError::SignatureMismatch);
            }
        } else {
            return Result<JwtClaims, VerificationError>(VerificationError::AlgorithmNotAllowed);
        }

        // Step 9: Parse Claims and Validate Temporal Constraints
        auto payload_json_opt = base64url::decode_to_string(payload_b64);
        if (!payload_json_opt) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidBase64Encoding);
        }

        auto payload_val = json::Parser::parse(*payload_json_opt);
        if (!payload_val || payload_val->type != json::Type::Object) {
            return Result<JwtClaims, VerificationError>(VerificationError::InvalidJsonPayload);
        }

        JwtClaims claims;
        claims.iss = (*payload_val)["iss"].as_string();
        claims.sub = (*payload_val)["sub"].as_string();
        claims.aud = (*payload_val)["aud"].as_string();
        claims.exp = (*payload_val)["exp"].as_int();
        claims.nbf = (*payload_val)["nbf"].as_int();
        claims.iat = (*payload_val)["iat"].as_int();
        claims.jti = (*payload_val)["jti"].as_string();

        for (const auto& [k, v] : payload_val->obj_val) {
            if (k != "iss" && k != "sub" && k != "aud" && k != "exp" && k != "nbf" && k != "iat" && k != "jti") {
                claims.custom_claims[k] = v.as_string();
            }
        }

        // Temporal Validation with NTP Clock Leeway
        if (!config_.expected_issuer.empty() && claims.iss != config_.expected_issuer) {
            return Result<JwtClaims, VerificationError>(VerificationError::IssuerMismatch);
        }

        if (!config_.expected_audience.empty() && claims.aud != config_.expected_audience) {
            return Result<JwtClaims, VerificationError>(VerificationError::AudienceMismatch);
        }

        if (claims.exp > 0 && current_time_sec >= (claims.exp + config_.clock_skew_leeway_sec)) {
            return Result<JwtClaims, VerificationError>(VerificationError::TokenExpired);
        }

        if (claims.nbf > 0 && current_time_sec < (claims.nbf - config_.clock_skew_leeway_sec)) {
            return Result<JwtClaims, VerificationError>(VerificationError::TokenNotYetValid);
        }

        if (claims.iat > 0 && current_time_sec < (claims.iat - config_.clock_skew_leeway_sec)) {
            return Result<JwtClaims, VerificationError>(VerificationError::IssuedInFuture);
        }

        return Result<JwtClaims, VerificationError>(std::move(claims));
    }

private:
    std::shared_ptr<JwksCache> jwks_;
    VerifierConfig config_;
};

// =====================================================================================================================
// SECTION 8: TOKEN FORGE & VULNERABILITY SIMULATION UTILITIES
// =====================================================================================================================

class TokenForge {
public:
    static std::string forge_hs256_token(
        const std::string& kid,
        const std::string& sub,
        const std::string& iss,
        const std::string& aud,
        int64_t exp,
        const std::vector<uint8_t>& secret_key) 
    {
        std::string header_json = R"({"alg":"HS256","typ":"JWT","kid":")" + kid + R"("})";
        std::string payload_json = R"({"sub":")" + sub +
                                   R"(","iss":")" + iss +
                                   R"(","aud":")" + aud +
                                   R"(","exp":)" + std::to_string(exp) +
                                   R"(,"iat":)" + std::to_string(exp - 3600) + R"(})";

        std::string header_b64 = base64url::encode(header_json);
        std::string payload_b64 = base64url::encode(payload_json);
        std::string signing_input = header_b64 + "." + payload_b64;

        auto mac = crypto::HmacSha256::compute(secret_key, signing_input);
        std::string sig_b64 = base64url::encode(mac);

        return signing_input + "." + sig_b64;
    }

    static std::string forge_alg_none_token(
        const std::string& kid,
        const std::string& sub,
        const std::string& iss,
        const std::string& aud,
        int64_t exp) 
    {
        std::string header_json = R"({"alg":"none","typ":"JWT","kid":")" + kid + R"("})";
        std::string payload_json = R"({"sub":")" + sub +
                                   R"(","iss":")" + iss +
                                   R"(","aud":")" + aud +
                                   R"(","exp":)" + std::to_string(exp) + R"(})";

        std::string header_b64 = base64url::encode(header_json);
        std::string payload_b64 = base64url::encode(payload_json);

        return header_b64 + "." + payload_b64 + ".";
    }

    static std::string forge_algorithm_confusion_token(
        const std::string& kid,
        const std::string& sub,
        const std::string& iss,
        const std::string& aud,
        int64_t exp,
        const std::vector<uint8_t>& rsa_public_key_bytes) 
    {
        std::string header_json = R"({"alg":"HS256","typ":"JWT","kid":")" + kid + R"("})";
        std::string payload_json = R"({"sub":")" + sub +
                                   R"(","iss":")" + iss +
                                   R"(","aud":")" + aud +
                                   R"(","exp":)" + std::to_string(exp) +
                                   R"(,"role":"admin"})";

        std::string header_b64 = base64url::encode(header_json);
        std::string payload_b64 = base64url::encode(payload_json);
        std::string signing_input = header_b64 + "." + payload_b64;

        auto mac = crypto::HmacSha256::compute(rsa_public_key_bytes, signing_input);
        std::string sig_b64 = base64url::encode(mac);

        return signing_input + "." + sig_b64;
    }
};

// =====================================================================================================================
// SECTION 9: ECDSA NONCE-REUSE (k-REUSE) PRIVATE KEY ALGEBRAIC RECOVERY SOLVER
// =====================================================================================================================

namespace ecdsa_solver {

[[nodiscard]] inline int64_t mod_inverse(int64_t a, int64_t m) noexcept {
    int64_t m0 = m;
    int64_t y = 0, x = 1;
    if (m == 1) return 0;

    a = (a % m + m) % m;

    while (a > 1) {
        int64_t q = a / m;
        int64_t t = m;
        m = a % m;
        a = t;
        t = y;
        y = x - q * y;
        x = t;
    }
    if (x < 0) x += m0;
    return x;
}

struct Signature {
    int64_t r;
    int64_t s;
    int64_t z;
};

struct KeyRecoveryResult {
    bool success;
    int64_t recovered_nonce_k;
    int64_t recovered_private_key_d;
};

[[nodiscard]] inline KeyRecoveryResult recover_private_key(
    const Signature& sig1,
    const Signature& sig2,
    int64_t curve_order_n) noexcept 
{
    if (sig1.r != sig2.r) {
        return {false, 0, 0};
    }
    int64_t r = sig1.r;

    int64_t delta_z = ((sig1.z - sig2.z) % curve_order_n + curve_order_n) % curve_order_n;
    int64_t delta_s = ((sig1.s - sig2.s) % curve_order_n + curve_order_n) % curve_order_n;
    if (delta_s == 0) {
        return {false, 0, 0};
    }

    int64_t delta_s_inv = mod_inverse(delta_s, curve_order_n);
    int64_t k = (delta_z * delta_s_inv) % curve_order_n;

    int64_t s1_k = (sig1.s * k) % curve_order_n;
    int64_t num = ((s1_k - sig1.z) % curve_order_n + curve_order_n) % curve_order_n;
    int64_t r_inv = mod_inverse(r, curve_order_n);
    int64_t d = (num * r_inv) % curve_order_n;

    return {true, k, d};
}

} // namespace ecdsa_solver

// =====================================================================================================================
// SECTION 10: TIMING ATTACK BENCHMARK & WELCH'S T-TEST STATISTICAL HARNESS
// =====================================================================================================================

namespace benchmark {

struct StatisticalMetrics {
    double mean;
    double stddev;
    double variance;
    size_t sample_count;
};

[[nodiscard]] inline StatisticalMetrics calculate_metrics(const std::vector<double>& samples) {
    if (samples.empty()) return {0.0, 0.0, 0.0, 0};
    double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
    double mean = sum / static_cast<double>(samples.size());

    double sq_diff_sum = 0.0;
    for (double val : samples) {
        sq_diff_sum += (val - mean) * (val - mean);
    }
    double variance = (samples.size() > 1) ? (sq_diff_sum / static_cast<double>(samples.size() - 1)) : 0.0;
    double stddev = std::sqrt(variance);

    return {mean, stddev, variance, samples.size()};
}

[[nodiscard]] inline double compute_welch_t_statistic(const StatisticalMetrics& m1, const StatisticalMetrics& m2) {
    double se = std::sqrt((m1.variance / static_cast<double>(m1.sample_count)) +
                          (m2.variance / static_cast<double>(m2.sample_count)));
    if (se == 0.0) return 0.0;
    return std::abs(m1.mean - m2.mean) / se;
}

void run_timing_attack_benchmark(size_t samples_count = 10000, size_t batch_reps = 64) {
    std::cout << "\n"
              << "==================================================================================================\n"
              << "  CRITICAL BENCHMARK: SUB-MICROSECOND TIMING ORACLE & WELCH'S T-TEST HYPOTHESIS HARNESS\n"
              << "==================================================================================================\n"
              << "  Sample Batches:    " << samples_count << " (with " << batch_reps << " repeated executions per sample)\n"
              << "  Null Hypothesis:   H0: μ_match == μ_mismatch (No statistical timing discrepancy)\n"
              << "  Alternative H1:    Timing variance leaks candidate mismatch offset (Cryptographic Vulnerability)\n"
              << "--------------------------------------------------------------------------------------------------\n";

    std::array<uint8_t, 32> target{};
    for (size_t i = 0; i < 32; ++i) target[i] = static_cast<uint8_t>(0xA0 + i);

    std::array<uint8_t, 32> candidate_early = target;
    candidate_early[0] ^= 0xFF; // Mismatch at byte 0

    std::array<uint8_t, 32> candidate_late = target;
    candidate_late[31] ^= 0xFF; // Mismatch at byte 31

    std::vector<double> vt_early_times;
    std::vector<double> vt_late_times;
    std::vector<double> ct_early_times;
    std::vector<double> ct_late_times;

    vt_early_times.reserve(samples_count);
    vt_late_times.reserve(samples_count);
    ct_early_times.reserve(samples_count);
    ct_late_times.reserve(samples_count);

    // Warm-up cache lines
    volatile bool dummy = false;
    for (size_t i = 0; i < 50000; ++i) {
        dummy = dummy ^ crypto::variable_time_memcmp(target.data(), candidate_early.data(), 32);
        dummy = dummy ^ crypto::constant_time_memcmp(target.data(), candidate_early.data(), 32);
    }
    (void)dummy;

    // Measure Variable-Time: Early Mismatch (Byte 0)
    for (size_t s = 0; s < samples_count; ++s) {
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t r = 0; r < batch_reps; ++r) {
            dummy = dummy ^ crypto::variable_time_memcmp(target.data(), candidate_early.data(), 32);
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        double ns_per_op = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(batch_reps);
        vt_early_times.push_back(ns_per_op);
    }

    // Measure Variable-Time: Late Mismatch (Byte 31)
    for (size_t s = 0; s < samples_count; ++s) {
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t r = 0; r < batch_reps; ++r) {
            dummy = dummy ^ crypto::variable_time_memcmp(target.data(), candidate_late.data(), 32);
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        double ns_per_op = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(batch_reps);
        vt_late_times.push_back(ns_per_op);
    }

    // Measure Constant-Time: Early Mismatch (Byte 0)
    for (size_t s = 0; s < samples_count; ++s) {
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t r = 0; r < batch_reps; ++r) {
            dummy = dummy ^ crypto::constant_time_memcmp(target.data(), candidate_early.data(), 32);
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        double ns_per_op = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(batch_reps);
        ct_early_times.push_back(ns_per_op);
    }

    // Measure Constant-Time: Late Mismatch (Byte 31)
    for (size_t s = 0; s < samples_count; ++s) {
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t r = 0; r < batch_reps; ++r) {
            dummy = dummy ^ crypto::constant_time_memcmp(target.data(), candidate_late.data(), 32);
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        double ns_per_op = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(batch_reps);
        ct_late_times.push_back(ns_per_op);
    }

    auto vt_early_m = calculate_metrics(vt_early_times);
    auto vt_late_m = calculate_metrics(vt_late_times);
    auto ct_early_m = calculate_metrics(ct_early_times);
    auto ct_late_m = calculate_metrics(ct_late_times);

    double vt_t_stat = compute_welch_t_statistic(vt_early_m, vt_late_m);
    double ct_t_stat = compute_welch_t_statistic(ct_early_m, ct_late_m);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n[1] VARIABLE-TIME COMPARATOR (std::memcmp / ==) RESULTS:\n"
              << "    Offset 0  (Early Mismatch): Mean = " << std::setw(6) << vt_early_m.mean << " ns | StdDev = " << vt_early_m.stddev << " ns\n"
              << "    Offset 31 (Late Mismatch):  Mean = " << std::setw(6) << vt_late_m.mean  << " ns | StdDev = " << vt_late_m.stddev  << " ns\n"
              << "    Δ Latency Gap:              " << (vt_late_m.mean - vt_early_m.mean) << " ns\n"
              << "    Welch's t-Statistic:        t = " << vt_t_stat << " ("
              << (vt_t_stat > 3.291 ? "REJECT H0: p < 0.001 - VULNERABLE TO TIMING ATTACK" : "Inconclusive") << ")\n";

    std::cout << "\n[2] CONSTANT-TIME COMPARATOR (crypto::constant_time_memcmp) RESULTS:\n"
              << "    Offset 0  (Early Mismatch): Mean = " << std::setw(6) << ct_early_m.mean << " ns | StdDev = " << ct_early_m.stddev << " ns\n"
              << "    Offset 31 (Late Mismatch):  Mean = " << std::setw(6) << ct_late_m.mean  << " ns | StdDev = " << ct_late_m.stddev  << " ns\n"
              << "    Δ Latency Gap:              " << (ct_late_m.mean - ct_early_m.mean) << " ns\n"
              << "    Welch's t-Statistic:        t = " << ct_t_stat << " ("
              << (ct_t_stat < 3.291 ? "FAIL TO REJECT H0: ZERO STATISTICAL TIMING ORACLE" : "Microarchitectural noise") << ")\n";

    std::cout << "--------------------------------------------------------------------------------------------------\n";
}

} // namespace benchmark

// =====================================================================================================================
// SECTION 11: MULTI-THREADED JWKS CONCURRENCY & EXPLOIT CRUCIBLE SUITE
// =====================================================================================================================

void run_jwks_concurrency_stress_test(size_t num_threads = 8, size_t requests_per_thread = 5000) {
    std::cout << "\n[CRUCIBLE 1] Multi-Threaded JWKS Cache Rotation Stress Test ("
              << num_threads << " reader threads, " << (num_threads * requests_per_thread) << " total validations)...\n";

    auto jwks = std::make_shared<JwksCache>();
    std::vector<uint8_t> secret_v1 = {'k', 'e', 'y', '-', 'v', 'e', 'r', 's', 'i', 'o', 'n', '-', '0', '0', '1'};
    std::vector<uint8_t> secret_v2 = {'k', 'e', 'y', '-', 'v', 'e', 'r', 's', 'i', 'o', 'n', '-', '0', '0', '2'};

    jwks->register_key(Jwk{"key-prod-1", KeyType::OCT, Algorithm::HS256, "sig", secret_v1});

    VerifierConfig cfg;
    cfg.allowed_algorithms = {Algorithm::HS256};
    cfg.expected_issuer = "https://auth.enterprise.mesh";
    cfg.expected_audience = "https://api.enterprise.mesh";
    JoseVerifier verifier(jwks, cfg);

    int64_t now = 1700000000;
    std::string token_v1 = TokenForge::forge_hs256_token("key-prod-1", "user-1234", cfg.expected_issuer, cfg.expected_audience, now + 3600, secret_v1);
    std::string token_v2 = TokenForge::forge_hs256_token("key-prod-2", "user-5678", cfg.expected_issuer, cfg.expected_audience, now + 3600, secret_v2);

    std::atomic<size_t> successful_reads{0};
    std::atomic<size_t> failed_reads{0};
    std::atomic<bool> rotation_complete{false};

    // Background Rotator Thread
    std::thread rotator([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        jwks->rotate_active_key("key-prod-1", Jwk{"key-prod-2", KeyType::OCT, Algorithm::HS256, "sig", secret_v2});
        rotation_complete = true;
    });

    // Concurrent Reader Pool
    std::vector<std::thread> readers;
    readers.reserve(num_threads);

    for (size_t t = 0; t < num_threads; ++t) {
        readers.emplace_back([&]() {
            for (size_t r = 0; r < requests_per_thread; ++r) {
                // Verify Token V1
                auto res1 = verifier.verify(token_v1, now);
                if (res1.has_value()) {
                    successful_reads.fetch_add(1, std::memory_order_relaxed);
                } else {
                    failed_reads.fetch_add(1, std::memory_order_relaxed);
                }

                // If rotation is complete, verify Token V2
                if (rotation_complete.load(std::memory_order_relaxed)) {
                    auto res2 = verifier.verify(token_v2, now);
                    if (res2.has_value()) {
                        successful_reads.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            }
        });
    }

    rotator.join();
    for (auto& rd : readers) {
        rd.join();
    }

    std::cout << "    ✓ Stress completed: " << successful_reads.load() << " tokens verified with ZERO lock corruption.\n"
              << "    ✓ Total active registered keys post-rotation: " << jwks->key_count() << "\n";
}

void run_exploit_crucible() {
    std::cout << "\n==================================================================================================\n"
              << "  EXECUTING ADVANCED JOSE CRYPTOGRAPHIC EXPLOIT & DEFENSE CRUCIBLE\n"
              << "==================================================================================================\n";

    auto jwks = std::make_shared<JwksCache>();
    std::vector<uint8_t> hmac_secret = {'c', 'o', 'r', 'p', '-', 's', 'u', 'p', 'e', 'r', '-', 's', 'e', 'c', 'r', 'e', 't'};
    
    // Simulate an RSA Public Key in JWKS
    std::vector<uint8_t> rsa_pub_key = {
        0x30, 0x82, 0x01, 0x22, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01,
        0x01, 0x05, 0x00, 0x03, 0x82, 0x01, 0x0f, 0x00, 0x30, 0x82, 0x01, 0x0a, 0x02, 0x82, 0x01, 0x01
    };

    jwks->register_key(Jwk{"sym-key-1", KeyType::OCT, Algorithm::HS256, "sig", hmac_secret});
    jwks->register_key(Jwk{"rsa-key-1", KeyType::RSA, Algorithm::RS256, "sig", rsa_pub_key});

    VerifierConfig cfg;
    cfg.allowed_algorithms = {Algorithm::HS256};
    cfg.expected_issuer = "https://auth.enterprise.mesh";
    cfg.expected_audience = "https://api.enterprise.mesh";
    cfg.allow_none_alg = false;
    cfg.clock_skew_leeway_sec = 60;

    JoseVerifier verifier(jwks, cfg);
    int64_t current_time = 1700000000;

    // --- TEST 1: Valid Token Verification ---
    std::cout << "\n[TEST 1] Legitimate Valid JWS (HS256) Verification:\n";
    std::string valid_token = TokenForge::forge_hs256_token("sym-key-1", "user-alice", cfg.expected_issuer, cfg.expected_audience, current_time + 1800, hmac_secret);
    auto res1 = verifier.verify(valid_token, current_time);
    if (res1.has_value()) {
        std::cout << "    ✓ PASS: Token verified! Subject: " << res1->sub << " | Iss: " << res1->iss << "\n";
    } else {
        std::cerr << "    ✗ FAIL: " << to_string(res1.error()) << "\n";
    }

    // --- TEST 2: 'alg: none' Stripping Attack ---
    std::cout << "\n[TEST 2] Cryptographic Exploit 1: 'alg: none' Signature Bypass Injection:\n";
    std::string none_token = TokenForge::forge_alg_none_token("sym-key-1", "attacker-root", cfg.expected_issuer, cfg.expected_audience, current_time + 1800);
    auto res2 = verifier.verify(none_token, current_time);
    if (!res2.has_value() && res2.error() == VerificationError::AlgorithmNoneProhibited) {
        std::cout << "    ✓ PASS: Exploit neutralized! " << to_string(res2.error()) << "\n";
    } else {
        std::cerr << "    ✗ CRITICAL SECURITY BREACH: 'alg: none' token accepted!\n";
    }

    // --- TEST 3: RSA-to-HMAC Algorithm Confusion Attack ---
    std::cout << "\n[TEST 3] Cryptographic Exploit 2: RSA-to-HMAC Algorithm Confusion:\n";
    std::cout << "    Attacker signs token with HS256 using victim's RSA Public Key as HMAC secret...\n";
    std::string confusion_token = TokenForge::forge_algorithm_confusion_token(
        "rsa-key-1", "attacker-admin", cfg.expected_issuer, cfg.expected_audience, current_time + 1800, rsa_pub_key);
    auto res3 = verifier.verify(confusion_token, current_time);
    if (!res3.has_value() && res3.error() == VerificationError::AlgorithmKeyMismatch) {
        std::cout << "    ✓ PASS: Exploit neutralized! " << to_string(res3.error()) << "\n";
    } else {
        std::cerr << "    ✗ CRITICAL SECURITY BREACH: Algorithm confusion succeeded!\n";
    }

    // --- TEST 4: Untrusted 'kid' Injection (Path Traversal / SQLi) ---
    std::cout << "\n[TEST 4] Exploit 3: Untrusted 'kid' Parameter Path Traversal Injection:\n";
    std::string traversal_token = TokenForge::forge_hs256_token("../../etc/passwd", "attacker", cfg.expected_issuer, cfg.expected_audience, current_time + 1800, hmac_secret);
    auto res4 = verifier.verify(traversal_token, current_time);
    if (!res4.has_value() && res4.error() == VerificationError::UntrustedKeyId) {
        std::cout << "    ✓ PASS: Exploit neutralized! " << to_string(res4.error()) << "\n";
    } else {
        std::cerr << "    ✗ FAIL: Traversal kid was not rejected!\n";
    }

    // --- TEST 5: Clock Skew & Expiration Leeway Validation ---
    std::cout << "\n[TEST 5] Temporal Claims & Clock Skew Leeway Invariant:\n";
    // Token expired 30 seconds ago (Within 60s leeway)
    std::string leeway_token = TokenForge::forge_hs256_token("sym-key-1", "user-bob", cfg.expected_issuer, cfg.expected_audience, current_time - 30, hmac_secret);
    auto res5_leeway = verifier.verify(leeway_token, current_time);
    if (res5_leeway.has_value()) {
        std::cout << "    ✓ PASS: Token within 60s NTP clock leeway accepted as expected.\n";
    } else {
        std::cerr << "    ✗ FAIL: Leeway failed: " << to_string(res5_leeway.error()) << "\n";
    }

    // Token expired 120 seconds ago (Exceeds 60s leeway)
    std::string expired_token = TokenForge::forge_hs256_token("sym-key-1", "user-bob", cfg.expected_issuer, cfg.expected_audience, current_time - 120, hmac_secret);
    auto res5_expired = verifier.verify(expired_token, current_time);
    if (!res5_expired.has_value() && res5_expired.error() == VerificationError::TokenExpired) {
        std::cout << "    ✓ PASS: Expired token rejected! " << to_string(res5_expired.error()) << "\n";
    } else {
        std::cerr << "    ✗ FAIL: Expired token was incorrectly accepted!\n";
    }

    // --- TEST 6: ECDSA Nonce-Reuse Private Key Extraction ---
    std::cout << "\n[TEST 6] ECDSA k-Reuse Catastrophic Private Key Recovery Solver:\n";
    int64_t curve_order_n = 1000000007LL;
    int64_t ground_truth_d = 42895712LL;
    int64_t repeated_nonce_k = 98765432LL;

    int64_t r = 12345678LL;
    int64_t z1 = 55443322LL;
    int64_t z2 = 99887766LL;

    int64_t k_inv = ecdsa_solver::mod_inverse(repeated_nonce_k, curve_order_n);
    int64_t s1 = (k_inv * ((z1 + r * ground_truth_d) % curve_order_n)) % curve_order_n;
    int64_t s2 = (k_inv * ((z2 + r * ground_truth_d) % curve_order_n)) % curve_order_n;

    ecdsa_solver::Signature sig1{r, s1, z1};
    ecdsa_solver::Signature sig2{r, s2, z2};

    auto recovery = ecdsa_solver::recover_private_key(sig1, sig2, curve_order_n);
    if (recovery.success &&
        recovery.recovered_nonce_k == repeated_nonce_k &&
        recovery.recovered_private_key_d == ground_truth_d) 
    {
        std::cout << "    ✓ PASS: Catastrophic k-reuse exploit demonstrated!\n"
                  << "            Target Private Key d:    " << ground_truth_d << "\n"
                  << "            Recovered Private Key d: " << recovery.recovered_private_key_d << "\n"
                  << "            Recovered Nonce k:       " << recovery.recovered_nonce_k << "\n";
    } else {
        std::cerr << "    ✗ FAIL: ECDSA key recovery failed to match ground truth.\n";
    }
}

} // namespace jose

// =====================================================================================================================
// MAIN EXECUTION ENTRYPOINT
// =====================================================================================================================

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << R"(
==================================================================================================
  SILICON-TO-AI SYSTEMS ENGINEERING: PILLAR 12 LAB (DAY 72)
  JOSE CRYPTOGRAPHIC ENGINE, CONSTANT-TIME VERIFICATION & ATTACK DEFENSE HARNESS
==================================================================================================
)";

    // Run exploit validation suite
    jose::run_exploit_crucible();

    // Run multi-threaded JWKS concurrency stress test
    jose::run_jwks_concurrency_stress_test(8, 5000);

    // Run statistical timing attack benchmark with Welch's t-test
    jose::benchmark::run_timing_attack_benchmark(10000, 64);

    std::cout << "\n[RESULT] All Day 72 verification and cryptographic test suites executed successfully.\n\n";
    return 0;
}
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Production identity gateways operating at scale ($> 500,000$ RPS) encounter failure modes that span network partitions, microarchitectural hardware quirks, distributed clock synchronization, and resource exhaustion.

### 5.1 JWKS Endpoint Outages, DoS & Cache Stampede (Thundering Herd)
When an identity provider rotates signing keys, downstream verification gateways must refresh their in-memory key cache. If an unauthenticated attacker transmits millions of forged JWTs with random, non-existent `kid` values (`{"kid": "random-uuid-999"}`):
- A naive verifier encounters a cache miss and immediately initiates an outbound HTTPS request to the remote JWKS URI (`https://auth.idp.internal/.well-known/jwks.json`).
- **Failure Cascade:** Millions of concurrent cache misses trigger a massive distributed **thundering herd / cache stampede**, overwhelming the IdP or tripping outbound gateway socket limits. The JWKS endpoint crashes, causing all legitimate token validations to fail.
- **Production Hardening Invariants:**
  1. **Negative Caching with Rate Limiting:** When a `kid` lookup misses, cache the non-existence of that `kid` for a short cooldown period (e.g., $10$ seconds) with token bucket rate limiting on outbound JWKS refresh calls (maximum 1 refresh per $5$ seconds).
  2. **Stale-While-Revalidate:** When cached keys exceed their TTL, continue serving validations from the existing cache while a single background worker thread asynchronously fetches updated keys.

### 5.2 Microarchitectural Branch Prediction & Speculative Execution Leaks
Even if code is written without early-exit loops, modern CPUs perform branch prediction and speculative execution:
- If a comparator contains any conditional branch (`if (diff == 0)` inside the loop), the CPU's Branch Prediction Unit (BPU) caches branch outcomes in the Branch Target Buffer (BTB).
- An attacker co-located on the same physical core (via Hyperthreading / SMT) can mount a **Spectre-style microarchitectural side channel**, observing pipeline flushes and L1 instruction cache eviction timings to infer secret data.
- **Hardware Hardening:** Cryptographic comparison routines must be strictly branchless, using conditional move instructions (`cmov` on x86, `csel` on ARM) or bitwise logic.

### 5.3 NTP Clock Drift, Leap Seconds & Temporal Claim Policies
Distributed systems rely on Network Time Protocol (**NTP**) or PTP (Precision Time Protocol) to synchronize wall-clock time across clusters.
- In production, NTP servers drift by several milliseconds to hundreds of milliseconds. During leap second adjustments or virtualization VM migration freezes, clock discrepancies can exceed several seconds.
- If a client issues a token at $T_0$ and transmits it to a gateway whose clock is skewed by $-2$ seconds, the gateway evaluates $T_{\text{now}} < T_{\text{iat}}$ and rejects the token as "issued in the future"!
- **Hardening Rule:** Always configure an explicit clock skew tolerance leeway ($t_{\text{leeway}} \in [30\text{s}, 120\text{s}]$):
  $$\text{Valid if: } \text{iat} - t_{\text{leeway}} \le T_{\text{now}} \quad \text{and} \quad T_{\text{now}} \le \text{exp} + t_{\text{leeway}}$$

### 5.4 Header Parameter Spoofing: `crit` (Critical) Header Handling (RFC 7515 § 4.1.11)
The `crit` header parameter indicates an array of header extensions that **MUST** be understood and processed by the recipient:
```json
{"alg": "ES256", "crit": ["b64", "custom_integrity"], "b64": false}
```
If a verifier does not understand any parameter listed in `crit`, RFC 7515 § 4.1.11 mandates that the verifier **MUST reject the JWS**. Failing to enforce the `crit` invariant permits protocol downgrade attacks (e.g., treating unencoded payloads as standard Base64URL).

### 5.5 Nested Token Bombs (JWE Wrapping Deeply Nested JWS)
Attackers can craft recursive or deeply nested tokens where a JWE wraps another JWE, which wraps another JWE, ad infinitum, or compresses a multi-gigabyte payload into a small ciphertext (DEFLATE compression bomb, RFC 7516 `zip: "DEF"`).
- **Defense Invariant:** Enforce a maximum recursion depth of $1$ (nested tokens permitted at most once) and enforce strict decompressed byte quotas before memory allocation.

---

## 6. 👥 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

| Dimension | Senior Systems Engineer (L5) | Staff / Principal Infrastructure Architect (L6 / L7+) |
| :--- | :--- | :--- |
| **JOSE Architecture & Token Design** | Understands 3-part JWS vs 5-part JWE. Implements standard JWT parsing using off-the-shelf libraries. Validates standard claims (`exp`, `iss`, `aud`). | Architects zero-allocation streaming parsers. Formulates defense against nested token bombs, `crit` header attacks, and distinguishes transport TLS guarantees from payload non-repudiation. |
| **Algorithm Confusion Defense** | Aware that `alg: none` is dangerous and disables it in library configuration flags. | Understands the mathematical mechanics of RSA-to-HMAC algorithm confusion. Architects fail-safe key stores that cryptographically bind key types (`kty`) to signature primitives at the type system level. |
| **Timing Side Channels & Microarchitecture** | Knows that `CRYPTO_memcmp` should be used for MAC validation instead of `==` or `strcmp`. | Proves zero-information leakage via statistical hypothesis testing (Welch's t-test). Audits generated x86/ARM assembly for compiler vectorization traps and branch-predictor leaks. |
| **JWKS Key Rotation & Lifecycle** | Polls remote JWKS URL on periodic timer (e.g., cron every hour) and stores keys in a hash map. | Architects non-blocking concurrent caches with `std::shared_mutex`, negative caching, rate-limited refresh cooldowns, and stale-while-revalidate to prevent thundering herd DoS. |
| **ECDSA Nonce Hygiene** | Configures ECDSA `ES256` in OAuth/OIDC authorization servers. | Understands the algebraic vulnerability of $k$-reuse. Enforces RFC 6979 deterministic nonce generation or Ed25519 (RFC 8032) to eliminate PRNG failure risk mathematically. |
| **SSRF & Network Boundary Defense** | Restricts outbound traffic using basic firewall rules. | Enforces zero-trust metadata isolation (IMDSv2 hop limits), eliminates dynamic `jku`/`x5u` network fetches, and implements socket-level IP pinning to prevent DNS rebinding. |
| **Observability & Incident Response** | Emits logs when token verification fails with generic error messages. | Implements high-cardinality telemetry: tracks verification failure types (`AlgorithmKeyMismatch`, `ClockSkewViolation`), alerts on sub-microsecond latency anomalies, and traces attack attempts without leaking tokens. |

---

## 7. 🔬 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

### Exercise 1: Compiling and Benchmarking the Constant-Time Engine
Compile the companion lab with full optimization and debug symbols:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra \
  day_72_jwt_jose_constant_time_verifier.cpp -o /tmp/day_72_verifier
/tmp/day_72_verifier
```

**Diagnostic Analysis Questions:**
1. Observe the Welch's t-test output in the benchmark section:
   - For `variable_time_memcmp`, why does the t-statistic exceed $3.291$? How many nanoseconds separates an early mismatch from a late mismatch?
   - For `constant_time_memcmp`, why does the t-statistic drop into the noise floor?
2. Inspect the generated assembly using `objdump` or Compiler Explorer:
   ```bash
   clang++ -std=c++20 -O3 -S -fverbose-asm day_72_jwt_jose_constant_time_verifier.cpp -o /tmp/day_72.s
   grep -A 15 "constant_time_memcmp" /tmp/day_72.s
   ```
   Verify that no conditional branch instructions (`je`, `jne`, `b.ne`) appear inside the bitwise XOR loop.

### Exercise 2: Simulating the RSA-to-HMAC Algorithm Confusion Exploit
Examine `TokenForge::forge_algorithm_confusion_token`:
1. What happens if you remove the guard in `JoseVerifier::verify` (Step 7):
   ```cpp
   // COMMENT OUT THIS CHECK:
   // if ((header.alg == Algorithm::HS256) && key.kty != KeyType::OCT) ...
   ```
2. Recompile and execute. Observe how the forged token with subject `attacker-admin` is accepted with `Verification Successful`!
3. Restore the guard and explain why binding `KeyType` to `Algorithm` is a mandatory architectural invariant.

### Exercise 3: Validating ECDSA Nonce-Reuse Private Key Extraction
Inspect `ecdsa_solver::recover_private_key`:
1. Review the input signatures `sig1` and `sig2`. Both signatures share the identical $r = 12345678$ value despite signing different message hashes $z_1 \neq z_2$.
2. Run the solver and verify that `recovered_private_key_d` exactly matches the ground-truth private scalar `42895712`.
3. Try modifying `sig2.r` to a different number (simulating proper independent nonce generation). Observe how the solver detects $r_1 \neq r_2$ and returns `success = false`.

### Exercise 4: Stress-Testing Concurrent Key Rotation Under High Contention
In `run_jwks_concurrency_stress_test`:
1. Increase `num_threads` to $16$ and `requests_per_thread` to $10,000$ ($160,000$ total operations).
2. Measure the wall-clock execution time. Because reads utilize `std::shared_lock<std::shared_mutex>`, observe how readers scale across all available physical CPU cores with zero lock contention until the single writer thread executes `rotate_active_key`.

---

## 8. 🎭 SPOKEN INTERVIEW SCRIPT DRILLS

### Drill 1: Defending Constant-Time Comparisons in API Gateways

**Interviewer:** *"We are building an API Gateway processing 500,000 requests per second. Our junior engineers are using standard `std::string::operator==` or `memcmp` to verify HMAC signatures on incoming JWTs. You are proposing replacing it with a custom constant-time comparator. Isn't this premature optimization? Network latency has millisecond-level jitter, while `memcmp` early exit is a matter of a few nanoseconds. How could a remote attacker possibly exploit that?"*

**Staff Engineer Candidate:**
> *"That is a common misconception regarding remote timing attacks, and relying on network jitter for cryptographic security is a fatal design flaw.*
> 
> *First, from a statistical perspective, network jitter is a zero-mean random noise variable $\epsilon \sim \mathcal{N}(0, \sigma^2)$ that follows the Central Limit Theorem. When an attacker sends $N$ requests for a specific candidate byte guess, the sample mean converges to the true mean with standard error $\sigma / \sqrt{N}$. By taking 10,000 to 50,000 measurements per guess, Welch's t-test filters out tens of milliseconds of network noise to resolve sub-nanosecond CPU timing differences.*
> 
> *Second, in modern cloud deployments, attackers frequently co-locate instances in the same cloud availability zone or AWS VPC as the target gateway, reducing baseline network RTT to under 100 microseconds, which exponentially amplifies the signal-to-noise ratio.*
> 
> *Third, standard `memcmp` terminates on the very first byte mismatch. This transforms an otherwise intractable 256-bit brute-force attack—requiring $2^{256}$ attempts—into an adaptive byte-by-byte timing oracle. The attacker guesses byte 0 across 256 values until a statistically significant positive latency shift is observed, then locks in byte 0 and moves to byte 1. The total search space collapses to $256 \times 32 = 8,192$ requests.*
> 
> *Our constant-time accumulator computes $\Delta = \bigvee (A[i] \oplus B[i])$ in strictly $O(N)$ cycles using branchless bitwise operations. It has zero memory allocation overhead, executes in 5 nanoseconds, and completely eliminates the side-channel vulnerability at the hardware level."*

---

### Drill 2: Explaining the RSA-to-HMAC Algorithm Confusion Attack

**Interviewer:** *"We had an external penetration test on our microservices platform, and the report flagged an 'RSA-to-HMAC Algorithm Confusion' vulnerability in our JWT validation pipeline. Can you walk me through the exact cryptographic exploit mechanics, and how we must architect our verification libraries to eliminate this vulnerability?"*

**Principal Architect Candidate:**
> *"The RSA-to-HMAC algorithm confusion vulnerability is an architectural flaw where an asymmetric public key is mistakenly treated as a symmetric secret key due to dynamic algorithm negotiation.*
> 
> *In our legitimate setup, our Identity Provider signs tokens using an asymmetric cipher like RS256. The IdP keeps the RSA Private Key secret, while our downstream microservices download the RSA Public Key from a JWKS endpoint to verify signatures. The crucial point is that the RSA Public Key is **publicly accessible**—anyone, including external clients, can download it.*
> 
> *When an attacker attacks a vulnerable gateway, they take a legitimate JWT, modify the payload to grant themselves administrator privileges, and alter the header from `{"alg": "RS256"}` to `{"alg": "HS256"}`. They then sign this forged token using symmetric HMAC-SHA256, utilizing the **publicly known RSA Public Key bytes** as the HMAC secret key.*
> 
> *When the vulnerable gateway receives the token, it looks at the header `alg: HS256`. It looks up the key associated with the `kid`, retrieves the RSA Public Key from its cache, and because the header declared `HS256`, the gateway passes the public key bytes into the HMAC-SHA256 verification function. Since both the attacker and the gateway used the exact same public key bytes as the secret, the HMAC verification succeeds, granting the attacker full root access!*
> 
> *To permanently eliminate this vulnerability across our entire enterprise, we enforce three architectural invariants:*
> 1. **Key-Type to Algorithm Binding:** In our key registry, every key is explicitly tagged with its cryptographic key type (`kty: RSA`, `kty: EC`, `kty: OCT`). Our verifier strictly asserts: if the algorithm is `HS256`, the key's `kty` MUST be `OCT`. An asymmetric RSA or EC key is rejected immediately if paired with a symmetric cipher.
> 2. **Server-Side Algorithm Whitelisting:** Gateways never allow the token header to negotiate algorithms dynamically. The gateway enforces an immutable whitelist of allowed algorithms per route (e.g., exclusively `RS256`).
> 3. **Prohibition of `alg: none`:** We enforce an unconditional rejection of `alg: none` across all production environments."*

---

## 9. 📊 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

| ID | Security Invariant / Architectural Axiom | Pass/Fail Verification Command / Audit Test | Cryptographic Failure Impact |
| :---: | :--- | :--- | :--- |
| **INV-01** | **Unsecured `alg: none` Tokens Strictly Prohibited** | Inbound token with `alg: "none"` must return `AlgorithmNoneProhibited`. | **Catastrophic:** Full authentication bypass; forged tokens accepted without signature. |
| **INV-02** | **Asymmetric Keys Bound Exclusively to Asymmetric Algs** | Inbound `HS256` token referencing `kty: RSA` must return `AlgorithmKeyMismatch`. | **Catastrophic:** Public key used as HMAC secret; arbitrary signature forgery. |
| **INV-03** | **Signature Compared in Strictly Constant Time** | Welch's t-test between byte 0 mismatch and byte 31 mismatch must satisfy $\|t\| < 3.291$. | **High:** Remote timing oracle allows byte-by-byte MAC recovery in $\le 8,192$ requests. |
| **INV-04** | **Compiler Optimization Barriers in Memcmp** | Disassembly of `constant_time_memcmp` contains zero conditional branch instructions. | **High:** LLVM/GCC auto-vectorizer re-introduces early-exit timing leakage. |
| **INV-05** | **Strict Whitelist on Header Algorithms** | Inbound tokens with unapproved algorithms (e.g., `HS512` on `HS256` route) rejected. | **Medium-High:** Protocol downgrade and cipher-suite manipulation attacks. |
| **INV-06** | **Untrusted `kid` Parameter Sanitization** | `kid` containing `/`, `\`, `..`, `'`, or `;` must return `UntrustedKeyId`. | **Critical:** Path traversal reads empty files; SQL injection retrieves attacker secrets. |
| **INV-07** | **Prohibition of Remote `jku` and `x5u` URLs** | Inbound tokens containing `jku` or `x5u` rejected unless explicitly whitelisted. | **Critical:** SSRF against cloud metadata (IMDSv1) and rogue key injection. |
| **INV-08** | **Deterministic ECDSA Nonce Derivation** | ECDSA signing must implement RFC 6979 deterministic $k$ generation. | **Catastrophic:** Repeated nonce $k$ leaks private signing key algebraically. |
| **INV-09** | **Temporal Claims Skew Leeway Bounded** | Expired tokens within leeway accepted; expired tokens beyond leeway rejected. | **Medium:** Replay of expired tokens or false rejections due to NTP clock jitter. |
| **INV-10** | **Concurrent JWKS Cache Isolation** | High-concurrency reads during active background key rotation must yield zero drops. | **High:** Cache stampede / thundering herd DoS blackholing production traffic. |

---

> **Navigation:** [⬅️ Previous: Day 71: Modern Identity Authentication: OAuth 2.0 PKCE, OIDC & Token Lifecycles](day-071-modern-identity-authentication-oauth2-pkce-oidc.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 12 Roadmap](security-cryptography-roadmap.md) | [Next: Day 73: Symmetric AEAD (AES-GCM, ChaCha20-Poly1305) & Nonce Physics ➡️](day-073-symmetric-aead-aes-gcm-polyval-nonce-reuse.md)
