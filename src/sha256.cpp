#include "sha256.h"

#include <cstring>

// =============================================================================
// SHA-256, implemented from scratch (no crypto library).
// Maps directly onto docs/02-hash-functions.md Part 2 section 3.
// All arithmetic on 32-bit words is mod 2^32 — which uint32_t gives us for free
// (unsigned overflow wraps). Embedded-friendly: fixed ~300-byte working set,
// no heap, no OS calls, so it ports straight to the Cortex-M7.
// =============================================================================

namespace {

// Right-rotate a 32-bit word (the doc's ROTR^n).
inline uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

// The six logical functions from section 3.3.
inline uint32_t Ch(uint32_t x, uint32_t y, uint32_t z)  { return (x & y) ^ (~x & z); }
inline uint32_t Maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }
inline uint32_t BigSigma0(uint32_t x)   { return rotr(x, 2)  ^ rotr(x, 13) ^ rotr(x, 22); }
inline uint32_t BigSigma1(uint32_t x)   { return rotr(x, 6)  ^ rotr(x, 11) ^ rotr(x, 25); }
inline uint32_t SmallSigma0(uint32_t x) { return rotr(x, 7)  ^ rotr(x, 18) ^ (x >> 3); }
inline uint32_t SmallSigma1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

// The 64 round constants K_0..K_63: first 32 bits of the fractional parts of
// the cube roots of the first 64 primes (the "nothing-up-my-sleeve" numbers).
const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

// Compress one 512-bit (64-byte) block into the running 256-bit state.
// This is sections 3.4 (message schedule) and 3.5 (the 64 rounds).
void process_block(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];

    // 3.4 — message schedule. First 16 words are the block, read big-endian.
    for (int t = 0; t < 16; ++t) {
        w[t] = (uint32_t(block[t * 4])     << 24) |
               (uint32_t(block[t * 4 + 1]) << 16) |
               (uint32_t(block[t * 4 + 2]) <<  8) |
               (uint32_t(block[t * 4 + 3]));
    }
    // Words 16..63 are derived from earlier ones.
    for (int t = 16; t < 64; ++t) {
        w[t] = SmallSigma1(w[t - 2]) + w[t - 7] + SmallSigma0(w[t - 15]) + w[t - 16];
    }

    // 3.5 — initialize the eight working variables from the current state.
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

    // 64 rounds.
    for (int t = 0; t < 64; ++t) {
        uint32_t T1 = h + BigSigma1(e) + Ch(e, f, g) + K[t] + w[t];
        uint32_t T2 = BigSigma0(a) + Maj(a, b, c);
        h = g;  g = f;  f = e;  e = d + T1;
        d = c;  c = b;  b = a;  a = T1 + T2;
    }

    // Davies–Meyer feed-forward: add the working variables back into the state.
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

} // namespace

void sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
    // 3.2 — initial state H0..H7: first 32 bits of the fractional parts of the
    // square roots of the first eight primes.
    uint32_t state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    // Consume every complete 64-byte block straight from the input.
    size_t i = 0;
    for (; i + 64 <= len; i += 64) {
        process_block(state, data + i);
    }

    // 3.1 — padding. Build the final block(s): copy the leftover bytes, append
    // a single 0x80 (the '1' bit), then zeros, then the 64-bit big-endian length.
    uint8_t block[64];
    size_t rem = len - i;                 // 0..63 leftover bytes
    memcpy(block, data + i, rem);
    block[rem] = 0x80;

    if (rem >= 56) {
        // No room for the 8-byte length here: zero-fill, process, then start a
        // fresh block that holds only the length.
        memset(block + rem + 1, 0, 64 - rem - 1);
        process_block(state, block);
        memset(block, 0, 56);
    } else {
        memset(block + rem + 1, 0, 56 - rem - 1);
    }

    // Append the message length in BITS, big-endian, in the last 8 bytes.
    uint64_t bitlen = uint64_t(len) * 8;
    for (int j = 0; j < 8; ++j) {
        block[56 + j] = uint8_t(bitlen >> (56 - 8 * j));
    }
    process_block(state, block);

    // 3.5 (final) — serialize the state big-endian as the 32-byte digest.
    for (int j = 0; j < 8; ++j) {
        out[j * 4]     = uint8_t(state[j] >> 24);
        out[j * 4 + 1] = uint8_t(state[j] >> 16);
        out[j * 4 + 2] = uint8_t(state[j] >> 8);
        out[j * 4 + 3] = uint8_t(state[j]);
    }
}

// Hex conversion helper (formatting only, not part of the SHA algorithm).
std::string sha256_hex(const std::string& input) {
    uint8_t digest[32];
    sha256(reinterpret_cast<const uint8_t*>(input.data()), input.size(), digest);

    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (int i = 0; i < 32; ++i) {
        out.push_back(hex[digest[i] >> 4]);
        out.push_back(hex[digest[i] & 0x0F]);
    }
    return out;
}
