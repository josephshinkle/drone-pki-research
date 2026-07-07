// Stage 1 of 4: P-256 key-pair generation.
//
// Standalone executable so this operation can be timed — and, on-target,
// flashed and its flash/RAM footprint measured — in isolation from the others.
// The pattern here (setup -> correctness check -> bench::run) is identical in
// all four stage files; only the timed body differs.

#include "bench_common.h"
#include "bench_timer.h"

#include <mbedtls/pk.h>
#include <cstdio>

BENCH_STAGE_ENTRY {   // main() on host; run_benchmark() on the drone (see bench_common.h)
    // --- Setup (un-timed): seed the RNG, init PSA on p256-m builds. ---
    bench::Crypto crypto;
    if (crypto.init() != 0) return 1;

    // --- Correctness check: one key must actually generate before we time. ---
    mbedtls_pk_context probe;
    if (bench::generate_key(&probe, &crypto.ctr_drbg) != 0) {
        std::printf("key generation failed\n");
        return 1;
    }
    std::printf("Key generation works (P-256, %d-bit)\n",
                static_cast<int>(mbedtls_pk_get_bitlen(&probe)));
    mbedtls_pk_free(&probe);

    // --- The measurement: this stage's timed body is one full keygen. ---
    // Freed every iteration, or we'd leak 5000 keys.
    bench::run("Key generation (P-256)", 5000, [&] {
        mbedtls_pk_context key;
        bench::generate_key(&key, &crypto.ctr_drbg);
        mbedtls_pk_free(&key);
    });

    crypto.free();
    return 0;
}
