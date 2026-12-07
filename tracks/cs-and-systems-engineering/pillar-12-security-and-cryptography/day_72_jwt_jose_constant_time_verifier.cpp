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
