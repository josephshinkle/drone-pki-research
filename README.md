# Is P-256 PKI fast enough for drone-to-drone authentication?

**NSF-REU · IREAAMU Program · University of Tennessee, Knoxville · Summer 2026**

A benchmark-driven feasibility study of elliptic-curve public-key
infrastructure on flight-controller hardware.

**Answer: yes.** A mutual-authentication handshake lands in the tens of
milliseconds on a Pixhawk 6C, and the binding constraint is **signature
verification time**, not memory.

---

## The question

Drones that talk to each other need to know who they are talking to. PKI is
the standard answer — certificates, signatures, a chain of trust. But PKI is
expensive, and a flight controller is not a server: the Pixhawk 6C's FMU is an
**STM32H743 — a single-core Arm Cortex-M7 at 480 MHz, with 2 MB flash and
1 MB RAM**, and it is flying an aircraft in real time.

So the question is not whether ECC-based PKI *works*. It is whether it fits.

This work is the authentication foundation that prior REU work on
privacy-preserving drone communication assumes already exists.

---

## Method

Four PKI operations, measured per-stage: **key generation, X.509 certificate
issuance, ECDSA signing, ECDSA verification**. ECC P-256 (secp256r1)
throughout, SHA-256 for hashing.

**Measured on a laptop, then projected onto the Cortex-M7.** The projection is
the honest part of this study and is documented in full in
[`docs/03-hardware-comparison.md`](docs/03-hardware-comparison.md).

### Why mbed TLS and not OpenSSL

The Python/OpenSSL baseline ran the same operations roughly **16× faster**
(sign: 0.036 ms vs 0.572 ms). mbed TLS was used anyway, deliberately: it is
the library that actually compiles and runs bare-metal on a Cortex-M7.
Benchmarking with OpenSSL would have overstated the drone's capability by that
same 16×, because the numbers would come from a library that cannot run on the
target at all.

### Verifying the primitives before trusting the timings

A from-scratch C++ **SHA-256** implementation ([`src/sha256.cpp`](src/sha256.cpp))
was validated as **byte-exact against the complete set of NIST FIPS 180-4 test
vectors** before any timing number was taken.

This matters more than it sounds: a subtly wrong hash still produces
plausible-looking benchmarks — it just produces them for the wrong function.
Correctness has to be established before performance means anything.

---

## Results

### Laptop baseline — mbed TLS, P-256, 100 iterations

| Operation | Average | Core cost |
|---|---|---|
| Key-pair generation | 0.491 ms | 1 scalar multiplication |
| Signature creation (ECDSA + SHA-256) | 0.572 ms | 1 scalar multiplication |
| **Signature verification** | **1.766 ms** | **2 scalar multiplications** |
| Certificate creation (self-signed X.509) | 0.547 ms | 1 hash + 1 sign |
| SHA-256 alone (from-scratch impl.) | 0.000685 ms | hashing only |

**Verification dominates** — it needs two scalar multiplications, and one of
them (`u₂·Q`) is on the *variable* public-key point, so it cannot use the
precomputed table that accelerates multiplication by the fixed generator `G`.
The hash is negligible: about 0.03% of a signature.

### Projected to the Cortex-M7

Three independent factors each make the drone slower, and they multiply:
clock speed (~2.3–5.8×), 32-bit word size on quadratic-cost bignum
multiplication (~2–4×), and an in-order core with **no public-key hardware
accelerator**. A defensible first-order estimate is **5×–20× slower, central
estimate ~10×**.

| Operation | Laptop | Drone est. (~10×) | Range (5–20×) |
|---|---|---|---|
| Key generation | 0.49 ms | ~4.9 ms | 2.5–9.8 ms |
| Signature creation | 0.57 ms | ~5.7 ms | 2.9–11 ms |
| Signature verification | 1.77 ms | **~18 ms** | 8.8–35 ms |
| Certificate creation | 0.55 ms | ~5.5 ms | 2.7–11 ms |

> These are **estimates pending on-hardware validation**, not measurements.
> See [§5b](docs/03-hardware-comparison.md) for the on-target measurement
> protocol.

### The counterintuitive result: p256-m is slower here

`p256-m` is a compact P-256 implementation written specifically for
Cortex-M. On the laptop it lost badly on the operation that matters most:

| Operation | generic | p256-m | ratio |
|---|---|---|---|
| Key generation | 0.491 ms | 0.451 ms | 0.92× |
| Signature creation | 0.572 ms | 0.520 ms | 0.91× |
| **Signature verification** | 1.766 ms | 8.205 ms | **4.65× slower** |
| Certificate creation | 0.547 ms | 0.559 ms | 1.02× |

**This is expected, and it is the interesting part.** p256-m is optimized for
*code size and RAM* on 32-bit Cortex-M — constant-time, no multi-KB
precomputed point tables, no window methods. The generic `mbedtls_ecp` path
uses exactly the tricks p256-m deliberately omits, and verification leans on
those tricks hardest, so it is where their absence shows.

So the laptop A/B measures *relative implementation trade-offs*, not which is
faster on the drone. **On a 32-bit Cortex-M7, the ranking is predicted to
flip** — but that is a prediction, not yet a measurement, and the laptop
p256-m numbers must **not** be scaled by the ×10 method above.

### Feasibility verdict

**Compute — feasible.** A mutual handshake is roughly one sign plus one or two
verifies: tens of milliseconds even at the pessimistic end. Authentication
happens at *connection setup*, not inside the flight-control loop, so a
one-time cost of that size is well within budget. The lever to manage is
**verification count** — minimize verifies, and push them to whichever side
has more compute.

**Memory — feasible, comfortably.** Working set per operation is a few KB
(SHA-256 ~300 bytes; an ECC operation a few KB of stack) against **1 MB RAM**.
Keys are 32 B, signatures ~72 B, certificates ~281 B. Code fits easily in
**2 MB flash**.

---

## Repository layout

| Path | What |
|---|---|
| `src/` | From-scratch SHA-256 (+ NIST test vectors), per-stage mbed TLS PKI benchmarks |
| `docs/` | PKI mathematics, hash functions, hardware comparison & feasibility analysis |
| `results/` | Raw benchmark output — tracked, because it is the evidence |
| `configs/` | mbed TLS user configs for the p256-m accelerated build |
| `scripts/` | One-command A/B: builds both flavors, self-tests, benchmarks |
| `benchmarks/` | The original Python/OpenSSL baseline |
| `drone/` | On-target Cortex-M7 platform layer (DWT cycle timer, STM32 TRNG entropy) |
| `poster/` | IREAAMU 2026 poster |

> **`drone/` is an unverified template.** It has not yet been run on physical
> hardware — it is the scaffolding for the on-target measurement described in
> `docs/03`, not a validated result.

---

## Building

**Prerequisite:** mbed TLS 3.6.2 is fetched from a local tarball in `deps/`,
which is gitignored (it is a multi-MB vendor archive). CMake on the
development machine could not download it directly — no CA bundle — so
`FetchContent` reads it from disk with a `URL_HASH` check. **Download
`mbedtls-3.6.2.tar.bz2` from the mbed TLS releases page into `deps/` before
building.**

```powershell
# Generic baseline (mbedtls_ecp bignum path)
cmake -S . -B cmake-build -G "MinGW Makefiles"
cmake --build cmake-build -j

# p256-m accelerated (PSA dispatch -> p256-m driver)
cmake -S . -B cmake-build-p256m -G "MinGW Makefiles" -DENABLE_P256M=ON
cmake --build cmake-build-p256m -j

# SHA-256 self-test against NIST FIPS 180-4 vectors
ctest --test-dir cmake-build --output-on-failure

# Everything above, plus benchmarks, in one command:
powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
```

Never share a build directory between the two flavors.

### Build notes worth knowing

- **GCC 15 + `-Werror`**: mbed TLS's TLS/networking library does not compile
  (`ssl_tls13_keys.c`, unterminated string initialization). Only `mbedcrypto`
  and `mbedx509` are linked, and the mbed TLS subproject is
  `EXCLUDE_FROM_ALL`, so a plain build never touches the TLS target.
- **PSA must be initialized**: under `MBEDTLS_USE_PSA_CRYPTO`, `pk_sign` and
  `pk_verify` fail unless `psa_crypto_init()` ran first — see
  `bench::Crypto::init` in `src/bench_common.cpp`.
- **p256-m only implements secp256r1**, and mbed TLS rejects "partial" ECC
  acceleration, so `configs/p256m_psa_user_config.h` trims the wanted-curve
  list to P-256 only. Legitimate for a P-256-only drone build.

---

## Next steps

1. Measure on physical hardware — a **NUCLEO-H743ZI2** (same STM32H743
   silicon as the Pixhawk 6C FMU) confirms the result with zero
   flight-controller risk.
2. Time with the Cortex-M7 **DWT cycle counter**, reporting cycles rather than
   milliseconds so results are clock-independent.
3. Confirm or refute the predicted p256-m flip on-target.
4. Profile verification specifically, since it is the binding constraint.
5. Test certificate chain depth — a longer chain multiplies the dominant cost.

---

## Context

Conducted as an undergraduate researcher in the NSF-funded IREAAMU program at
the University of Tennessee, Knoxville (June–July 2026), under mentor Jaehwan
Park and faculty advisor Dr. Doowon Kim. Project title: *Secure Authentication
Protocol Between Drones.*

**Joseph Shinkle** — [LinkedIn](https://www.linkedin.com/in/josephshinkle) · jtshinkle42@tntech.edu
