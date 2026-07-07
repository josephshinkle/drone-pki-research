// Stage 3 of 4: ECDSA signature verification (P-256).
//
// Same template. The extra setup wrinkle: verification needs something valid
// to verify, so we make ONE signature un-timed, then time only pk_verify.
// This is your bottleneck operation (two scalar mults; see docs/03 §2).

#include "bench_common.h"
#include "bench_timer.h"

#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#include <cstring>
#include <cstdio>

BENCH_STAGE_ENTRY {   // main() on host; run_benchmark() on the drone (see bench_common.h)
    bench::Crypto crypto;
    if (crypto.init() != 0) return 1;

    // Setup (un-timed): a key, and one valid signature to verify repeatedly.
    mbedtls_pk_context key;
    if (bench::generate_key(&key, &crypto.ctr_drbg) != 0) {
        std::printf("setup key generation failed\n");
        return 1;
    }

    const unsigned char* msg = reinterpret_cast<const unsigned char*>(bench::kMessage);
    const size_t         msg_len = std::strlen(bench::kMessage);

    unsigned char hash[32];
    unsigned char sig[MBEDTLS_PK_SIGNATURE_MAX_SIZE];
    size_t        sig_len = 0;

    mbedtls_sha256(msg, msg_len, hash, 0);
    if (mbedtls_pk_sign(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                        sig, sizeof(sig), &sig_len,
                        mbedtls_ctr_drbg_random, &crypto.ctr_drbg) != 0) {
        std::printf("setup signing failed\n");
        return 1;
    }

    // The measurement: verify (r,s) against the hash and public key Q.
    bench::run("Signature verification (ECDSA)", 5000, [&] {
        mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                          sig, sig_len);
    });

    mbedtls_pk_free(&key);
    crypto.free();
    return 0;
}
