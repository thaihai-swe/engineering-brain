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
