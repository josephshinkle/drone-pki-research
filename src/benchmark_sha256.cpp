#include "sha256.h"

#include <chrono>     // the precise clock
#include <iostream>
#include <string>

// Times our from-scratch SHA-256 so we know the per-hash cost on this laptop.
// (Block 4 will scale this number to the drone's Cortex-M7.)
int main() {
    // Same handshake message the Python benchmark uses, so numbers are comparable.
    const std::string message = "DRONE_A_HANDSHAKE_CHALLENGE_2026_AAM_AUTH_PROTOCOL";
    const int iterations = 200000;   // many runs: one hash is too fast to measure alone

    const uint8_t* data = reinterpret_cast<const uint8_t*>(message.data());
    const size_t   len  = message.size();
    uint8_t digest[32];

    // A volatile "sink" the optimizer isn't allowed to delete. We XOR one byte of
    // each digest into it, so the compiler can't prove the loop is useless and
    // erase it (which would make us "measure" zero work).
    volatile uint8_t sink = 0;

    // --- the stopwatch ---
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        sha256(data, len, digest);
        sink ^= digest[0];
    }
    auto end = std::chrono::high_resolution_clock::now();
    // ---------------------

    // duration<double, std::milli> expresses the gap in milliseconds as a decimal.
    double total_ms   = std::chrono::duration<double, std::milli>(end - start).count();
    double per_hash_us = (total_ms * 1000.0) / iterations;   // ms -> microseconds per hash

    std::cout << "SHA-256 benchmark (from-scratch implementation)\n";
    std::cout << "  Message size: " << len << " bytes\n";
    std::cout << "  Iterations:   " << iterations << "\n";
    std::cout << "  Total time:   " << total_ms << " ms\n";
    std::cout << "  Per hash:     " << per_hash_us << " microseconds\n";

    (void)sink;  // silence "unused" — its real job was to defeat the optimizer
    return 0;
}
