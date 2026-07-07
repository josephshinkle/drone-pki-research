/* PSA user config — included AFTER psa/crypto_config.h.
 * p256-m accelerates ONLY secp256r1. mbed TLS forbids "partial" ECC
 * acceleration when PK/X.509 is in use, so we narrow the wanted-curve list
 * down to secp256r1 alone. That makes acceleration "complete" and clears the
 * check_config.h #error. Legitimate for a P-256-only drone build.
 */
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_256
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_384
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_512
#undef PSA_WANT_ECC_MONTGOMERY_255
#undef PSA_WANT_ECC_MONTGOMERY_448
#undef PSA_WANT_ECC_SECP_K1_192
#undef PSA_WANT_ECC_SECP_K1_224
#undef PSA_WANT_ECC_SECP_K1_256
#undef PSA_WANT_ECC_SECP_R1_192
#undef PSA_WANT_ECC_SECP_R1_224
#undef PSA_WANT_ECC_SECP_R1_384
#undef PSA_WANT_ECC_SECP_R1_521
/* keep: PSA_WANT_ECC_SECP_R1_256 */
