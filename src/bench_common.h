// Shared setup for the per-stage PKI benchmarks.
//
// Every stage needs the same two things before it can do any crypto:
//   1. a seeded CSPRNG (entropy -> CTR_DRBG), and
//   2. (on PSA builds) psa_crypto_init(), so pk_sign/pk_verify reach p256-m.
// Rather than paste that into all four stage files, it lives here once.

#ifndef BENCH_COMMON_H
#define BENCH_COMMON_H

#include <mbedtls/pk.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>

namespace bench {

// Bundles the RNG contexts a stage needs. init() seeds them (and inits PSA
// when built with MBEDTLS_USE_PSA_CRYPTO); free() tears everything down.
struct Crypto {
    mbedtls_entropy_context  entropy;
    mbedtls_ctr_drbg_context ctr_drbg;

    int  init();   // 0 on success, non-zero on failure
    void free();
};

// Generate one fresh P-256 key pair into `key`. 0 on success.
// (Un-timed setup for the sign/verify/cert stages; the whole POINT of the
// keygen stage. Same helper either way.)
int generate_key(mbedtls_pk_context* key, mbedtls_ctr_drbg_context* rng);

// The handshake message the sign/verify stages operate on (same bytes as the
// combined benchmark and the Python baseline, so numbers stay comparable).
extern const char* const kMessage;

} // namespace bench

#endif // BENCH_COMMON_H
