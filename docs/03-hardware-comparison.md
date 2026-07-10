# Hardware Comparison & Feasibility: PKI on the Pixhawk 6C

**The question this document answers.** *How can we adapt PKI systems into drones with
limited computational resources?* — concretely: do the four ECC/P-256 PKI operations fit
within the Pixhawk 6C's compute and memory budget? We answer it by **measuring** the
operations on a laptop, then **projecting** to the drone's processor and checking the
result against the drone's constraints.

---

## 1. The two platforms

| | Measurement laptop | Pixhawk 6C — FMU (target) |
|---|---|---|
| Board | Lenovo IdeaPad 1i 15IJL7 (82LX) | Holybro Pixhawk 6C |
| Processor | Intel Celeron N4500 (Tremont) | STM32H743 — Arm Cortex-M7 |
| Cores | 2 cores / 2 threads | 1 core |
| Clock | 1.1 GHz base, up to 2.8 GHz burst | 480 MHz |
| Word size | 64-bit | 32-bit |
| RAM | ~20 GB (4 GB onboard + 16 GB upgrade; base config ships 8 GB) | **1 MB** |
| Flash/Storage | SSD | **2 MB** |
| OS | Windows 11 | bare-metal / RTOS (PX4) |
| Public-key HW accel | n/a (software) | none on STM32H743 (software) |

The gulf is enormous — **~20,000× more RAM** on the laptop — which is exactly why
"does it fit?" is a real question and not a foregone conclusion.

---

## 2. Measured laptop baseline (mbed TLS 3.6.2, ECC P-256)

Measured on the generic build with the per-stage benchmarks (`src/stage_*.cpp` +
`bench_timer.h`) — `std::chrono::high_resolution_clock`, optimized (`-O2`/Release) build,
thousands of iterations averaged per operation. Current numbers regenerate into
`results/` via `scripts/run_benchmarks.ps1`; the table below is the reference baseline the
§3 projection scales from.

| Operation | Average (laptop) | Output size | Core cost |
|---|---|---|---|
| Key-pair generation | 0.491 ms | 256-bit key | 1 scalar mult |
| Signature creation (ECDSA+SHA-256) | 0.572 ms | 70 bytes | 1 scalar mult |
| **Signature verification** | **1.766 ms** | — | **2 scalar mults** |
| Certificate creation (self-signed X.509) | 0.547 ms | 281 bytes | 1 hash + 1 sign |
| (SHA-256 alone, from-scratch impl.) | 0.000685 ms | 32 bytes | hashing only |

**Two findings already visible in the laptop data:**
- **Verification is the bottleneck** — ~3.5× the other operations — because it does two
  scalar multiplications, and one of them (`u₂·Q`) is on the *variable* public-key point,
  so it can't use the precomputed table that speeds up multiplication by the fixed
  generator `G`. The hash is negligible (~0.03% of a signature).
- **The crypto library dominates performance.** The same operations via OpenSSL (the Python
  baseline) ran ~16× faster (e.g. sign 0.036 ms vs 0.572 ms). We deliberately use **mbed
  TLS** anyway, because it is the library that actually compiles and runs on the Cortex-M7 —
  benchmarking with OpenSSL would overstate the drone's capability by ~16×.

---

## 2b. A/B: generic mbed TLS vs the p256-m driver (laptop)

Both flavors built and run back-to-back by `scripts/run_benchmarks.ps1` (same session,
same machine — internally comparable). The p256-m build routes sign/verify/keygen through
PSA into the [p256-m](https://github.com/mpg/p256-m) driver, the size-optimized P-256
implementation written for Cortex-M.

| Operation | generic | p256-m | p256-m / generic |
|---|---|---|---|
| Key-pair generation | 0.491 ms | 0.451 ms | 0.92× |
| Signature creation | 0.572 ms | 0.520 ms | 0.91× |
| **Signature verification** | 1.766 ms | **8.205 ms** | **4.65× slower** |
| Certificate creation | 0.547 ms | 0.559 ms | 1.02× |

*Source: `results/stages_summary.txt`, one per-stage run of each flavor
(`scripts/run_benchmarks.ps1`). Laptop run-to-run variance is ~±10% (burst-clock
dependent), so keygen / sign / cert are effectively a **wash** — the only difference
that clears the noise floor is **signature verification**, which is reproducibly ~4–5×
slower under p256-m.*

**Why verification specifically — and why that's the expected result.** p256-m is
optimized for *code size and RAM* on 32-bit Cortex-M (constant-time, no multi-KB
precomputed point tables, no window methods), not for speed on a 64-bit desktop CPU.
The generic `mbedtls_ecp` path uses exactly the tricks p256-m deliberately omits, and
verification — two scalar multiplications — is the one operation that leans on them
hardest, so it is the one that visibly pays for their absence. So the laptop
A/B tells us about *relative implementation trade-offs*, not about which is faster on
the drone: on the actual Cortex-M7, p256-m's 32-bit-native arithmetic is expected to
win. **Do not scale the laptop p256-m numbers by the ×10 method of §3** — that method's
assumptions (see below) are calibrated for the generic build; the p256-m question needs
on-target measurement.

---

## 3. Projecting to the Cortex-M7 (the scaling method)

A laptop measurement is only a **proxy** for the drone. Three independent factors each make
the drone slower; the projection multiplies them:

1. **Clock speed** — 480 MHz vs 1.1–2.8 GHz → **~2.3×–5.8×** slower.
2. **Word size** — the M7 is 32-bit, so big-integer multiplication uses half-width limbs;
   since multiply cost grows ~quadratically in the number of limbs, this adds **~2×–4×**.
3. **Microarchitecture** — in-order M7 vs out-of-order Tremont, and **no public-key hardware
   accelerator** on the STM32H743, so every scalar multiplication is pure software:
   a further penalty.

Combined, a defensible first-order estimate is **~5×–20× slower than the laptop** (central
estimate ~10×). **Important caveat:** clock-scaling *alone* is only a lower bound — factors
2 and 3 mean the real device is slower than a naive clock ratio.

### Estimated Cortex-M7 timings (order-of-magnitude, pending hardware validation)

| Operation | Laptop | Drone est. (~10×) | Plausible range (5×–20×) |
|---|---|---|---|
| Key generation | 0.49 ms | ~4.9 ms | ~2.5–9.8 ms |
| Signature creation | 0.57 ms | ~5.7 ms | ~2.9–11 ms |
| Signature verification | 1.77 ms | ~18 ms | ~8.8–35 ms |
| Certificate creation | 0.55 ms | ~5.5 ms | ~2.7–11 ms |

---

## 4. Feasibility verdict

**Compute — feasible.** A mutual-authentication handshake is roughly one sign + one or two
verifies ≈ **tens of milliseconds** even at the pessimistic end. Authentication happens at
*connection setup*, not inside the flight-control loop, so a one-time cost of tens of ms is
well within budget. The lever to manage is **verification count** — minimize verifies and
push them to whichever side has the most compute.

**Memory — feasible.** The working set per operation is a few KB (SHA-256 ~300 bytes; an ECC
operation a few KB of stack), far under the **1 MB RAM**; keys (32 B), signatures (~72 B),
and certificates (~281 B) are tiny. Code fits comfortably in **2 MB flash**.

**Conclusion.** ECC/P-256 PKI is **feasible on the Pixhawk 6C**. Verification is the
operation to design around. This directly answers the research question: PKI *can* be adapted
to the drone, and the binding constraint is **verification time**, not memory.

---

## 5. Caveats & next step

- The drone numbers are **estimates**, not measurements. Clock-scaling is first-order; the
  definitive figures must come from **running the per-stage benchmarks on-target** (see §5b).
- The laptop A/B (§2b) shows p256-m *slower* because the laptop rewards the memory-hungry
  speedups p256-m omits. On the 32-bit Cortex-M7 the ranking is **expected to flip** — but
  that is a prediction, not yet a measurement.
- The laptop's burst clock during the benchmark is uncertain (1.1–2.8 GHz), which is the
  main source of spread in the clock-speed factor.

## 5b. On-target measurement protocol (to confirm the flip)

Goal: replace the §3 estimates and the §2b prediction with real Cortex-M7 numbers, measured
fairly for both flavors.

1. **Platform.** Start on a **NUCLEO-H743ZI2** dev board (~$27, same STM32H743 silicon as the
   Pixhawk 6C FMU, onboard ST-Link for flash + `printf`-over-USB). Confirms the result with
   zero flight-controller risk; a PX4 module on the real Pixhawk is a smaller follow-on step.
2. **Timing.** Use the Cortex-M7 **DWT cycle counter** (`DWT->CYCCNT`), not an OS clock.
   Read before/after each single op; report **cycles** (clock-independent) and ms = cycles /
   480 MHz. The 32-bit counter wraps ~every 9 s, so time one op per read, not a whole loop.
3. **Build.** Cross-compile with `arm-none-eabi-gcc` at a fixed `-O2` for **both** flavors.
   The only new glue vs the laptop build: wire mbed TLS's entropy callback to the STM32
   **hardware RNG (TRNG)** — there is no `/dev/urandom` on bare metal.
4. **Fairness controls (an unfair on-target benchmark is worse than none).**
   - Enable I-cache, D-cache, and the flash ART accelerator once at startup; keep them on for
     both flavors (this can swing results several-fold).
   - Same clock and same compiler flags for both runs.
   - Warm up (run + discard one op) before timing; report the **min** over N iters alongside
     the mean.
5. **Measure footprint too — this is where p256-m is designed to win.** Beyond time, record
   **flash** (`arm-none-eabi-size` per binary) and **peak stack** (stack-painting). p256-m
   should clearly win both; footprint, not raw speed, is the constraint that decides what
   fits in 2 MB flash / 1 MB RAM.
6. **Success criterion.** Populate a real version of the §3 table (measured, both flavors),
   and state whether p256-m's verify actually beat generic's on-target as predicted.

## References / provenance
- Laptop baseline: `src/stage_*.cpp` + `src/bench_common.*` + `src/bench_timer.h`, mbed TLS
  3.6.2, MinGW g++ 15.2.0. Runner: `scripts/run_benchmarks.ps1` → `results/`.
- Pixhawk 6C / STM32H743 specs: 480 MHz Cortex-M7, 2 MB flash, 1 MB RAM.
- From-scratch SHA-256 timing: `src/benchmark_sha256.cpp` (verified vs NIST FIPS 180-4).
