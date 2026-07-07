/* User config appended to mbed TLS's mbedtls_config.h.
 * Purpose: turn on the p256-m software accelerator for P-256 and route the
 * legacy pk_sign / pk_verify calls through PSA so they actually reach it.
 *
 * Enabled via CMake:  -DENABLE_P256M=ON  (see CMakeLists.txt, which sets
 * MBEDTLS_USER_CONFIG_FILE to this file and passes the PSA user config
 * path — configs/p256m_psa_user_config.h — as a compile definition).
 * This lets us A/B the p256-m build against the generic mbedtls_ecp baseline
 * without editing the fetched mbed TLS source tree.
 */

/* 1. Build the p256-m driver (its .c is #if-guarded on this macro). */
#define MBEDTLS_PSA_P256M_DRIVER_ENABLED

/* 2. Turn on PSA's accel/builtin dispatch machinery so the driver is used. */
#define MBEDTLS_PSA_CRYPTO_CONFIG

/* 3. Make the legacy mbedtls_pk_* API dispatch into PSA (and thus the driver). */
#define MBEDTLS_USE_PSA_CRYPTO

/* 4. Trim the LEGACY curve list to P-256 only. This must happen here (not
 * just in the PSA user config): config_adjust_psa_superset_legacy.h runs
 * AFTER the PSA user config and re-derives PSA_WANT_ECC_* from every legacy
 * MBEDTLS_ECP_DP_*_ENABLED it finds — so any curve left enabled here would
 * resurrect its PSA_WANT and re-trigger the "partial acceleration" #error. */
#undef MBEDTLS_ECP_DP_SECP192R1_ENABLED
#undef MBEDTLS_ECP_DP_SECP224R1_ENABLED
/* keep: MBEDTLS_ECP_DP_SECP256R1_ENABLED */
#undef MBEDTLS_ECP_DP_SECP384R1_ENABLED
#undef MBEDTLS_ECP_DP_SECP521R1_ENABLED
#undef MBEDTLS_ECP_DP_SECP192K1_ENABLED
#undef MBEDTLS_ECP_DP_SECP224K1_ENABLED
#undef MBEDTLS_ECP_DP_SECP256K1_ENABLED
#undef MBEDTLS_ECP_DP_BP256R1_ENABLED
#undef MBEDTLS_ECP_DP_BP384R1_ENABLED
#undef MBEDTLS_ECP_DP_BP512R1_ENABLED
#undef MBEDTLS_ECP_DP_CURVE25519_ENABLED
#undef MBEDTLS_ECP_DP_CURVE448_ENABLED

/* Note: MBEDTLS_PSA_CRYPTO_USER_CONFIG_FILE (the second config, which trims
 * the wanted-curve list to secp256r1 only) is defined by CMakeLists.txt via
 * add_compile_definitions, so no machine-specific path lives in this file. */
