# drone/ — on-target (Cortex-M7) build layer

The files you actually flash to measure PKI timing on the **Pixhawk 6C** (STM32H743,
Cortex-M7). This folder is **only the platform layer** — the parts that genuinely differ on
bare metal. The benchmark logic itself is reused unchanged from `../src/`.

> **Status: UNVERIFIED templates.** These were written to the standard CMSIS/DWT and
> mbed TLS patterns but have **not** been compiled or run on hardware from this repo (no ARM
> toolchain / board in the authoring environment). Treat them as a correct-by-construction
> starting point; the on-hardware checks below are how you confirm them.

> **Assumed target: NUCLEO-H743ZI2 + STM32CubeIDE (ST HAL).** Same STM32H743 silicon as the
> Pixhawk FMU, with an onboard ST-Link (flash + `printf` over the USB virtual COM port) — the
> low-risk board recommended in `../docs/03-hardware-comparison.md` §5b. Going straight to the
> Pixhawk via a PX4 module instead? The timer works as-is; the entropy and `printf` wiring
> come from PX4 instead of these files — ask and I'll adapt them.

## What's here

| File | Role | Replaces / adds |
|------|------|-----------------|
| `bench_timer.h` | DWT cycle-counter timing shim | shadows `src/bench_timer.h` on the include path |
| `mbedtls_hardware_poll.c` | mbed TLS entropy from the STM32 TRNG | new; there is no OS entropy on bare metal |
| `README.md` | this assembly + verification guide | — |

## What you reuse from `../src/` UNCHANGED

- `src/stage_keygen.cpp`, `stage_sign.cpp`, `stage_verify.cpp`, `stage_cert.cpp`
- `src/bench_common.h` / `bench_common.cpp`

That reuse is the whole point of the earlier refactor: only the clock and the entropy source
are platform-specific, and both are isolated here.

## Assembly (CubeIDE)

1. **Generate the project** in CubeMX for the NUCLEO-H743ZI2 with:
   - **RNG** peripheral enabled (gives you `hrng` + `MX_RNG_Init`),
   - **USART3** enabled and retargeted for `printf` (ST-Link virtual COM port),
   - **I-cache and D-cache enabled** (CubeMX: System Core → Cortex-M7; or call
     `SCB_EnableICache(); SCB_EnableDCache();` at the top of `main`).
2. **Add mbed TLS** (same 3.6.2 tree) with a **target config** that includes, in addition to
   your P-256/ECDSA/X.509/SHA-256 selections:
   ```c
   #define MBEDTLS_ENTROPY_HARDWARE_ALT   // use mbedtls_hardware_poll (this folder)
   #define MBEDTLS_NO_PLATFORM_ENTROPY    // do NOT look for an OS RNG
   #define MBEDTLS_NO_PLATFORM_TIME       // no OS clock on bare metal
   ```
   For the **p256-m flavor**, reuse `../configs/p256m_user_config.h` +
   `p256m_psa_user_config.h` exactly as the laptop build does.
3. **Add the sources**: `mbedtls_hardware_poll.c` (this folder), plus `src/bench_common.cpp`
   and exactly **one** `src/stage_*.cpp` (see next step). Put `drone/` **ahead of** `src/` on
   the include path so `drone/bench_timer.h` shadows the host one.
4. **One stage per firmware image.** An MCU image has exactly one `main()`, so build **one
   stage at a time**. Compile that stage with **`-DBENCH_STAGE_AS_FUNCTION`** — the stage
   files switch their entry point to `run_benchmark()` (C linkage) instead of `main()`, so
   no hand-editing is needed (see `bench_common.h`). Then from CubeMX's generated `main()`,
   after all the `MX_*_Init()` calls:
   ```c
   SCB_EnableICache();  SCB_EnableDCache();   // if not already in SystemInit
   bench_timer_init_c();                      // start DWT (see note below)
   extern int run_benchmark(void);            // the stage, compiled as a function
   run_benchmark();                           // runs + prints this stage
   while (1) { }
   ```
   Note: `bench::timer_init()` is C++; call it from a C++ file, or add a tiny
   `extern "C" void bench_timer_init_c(){ bench::timer_init(); }` shim if your `main.c`
   stays C. Building one stage per image is not a chore — it's exactly what lets you measure
   **per-stage flash and RAM** (§5b step 5): run `arm-none-eabi-size` on each `.elf`.

## Fairness checklist (from docs/03 §5b — an unfair on-target A/B is worse than none)

- [ ] I-cache + D-cache **on**, and the same for both flavors.
- [ ] Same core clock (confirm `SystemCoreClock == BENCH_CPU_HZ`, 480 MHz) for both.
- [ ] Same `arm-none-eabi-gcc` optimization level (`-O2`) for both flavors.
- [ ] Warm-up before timing — already baked into `bench::run()`.
- [ ] Report **cycles/op** (primary) alongside ms — `bench_timer.h` already does.

## Verify on hardware (the checks I couldn't run here)

1. **Timer sanity:** time a `for` loop of ~1,000,000 `__NOP()`s; cycles should be
   ~1,000,000. If it reads 0, uncomment the `DWT->LAR` unlock in `bench_timer.h`.
2. **Entropy sanity:** the program reaches "key generation works" — i.e. `ctr_drbg_seed`
   succeeded, which means `mbedtls_hardware_poll` is being called and returning good data.
3. **Correctness:** each stage still prints its "works" line before timing (the stage files'
   built-in check) — a wrong config surfaces here, not in the numbers.
4. **The headline question:** does p256-m verify now **beat** generic verify in cycles/op?
   That's the predicted "flip" from §2b. Record all four ops × both flavors into a real
   version of the §3 table.
