# Drone PKI Research — Documentation

**Central research question:** *Can standard Public-Key Infrastructure (PKI) cryptography
run on a resource-constrained drone flight controller (e.g., a Pixhawk 6C with an Arm
Cortex-M7 @ 480 MHz, ~1 MB RAM) fast enough to authenticate drones in an Advanced Air
Mobility (AAM) protocol — and what happens to that feasibility when the world migrates to
post-quantum cryptography?*

Every document below is evidence for or against that thesis.

| # | Document | Goal |
|---|----------|------|
| 1 | [01-pki-mathematical-formulation.md](01-pki-mathematical-formulation.md) | Formal math of all 4 PKI operations (ECDSA / P-256) |
| 2 | [02-hash-functions.md](02-hash-functions.md) | Hash functions in depth (SHA-2, SHA-3, role in PKI) |
| 3 | [03-hardware-comparison.md](03-hardware-comparison.md) | Laptop specs + formal hardware comparison & feasibility |
| 4 | [04-post-quantum-cryptography.md](04-post-quantum-cryptography.md) | What PQC is and why it matters for drones |

Companion code:
- `benchmarks/pki_benchmark.py` — Python/`cryptography` (OpenSSL) benchmark of the 4 operations.
- `src/` — C++ implementation built with CMake:
  - `sha256.{h,cpp}` + `test_sha256.cpp` — **hand-written SHA-256**, verified against NIST
    FIPS 180-4 test vectors.
  - `benchmark_sha256.cpp` — times the from-scratch SHA-256.
  - `stage_{keygen,sign,verify,cert}.cpp` — one standalone executable per PKI operation,
    each timing that operation in isolation using **mbed TLS** (the same crypto library that
    runs on the Pixhawk's Cortex-M7). Shared setup in `bench_common.*`; timing shim in
    `bench_timer.h`.
- Build + run everything: `powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1`
  (builds both flavors, runs all four stages, writes `results/`). See
  `docs/03-hardware-comparison.md` for results and the projection to the drone.

## The "4 PKI steps" in this project

PKI is the system of keys, certificates, and authorities that lets two parties trust each
other's public keys. For a drone authenticating to ground infrastructure, the operational
lifecycle reduces to four primitive operations, all built on the **Elliptic Curve Digital
Signature Algorithm (ECDSA)** over the NIST **P-256** curve:

1. **Key-pair generation** — the drone creates a private/public key pair.
2. **Certificate creation (signing)** — a Certificate Authority (CA) binds the drone's
   identity to its public key by signing an X.509 certificate.
3. **Signature creation** — the drone signs a challenge/handshake message with its private key.
4. **Signature verification** — the verifier checks the signature against the drone's
   certified public key.

These four are exactly what `pki_benchmark.py` and the C++ harness measure.
