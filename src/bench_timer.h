// Timing shim for the per-stage benchmarks.
//
// WHY THIS FILE EXISTS: the *what we measure* (a crypto operation, run N times)
// should not be tangled with the *how we measure it* (a clock). We're on a
// laptop now, but docs/03 §5b moves this to the Cortex-M7, which has no OS
// clock — it has a hardware cycle counter (DWT->CYCCNT). Keeping the clock
// behind these three symbols means the port is a one-file change:
//
//   HOST (now):            TARGET (Cortex-M7, later):
//     Ticks   = time_point   Ticks   = uint32_t          (raw cycle count)
//     now()   = chrono        now()   = DWT->CYCCNT        (read the counter)
//     to_ms() = duration      to_ms() = cycles / 480000.0  (480 MHz -> ms)
//
// Nothing in the stage files changes when we swap those out.

#ifndef BENCH_TIMER_H
#define BENCH_TIMER_H

#include <chrono>
#include <cstdio>

namespace bench {

// ---- The three swap points (host implementation) ----------------------------
using Ticks = std::chrono::high_resolution_clock::time_point;

inline Ticks now() {
    return std::chrono::high_resolution_clock::now();
}

inline double to_ms(Ticks start, Ticks end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// ---- The measurement itself (portable; never changes) -----------------------
// Runs `body` once un-timed (warm-up: lets caches / branch predictors settle,
// per the §5b fairness rules), then times `iters` more and prints the average.
// `body` is any callable — we pass a lambda from each stage.
template <typename Body>
void run(const char* label, int iters, Body body) {
    body();                                   // warm-up, discarded

    Ticks t0 = now();
    for (int i = 0; i < iters; ++i) body();
    Ticks t1 = now();

    double ms = to_ms(t0, t1);
    std::printf("%-32s iters=%-5d  avg=%.6f ms/op\n", label, iters, ms / iters);
    // On-target you'd also print raw cycles here — clock-independent, the
    // real currency for comparing generic vs p256-m (see docs/03 §5b step 2).
}

} // namespace bench

#endif // BENCH_TIMER_H
