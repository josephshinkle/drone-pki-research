# Drone PKI Research — project context

ECC-based PKI authentication feasibility study for drone-to-drone auth on a
Pixhawk 6C (Cortex-M7). NSF-REU project (IREAAMU @ UTK). The core question:
are P-256 keygen / ECDSA sign / verify / X.509 issuance fast enough on
flight-controller-class hardware?

## Working agreement (important)

Joseph is here to **learn**, not just ship. Every deliverable must be
explainable to his mentor (Jaehwan Park) in his own words.

- Teach intuition first, then formal math. Build code in guided chunks —
  never dump a finished file without walking through it.
- Use explain-back checkpoints: after each concept, Joseph explains it back
  and gets one or two "why" questions.
- Prefer quizzing over producing when reviewing material.

## Layout

| Path | What |
|------|------|
| `docs/` | Study docs: 01 PKI math, 02 hashes, 03 hardware comparison (04 PQC: planned, unwritten) |
| `src/` | From-scratch SHA-256 (+ test/bench) and the mbedTLS PKI benchmark |
| `benchmarks/pki_benchmark.py` | Original Python (cryptography lib) benchmark |
| `configs/` | mbedTLS user configs for the p256-m accelerated flavor |
| `scripts/run_benchmarks.ps1` | One-command A/B: builds both flavors, self-tests, benchmarks |
| `results/` | Raw benchmark outputs (tracked — research evidence) |
| `drone/` | On-target (Cortex-M7) platform layer: DWT timer + STM32 TRNG entropy + build guide. UNVERIFIED templates; reuses `src/stage_*.cpp` + `bench_common.*` unchanged |

## Build & run

Two flavors, separate build dirs (never share a build dir between flavors):

```powershell
# Generic baseline (mbedtls_ecp bignum path)
cmake -S . -B cmake-build -G "MinGW Makefiles"
cmake --build cmake-build -j

# p256-m accelerated (PSA dispatch -> p256-m driver)
cmake -S . -B cmake-build-p256m -G "MinGW Makefiles" -DENABLE_P256M=ON
cmake --build cmake-build-p256m -j

# Tests (SHA-256 self-test vs NIST FIPS 180-4 vectors)
ctest --test-dir cmake-build --output-on-failure

# Or all of the above + benchmarks in one shot:
powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
```

## Gotchas learned the hard way

- **CMake can't download on this machine** (missing CA bundle): mbedTLS 3.6.2
  comes from a local tarball in `deps/` via `FetchContent` + `URL_HASH`.
  `deps/` is gitignored — if it's missing, re-download the tarball manually.
- **GCC 15 + `-Werror`**: mbedTLS's TLS/networking lib doesn't compile
  (`ssl_tls13_keys.c`, unterminated-string-initialization). We link only
  `mbedcrypto` + `mbedx509`, and the mbedTLS subproject is `EXCLUDE_FROM_ALL`
  in CMakeLists.txt so a plain `cmake --build` never touches the TLS target.
- **PSA must be initialized**: under `MBEDTLS_USE_PSA_CRYPTO`,
  `pk_sign`/`pk_verify` fail unless `psa_crypto_init()` ran first
  (see `bench::Crypto::init` in `src/bench_common.cpp`).
- **p256-m only does secp256r1**: mbedTLS rejects "partial" ECC acceleration,
  so `configs/p256m_psa_user_config.h` trims the wanted-curve list to P-256
  only. Legitimate for a P-256-only drone build.

## Session workflow

- Start each session by stating "done when ..." success criteria (see the
  table style in `docs/00-study-plan.md`).
- Commit small and often — one commit ≈ one explainable change. Don't let
  finished work sit uncommitted.
- Before mentor meetings: run `scripts/run_benchmarks.ps1`, then a
  `/code-review` pass on anything new.
- Model choice: lighter models are fine for formatting/build triage; save the
  big model for crypto teaching and design. Check `/usage` occasionally.
