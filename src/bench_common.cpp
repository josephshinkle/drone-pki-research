#include "bench_common.h"

#include <mbedtls/ecp.h>
#include <psa/crypto.h>   // psa_crypto_init on PSA builds
#include <cstring>
#include <cstdio>

namespace bench {

const char* const kMessage =
    "DRONE_A_HANDSHAKE_CHALLENGE_2026_AAM_AUTH_PROTOCOL";

int Crypto::init() {
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&ctr_drbg);

    // Mix a fixed label into the seed (domain separation; standard practice).
    const char* pers = "drone_pki_benchmark";
    int rc = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                                   reinterpret_cast<const unsigned char*>(pers),
                                   std::strlen(pers));
    if (rc != 0) {
        std::printf("RNG seed failed: -0x%04x\n", -rc);
        return rc;
    }

    // On PSA builds, pk_sign/pk_verify dispatch through PSA (and, if enabled,
    // p256-m) and fail unless PSA is initialized first. No-op otherwise.
#if defined(MBEDTLS_USE_PSA_CRYPTO)
    if (psa_crypto_init() != PSA_SUCCESS) {
        std::printf("psa_crypto_init failed\n");
        return -1;
    }
#endif
    return 0;
}

void Crypto::free() {
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);
}

int generate_key(mbedtls_pk_context* key, mbedtls_ctr_drbg_context* rng) {
    mbedtls_pk_init(key);

    int rc = mbedtls_pk_setup(key, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
    if (rc != 0) return rc;

    // The work: pick random d in [1, n-1], compute Q = d*G on P-256.
    return mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1,
                               mbedtls_pk_ec(*key),
                               mbedtls_ctr_drbg_random, rng);
}

} // namespace bench
