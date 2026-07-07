// TARGET timing shim — Cortex-M7 / STM32H743 (NUCLEO-H743, Pixhawk 6C FMU).
//
// This is the on-drone replacement for src/bench_timer.h. It exposes the SAME
// bench:: interface (Ticks / now() / to_ms() / run()), so the portable stage
// files (src/stage_*.cpp) and src/bench_common.cpp compile against it UNCHANGED
// — you just put this folder ahead of src/ on the include path so this header
// shadows the host one.
//
// The only differences from the host version are the three "swap points":
//   host:  Ticks = chrono time_point   target: Ticks = uint32_t (raw cycles)
//   host:  now() = chrono clock         target: now() = DWT->CYCCNT
//   host:  to_ms() = chrono duration    target: to_ms() = cycles / (Hz/1000)
//
// STATUS: unverified — written against the standard CMSIS/DWT pattern but not
// compiled or run here (no ARM toolchain / hardware in the authoring env).
// See drone/README.md for the on-hardware checks to confirm it works.

#ifndef BENCH_TIMER_H
#define BENCH_TIMER_H

#include <cstdint>
#include <cstdio>
#include "stm32h7xx.h"   // CMSIS: DWT, CoreDebug, SCB (from ST HAL / STM32Cube)

namespace bench {

// The ACTUAL core clock you configure (CubeMX SystemCoreClock). The NUCLEO-H743
// and the Pixhawk FMU run the H7 at 480 MHz. If this doesn't match reality, the
// cycle counts stay correct but the millisecond conversion will be wrong.
#ifndef BENCH_CPU_HZ
#define BENCH_CPU_HZ 480000000u
#endif

// ---- Call ONCE at startup, before any timing -------------------------------
// Enables the DWT (Data Watchpoint & Trace) cycle counter. After this, CYCCNT
// increments by 1 every core clock tick.
inline void timer_init() {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // enable the trace subsystem
    DWT->CYCCNT = 0;                                 // reset the counter
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;            // start counting
    // If CYCCNT reads 0 forever on your part/debugger, it needs unlocking:
    //   DWT->LAR = 0xC5ACCE55;   // (add above the CYCCNT reset)
}

// ---- The three swap points (target implementation) -------------------------
using Ticks = uint32_t;                              // was chrono time_point

inline Ticks now() { return DWT->CYCCNT; }           // read the cycle counter

inline double to_ms(Ticks start, Ticks end) {
    // Unsigned subtraction is correct across a single 2^32 wrap (~8.9 s @ 480 MHz),
    // which is why run() times ONE op per read, never a whole loop.
    return static_cast<double>(end - start) / (BENCH_CPU_HZ / 1000.0);
}

// ---- The measurement (identical to host: warm-up, loop, average) -----------
template <typename Body>
void run(const char* label, int iters, Body body) {
    body();                                          // warm-up, discarded

    Ticks t0 = now();
    for (int i = 0; i < iters; ++i) body();
    Ticks t1 = now();

    uint32_t cycles = t1 - t0;
    // Cycles/op is the clock-independent, always-printable result — report this
    // as the primary number. The ms line needs float-enabled printf (newlib):
    // add linker flag  -u _printf_float  in CubeIDE, or read ms = cyc/480000.
    std::printf("%-30s iters=%d  avg=%lu cyc/op  (%.6f ms/op)\n",
                label, iters,
                static_cast<unsigned long>(cycles / static_cast<uint32_t>(iters)),
                to_ms(t0, t1) / iters);
}

} // namespace bench

#endif // BENCH_TIMER_H
