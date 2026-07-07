# drone-pki-research

Feasibility study: **ECC-based PKI authentication between drones** on
flight-controller-class hardware (Pixhawk 6C, Cortex-M7). Part of the
NSF-REU IREAAMU program at UTK.

We benchmark the four PKI operations — key generation, X.509 certificate
issuance, ECDSA sign, ECDSA verify — on P-256, in two builds of mbedTLS:

- **generic** — the standard `mbedtls_ecp` bignum path (baseline)
- **p256-m** — the single-curve accelerated driver designed for Cortex-M,
  reached via mbedTLS's PSA dispatch layer

## Quick start

```powershell
# Builds both flavors, runs the SHA-256 self-test, benchmarks both,
# saves raw output to results\
powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
```

Manual build/test commands, layout, and Windows toolchain gotchas: see
[CLAUDE.md](CLAUDE.md). Study docs (intuition-first, then formal):
[docs/README.md](docs/README.md).

## Status

- [x] Python benchmark (`cryptography` lib) — `benchmarks/`
- [x] From-scratch SHA-256, verified against NIST FIPS 180-4 vectors — `src/`
- [x] C++ mbedTLS benchmark of all 4 PKI ops — one executable per op, `src/stage_*.cpp`
- [x] p256-m accelerated build (A/B vs generic)
- [ ] p256-m numbers recorded in `docs/03-hardware-comparison.md`
- [ ] `docs/04-post-quantum-cryptography.md` (planned, unwritten)
