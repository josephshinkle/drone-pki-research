// Stage 2 of 4: ECDSA signature creation (SHA-256 + P-256).
//
// Same template as stage_keygen.cpp: setup -> correctness check -> bench::run.
// The timed body is hash-then-sign (kept together, as in the combined
// benchmark and your math doc, where z = H(M) is step 1 of signing).

#include "bench_common.h"
#include "bench_timer.h"

#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#include <cstring>
#include <cstdio>

BENCH_STAGE_ENTRY {   // main() on host; run_benchmark() on the drone (see bench_common.h)
    bench::Crypto crypto;
    if (crypto.init() != 0) return 1;

    // Setup (un-timed): one key pair to sign with.
    mbedtls_pk_context key;
    if (bench::generate_key(&key, &crypto.ctr_drbg) != 0) {
        std::printf("setup key generation failed\n");
        return 1;
    }

    const unsigned char* msg = reinterpret_cast<const unsigned char*>(bench::kMessage);
    const size_t         msg_len = std::strlen(bench::kMessage);

    unsigned char hash[32];                             // z = H(M)
    unsigned char sig[MBEDTLS_PK_SIGNATURE_MAX_SIZE];   // (r,s), DER-encoded
    size_t        sig_len = 0;

    // The measurement: hash the message, then ECDSA-sign the hash.
    bench::run("Signature creation (ECDSA)", 5000, [&] {
        mbedtls_sha256(msg, msg_len, hash, 0);          // is224=0 -> SHA-256
        mbedtls_pk_sign(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                        sig, sizeof(sig), &sig_len,
                        mbedtls_ctr_drbg_random, &crypto.ctr_drbg);
    });
    std::printf("  signature: %zu bytes\n", sig_len);

    mbedtls_pk_free(&key);
    crypto.free();
    return 0;
}
