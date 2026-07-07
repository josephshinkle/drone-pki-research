// TARGET entropy source — STM32H7 hardware RNG (TRNG) for mbed TLS.
//
// WHY THIS FILE: on your laptop, mbed TLS seeds its CSPRNG from OS entropy
// (/dev/urandom, Windows CryptoAPI). Bare metal has none. mbed TLS's standard
// answer is a "hardware poll" hook: when the TARGET config defines
//     MBEDTLS_ENTROPY_HARDWARE_ALT   (use a hardware source)
//     MBEDTLS_NO_PLATFORM_ENTROPY    (do NOT look for an OS source)
// then mbedtls_entropy_func() calls the function below to get raw entropy.
//
// This is why src/bench_common.cpp needs NO changes: it still calls
//   mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy, ...)
// exactly as on the host — only the entropy *source* underneath swaps to this.
//
// ASSUMES ST HAL: the RNG peripheral is initialized by CubeMX-generated code
// (MX_RNG_Init) which also defines the global `hrng`. For LL/bare-metal, replace
// the HAL_RNG_GenerateRandomNumber call with your own RNG register reads.
//
// STATUS: unverified — standard pattern, not compiled/run here. Confirm on
// hardware per drone/README.md.

#include "stm32h7xx_hal.h"
#include <string.h>
#include <stddef.h>

// Provided by CubeMX's generated main.c (RNG enabled in the .ioc).
extern RNG_HandleTypeDef hrng;

// mbed TLS entropy hook. Signature is fixed by mbed TLS — do not change it.
// Returns 0 on success; non-zero becomes MBEDTLS_ERR_ENTROPY_SOURCE_FAILED.
int mbedtls_hardware_poll(void *data, unsigned char *output,
                          size_t len, size_t *olen)
{
    (void)data;

    size_t filled = 0;
    while (filled < len) {
        uint32_t word;
        if (HAL_RNG_GenerateRandomNumber(&hrng, &word) != HAL_OK) {
            return -1;                       // TRNG failure -> caller aborts seeding
        }
        size_t take = (len - filled < sizeof(word)) ? (len - filled) : sizeof(word);
        memcpy(output + filled, &word, take);
        filled += take;
    }

    *olen = len;
    return 0;
}
