#ifndef SHA256_H
#define SHA256_H

#include <cstdint>
#include <cstddef>
#include <string>

// Compute the SHA-256 digest of `len` bytes starting at `data`.
// Writes the 32-byte (256-bit) digest into out[32].
//
// This is a from-scratch implementation (no crypto library) so it can run
// bare-metal on the Pixhawk's Cortex-M7: tiny fixed working set, no heap,
// no OS dependencies. See docs/02-hash-functions.md Part 2 section 3 for the
// algorithm this implements.
void sha256(const uint8_t* data, size_t len, uint8_t out[32]);

// Convenience wrapper: hash the bytes of `input` and return the digest as a
// 64-character lowercase hex string (the form used by the FIPS test vectors).
std::string sha256_hex(const std::string& input);

#endif // SHA256_H
