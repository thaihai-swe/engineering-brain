# Enterprise Cryptography & Key Management Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | Guide 06 | ADR-SEC-006**

Edition: 2026-12-12. Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis, Azure Key Vault and Managed HSM. Proposed engineering reference, not a certified cryptographic module or production deployment. All labs use synthetic data and owned disposable environments. Never use production keys, certificates, customer information or payment rails in these exercises.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity](guide-02-identity-and-authentication.md), [Authorization](guide-03-authorization-and-access-control.md), [OAuth/OIDC](guide-04-oauth2-and-openid-connect.md), [Web/API security](guide-05-api-and-web-application-security.md), [Database security](../../databases/sql-server/database-security-access-control.md), [Backend reference](../../system-design/decision-guides/enterprise-reference-architecture.md), [Distributed reference](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Regional recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md), [Idempotency](../../system-design/distributed-systems/decision-guides/idempotency-deduplication-and-retries.md). These laboratories introduce a separate cryptographic storage boundary; do not merge incompatible lab schemas.

## 01 — Core principles and mental models

Cryptography transforms a trust problem into a key-management problem. It does not eliminate the need for trusted endpoints, authorization, transaction boundaries, secure software or recovery. Start with the asset, adversary, lifetime and trust boundary, not the algorithm. A database operator who can copy a disk differs from a compromised API process that can request decryption using a legitimate identity. Encryption protects confidentiality only within its defined boundary; signatures establish verifiable origin and integrity relative to a key, not whether the signer had business authority or understood the transaction.

### Security properties

| Property | Mechanism | Limitation |
|---|---|---|
| Confidentiality | Encryption | Authorized endpoint sees plaintext |
| Integrity | AEAD, MAC, signature | Cannot prove data was complete or current |
| Authenticity | MAC, signatures, authenticated channels | Requires trustworthy key binding |
| Freshness | Challenges, counters, expiry, durable replay state | Clock uncertainty and state loss |
| Accountability | Attributed audit and protected evidence | Shared secrets weaken attribution |
| Non-repudiation evidence | Signatures, certificate history, trusted timestamps | Legal conclusion depends on context and custody |
| Availability | Replication, recovery, tested key backups | Revoked or lost keys can render data inaccessible |

A hash is not encryption. Encryption is not authorization. A signature is not a financial receipt. A key ID is not a secret. A certificate contains a public key, not necessarily a private key. Randomness is not a substitute for uniqueness when a protocol requires deterministic nonce allocation. A cryptographic operation must have an approved purpose and an explicit algorithm suite.

### Engineering invariants

| ID | Invariant | Enforcement |
|---|---|---|
| K01 | No plaintext private key or DEK in persistent application data | KMS, envelope encryption |
| K02 | Never reuse an AEAD nonce under the same key | Fresh DEK per envelope or proven nonce allocator |
| K03 | Authenticate exact record context | Canonical associated data |
| K04 | Only supported suites and trusted versioned key identifiers | Registry and validation |
| K05 | New writes use approved current key versions | Key policy and transactional write gate |
| K06 | Historical decryptability preserved during rotation | Reference inventory and verified rewrap |
| K07 | Key administration distinct from use | Scoped identities and dual control |
| K08 | Signed payment intent includes exact immutable business details | Versioned canonical contract |
| K09 | Signature verification cannot bypass maker-checker or funds | Authoritative SQL transaction |
| K10 | Replay of signed command never creates a second effect | Durable business identity |
| K11 | No unauthenticated plaintext returned on tag failure | Fail-closed decoder |
| K12 | Recovery cannot silently reactivate retired write authority | Independent epoch/fencing |
| K13 | Logs never contain secrets, tokens or plaintext protected fields | Allowlisted telemetry |
| K14 | Cryptographic deletion accounts for backups and retained copies | Governed destruction |

```mermaid
flowchart LR
 A[Business asset] --> T[Threat and trust model]
 T --> P[Cryptographic purpose]
 P --> S[Approved suite]
 S --> K[Key custody and lifecycle]
 K --> E[Enforcement and recovery]
 E --> V[Independent verification]
 V --> T
```

### Threat-to-control baseline

| Threat | Primary control | Evidence |
|---|---|---|
| Copied SQL backup | TDE plus protected recovery certificate | Restore authorized copy; no unauthorized key access |
| Untrusted database administrator | Always Encrypted or application envelope | Database principal cannot read protected plaintext |
| Record substitution | AEAD AAD includes tenant, record and field | Move ciphertext to another record; decrypt fails |
| Compromised application identity | Narrow unwrap/sign scopes, isolation, revocation | Identity cannot use unrelated keys |
| Lost signing key | Protected recovery or replacement policy | Historical signature verification still possible |
| Malicious key administrator | Independent approval, data-plane separation | Administrative role cannot sign payments |
| Regional rollback | Independent key epoch and history checks | Restored old writer rejected |
| Harvest now, decrypt later | PQC inventory and prioritized migration | Long-lived confidentiality dependencies identified |

## 02 — Architecture and internal mechanisms

### 2.1 Symmetric encryption and AEAD

AES is a 128-bit block cipher with 128-, 192- or 256-bit keys. A mode defines how it processes longer messages. ECB exposes repeated blocks and is unsuitable for ordinary application data. CBC chains each block with the preceding ciphertext (first block uses an unpredictable IV); confidentiality alone does not authenticate the message. Padding and error distinctions can introduce vulnerabilities. Do not design a new CBC+MAC protocol; migrate legacy formats with approved libraries and explicit authenticated format boundaries. GCM combines counter-mode encryption and a polynomial authentication function. The tag authenticates ciphertext and associated data (AAD); AAD is visible, not encrypted. A nonce must be unique per key. Reuse can break both confidentiality and authentication. Use a 96-bit nonce and 128-bit tag for the teaching suite. A random nonce under a long-lived key requires an invocation budget, including all replicas and restored instances. A fresh independently generated DEK per encryption greatly simplifies uniqueness; never reuse a DEK for another encryption in this guide.

ChaCha20 is a stream cipher; Poly1305 is its authenticator in the standardized AEAD composition. ChaCha20-Poly1305 uses a 256-bit key, 96-bit nonce and 128-bit tag. It may perform well without hardware AES acceleration. Both require nonce uniqueness. Select by platform, interoperability, hardware and approved cryptographic module, not a universal benchmark ranking.

```mermaid
flowchart LR
 P[Plaintext] --> E[AEAD encrypt]
 K[DEK] --> E
 N[Unique nonce] --> E
 A[Canonical associated data] --> E
 E --> C[Ciphertext]
 E --> G[Authentication tag]
 C --> D[AEAD decrypt and verify]
 G --> D
 K --> D
 N --> D
 A --> D
 D --> O[Plaintext only on success]
```

AEAD authenticates a message under a key, not its latest version. An adversary with storage write access can restore an entire old valid envelope. Protect monotonic business revisions separately. Authentication failure must not expose partial plaintext, detailed cryptographic errors or a useful oracle. Bounds must be checked before allocating memory or calling KMS. Encryption of large files requires a standard streaming format or managed storage encryption; independently encrypting chunks without authenticating sequence, length and finalization is insufficient.

### 2.2 Public-key cryptography

RSA relies on integer factorization-related hardness. Use RSA-OAEP with an approved digest for small key wrapping operations and RSA-PSS for new RSA signature protocols where interoperable. Never perform raw textbook RSA. OAEP plaintext limit is modulusBytes - 2*hashBytes - 2; a 2048-bit modulus with SHA-256 permits 190 bytes, not an arbitrary document. RSA signatures are not private-key encryption. PKCS#1 v1.5 legacy interoperability requires policy and a supported library; do not automatically fall back from OAEP or PSS.

Elliptic curve cryptography uses discrete-logarithm hardness over selected groups. ECDSA signs; ECDH establishes a shared secret; they are different operations and should use distinct keys. ECDSA signing nonce failures can disclose the private key; delegate to a vetted provider. ECDH requires authentication of peer keys to prevent impersonation, then a KDF binding the protocol transcript and roles. Ephemeral authenticated key agreement can provide forward secrecy. EdDSA (e.g., Ed25519) uses a different signature construction with deterministic signing; do not assume that ECDsa APIs support Ed25519. Verify library, platform, validation module and protocol support. ECDSA encoding may be ASN.1 DER or fixed-width IEEE P1363; specify exactly which. Signature bytes may differ between valid signing attempts: business identity cannot be the signature.

### 2.3 Hashing, MAC and KDF

SHA-2 includes SHA-256 and SHA-512. SHA-3 uses a different sponge construction and includes SHA3-256. Both provide unkeyed digest functions; a digest stored beside an editable record does not authenticate it. Collision resistance for an ideal n-bit digest is roughly 2^(n/2) work; preimage resistance roughly 2^n. HMAC binds a secret key to a message with a standard construction, not naive hash(key || message). HMAC-SHA-256 is appropriate for a shared-secret webhook contract; either key holder can generate the MAC, so it cannot independently attribute the signer. Compare authentication tags using fixed-time comparison after validating lengths. Digital signatures enable verification by holders of the public key without sharing signing authority.

Entropy measures unpredictability, not string length. Use RandomNumberGenerator, not Random, time, GUID formatting or a password as a cryptographic key. A salt is public and separates password derivations; a pepper is a separately protected secret. IV requirements differ by mode: CBC needs unpredictability, GCM needs uniqueness. HKDF extract/expand derives context-separated keys from suitable input key material; it is not a password-hardening algorithm. PBKDF2 iterates a PRF and is appropriate where required by policy; Argon2id adds memory hardness and is preferred by OWASP for many password storage systems. Use framework password hashing or vetted packages, tune on deployment hardware, rate-limit verification and migrate work factors on successful authentication. Do not reuse password hashes as encryption keys.

### 2.4 TLS, mTLS and PKI

TLS authenticates the server and protects the channel. TLS 1.3 simplifies negotiation and normally uses ephemeral key establishment; TLS 1.2 remains necessary for some approved compatibility profiles. Disable deprecated versions and weak suites via supported OS/platform policy. TLS 1.3 early data (0-RTT) has replay considerations; disable it for financial mutations. mTLS adds client certificate authentication but does not establish the client's business permissions. At a gateway terminating TLS, the next hop is a separate trust boundary. Re-encrypt and authenticate upstream. Never trust an arbitrary forwarded client-certificate header; strip untrusted ingress headers and accept only authenticated proxy assertions under a reviewed design.

```mermaid
sequenceDiagram
 participant C as Client
 participant S as Server
 participant CA as Trust and revocation infrastructure
 C->>S: ClientHello and key share
 S->>C: ServerHello, certificate, proof, Finished
 C->>CA: Validate chain and policy as required
 C->>S: Client proof if mTLS, Finished
 C->>S: Protected application request
 S->>C: Protected response
```

X.509 binds a public key to identity attributes through a certificate issuer. Validate chain to approved trust anchors, validity, hostname/SAN for server identity, extended key usage (EKU), key usage, algorithm policy and revocation according to the intended use. A root is a configured trust anchor, not trusted simply because self-signed. Intermediate CAs reduce root exposure; protect issuance, constraints and CA keys. CRLs distribute revoked serial numbers; OCSP queries status. Revocation availability, caching and soft-fail behavior differ by platform. Specify fail-closed requirements for high-value channels and measure availability impact. Short-lived certificates reduce but do not remove revocation needs. Rotate with overlap: distribute trust first, issue new leaf, deploy, verify handshakes, drain old connections, then retire old credentials. Existing pooled connections may survive certificate changes. Do not disable certificate checks to resolve outages.

### 2.5 Envelope encryption and key hierarchy

A DEK encrypts data locally; a KEK wraps the DEK. Store ciphertext, tag, nonce, format version, exact KEK version and wrapped DEK. A KMS is the managed key control and operations service; an HSM protects key operations within a hardware-backed security boundary. HSM custody does not prevent misuse by authorized applications. Azure Key Vault supports keys, secrets and certificates; Managed HSM focuses on hardware-protected keys with distinct data-plane roles and security-domain recovery. Choose based on required key type, module validation, tenancy, throughput, availability, region and administrative model. Verify actual certification and service tier rather than inferring compliance from the product name.

```mermaid
flowchart TB
 subgraph Application
 P[Protected field] --> E[AES-GCM]
 R[CSPRNG fresh DEK] --> E
 R --> W[Wrap DEK request]
 end
 subgraph KeyAuthority
 K[Versioned KEK in KMS or HSM] --> W
 end
 W --> D[Wrapped DEK]
 E --> S[(SQL envelope)]
 D --> S
 K -. version reference .-> S
```

BYOK means customer-supplied key material imported using an approved mechanism, not necessarily external custody. Customer-managed keys may also be generated inside KMS. HYOK refers to customer-retained external key control; implementations differ. Confirm whether the selected service supports external key operations, residency, availability and recovery. Key material generated in an HSM may be non-exportable; backup mechanisms can yield protected blobs rather than plaintext keys. Never copy private keys into source control, container images, Terraform outputs, Redis or ordinary environment variables. Use managed/workload identity and narrowly scoped key operations.

### 2.6 Key lifecycle, policy and dual control

```mermaid
stateDiagram-v2
 [*] --> PreActive
 PreActive --> Active: independent approval
 Active --> DecryptOnly: activate successor
 Active --> Compromised: incident
 DecryptOnly --> Compromised: incident
 DecryptOnly --> Retired: verify no required references
 Retired --> Destroyed: authorized destruction
 Compromised --> Retired: incident disposition
 Destroyed --> [*]
```

Separate key creation, policy approval, application use, backup custody and destruction. Dual control requires independent people or authorities; two clicks by the same administrator are not separation of duties. Maintain inventory: owner, purpose, suite, exact provider key version, creation, activation, cryptoperiod, state, dependent data, backup references, recovery location, retention and audit. Define different cryptoperiods for DEK, KEK, signing, TLS and MAC keys. Rotation is not revocation: planned rotation keeps historical decryption/verification available; compromise may require immediate disablement and incident-driven re-encryption or replacement. Deleting a key is not a routine rotation step. Historical signatures need public key and validation evidence, not continued private signing access. Revocation of a certificate does not prove every prior signature invalid; evaluate signing time and policy.

Key rewrap decrypts the DEK under the old KEK and wraps it under a new KEK without altering ciphertext. Data re-encryption generates a new DEK and AEAD envelope; necessary when DEK compromise or suite migration demands it. Rewrap does not undo prior exposure of a DEK. Store exact historical key versions, retain old versions until every required live and backup reference is accounted for, and check recovery before disablement. Use compare-and-set against concurrent updates. Never allow rotation to overwrite a newer business record.

```mermaid
sequenceDiagram
 participant W as Rotation worker
 participant D as SQL
 participant O as Old KEK
 participant N as New KEK
 W->>D: Read envelope and rowversion
 W->>O: Unwrap existing DEK
 W->>N: Wrap same DEK
 W->>D: CAS wrapped DEK and KEK version
 alt Concurrent modification
 D-->>W: Conflict; reread or stop
 else Success
 D-->>W: Updated reference
 end
```

### 2.7 Data protection layers

SQL Server TDE protects data/log files and TDE-encrypted backups against offline media exposure, not a privileged live query. Protect the server certificate/private key used to protect the database encryption key and test restore on another instance. Azure SQL customer-managed TDE integrates with supported KMS protectors; on-premises SQL Server integration differs (e.g., EKM). Always Encrypted encrypts selected values in the client driver; column master key (CMK) metadata references an external protector, column encryption key (CEK) is stored wrapped. Deterministic encryption exposes equality and frequency; randomized encryption limits ordinary query operations. Secure enclaves enable selected additional operations under supported deployment and attestation configurations. Confirm SQL 2022 and driver compatibility. Column-level encryption with SQL ENCRYPTBYKEY exposes plaintext to the database engine and is a different boundary. Application encryption can bind richer record context but imposes query, migration and operational complexity. Do not use reversible encryption for passwords.

ASP.NET Core Data Protection protects framework payloads (cookies, antiforgery) with purpose isolation, authenticated protection and key rings. Share the ring and application discriminator only among intended replicas; isolate applications and environments. Protect the ring at rest using an approved wrapping key; persistence and protection are separate settings. Preserve historical ring keys through token lifetimes. Redis requires TLS, ACLs, private network and scoped keys. Cache only approved derived data or authenticated encrypted payloads, never raw DEKs. Redis replication, persistence and eviction do not establish durable key custody or financial authority.

### 2.8 Financial signing and audit evidence

Use a versioned canonical encoding of tenant, operation ID, source/destination, currency, minor-unit amount, immutable revision, purpose and validity context. Bind signer identity and key version through trusted registry and signing contract. Never sign arbitrary opaque client-supplied bytes in a privileged payment signer. Distinguish human transaction consent, service attestation, provider message signature and ledger receipt. A service signature alone does not demonstrate human consent. Verify the signer is authorized for the tenant and operation at commit, independent maker/checker, current revision and sufficient funds. Stable receipt identity prevents duplicate effects. Preserve the original signed bytes, algorithm, public key/certificate chain, timestamp evidence, approval records and policy version; logs alone cannot establish non-repudiation. Hash chains detect certain modifications only relative to an independently protected anchor; an attacker controlling all records and anchors can rewrite history. Use immutable retention and independent reconciliation.

### 2.9 Post-quantum cryptography and agility

NIST published FIPS 203 (ML-KEM), 204 (ML-DSA) and 205 (SLH-DSA) in 2024. ML-KEM is key encapsulation, not a direct bulk cipher; ML-DSA and SLH-DSA are signatures. RSA and ECC are exposed to sufficiently capable quantum computers; long-lived secrets face harvest-now-decrypt-later risk. AES and hash functions have different quantum security considerations; do not claim all symmetric primitives become unusable. NIST IR 8547 final provides transition guidance and milestones (see official reference); assess applicable policy and earlier high-risk deadlines rather than treating one date as universal law. .NET 10 exposes PQC APIs, but operating system and provider support vary. Feature-test and measure supported platforms; do not invent hybrid combiners or silently negotiate downgrade. Use standardized protocol profiles and vendor interoperability tests.

Migration: inventory algorithms in certificates, TLS, JWT, signatures, wrapped keys, archived records and third-party contracts; classify confidentiality lifetime; assign owner and migration deadline; test supported new suites in isolated environments; deploy explicit version negotiation with downgrade prevention; verify larger payloads, handshake cost and storage; retain historical verification; migrate or rewrap data as appropriate; retire legacy suites only after dependency and recovery checks.

## 03 — Capability comparison matrices

| Primitive | Purpose | Key/size example | Selection rule |
|---|---|---|---|
| AES-GCM | AEAD | AES-256, 12-byte nonce, 16-byte tag | Default envelope suite if approved |
| ChaCha20-Poly1305 | AEAD | 256-bit key, 12-byte nonce | Approved interoperability or performance alternative |
| AES-CBC | Confidentiality | 16-byte IV | Legacy only with approved authentication scheme |
| RSA-OAEP | Key wrapping | RSA-3072, SHA-256 | KMS-compatible small DEKs |
| RSA-PSS | Signature | RSA-3072, SHA-256 | Approved RSA signature profile |
| ECDSA | Signature | P-256/SHA-256 | Compact interoperable signatures |
| ECDH | Key establishment | P-256 | Authenticated protocol plus KDF |
| EdDSA | Signature | Ed25519 | Where vetted implementation/profile supports it |
| SHA-256/SHA3-256 | Digest | 32 bytes | Integrity fingerprint with separate authenticity |
| HMAC-SHA-256 | MAC | Random secret | Shared-secret authentication |
| HKDF | Key derivation | SHA-256 | Context-separated derivation from high-entropy input |
| PBKDF2/Argon2id | Password hardening | Tuned cost, unique salt | Approved adaptive credential storage |
| ML-KEM | Key encapsulation | ML-KEM-768 candidate | Standardized PQC protocol integration |
| ML-DSA / SLH-DSA | Signatures | Profile-dependent | PQC signature migration |

| Boundary | TDE | Always Encrypted | App envelope | TLS |
|---|---|---|---|---|
| Offline database media | Yes | Selected columns | Selected fields | No |
| Live SQL engine plaintext | Visible | Normally hidden | Hidden | Visible |
| App process plaintext | Visible | Visible | Visible | Visible |
| Record-context authentication | Not business binding | Driver format | Explicit AAD | Channel only |
| Query flexibility | High | Limited/profile-dependent | Low | Unchanged |
| Recovery dependency | TDE protector | CMK/CEK | KEK registry | Trust and certificates |

| Key custody | Local OS store | Key Vault | Managed HSM | External HSM |
|---|---|---|---|---|
| Candidate use | Local TLS/test | Application KEK/signing | Higher-assurance custody | Sovereignty-specific |
| Administrative scope | Host | Azure control/data plane | Separate HSM roles | Customer-operated |
| Recovery | Host backup | Service-specific backup | Security domain and backup | Operator-managed |
| Main risk | Host compromise | Overbroad identity | Custody/availability error | Integration and operational complexity |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A{Need confidentiality?} -->|Channel| T[TLS or mTLS]
 A -->|Persistent data| B{Protect from live SQL operator?}
 B -->|No| C[TDE plus access control]
 B -->|Yes| D{Need supported SQL queries?}
 D -->|Yes| E[Evaluate Always Encrypted]
 D -->|No| F[Application envelope AEAD]
 A -->|No| G{Need origin verification?}
 G -->|Shared secret| H[HMAC]
 G -->|Public verification| I[Digital signature]
 G -->|Fingerprint only| J[Hash]
```

For each selected mechanism write down the adversary, protected data, plaintext exposure, trust anchors, cryptoperiod, algorithm ID, acceptable failure behavior, recovery dependency and verification owner. Prefer platform TLS and Data Protection instead of building replacements. Select a KMS wrap operation rather than remote encryption of bulk records. Select HSM when required by assurance/custody, not merely for marketing. Select a digital signature when public verification and distinct signing authority are needed; choose HMAC for appropriate shared-secret message contracts. Choose deterministic encryption only after quantifying equality leakage and query need. For high-value workflows, denial of unavailable cryptographic authority is safer than fallback to a retired key. Existing accepted obligations remain durable and recoverable. Do not combine key rotation and algorithm migration into an unreviewed simultaneous rollout.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment and contract

Create a disposable solution with a class library, minimal API and xUnit tests. Install pinned compatible packages and record lock files; commands below omit patch numbers deliberately, so select approved versions before running. Use SQL Server 2022 locally, Redis on an isolated network and an optional approved test Azure vault. Never expose development services publicly. The local RSA wrapper is a teaching substitute for a KMS, not production key custody. Run each code fragment in its indicated project; later adapter snippets are extensions, not a fully provisioned deployment.

```bash
dotnet new sln -n CryptoLab
dotnet new classlib -n CryptoCore -f net10.0
dotnet new web -n Api -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add CryptoCore Api Tests
dotnet add Api reference CryptoCore
dotnet add Tests reference CryptoCore
dotnet add Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add Api package Azure.Identity
dotnet add Api package Azure.Security.KeyVault.Keys
dotnet add Api package Microsoft.AspNetCore.DataProtection.StackExchangeRedis
dotnet add Api package Azure.Extensions.AspNetCore.DataProtection.Keys
dotnet add Api package StackExchange.Redis
```

Record platform crypto support (`AesGcm.IsSupported`, `ChaCha20Poly1305.IsSupported`, OS/provider documentation), dependency versions and test identities. Abort if approved suite unavailable. Set LangVersion 14.0 in project files if explicit language pinning is required. Use synthetic tenant 1, record GUIDs and short memo fields only. The envelope lab is not a ledger encryption migration: arithmetic and transactional balances remain in the existing financial authority.

### Lab B — Versioned AEAD envelope and local wrapper

Place this in CryptoCore/Envelope.cs. The AAD encoding is fixed-width, big-endian, domain separated, and binds tenant, record and business revision. It intentionally excludes mutable KEK reference so rewrap can preserve ciphertext. The format ID fixes AES-256-GCM plus RSA-OAEP-256 wrapping. The wrapper registry is trusted configuration, not arbitrary URLs supplied by users or read from unvalidated storage. Each encryption creates a fresh DEK, so no per-key nonce counter is required in this single-use model. Arrays in the DTO are mutable: do not share them across trust boundaries without defensive copies.

```csharp
using System.Buffers.Binary;
using System.Security.Cryptography;

namespace CryptoCore;

public sealed record Envelope(int Format, string KekId, byte[] Wrapped,
    byte[] Nonce, byte[] Cipher, byte[] Tag);
public readonly record struct Context(int Tenant, Guid Record, long Revision);
public interface IKeyWrapper
{
    string CurrentId { get; }
    ValueTask<byte[]> Wrap(string id, byte[] dek, CancellationToken ct);
    ValueTask<byte[]> Unwrap(string id, byte[] wrapped, CancellationToken ct);
}
public sealed class EnvelopeService(IKeyWrapper keys)
{
    public const int MaxPlaintext = 4096;
    private static byte[] Aad(Context c)
    {
        if (c.Tenant <= 0 || c.Record == Guid.Empty || c.Revision <= 0)
            throw new ArgumentException("Invalid context");
        var a = new byte[36];
        "MEMO-V01"u8.CopyTo(a);
        BinaryPrimitives.WriteInt32BigEndian(a.AsSpan(8,4), c.Tenant);
        c.Record.TryWriteBytes(a.AsSpan(12,16), bigEndian:true, out _);
        BinaryPrimitives.WriteInt64BigEndian(a.AsSpan(28,8), c.Revision);
        return a;
    }
    private static void Validate(Envelope e)
    {
        if (e.Format != 1 || e.KekId.Length is < 1 or > 512 ||
            e.Nonce.Length != 12 || e.Tag.Length != 16 ||
            e.Cipher.Length > MaxPlaintext || e.Wrapped.Length is < 256 or > 1024)
            throw new CryptographicException("Invalid envelope");
    }
    public async Task<Envelope> Encrypt(Context c, byte[] plain, CancellationToken ct)
    {
        if (plain.Length > MaxPlaintext) throw new ArgumentException("Too large");
        var aad = Aad(c);
        var dek = RandomNumberGenerator.GetBytes(32);
        try
        {
            var nonce = RandomNumberGenerator.GetBytes(12);
            var cipher = new byte[plain.Length];
            var tag = new byte[16];
            using var aes = new AesGcm(dek, 16);
            aes.Encrypt(nonce, plain, cipher, tag, aad);
            var id = keys.CurrentId;
            var wrapped = await keys.Wrap(id, dek, ct);
            return new(1,id,wrapped,nonce,cipher,tag);
        }
        finally { CryptographicOperations.ZeroMemory(dek); }
    }
    public async Task<byte[]> Decrypt(Context c, Envelope e, CancellationToken ct)
    {
        Validate(e);
        var aad = Aad(c);
        var dek = await keys.Unwrap(e.KekId, e.Wrapped, ct);
        var plain = new byte[e.Cipher.Length];
        try
        {
            if (dek.Length != 32) throw new CryptographicException("Invalid DEK");
            using var aes = new AesGcm(dek,16);
            aes.Decrypt(e.Nonce,e.Cipher,e.Tag,plain,aad);
            return plain;
        }
        catch { CryptographicOperations.ZeroMemory(plain); throw; }
        finally { CryptographicOperations.ZeroMemory(dek); }
    }
    public async Task<Envelope> Rewrap(Context c, Envelope e, string target, CancellationToken ct)
    {
        // Verify old envelope before replacing its wrapper. No plaintext returned.
        var plain = await Decrypt(c,e,ct);
        CryptographicOperations.ZeroMemory(plain);
        var dek = await keys.Unwrap(e.KekId,e.Wrapped,ct);
        try
        {
            if (dek.Length != 32) throw new CryptographicException("Invalid DEK");
            return e with { KekId=target, Wrapped=await keys.Wrap(target,dek,ct) };
        }
        finally { CryptographicOperations.ZeroMemory(dek); }
    }
}

// Disposable in-process lab wrapper. No persistence or distributed trust.
public sealed class LocalWrapper : IKeyWrapper, IDisposable
{
    private readonly Dictionary<string,RSA> registry = new()
    { ["lab-kek-v1"] = RSA.Create(3072), ["lab-kek-v2"] = RSA.Create(3072) };
    private readonly object gate = new();
    private string current = "lab-kek-v1";
    public string CurrentId { get { lock(gate) return current; } }
    public void ActivateV2() { lock(gate) current = "lab-kek-v2"; }
    private RSA Resolve(string id) => registry.TryGetValue(id,out var key)
        ? key : throw new CryptographicException("Unknown key");
    public ValueTask<byte[]> Wrap(string id, byte[] dek, CancellationToken ct)
    {
        ct.ThrowIfCancellationRequested();
        lock(gate) return ValueTask.FromResult(Resolve(id).Encrypt(dek,RSAEncryptionPadding.OaepSHA256));
    }
    public ValueTask<byte[]> Unwrap(string id, byte[] wrapped, CancellationToken ct)
    {
        ct.ThrowIfCancellationRequested();
        lock(gate) return ValueTask.FromResult(Resolve(id).Decrypt(wrapped,RSAEncryptionPadding.OaepSHA256));
    }
    public void Dispose() { lock(gate) foreach(var k in registry.Values) k.Dispose(); }
}
```

Run a round trip, then alter the tag, ciphertext, nonce, tenant, record or revision independently. Each altered envelope must fail; the unmodified original must still decrypt. LocalWrapper regenerates keys on restart, so do not persist data requiring recovery under it. ZeroMemory limits explicit buffer lifetime but cannot guarantee elimination of all managed copies, strings, SDK buffers, crash dumps or swapped pages. Use appropriate process isolation and protected memory policies. Do not expose Decrypt as a general-purpose public endpoint. The example assumes immutable snapshots while rewrapping; ensure callers cannot mutate arrays concurrently. Production rewrap can authenticate once while holding the same DEK to avoid the duplicate unwrap used for clarity here.

### Lab C — SQL envelope store and transactional key gate

Use a fresh disposable database. The database stores encrypted memo fields, not financial balances. SQL is authoritative for current accepted write version and optimistic update. SQL cannot validate AEAD or prove a wrapped DEK corresponds to a KEK; trusted app validates the envelope, and SQL protects its version and mutation boundary. Separate writer and rotation roles. No direct table grants to runtime roles.

```sql
CREATE DATABASE CryptoDecisionLab;
GO
USE CryptoDecisionLab;
GO
ALTER DATABASE CryptoDecisionLab SET COMPATIBILITY_LEVEL=160;
GO
CREATE TABLE dbo.KeyGate(
 Id int NOT NULL PRIMARY KEY CHECK(Id=1),
 Epoch bigint NOT NULL CHECK(Epoch>0),
 CurrentKek nvarchar(512) COLLATE Latin1_General_100_BIN2 NOT NULL,
 Enabled bit NOT NULL);
INSERT dbo.KeyGate VALUES(1,1,N'lab-kek-v1',1);
CREATE TABLE dbo.Memo(
 TenantId int NOT NULL CHECK(TenantId>0), RecordId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL CHECK(Revision>0), Format int NOT NULL CHECK(Format=1),
 KekId nvarchar(512) COLLATE Latin1_General_100_BIN2 NOT NULL,
 Wrapped varbinary(1024) NOT NULL CHECK(DATALENGTH(Wrapped) BETWEEN 256 AND 1024),
 Nonce binary(12) NOT NULL, Cipher varbinary(4096) NOT NULL, Tag binary(16) NOT NULL,
 Stamp rowversion NOT NULL,
 CONSTRAINT PK_Memo PRIMARY KEY(TenantId,RecordId));
CREATE INDEX IX_Memo_Kek ON dbo.Memo(KekId,TenantId,RecordId);
CREATE TABLE dbo.KeyAudit(
 AuditId bigint IDENTITY PRIMARY KEY, Epoch bigint NOT NULL,
 ActionName varchar(24) NOT NULL, OldKek nvarchar(512) NOT NULL,
 NewKek nvarchar(512) NOT NULL, OccurredUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 OperatorName sysname NOT NULL DEFAULT ORIGINAL_LOGIN());
GO
CREATE OR ALTER PROC dbo.InsertMemo
 @TenantId int,@RecordId uniqueidentifier,@Epoch bigint,@KekId nvarchar(512),
 @Wrapped varbinary(max),@Nonce varbinary(max),@Cipher varbinary(max),@Tag varbinary(max)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Requires own transaction',1;
 IF @TenantId IS NULL OR @TenantId<=0 OR @RecordId IS NULL OR @Epoch IS NULL OR @KekId IS NULL
 OR @Wrapped IS NULL OR DATALENGTH(@Wrapped) NOT BETWEEN 256 AND 1024
 OR @Nonce IS NULL OR DATALENGTH(@Nonce)<>12 OR @Tag IS NULL OR DATALENGTH(@Tag)<>16
 OR @Cipher IS NULL OR DATALENGTH(@Cipher)>4096 THROW 51001,'Invalid envelope',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.KeyGate WITH(HOLDLOCK)
    WHERE Id=1 AND Enabled=1 AND Epoch=@Epoch AND CurrentKek=@KekId)
    THROW 51002,'Obsolete write authority',1;
  INSERT dbo.Memo(TenantId,RecordId,Revision,Format,KekId,Wrapped,Nonce,Cipher,Tag)
  VALUES(@TenantId,@RecordId,1,1,@KekId,@Wrapped,@Nonce,@Cipher,@Tag);
  COMMIT;
 END TRY
 BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROC dbo.ActivateKek
 @ExpectedEpoch bigint,@NewKek nvarchar(512)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Requires own transaction',1;
 IF @NewKek IS NULL OR LEN(@NewKek)=0 THROW 51001,'Invalid key',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @old nvarchar(512),@epoch bigint;
  SELECT @old=CurrentKek,@epoch=Epoch FROM dbo.KeyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
  IF @ExpectedEpoch IS NULL OR @epoch<>@ExpectedEpoch OR @old=@NewKek
   THROW 51002,'Invalid activation',1;
  UPDATE dbo.KeyGate SET Epoch=Epoch+1,CurrentKek=@NewKek WHERE Id=1;
  INSERT dbo.KeyAudit(Epoch,ActionName,OldKek,NewKek) VALUES(@epoch+1,'Activate',@old,@NewKek);
  COMMIT;
 END TRY
 BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROC dbo.RewrapMemo
 @TenantId int,@RecordId uniqueidentifier,@Stamp binary(8),@Epoch bigint,
 @NewKek nvarchar(512),@Wrapped varbinary(max)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Requires own transaction',1;
 IF @Wrapped IS NULL OR DATALENGTH(@Wrapped) NOT BETWEEN 256 AND 1024
  THROW 51001,'Invalid wrapped key',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.KeyGate WITH(HOLDLOCK)
   WHERE Id=1 AND Enabled=1 AND Epoch=@Epoch AND CurrentKek=@NewKek)
   THROW 51002,'Obsolete rotation authority',1;
  UPDATE dbo.Memo SET KekId=@NewKek,Wrapped=@Wrapped
   WHERE TenantId=@TenantId AND RecordId=@RecordId AND Stamp=@Stamp AND KekId<>@NewKek;
  IF @@ROWCOUNT<>1 THROW 51003,'Conflict or no change',1;
  COMMIT;
 END TRY
 BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE ROLE memo_writer;
GRANT EXECUTE ON dbo.InsertMemo TO memo_writer;
CREATE ROLE memo_rotator;
GRANT EXECUTE ON dbo.RewrapMemo TO memo_rotator;
CREATE ROLE key_approver;
GRANT EXECUTE ON dbo.ActivateKek TO key_approver;
GO
```

The activation procedure is a trusted administrative primitive, not a dual-control workflow: a production change service must enforce approved registry membership, independent approvals, monotonic lifecycle and no rollback to a retired key. Gate locks serialize activation with accepted writes. A local SQL gate does not fence a disconnected restored primary; regional recovery requires independent authority. This schema intentionally omits update/delete and read procedures; add authorized tenant-bound access in a real deployment. Use dedicated database users mapped to separate workload identities, not shared administrator logins. SQL duplicate insert returns unique-key conflict; this memo lab does not implement a business replay receipt. For financial commands reuse Guide 05's stable operation identity contract.

### Lab D — EF Core persistence and ASP.NET Core boundary

Map encrypted fields without value converters that hide cryptographic I/O. Async wrapping is an application operation, not an EF property conversion. Query only authorized records and project non-sensitive metadata by default. The following read-side mapping is for a trusted worker with explicit scoped read grants, not an unrestricted public API.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class MemoRow
{
    public int TenantId {get;set;}
    public Guid RecordId {get;set;}
    public long Revision {get;set;}
    public int Format {get;set;}
    public string KekId {get;set;} = "";
    public byte[] Wrapped {get;set;} = [];
    public byte[] Nonce {get;set;} = [];
    public byte[] Cipher {get;set;} = [];
    public byte[] Tag {get;set;} = [];
    public byte[] Stamp {get;set;} = [];
}
public sealed class CryptoDb(DbContextOptions<CryptoDb> options):DbContext(options)
{
    public DbSet<MemoRow> Memos => Set<MemoRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var m=b.Entity<MemoRow>(); m.ToTable("Memo","dbo");
        m.HasKey(x=>new{x.TenantId,x.RecordId}); m.Property(x=>x.Stamp).IsRowVersion();
    }
}
```

For trusted integration tests, grant SELECT on dbo.Memo to a dedicated test worker only; production use scoped procedures or tenant-bound policies. Use parameterized SqlClient procedure calls for the write gate:

```csharp
using Microsoft.Data.SqlClient;
using System.Data;
using CryptoCore;
public static class MemoStore
{
    public static async Task Insert(string cs, Context c, long epoch, Envelope e, CancellationToken ct)
    {
        if(c.Revision!=1 || e.Format!=1) throw new ArgumentException("Invalid insert");
        await using var conn=new SqlConnection(cs);
        await conn.OpenAsync(ct);
        await using var cmd=new SqlCommand("dbo.InsertMemo",conn){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=c.Tenant;
        cmd.Parameters.Add("@RecordId",SqlDbType.UniqueIdentifier).Value=c.Record;
        cmd.Parameters.Add("@Epoch",SqlDbType.BigInt).Value=epoch;
        cmd.Parameters.Add("@KekId",SqlDbType.NVarChar,512).Value=e.KekId;
        cmd.Parameters.Add("@Wrapped",SqlDbType.VarBinary,-1).Value=e.Wrapped;
        cmd.Parameters.Add("@Nonce",SqlDbType.VarBinary,-1).Value=e.Nonce;
        cmd.Parameters.Add("@Cipher",SqlDbType.VarBinary,-1).Value=e.Cipher;
        cmd.Parameters.Add("@Tag",SqlDbType.VarBinary,-1).Value=e.Tag;
        await cmd.ExecuteNonQueryAsync(ct);
    }
}
```

API extension: reuse Guide 04 JWT middleware with approved issuer/audience, delegated scope and trusted business identity mapping; add resource authorization before reading or encrypting memo content. Do not trust tenant or epoch from the body. Resolve active key version and epoch from trusted policy; enforce at SQL commit. Bind approved record ID, reject unknown JSON properties and bound request body. Return opaque record metadata; use `Cache-Control: no-store` on sensitive responses. On timeout after dispatch, return an unknown result and look up the original record, never assume rollback. Map stale epoch to controlled retry of the same logical record after policy refresh; regenerate DEK for a new encryption attempt. Avoid automatic retries on unknown financial mutations. The snippets are intentionally not a public decrypt service or complete authenticated host.

### Lab E — Azure Key Vault and Managed HSM adapter

Provision a test vault with soft delete/purge protection, approved network access, managed identity and distinct wrap/unwrap permissions. Use exact versioned key URIs from an approved registry; do not fetch arbitrary key URIs. For Azure-hosted workloads use ManagedIdentityCredential with configured identity selection; for local development use an explicitly approved developer credential. Separate deployment and runtime roles. Managed HSM data-plane roles differ from vault Azure RBAC. Test actual provider algorithms and throughput. Example adapter (Api project) supports RSA-OAEP-256 only; maintain separate suite for AES wrapping if using symmetric HSM keys.

```csharp
using Azure.Core;
using Azure.Security.KeyVault.Keys.Cryptography;
using CryptoCore;
public sealed class VaultWrapper : IKeyWrapper
{
    private readonly IReadOnlyDictionary<string,CryptographyClient> clients;
    public string CurrentId {get;}
    public VaultWrapper(TokenCredential credential, IReadOnlyDictionary<string,Uri> approved, string current)
    {
        clients=approved.ToDictionary(p=>p.Key,p=>new CryptographyClient(p.Value,credential),StringComparer.Ordinal);
        if(!clients.ContainsKey(current)) throw new ArgumentException("Unknown current key");
        CurrentId=current;
    }
    private CryptographyClient Resolve(string id)=>clients.TryGetValue(id,out var client)
       ? client : throw new System.Security.Cryptography.CryptographicException("Unknown key version");
    public async ValueTask<byte[]> Wrap(string id,byte[] dek,CancellationToken ct)
       => (await Resolve(id).WrapKeyAsync(KeyWrapAlgorithm.RsaOaep256,dek,ct)).EncryptedKey;
    public async ValueTask<byte[]> Unwrap(string id,byte[] wrapped,CancellationToken ct)
       => (await Resolve(id).UnwrapKeyAsync(KeyWrapAlgorithm.RsaOaep256,wrapped,ct)).Key;
}
```

Registry entries must be validated at deployment against approved vault host, exact key version, purpose, algorithm and state. Use separate adapter instances/identities for writer (wrap only), reader (unwrap), and rotation worker (unwrap old and wrap new); the interface exposes both methods but provider permissions enforce actual scope. Configure finite SDK retry count and per-attempt timeout, plus overall cancellation budget; account for unknown outcomes. Reuse clients, do not allocate per request. In production restrict `Wrap` to the current approved key and allow historical `Unwrap` only as policy permits. Local RSA key IDs cannot be reused for Azure keys; set a fresh database gate to exact registry alias before tests.

### Lab F — Rotation, concurrency and recovery

1. Encrypt synthetic memo under v1; persist it with epoch 1. Read and decrypt using the trusted worker. Record SHA-256 of ciphertext and tag (not plaintext) for test evidence.
2. Create v2 under independent approval; validate wrap/unwrap and backup recovery. Activate v2 in registry and execute dbo.ActivateKek with expected epoch 1. Coordinate config and SQL; temporary mismatch must fail closed.
3. Attempt an epoch-1 insert from an old API instance: expect 51002 and no new row. Insert new record at epoch 2 using v2.
4. Select v1 rows in bounded batches using key index and stable keyset cursor. Snapshot rowversion; decrypt/verify and rewrap outside the SQL transaction. Call dbo.RewrapMemo with expected stamp and epoch 2. Never hold SQL locks during KMS I/O.
5. Race two workers on the same stamp: one succeeds; the other gets 51003. Reread; if already on v2 skip. Verify nonce, ciphertext, tag and business revision unchanged and plaintext still decrypts.
6. Crash after wrap but before CAS: old row remains valid. Crash after CAS but before acknowledgement: reread and confirm exact stored version. Rotation is resumable by querying remaining old references, not by trusting maximum processed ID alone.
7. Query references, including archive/backup inventory. Restore a backup containing v1 and verify decryptability in isolation. Do not disable v1 until required dependencies are migrated or recovery is explicitly supported. A compromise exercise follows a separate policy: stop affected use, investigate exposure, rotate and re-encrypt as necessary.

```sql
SELECT KekId,COUNT_BIG(*) AS LiveReferences FROM dbo.Memo GROUP BY KekId;
SELECT TOP (100) TenantId,RecordId,Revision,KekId,Wrapped,Nonce,Cipher,Tag,Stamp
FROM dbo.Memo WHERE KekId=N'lab-kek-v1' ORDER BY TenantId,RecordId;
SELECT Epoch,CurrentKek,Enabled FROM dbo.KeyGate;
SELECT AuditId,Epoch,ActionName,OldKek,NewKek,OccurredUtc FROM dbo.KeyAudit ORDER BY AuditId;
```

The final query is local audit, not tamper-proof evidence. Protect independent audit exports. Use bounded rotation permits and rate limits; pause maintenance before impacting payment deadlines. Reject retirement if any live, archived or recoverable reference requires the key. Use an external recovery epoch before reopening restored write authority.

### Lab G — Signing, HMAC, key derivation and algorithm interoperability

The following teaching contract signs exactly 56 bytes (domain, tenant, operation, accounts, amount, revision, SGD and reserved format byte). A signature is verified only after resolving trusted signer key metadata and authorization. It is not a complete payment approval protocol: production also binds signer identity, approval role, expiry, challenge and policy version in a versioned signed contract or trusted evidence record. Do not accept keys embedded in request bodies as trust anchors.

```csharp
using System.Buffers.Binary;
using System.Security.Cryptography;
namespace CryptoCore;
public readonly record struct PaymentIntent(int Tenant,Guid Operation,int Source,int Destination,long Minor,long Revision)
{
    public byte[] Canonical()
    {
        if(Tenant<=0 || Operation==Guid.Empty || Source<=0 || Destination<=0 || Source==Destination || Minor<=0 || Revision<=0)
            throw new ArgumentException("Invalid intent");
        var b=new byte[56]; "PAY-SG01"u8.CopyTo(b);
        BinaryPrimitives.WriteInt32BigEndian(b.AsSpan(8,4),Tenant);
        Operation.TryWriteBytes(b.AsSpan(12,16),true,out _);
        BinaryPrimitives.WriteInt32BigEndian(b.AsSpan(28,4),Source);
        BinaryPrimitives.WriteInt32BigEndian(b.AsSpan(32,4),Destination);
        BinaryPrimitives.WriteInt64BigEndian(b.AsSpan(36,8),Minor);
        BinaryPrimitives.WriteInt64BigEndian(b.AsSpan(44,8),Revision);
        "SGD"u8.CopyTo(b.AsSpan(52,3)); b[55]=1;
        return b;
    }
}
public static class Signing
{
    public static byte[] Sign(ECDsa key,PaymentIntent p)=>key.SignData(p.Canonical(),HashAlgorithmName.SHA256,DSASignatureFormat.IeeeP1363FixedFieldConcatenation);
    public static bool Verify(ECDsa key,PaymentIntent p,byte[] signature)=>
        signature.Length==64 && key.VerifyData(p.Canonical(),signature,HashAlgorithmName.SHA256,DSASignatureFormat.IeeeP1363FixedFieldConcatenation);
}
```

Use P-256 keys for this exact signature contract. Export only public SubjectPublicKeyInfo for verifier, import through trusted provisioning. Use `RSA.SignData(data, HashAlgorithmName.SHA256, RSASignaturePadding.Pss)` and matching VerifyData for an alternative RSA profile, never automatically try both on untrusted input. Azure CryptographyClient signing uses supported algorithms and distinguishes digest signing from data signing; avoid double hashing. For HMAC webhook, reuse Guide 05's exact raw-body and timestamp contract, fixed-time comparison and durable inbox. Test with synthetic keys only:

```csharp
var key = RandomNumberGenerator.GetBytes(32);
try
{
    var tag = HMACSHA256.HashData(key,"fixture-v1"u8);
    var verified = CryptographicOperations.FixedTimeEquals(tag,HMACSHA256.HashData(key,"fixture-v1"u8));
    if(!verified) throw new InvalidOperationException();
    var salt = RandomNumberGenerator.GetBytes(32);
    var derived = HKDF.DeriveKey(HashAlgorithmName.SHA256,key,32,salt,"bank/memo/test/v1"u8.ToArray());
    CryptographicOperations.ZeroMemory(derived);
}
finally { CryptographicOperations.ZeroMemory(key); }
```

For PBKDF2 use `Rfc2898DeriveBytes.Pbkdf2` with approved iterations, SHA-256 or policy-approved PRF and random salt; use framework Identity for actual credential storage. Argon2id requires a vetted dependency; tune memory/time/parallelism and concurrency on target hardware. For ECDH use authenticated library protocols, not raw shared-secret transport. For ChaCha20-Poly1305 use the same nonce/tag constraints and a separate suite identifier; test `IsSupported` first. For SHA3-256 check `SHA3_256.IsSupported`. For EdDSA verify chosen provider supports exact curve and signature encoding; no custom implementation.

### Lab H — TLS, mTLS, certificate rotation and Data Protection

Use a disposable private test CA or approved development PKI. Issue separate server and client certificates with appropriate EKU and SAN. Trust only the test CA in the isolated environment. Verify HTTPS hostname and chain with platform defaults; do not set permissive certificate validation callbacks. Configure Kestrel TLS 1.2/1.3 through supported OS policy and explicit endpoint configuration where needed. For an mTLS-only test endpoint configure `ClientCertificateMode.RequireCertificate` and ASP.NET Core certificate authentication with chain, revocation and intended identity mapping. The following is a configuration fragment, not a complete host:

```csharp
// Requires Microsoft.AspNetCore.Authentication.Certificate package.
using Microsoft.AspNetCore.Authentication.Certificate;
using System.Security.Cryptography.X509Certificates;
builder.Services.AddAuthentication(CertificateAuthenticationDefaults.AuthenticationScheme)
 .AddCertificate(o=>{
    o.AllowedCertificateTypes=CertificateTypes.Chained;
    o.ValidateCertificateUse=true;
    o.ValidateValidityPeriod=true;
    o.RevocationMode=X509RevocationMode.Online;
 });
// Add an explicit OnCertificateValidated handler mapping approved certificate
// identity to a workload principal and rejecting unknown identities.
// Configure Kestrel HTTPS certificate and RequireCertificate separately.
```

Do not deploy the fragment without the identity handler, trust provisioning and resource authorization. Validate the service identity in addition to certificate-chain success. Test expired certificate, wrong hostname, wrong EKU, unknown issuer, revoked certificate, inaccessible revocation responder and rotation overlap. Use only your test endpoints. Verify both fresh and pooled connections. For HTTP clients rely on SocketsHttpHandler defaults and controlled pooled connection lifetime; do not install blanket trust overrides.

Data Protection example for a separate BFF host with approved Redis and versionless wrapping key URI (provider records version internally). Install the Azure storage blob persistence package as an alternative to Redis if durable ring retention is required. Redis ring persistence must be designed against eviction and loss; do not use a disposable cache as sole production key-ring store.

```csharp
using Microsoft.AspNetCore.DataProtection;
using StackExchange.Redis;
using Azure.Identity;
// redis is a shared IConnectionMultiplexer configured with TLS and scoped ACL.
// keyUri is an approved versionless Key Vault key URI.
builder.Services.AddDataProtection()
 .SetApplicationName("Bank.Bff.Production.CellGroup1")
 .PersistKeysToStackExchangeRedis(redis,"bank:bff:dp-ring")
 .ProtectKeysWithAzureKeyVault(keyUri,new ManagedIdentityCredential());
```

Share application name and ring only across intended trust domain; isolate staging. Keep old Key Vault versions needed to unwrap existing ring entries. The DP key lifetime is not a cookie revocation policy. Test cross-node cookie validation, rolling deployment and restored ring under controlled conditions. On ring loss expect existing protected payloads to fail; recover via governed reauthentication, not weakened validation. For development use a different application name and local protected ring.

### Lab I — SQL Server TDE, Always Encrypted and column encryption

On a disposable SQL Server instance, use DBA-controlled TDE setup. Substitute strong lab-only passwords through secure provisioning, not committed scripts. The commands are schematic because file paths and credentials depend on environment. Back up certificate before relying on encrypted backups.

```sql
USE master;
-- CREATE MASTER KEY ENCRYPTION BY PASSWORD = '<securely supplied lab password>';
CREATE CERTIFICATE CryptoLabTde WITH SUBJECT='Disposable Crypto Lab TDE';
-- BACKUP CERTIFICATE CryptoLabTde TO FILE='<protected path>'
-- WITH PRIVATE KEY(FILE='<protected path>', ENCRYPTION BY PASSWORD='<secure lab password>');
GO
USE CryptoDecisionLab;
CREATE DATABASE ENCRYPTION KEY WITH ALGORITHM=AES_256
 ENCRYPTION BY SERVER CERTIFICATE CryptoLabTde;
ALTER DATABASE CryptoDecisionLab SET ENCRYPTION ON;
SELECT DB_NAME(database_id),encryption_state,percent_complete
FROM sys.dm_database_encryption_keys WHERE database_id=DB_ID();
```

Do not run on an existing database without DBA review. Wait for encryption completion, back up database, restore to separate test instance after importing protected certificate/private key into master. Verify restored rows and application envelope decryptability; TDE restore alone does not prove KEK availability. Inspect SQL version/edition permissions. Do not delete a protector referenced by log backups. For Always Encrypted, use SSMS wizard or supported PowerShell tooling to provision CMK and CEK; create a separate synthetic table with encrypted national-ID surrogate. Use `Column Encryption Setting=Enabled` in Microsoft.Data.SqlClient and configured key-store provider; parameterize exact SQL types and sizes. Verify authorized client sees expected plaintext, database-only principal sees ciphertext, randomized equality queries are restricted, and CMK rotation differs from CEK rotation. Secure enclave exercise requires compatible server, driver and attestation configuration. No actual AE keys provisioned here. Column-level SQL encryption extension: compare `OPEN SYMMETRIC KEY`/`ENCRYPTBYKEY`/`DECRYPTBYKEY` under scoped permissions; close keys in pooled sessions and do not claim protection from engine administrators.

### Lab J — Financial signature integration and reconciliation

Integrate Guide 05 mapped-identity SQL transaction through a trusted signing/verification adapter. Do not alter its ledger schema blindly. Proposed evidence schema stores tenant, payment ID, revision, signer actor, approved public-key version, purpose, evidence ID, signed bytes hash, verified time, expiry, policy epoch and consumed receipt ID. Evidence issuance requires independently authenticated checker and exact instruction; verification and current policy checks precede durable evidence persistence. At financial commit lock current entitlement, payment, evidence and funds under consistent ordering; verify exact revision, immutable amount, expiry, epoch, actor separation and unused evidence; consume evidence and post atomically with receipt/audit/outbox. External signature verification occurs outside transaction, but trusted evidence and mutable authority are rechecked inside. The actual signed evidence insertion and consumption procedure is an extension, not implemented by the memo lab.

```mermaid
sequenceDiagram
 participant U as Checker
 participant V as Trusted verifier
 participant S as SQL authority
 participant R as Reconciliation
 U->>V: Signed exact intent and challenge
 V->>V: Validate key, signature, context and policy
 V->>S: Persist bound approval evidence
 U->>S: Approve original instruction
 S->>S: Recheck entitlement, revision, epoch, funds and consume evidence
 S->>S: Commit postings, receipt and audit
 R->>S: Compare exact expected effects
```

Test benign S$125 transfer against opening S$1000/S$500; expected result S$875/S$625, one receipt, two exact signed postings, one approval evidence consumption. Change amount or revision before approval: deny, balances unchanged. Replay exact receipt: no additional postings. Revocation race: define serialization point; if revocation commits first, approval fails. Lost response: inspect original receipt. Reconcile against independent instruction manifest and provider evidence rather than aggregate total alone. Cryptographic signature does not imply final external settlement; preserve holds during unknown outcomes. Store audit hash anchors outside the mutable ledger trust boundary. Never sign logs containing secret material.

### Lab K — Automated verification, architecture and fault injection

Add the following tests to Tests/EnvelopeTests.cs. The local wrapper is deliberately regenerated per test and never used to decrypt persistent production records. Run `dotnet test`; these are proposed tests, not reported results.

```csharp
using CryptoCore;
using System.Security.Cryptography;
using Xunit;
public sealed class EnvelopeTests
{
    [Fact]
    public async Task RoundTripAndRewrap()
    {
        using var wrapper=new LocalWrapper(); var svc=new EnvelopeService(wrapper);
        var c=new Context(1,Guid.NewGuid(),1);
        var p="synthetic memo"u8.ToArray();
        var e=await svc.Encrypt(c,p,default);
        Assert.Equal(p,await svc.Decrypt(c,e,default));
        wrapper.ActivateV2();
        var r=await svc.Rewrap(c,e,wrapper.CurrentId,default);
        Assert.Equal(e.Cipher,r.Cipher); Assert.Equal(e.Tag,r.Tag);
        Assert.Equal(e.Nonce,r.Nonce); Assert.NotEqual(e.KekId,r.KekId);
        Assert.Equal(p,await svc.Decrypt(c,r,default));
    }
    [Fact]
    public async Task ContextAndTagAreAuthenticated()
    {
        using var wrapper=new LocalWrapper(); var svc=new EnvelopeService(wrapper);
        var c=new Context(1,Guid.NewGuid(),1);
        var e=await svc.Encrypt(c,"fixture"u8.ToArray(),default);
        await Assert.ThrowsAnyAsync<CryptographicException>(()=>svc.Decrypt(c with {Tenant=2},e,default));
        await Assert.ThrowsAnyAsync<CryptographicException>(()=>svc.Decrypt(c with {Revision=2},e,default));
        var tag=e.Tag.ToArray(); tag[0]^=1;
        await Assert.ThrowsAnyAsync<CryptographicException>(()=>svc.Decrypt(c,e with {Tag=tag},default));
    }
    [Fact]
    public void SignatureBindsExactIntent()
    {
        using var signer=ECDsa.Create(ECCurve.NamedCurves.nistP256);
        using var verifier=ECDsa.Create();
        verifier.ImportSubjectPublicKeyInfo(signer.ExportSubjectPublicKeyInfo(),out _);
        var p=new PaymentIntent(1,Guid.NewGuid(),1,2,12500,1);
        var s=Signing.Sign(signer,p);
        Assert.True(Signing.Verify(verifier,p,s));
        Assert.False(Signing.Verify(verifier,p with {Minor=12501},s));
        Assert.False(Signing.Verify(verifier,p with {Tenant=2},s));
    }
}
```

Use real SQL integration tests with isolated database per suite, not EF InMemory for rowversion and lock semantics. Seed encrypted data using the test adapter and restrict test reader privileges. Execute simultaneous RewrapMemo calls with identical stamps and verify exactly one update; exercise activation versus insert with barriers and record the allowed serial outcomes. Simulate KMS failure using a wrapper decorator that returns a controlled exception before or after the delegated operation. Assert no plaintext response, no unauthorized fallback and no partial SQL write. For cancellation after persistence, read back the original identity. Architecture rules: domain cannot reference Azure SDK or Redis; cryptographic adapters implement ports; API must not log DTO bodies; only approved projects may reference signing/wrapping adapters. Enforce dependency direction using project-reference tests and review forbidden APIs with analyzers (not string searches alone). In CI use deterministic test vectors from official standards, synthetic test keys, and negative tests; never print generated private keys.

### Lab L — Performance, observability and chaos engineering

Create a separate BenchmarkDotNet project referencing CryptoCore. Benchmark AES-GCM independently of RSA/KMS, then measure whole-envelope operations to isolate provider overhead. Use fresh keys/nonces in any encryption benchmark. Never reuse a key/nonce pair merely to simplify setup. Example benchmark measures allocation-inclusive local AEAD for fixed synthetic sizes; this does not measure remote KMS.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Security.Cryptography;
BenchmarkRunner.Run<AeadBench>();
[MemoryDiagnoser]
public class AeadBench
{
    [Params(128,4096)] public int Bytes {get;set;}
    private byte[] data=[];
    [GlobalSetup] public void Setup()=>data=new byte[Bytes];
    [Benchmark] public byte[] Encrypt()
    {
        var k=RandomNumberGenerator.GetBytes(32);
        try
        {
            var n=RandomNumberGenerator.GetBytes(12); var c=new byte[data.Length]; var t=new byte[16];
            using var a=new AesGcm(k,16); a.Encrypt(n,data,c,t);
            return c;
        }
        finally {CryptographicOperations.ZeroMemory(k);}
    }
}
```

Use an approved sandbox and open-loop load generator for end-to-end tests. Cap concurrency and duration, start below service quotas, stop when unauthorized effects, unexpected exposure, memory pressure or SLO abort limits appear. Capture p50/p95/p99, CPU time, allocations, KMS requests/second, throttles, queue age, successful goodput and SQL CAS conflicts. Compare baseline and rotation under identical offered load; do not report extrapolation as measured throughput. Use `Meter` counters and histograms with low-cardinality suite/operation/outcome tags, not key URIs, customer IDs, ciphertext or plaintext. Example:

```csharp
using System.Diagnostics.Metrics;
static class CryptoTelemetry
{
    public static readonly Meter Meter=new("Bank.Crypto","1.0");
    public static readonly Counter<long> Operations=Meter.CreateCounter<long>("bank.crypto.operations");
    public static readonly Histogram<double> Duration=Meter.CreateHistogram<double>("bank.crypto.duration","ms");
}
// At adapter boundary: record approved operation/suite/result categories only.
```

Chaos scenarios: deny test wrap permission; delay unwrap; stop Redis; restart API with missing local key; simulate stale registry; crash rotation before/after CAS; restore historical backup to isolated instance; disconnect audit exporter; introduce clock offset in test verifier; rotate test TLS certificate with active pooled connections. For each establish steady state, inject only one controlled fault first, record exact time, abort if a safety invariant fails, restore dependencies, reconcile and preserve evidence. Real regional promotion and destructive key deletion require separate approval and disposable isolated resources. Never delete the only copy of a required key to test recovery.

## 06 — Enterprise banking scenarios

| Scenario | Decision | Failure disposition | Evidence |
|---|---|---|---|
| Customer identity document | Randomized field encryption or envelope | Key outage blocks authorized retrieval | Record-context verification and access audit |
| Payment instruction | Versioned canonical signature, separate consent | Unknown signer or stale revision denied | Signature bytes and exact approved intent |
| Internal transfer | SQL transaction, maker-checker and receipt | Ambiguous commit resolved by original identity | Exact signed debit and credit |
| External settlement | Authenticated channel, provider signature, durable workflow | Retain holds on unknown provider outcome | Provider reference, final evidence, reconciliation |
| Webhook | HMAC or provider asymmetric signature, replay window and inbox | Unverified event rejected; accepted event durable | Event ID, signature verification result, payload binding |
| Corporate BFF | OIDC, cookies and protected DP key ring | Reauthentication if ring unrecoverable | Cross-node session and revocation tests |
| Partner connectivity | mTLS with scoped workload identity | Expired/revoked credential denied | Chain, identity and entitlement checks |
| SQL backups | TDE, protected certificate and immutable backups | Restore blocked if protector missing | Independent restore evidence |
| Regional evacuation | Preprovisioned keys, independent fencing | Do not enable stale writer | Epoch, registry, receipt and backup verification |
| Fraud analytics | Minimized/tokenized derived state | No broad decryption privileges | Data minimization and scoped access |
| Key compromise | Isolate identity, stop affected operations, assess exposure | Governed replacement/re-encryption | Incident timeline and verified migration |
| Long-term records | Versioned suites and PQC migration | Preserve required verification evidence | Algorithm inventory and archive tests |

### Payment and settlement trust boundaries

```mermaid
flowchart TB
 C[Customer and checker] --> G[Authenticated gateway]
 G --> P[Payments API]
 P --> V[Trusted intent verifier]
 V --> K[Approved public key registry]
 P --> S[(SQL ledger and approval evidence)]
 S --> O[Transactional outbox]
 O --> W[Settlement workflow]
 W --> H[Scoped HSM signing identity]
 W --> R[External rail over authenticated TLS]
 R --> I[Verified durable inbox]
 I --> S
 S --> A[Independent reconciliation]
 R --> A
```

A signer should be a restricted business capability, not a general signing oracle. It receives a payment identity and loads the immutable authorized instruction from trusted storage. The signing key must not also be the encryption KEK. Maintain tenant and purpose separation, including distinct keys for development, testing and production. For cross-cell settlement, use stable provider identity, explicit ownership and resource-enforced fencing. Do not replicate unrestricted private-key access across all regions merely for convenience. Pre-provision approved regional key operations, test recovery, and verify data residency for keys, protected backups, telemetry and ciphertext. For real regulatory requirements obtain jurisdiction-specific legal and security assurance rather than assuming encryption alone satisfies residency.

### Incident classification

Lost key (unavailable) differs from compromised key (potential adversary access). Loss requires recovery evidence and may be irrecoverable; compromise requires scoping which data/operations were exposed, disabling affected permissions, key replacement and possible full re-encryption. Rewrapping old DEKs cannot undo historic disclosure. A compromised signing key may allow new fraudulent signatures; revoke signing authority, preserve public verification evidence, investigate receipts and use independently timestamped evidence. Do not retroactively treat every past record as fraudulent without evidence. Escalate to approved incident/legal teams and follow applicable notification obligations.

## 07 — Performance, security and operations

All calculations below are illustrative planning models, not measured values or approved production limits. Decimal storage units unless explicitly MiB/GiB. Use peak rates, tail latency, actual quotas and correlated failure models when sizing real systems.

| # | Calculation | Worked example and implication |
|---|---|---|
| 01 | AES-GCM envelope overhead | 12 nonce + 16 tag = 28 B, excluding wrapper and metadata; 128 B payload grows to 156 B (+21.9%) |
| 02 | RSA-3072 wrapped DEK | 384 B; with 28 B AEAD overhead and 100 B metadata, a 512 B record becomes 1024 B |
| 03 | Base64 expansion | 4*ceil(1024/3)=1368 chars, before JSON field names |
| 04 | RSA OAEP limit | 384-2*32-2=318 B for RSA-3072/SHA-256; a 32 B DEK fits |
| 05 | Random 96-bit nonce collision approximation | n(n-1)/2^97; n=10^9 gives about 6.3e-12 per reused key domain; not a safe invocation policy by itself |
| 06 | Aggregate nonce risk | 100 independent key domains each at 6.3e-12 gives union bound 6.3e-10; account for all replicas |
| 07 | Random 256-bit DEK collision | 10^12 DEKs: roughly 10^24/2^257 = 4.3e-54 under ideal independence |
| 08 | AEAD CPU | 5000 writes/s * 0.08 ms CPU = 0.4 cores; measure actual provider |
| 09 | Signature CPU | 3000 verifications/s * 0.3 ms = 0.9 cores; at 60% utilization budget at least 2 cores |
| 10 | KMS occupancy | 500 requests/s * 20 ms mean = 10 concurrent requests (Little's Law) |
| 11 | KMS permit budget | 10/0.65 = 15.4, round up 16; tail and quota remain independent |
| 12 | Envelope read/write rate | 200 writes/s + 800 decrypts/s = 1000 wrap/unwrap calls/s if no key cache and remote operations |
| 13 | Rotation cost | 12 million records * 2 calls = 24 million operations for optimized unwrap+wrap; lab uses 3 operations including verification |
| 14 | Rotation duration | 24 million / 400 calls/s = 60,000 s = 16.67 h, excluding conflicts and scans |
| 15 | Rotation bandwidth | 500 records/s * 1024 B = 0.512 MB/s raw read payload |
| 16 | Re-encryption I/O | 12 million * 4 KiB * 2 = 98.3 GB of read/write payload, before logging/indexes |
| 17 | CAS conflicts | 1% conflict rate, independent geometric model: 1/(1-.01)=1.0101 expected attempts |
| 18 | Backlog recovery | 600k pending wraps, spare 200/s -> 50 min; if spare <=0 cannot drain |
| 19 | Password memory | 64 concurrent Argon2id verifications * 64 MiB = 4 GiB plus overhead |
| 20 | Password CPU | 8 cores * .6 / .12 CPU s = 40 checks/s; memory may bind earlier |
| 21 | TLS handshake CPU | 200 new connections/s * 2 ms CPU = 0.4 cores; connection reuse reduces churn |
| 22 | TLS handshake latency | 40 ms RTT * 1 handshake round trip = 40 ms ideal TLS 1.3 contribution excluding TCP and processing |
| 23 | Certificate rotation window | 24 h propagation + 12 h drain + 24 h recovery = 60 h illustrative overlap minimum |
| 24 | Revocation cache exposure | 5 min status cache + 30 s skew = up to 330 s modeled stale window, not protocol guarantee |
| 25 | Audit storage | 500 security events/s * 400 B * 86400 = 17.28 GB/day raw |
| 26 | Backup retention | 2 TB full weekly * 4 + 100 GB daily * 28 = 10.8 TB raw; account for compression and copies |
| 27 | Restore throughput | 2 TB / 250 MB/s = 8000 s = 2.22 h lower bound, then key restore and verification |
| 28 | Crypto dependency availability | Independent serial 99.99% API and 99.95% KMS = 99.940005%; correlated failures invalidate model |
| 29 | Error budget | 10 million eligible ops * .001 = 10k bad ops at 99.9%; integrity failures have separate hard gate |
| 30 | PQC payload planning | ML-KEM-768 ciphertext 1088 B vs illustrative 32 B classic share: +1056 B for that component only; not full handshake size |
| 31 | PQC signature storage | ML-DSA-65 signature 3309 B vs P-256 P1363 64 B: +3245 B; 1M signatures adds 3.245 GB |
| 32 | Static stability | 3 cells * 500 ops/s; after loss 1000 ops/s; at 70% target serve 700 ops/s only if keys and dependencies available |

### Key-operation budgeting

Define a separate concurrency pool for unwrap, sign and rotation. A single shared KMS quota can create correlated failures across cells. Reserve capacity for already accepted financial obligations. Bounded retries for throttles use provider guidance, jitter and deadline; do not retry authorization errors or invalid tags. Rotation jobs pause when foreground SLO is threatened. Do not use plaintext DEK caching by default; if required, explicitly approve maximum lifetime, access isolation, revocation behavior, memory exposure and aggregate nonce limits. Cache public verification keys only with authenticated metadata, bounded refresh and explicit revocation policy. Never accept unknown key IDs by fetching arbitrary URLs. Monitor key access attempts with provider diagnostics; avoid exposing key identifiers to untrusted clients.

### Observability and alerts

| Indicator | Alert rationale | Action |
|---|---|---|
| Wrap/unwrap failure ratio | Availability or permission regression | Compare provider status, identity, key version |
| Authentication-tag failures | Corruption, context mismatch or unauthorized change | Isolate affected data; investigate evidence |
| Signing denied | Policy mismatch or compromised workload attempt | Verify authorized signer and scope |
| Old-key live references | Rotation progress or stuck rows | Review CAS conflicts and backup dependencies |
| KMS throttling and p99 | Resource exhaustion | Pause rotation, apply admission |
| Certificate days to expiry | Upcoming connectivity failure | Renew, deploy, verify and drain |
| Unapproved suite detected | Downgrade or configuration drift | Reject and investigate |
| Key ring retrieval failure | Session availability risk | Restore approved ring or require reauthentication |
| Audit export backlog | Accountability gap | Protect durable evidence and investigate |
| Financial reconciliation mismatch | Integrity incident | Contain writes regardless of green telemetry |

Use RED (rate/errors/duration) for crypto operations, USE (utilization/saturation/errors) for pools and HSM capacity. Distinguish malformed client input from stored-record integrity failure. Store event codes, approved suite, operation class, outcome and latency; restrict detailed key lifecycle audit to authorized security store. Trace IDs correlate diagnostics but are not transaction identities. Never log credentials, private key bytes, DEKs, plaintext, full signed requests or sensitive AAD. Avoid high-cardinality labels; key-version counts belong in controlled inventory. Azure Key Vault diagnostic logs and SQL audit are independent sources. A missing metric is not proof of healthy operation.

### Operational runbooks

| Runbook | Immediate containment | Diagnosis and recovery | Exit evidence |
|---|---|---|---|
| R01 KMS throttling | Pause rotation and optional decrypts | Check quota, retry amplification, occupancy; restore gradually | Goodput and p99 within SLO |
| R02 Key access denied | Fail closed for affected operation | Compare scoped role and identity, approval history | Correct least privilege restored |
| R03 Tag verification failure | Quarantine affected record | Check AAD, version, storage corruption, restore provenance | Independent known-good verification |
| R04 Suspected KEK compromise | Disable affected authority per incident policy | Determine exposure, rewrap or re-encrypt as required | Approved incident disposition |
| R05 Suspected signing compromise | Revoke signer authority | Investigate signed operations, preserve public evidence | Reconciled receipts and replacement signer |
| R06 Certificate expiry | Remove failing endpoints safely | Renew with approved issuer, verify chain and pooled connections | New valid handshakes |
| R07 Rotation stalled | Stop retry storm | Inspect CAS conflicts, provider quota, old references | Verified live/backup inventory |
| R08 Missing historical key | Block destructive cleanup | Recover protected backup or escalate irrecoverable data | Restore and decrypt evidence |
| R09 DP key ring unavailable | Prevent insecure session fallback | Restore protected ring or reauthenticate | Cross-node session tests |
| R10 Regional recovery | Fence obsolete region | Verify keys, key epoch, receipt history and provider obligations | Independent promotion approval |
| R11 Audit gap | Preserve local durable evidence | Restore collector and reconcile export positions | Completeness verification |
| R12 PQC compatibility failure | Disable unapproved rollout, not required security checks | Compare provider support and approved negotiation | Interoperability and downgrade tests |

## 08 — Best practices and anti-patterns

| # | Anti-pattern | Correction |
|---|---|---|
| 01 | Invent a cipher | Use vetted standard primitives and protocols |
| 02 | Reuse GCM nonce | Fresh DEK or audited unique nonce allocator |
| 03 | ECB for customer data | Approved AEAD |
| 04 | CBC without authentication | Migrate to AEAD or reviewed legacy profile |
| 05 | Ignore tag failure | Reject and isolate, never return partial plaintext |
| 06 | Hash passwords with SHA-256 alone | Adaptive password hashing |
| 07 | Use Random for keys | CSPRNG |
| 08 | Derive key from timestamp | Approved key generation |
| 09 | Reuse encryption and signing key | Purpose-specific keys |
| 10 | Encrypt large files with RSA | Standard envelope or streaming format |
| 11 | Raw RSA | OAEP or PSS as appropriate |
| 12 | Treat ECDH as authentication | Authenticated key agreement |
| 13 | Guess signature encoding | Explicit DER/P1363 profile |
| 14 | Accept arbitrary algorithm from message | Trusted suite allowlist |
| 15 | Accept arbitrary KMS URL | Trusted versioned registry |
| 16 | Use latest key for old ciphertext | Store exact historical version |
| 17 | Rotate by immediately deleting old key | Verify all dependencies and backups |
| 18 | Treat rewrap as DEK replacement | Re-encrypt if required |
| 19 | Hold SQL transaction during KMS I/O | Snapshot and CAS |
| 20 | Unbounded rotation workers | Dedicated bounded pool |
| 21 | Store DEKs in Redis | No plaintext key cache by default |
| 22 | Shared administrator and signer identity | Separate control/data plane roles |
| 23 | Dual control by same person | Independent approvals |
| 24 | Commit private key in repository | Managed custody and secret-free build |
| 25 | Disable certificate validation | Correct trust and identity provisioning |
| 26 | Trust forwarded client cert from internet | Authenticated proxy assertion only |
| 27 | Allow 0-RTT financial mutation | Explicit replay-safe policy |
| 28 | Treat mTLS as full authorization | Current resource policy |
| 29 | Treat TDE as DBA isolation | AE or app encryption for that threat |
| 30 | Assume deterministic AE hides equality | Quantify frequency leakage |
| 31 | Hide remote crypto in EF converter | Explicit async service |
| 32 | Use default ephemeral DP ring across replicas | Shared durable protected ring |
| 33 | Share DP ring across environments | Isolate application trust domains |
| 34 | Sign untrusted arbitrary payment bytes | Load authorized canonical instruction |
| 35 | Signature as idempotency key | Stable business identity |
| 36 | Signature as proof of settlement | Verify final provider evidence |
| 37 | Hash chain without independent anchor | Independent protected checkpoint |
| 38 | Log plaintext for debugging | Allowlisted telemetry |
| 39 | Treat HSM as immunity to misuse | Narrow key operation permissions |
| 40 | Restore old writer epoch | Independent recovery fence |
| 41 | Backup data but not protector | Verified joint restoration |
| 42 | Automatically fall back to weak suite | Fail closed on unsupported suite |
| 43 | DIY hybrid PQC protocol | Standardized interoperable profile |
| 44 | Claim compliance from algorithm name | Verify module, configuration and assurance |
| 45 | Assume deletion erases historical copies | Inventory replicas and backups |
| 46 | Trust cache for financial authority | SQL transactional guard |
| 47 | Treat all crypto errors as retryable | Classify integrity, permission and transient failure |
| 48 | Count successful signatures as financial success | Independent ledger reconciliation |

## 09 — Testing and validation

Run exclusively on owned synthetic environments under approved scope. A test pass requires captured reproducible evidence, not just an expected outcome. The matrix is a proposed assurance plan. Core unit examples are supplied in Lab K; remaining integration, platform and operational cases require setup. Use independent known-answer vectors, real providers, controlled clocks and explicitly authorized faults.

| ID | Scenario | Expected evidence |
|---|---|---|
| V01 | AEAD: Round trip empty payload | Exact empty plaintext |
| V02 | AEAD: Round trip maximum payload | Exact 4096-byte plaintext |
| V03 | AEAD: Oversize plaintext | Rejected before wrap |
| V04 | AEAD: Modified tag | No plaintext |
| V05 | AEAD: Modified ciphertext | No plaintext |
| V06 | AEAD: Modified nonce | No plaintext |
| V07 | AEAD: Wrong tenant | No plaintext |
| V08 | AEAD: Wrong record | No plaintext |
| V09 | AEAD: Wrong revision | No plaintext |
| V10 | AEAD: Unknown format | Rejected before KMS |
| V11 | AEAD: Unknown key ID | No unapproved network request |
| V12 | AEAD: Invalid wrapper length | Rejected before KMS |
| V13 | AEAD: Truncated tag | Rejected before KMS |
| V14 | AEAD: Repeated encryptions | Independent DEKs and nonces in test fixture |
| V15 | Signing: Valid P-256 signature | Verified with approved public key |
| V16 | Signing: Alter amount | Rejected |
| V17 | Signing: Alter currency/domain | Rejected |
| V18 | Signing: Alter revision | Rejected |
| V19 | Signing: Wrong public key | Rejected |
| V20 | Signing: Wrong encoding | Rejected |
| V21 | Signing: Expired approval | No financial effect |
| V22 | Signing: Revoked signer | No new authorized effect |
| V23 | Signing: Replay same instruction | One receipt and exact postings |
| V24 | Signing: Maker self-approval | Denied |
| V25 | Signing: Concurrent proof use | One proof consumption |
| V26 | Signing: Provider unknown outcome | Hold retained |
| V27 | Lifecycle: Rotate v1 to v2 | Epoch increments once |
| V28 | Lifecycle: Stale insert | SQL 51002 and no record |
| V29 | Lifecycle: Concurrent rotation workers | One CAS success |
| V30 | Lifecycle: Crash before CAS | Old envelope valid |
| V31 | Lifecycle: Crash after CAS | New wrapper found on reread |
| V32 | Lifecycle: Rewrap verification | Cipher and tag unchanged |
| V33 | Lifecycle: Re-encryption | Fresh DEK and envelope |
| V34 | Lifecycle: Old key required by backup | Retirement blocked |
| V35 | Lifecycle: Restore data and keys | Exact authorized plaintext |
| V36 | Lifecycle: Restore without protector | Expected isolated failure |
| V37 | Lifecycle: Unauthorized key activation | Denied |
| V38 | Lifecycle: Old writer after restore | Rejected by independent fence |
| V39 | PKI: Correct server hostname | TLS succeeds |
| V40 | PKI: Wrong server hostname | TLS fails |
| V41 | PKI: Expired leaf | TLS fails |
| V42 | PKI: Unknown issuer | TLS fails |
| V43 | PKI: Wrong EKU | Policy rejects |
| V44 | PKI: Revoked test leaf | Configured rejection |
| V45 | PKI: Revocation service outage | Documented approved fail behavior |
| V46 | PKI: Rotate leaf with overlap | New connections use new cert |
| V47 | PKI: Drain old pooled connections | Retired cert not reused after drain |
| V48 | PKI: Unknown mTLS principal | Resource authorization denies |
| V49 | Platform: TDE restore with protector | Recovered database verified |
| V50 | Platform: AE database-only reader | Protected columns unreadable |
| V51 | Platform: AE authorized driver | Expected test plaintext |
| V52 | Platform: AE CMK rotation | Historical CEK available |
| V53 | Platform: DP cross-node cookie | Intended replica validates |
| V54 | Platform: Wrong DP app discriminator | Payload fails validation |
| V55 | Platform: Redis eviction of test ring | No insecure fallback |
| V56 | Platform: Redis unavailable | Financial writes remain independent |
| V57 | Platform: Vault wrap permission absent | No unauthorized insert |
| V58 | Platform: Vault unwrap throttle | Bounded attempts and no plaintext |
| V59 | Platform: HSM admin attempts sign | Denied by data plane policy |
| V60 | Platform: Workload attempts purge | Denied |
| V61 | Operations: KMS latency injection | Bounded occupancy and measured errors |
| V62 | Operations: Rotation under peak traffic | Reserved foreground capacity |
| V63 | Operations: Telemetry outage | Durable audit intact |
| V64 | Operations: Inspect logs | No secret or plaintext values |
| V65 | Operations: PQC unavailable platform | Explicit unsupported result |
| V66 | Operations: PQC protocol negotiation | Approved profile only |
| V67 | Operations: Legacy suite downgrade | Rejected |
| V68 | Operations: Regional failover | Keys and history verified before promotion |
| V69 | Operations: Benchmark repetition | Reproducible versioned evidence |
| V70 | Operations: Independent reconciliation | Exact manifest, receipt and provider matches |

Total: 70 proposed verification cases.

### Acceptance and benchmark evidence template

For each run capture commit hash, package lock, OS and crypto provider, hardware, test key purpose/version alias, dataset size, concurrency, offered rate, duration, warm-up, successful goodput, p50/p95/p99, allocations, errors, KMS operations, SQL CAS conflicts, reconciliation results and reviewer. Do not include real secrets in evidence. Results remain TBD until execution. Establish a baseline with no rotation, then controlled rotation, then provider throttling and recovery. Compare like-for-like security configuration; never benchmark a weakened algorithm as an acceptable optimization. A single cryptographic or financial integrity violation blocks release regardless of throughput.

## 10 — Production readiness checklist

All items are open until an accountable reviewer verifies evidence. This is not an assessment quiz or certification claim.

### Architecture and inventory

- [ ] Asset and threat model approved
- [ ] Every cryptographic purpose documented
- [ ] Plaintext exposure boundaries recorded
- [ ] Approved algorithm suite registry
- [ ] No custom primitive or unreviewed protocol
- [ ] Key owner and dependency inventory
- [ ] Crypto module validation requirements assessed
- [ ] Data residency and custody reviewed

### Key generation and storage

- [ ] CSPRNG and key sizes approved
- [ ] Nonce uniqueness demonstrated
- [ ] Separate purpose and environment keys
- [ ] Exact historical key version persisted
- [ ] No private key or DEK in source control
- [ ] No plaintext key cache without explicit approval
- [ ] Managed identity scoped to operations
- [ ] Administrative/data-plane roles separated

### Lifecycle and recovery

- [ ] Independent key activation approval
- [ ] Rotation runbook tested
- [ ] Old and new versions overlap safely
- [ ] CAS protects concurrent updates
- [ ] Stale epochs rejected
- [ ] Live and archived key references tracked
- [ ] Key backups tested independently
- [ ] Compromise response distinguishes rewrap and re-encryption
- [ ] Destruction includes backup retention review
- [ ] Regional recovery authority independent

### Network and application

- [ ] TLS versions and policy approved
- [ ] Hostname and chain validation enabled
- [ ] Client certificate identity explicitly mapped
- [ ] Revocation policy tested
- [ ] Certificate rotation and drain tested
- [ ] DP ring durable and protected
- [ ] Separate DP trust domains
- [ ] Redis TLS and ACL validated
- [ ] Bounded request and crypto concurrency
- [ ] No unsafe downgrade fallback

### Data and financial integrity

- [ ] TDE restore with protector verified
- [ ] AE client and DBA boundaries verified
- [ ] AAD binds record context
- [ ] Stored record rollback threat addressed
- [ ] Canonical signed intent versioned
- [ ] Trusted signer registry approved
- [ ] Current entitlement at commit checked
- [ ] Maker-checker and funds invariant enforced
- [ ] Replay receipt and proof consumption atomic
- [ ] Provider finality and reconciliation verified

### Operations and assurance

- [ ] KMS quota and regional dependency budget
- [ ] Rotation capacity reserved and bounded
- [ ] Retry classification reviewed
- [ ] Secret-free logs and metrics verified
- [ ] Independent durable audit retained
- [ ] Security alerts and runbooks exercised
- [ ] Real-provider concurrency tests pass
- [ ] Fault injection and recovery evidence reviewed
- [ ] Performance regression thresholds approved
- [ ] PQC inventory and migration owner assigned
- [ ] Interop and downgrade tests recorded
- [ ] Residual risks approved with expiry
- [ ] Deployment rollback preserves key references
- [ ] Final independent security sign-off

## 11 — Architecture Decision Record — ADR-SEC-006

**Title:** Adopt purpose-bound cryptography, managed key custody and independently governed rotation.

**Status:** Proposed; production adoption requires evidence and independent approval.

**Context:** Prior security guides establish threat boundaries, human/workload identity, resource authorization and secure API contracts. The banking reference architecture must protect confidential records, authenticated integrations, financial intent and historical evidence while preserving recoverability during key rotation and regional failure. A universal encryption layer cannot satisfy all of these threats. Key loss and misuse are both material risks.

**Decision:** Use supported TLS 1.2/1.3 and selective mTLS; platform Data Protection for framework payloads; TDE for offline database media; Always Encrypted or application AEAD for selected data protected from live database access. Default application envelope uses fresh AES-256-GCM DEK per encryption and versioned approved KEK, with KMS/HSM-backed custody. Use approved signatures for canonical intent and HMAC for appropriate webhook protocols. Keep authorization and settlement authority in SQL transactions. Key administration, use, recovery and destruction are separately governed. Rotate via CAS and current write epochs, retain historical references, and test backups before retirement. Adopt cryptographic agility with explicit suite versions and a standards-based PQC migration plan.

**Alternatives:** TDE alone (insufficient for live DB threat); application encryption of every column (query and operations cost); software-only keys (custody and recovery exposure); remote bulk encryption (throughput and latency); custom cryptographic protocol (unacceptable assurance burden); immediate PQC-only deployment (provider/interoperability risk). Evaluate exceptions per threat, policy and supported technology.

**Consequences:** Additional KMS latency, quota, availability and recovery dependencies. Reduced query capability for selected fields. Higher governance and inventory requirements. Stronger contextual integrity and scoped key use. Rotation must preserve business availability and exact references. No claim that encryption eliminates insider risk or proves financial authorization.

**Verification:** K01–K14 invariants, V01 onward verification matrix, approved key inventory, provider policy tests, restore evidence, exact financial reconciliation, benchmark and incident drill results. No production release on unverified integrity, key custody or recovery hard gates.

**Review triggers:** New algorithm/provider, key compromise, data residency change, major OS/SDK release, new payment rail, region addition, cryptographic standard transition, backup/restore failure, or threat-model update.

**Reusable ADR template:** Title/ID; status/date/owners; business asset and threat; alternatives; approved suite/key purpose and custody; lifecycle and recovery; authorization boundary; performance/SLO impact; verification evidence; residual risk and expiry; rollback/retirement; review triggers.

## 12 — Official technical references

Selected Microsoft and NIST pages were checked during authoring on 2026-12-12. Other links are curated further reading, not individually validated. Confirm current standards, errata, SDK versions, supported platforms, service limits and organizational policy before implementation.

### Cryptographic standards and protocols

- [NIST FIPS 197 — AES](https://csrc.nist.gov/pubs/fips/197/final)
- [NIST SP 800-38D — GCM](https://csrc.nist.gov/pubs/sp/800/38/d/final)
- [NIST SP 800-38A — Block cipher modes](https://csrc.nist.gov/pubs/sp/800/38/a/final)
- [NIST FIPS 180-4 — Secure Hash Standard](https://csrc.nist.gov/pubs/fips/180-4/upd1/final)
- [NIST FIPS 202 — SHA-3](https://csrc.nist.gov/pubs/fips/202/final)
- [NIST FIPS 186-5 — Digital Signature Standard](https://csrc.nist.gov/pubs/fips/186-5/final)
- [NIST SP 800-57 Part 1 — Key management](https://csrc.nist.gov/pubs/sp/800/57/pt1/r5/final)
- [NIST SP 800-63B-4 — Authentication](https://pages.nist.gov/800-63-4/sp800-63b.html)
- [RFC 8439 — ChaCha20-Poly1305](https://www.rfc-editor.org/rfc/rfc8439)
- [RFC 8017 — RSA](https://www.rfc-editor.org/rfc/rfc8017)
- [RFC 8032 — EdDSA](https://www.rfc-editor.org/rfc/rfc8032)
- [RFC 2104 — HMAC](https://www.rfc-editor.org/rfc/rfc2104)
- [RFC 5869 — HKDF](https://www.rfc-editor.org/rfc/rfc5869)
- [RFC 8018 — Password-based cryptography](https://www.rfc-editor.org/rfc/rfc8018)
- [RFC 9106 — Argon2](https://www.rfc-editor.org/rfc/rfc9106)
- [RFC 5246 — TLS 1.2](https://www.rfc-editor.org/rfc/rfc5246)
- [RFC 8446 — TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446)
- [RFC 9325 — TLS recommendations](https://www.rfc-editor.org/rfc/rfc9325)
- [RFC 5280 — X.509 PKI](https://www.rfc-editor.org/rfc/rfc5280)
- [RFC 6960 — OCSP](https://www.rfc-editor.org/rfc/rfc6960)
- [RFC 8705 — OAuth mTLS](https://www.rfc-editor.org/rfc/rfc8705)
- [RFC 8785 — JSON canonicalization](https://www.rfc-editor.org/rfc/rfc8785)
- [RFC 3161 — Time stamping](https://www.rfc-editor.org/rfc/rfc3161)

### .NET and Microsoft Azure

- [.NET cryptography model](https://learn.microsoft.com/en-us/dotnet/standard/security/cryptography-model)
- [Cross-platform cryptography support](https://learn.microsoft.com/dotnet/standard/security/cross-platform-cryptography)
- [.NET 10 library changes](https://learn.microsoft.com/dotnet/core/whats-new/dotnet-10/libraries)
- [AesGcm](https://learn.microsoft.com/dotnet/api/system.security.cryptography.aesgcm)
- [ChaCha20Poly1305](https://learn.microsoft.com/dotnet/api/system.security.cryptography.chacha20poly1305)
- [RandomNumberGenerator](https://learn.microsoft.com/dotnet/api/system.security.cryptography.randomnumbergenerator)
- [HKDF](https://learn.microsoft.com/dotnet/api/system.security.cryptography.hkdf)
- [CryptographicOperations](https://learn.microsoft.com/dotnet/api/system.security.cryptography.cryptographicoperations)
- [Microsoft SDL cryptographic recommendations](https://learn.microsoft.com/en-us/security/engineering/Cryptographic-Recommendations)
- [Azure encryption models](https://learn.microsoft.com/en-us/azure/security/fundamentals/encryption-models)
- [Azure encryption at rest](https://learn.microsoft.com/en-us/azure/security/fundamentals/encryption-atrest)
- [Azure Key Vault key rotation](https://learn.microsoft.com/en-us/azure/key-vault/keys/how-to-configure-key-rotation)
- [Secure Azure Key Vault keys](https://learn.microsoft.com/en-us/azure/key-vault/keys/secure-keys)
- [Managed HSM algorithms and operations](https://learn.microsoft.com/en-us/azure/key-vault/managed-hsm/about-keys-details)
- [Secure Managed HSM](https://learn.microsoft.com/en-us/azure/key-vault/managed-hsm/secure-managed-hsm)
- [Key workload migration](https://learn.microsoft.com/en-us/azure/key-vault/general/migrate-key-workloads)
- [Key Vault soft delete](https://learn.microsoft.com/en-us/azure/key-vault/general/soft-delete-overview)
- [Key Vault RBAC](https://learn.microsoft.com/en-us/azure/key-vault/general/rbac-guide)
- [Key Vault service limits](https://learn.microsoft.com/en-us/azure/key-vault/general/service-limits)
- [CryptographyClient](https://learn.microsoft.com/dotnet/api/azure.security.keyvault.keys.cryptography.cryptographyclient)
- [ASP.NET Core Data Protection configuration](https://learn.microsoft.com/aspnet/core/security/data-protection/configuration/overview?view=aspnetcore-10.0)
- [ASP.NET Core certificate authentication](https://learn.microsoft.com/aspnet/core/security/authentication/certauth?view=aspnetcore-10.0)
- [Kestrel endpoints](https://learn.microsoft.com/aspnet/core/fundamentals/servers/kestrel/endpoints?view=aspnetcore-10.0)
- [EF Core concurrency](https://learn.microsoft.com/ef/core/saving/concurrency)
- [SQL Server TDE](https://learn.microsoft.com/sql/relational-databases/security/encryption/transparent-data-encryption?view=sql-server-ver16)
- [SQL Server Always Encrypted](https://learn.microsoft.com/sql/relational-databases/security/encryption/always-encrypted-database-engine?view=sql-server-ver16)
- [Rotate Always Encrypted keys](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/rotate-always-encrypted-keys-using-ssms?view=sql-server-ver17)
- [Azure SQL customer-managed TDE](https://learn.microsoft.com/en-us/azure/azure-sql/database/transparent-data-encryption-byok-azure-sql)

### Post-quantum and assurance

- [NIST FIPS 203 — ML-KEM](https://csrc.nist.gov/pubs/fips/203/final)
- [NIST FIPS 204 — ML-DSA](https://csrc.nist.gov/pubs/fips/204/final)
- [NIST FIPS 205 — SLH-DSA](https://csrc.nist.gov/pubs/fips/205/final)
- [NIST IR 8547 — PQC transition](https://csrc.nist.gov/pubs/ir/8547/final)
- [NIST PQC project](https://csrc.nist.gov/projects/post-quantum-cryptography)
- [OWASP Cryptographic Storage Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Cryptographic_Storage_Cheat_Sheet.html)
- [OWASP Key Management Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Key_Management_Cheat_Sheet.html)
- [OWASP Password Storage Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html)
- [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
- [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/)
- [Redis TLS](https://redis.io/docs/latest/operate/oss_and_stack/management/security/encryption/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)

### Authoring and validation status

This guide supplies illustrative source fragments and a local envelope/rotation schema plus an integration plan for the financial authority from Guide 05. It does not implement a complete financial signing or authenticated API host, actual HSM infrastructure, automated dual-control key activation, production certificate lifecycle, real Always Encrypted provisioning, independent regional fencing or PQC protocol integration. Local RSA keys are ephemeral. Compilation, SQL execution, live vault/HSM operations, Redis integration, Mermaid rendering and benchmarks have not been performed. All calculation inputs are hypothetical and all assurance cases remain open. The document is an engineering learning and decision reference, not a claim of compliance or readiness.
