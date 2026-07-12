# IREAAMU 2026 Poster — Template & Content

Readable companion to `poster/build_poster.js` (which generates
`poster/pki_drone_poster.pptx`). Same content, plain text — edit here to think,
regenerate the `.pptx` from the script.

- **Size / layout:** 48″ × 36″ landscape, 3 columns, UTK orange + smokey gray.
- **House style:** follows the 2025 MoA Lab poster skeleton (Intro → Background →
  Threat Model → System Model → … → References), but swaps that poster's
  *Protocol + Detailed Algorithm* blocks for **Methodology + Results**, because
  this is an empirical feasibility study, not a new scheme.
- **All numbers:** latest run (`results/stages_summary.txt`, mirrored in
  `docs/03-hardware-comparison.md`). Update in one place in the script.

---

## Abstract (mentor-revised — 185 words)

> Public Key Infrastructure (PKI) provides a foundation for authenticating
> communication with parties and establishing secure communication channels. As
> drones become increasingly prevalent in both commercial and military
> applications, they are expected to exchange commands, telemetry, and
> coordination messages over potentially exposed wireless links. Securing these
> communications is therefore critical to preventing attacks such as spoofing,
> impersonation, and command hijacking.
>
> Despite the importance of strong authentication, it remains unclear whether
> conventional PKI mechanisms can be deployed efficiently on resource-constrained
> drone platforms, particularly flight controllers with limited computational
> power, memory, and energy budgets. To address this gap, we conduct an empirical
> evaluation of the feasibility and performance overhead of PKI operations on
> drone-class hardware. Our results show that directly adopting conventional PKI
> mechanisms on such platforms is non-trivial, revealing substantial deployment
> challenges and motivating the need for lightweight authentication and
> credential-management mechanisms tailored to drones.
>
> We further extend our evaluation to post-quantum cryptography (PQC), examining
> the additional challenges involved in preparing drone authentication systems
> for future quantum threats. Our findings highlight the need for drone-specific
> PKI designs that jointly consider resource constraints, communication overhead,
> and post-quantum security.

**Open wording flags to reconcile with Jaehwan (see conversation):**
- *"empirical evaluation … on drone-class hardware"* — we measured on a **laptop
  proxy and projected** to the Cortex-M7; nothing ran on drone-class silicon yet.
  Either soften to "…and **project** onto drone-class hardware," or agree to get
  NUCLEO-H743 numbers first.
- *"substantial deployment challenges"* — supported only if the poster locates the
  challenge in **verification time** (not memory, which is fine; not energy, which
  was not measured).
- *"we further extend our evaluation to PQC"* — promises PQC results; soften to
  "we **discuss** PQC" unless the poster carries PQC numbers.

---

## Header

- **Title:** Can We Use PKI on Drones? Benchmarking ECC-Based Authentication on
  Resource-Constrained Flight Controllers
- **Authors:** Joseph Shinkle, Jaehwan Park, Doowon Kim
- **Affiliation:** 2026 IREAAMU NSF-REU & Collaborative REU Site, MoA Lab,
  University of Tennessee, Knoxville

---

## Column 1

### Introduction
Drones are increasingly prevalent across commercial and military applications,
exchanging commands, telemetry, and coordination messages over exposed wireless
links. Securing these links is critical to prevent spoofing, impersonation, and
command hijacking. Public Key Infrastructure (PKI) is the standard mechanism for
authenticating parties and establishing secure channels — but whether it can run
efficiently on resource-constrained flight controllers remains an open question.

`[FIGURE 1: drone-to-drone link with attacker intercepting]`

### Background
- **PKI / X.509:** a certificate binds an identity to a public key using a digital
  signature — an "ID card" for a public key.
- **Elliptic Curve Cryptography (P-256):** small keys and signatures (priv 32 B,
  sig ~72 B, cert 281 B) vs. RSA — ideal for constrained devices.
- **Four core operations:** key generation, signing, verification, and certificate
  creation.

`[FIGURE: anatomy of an X.509 certificate — Subject / Public Key / Issuer / Signature]`

### Research Question
Can conventional PKI be deployed efficiently on flight-controller-class hardware
(limited compute, memory, energy)? We evaluate empirically by measuring the four
PKI operations on a laptop proxy and projecting onto the Pixhawk 6C's Cortex-M7.

---

## Column 2

### Threat Model
An adversary on the wireless link attempts spoofing, impersonation, and command
hijacking of drone-to-drone messages. Mutual PKI authentication defends against
this — our study asks whether it is computationally affordable on-platform.

### System Model
Two drones (A and B) authenticate at connection setup: exchange X.509
certificates → verify signatures → establish a trusted, secure channel.
Authentication happens once per connection, not inside the flight-control loop —
so a one-time cost is acceptable.

`[FIGURE 2: Drone A ↔ Drone B authentication handshake]`

### Methodology
- **Library:** mbed TLS 3.6.2, curve P-256 — the crypto library that compiles and
  runs on Cortex-M7.
- **Benchmarks:** per-stage timing, 5000 iterations averaged (2000 for cert).
- **A/B comparison:** generic `mbedtls_ecp` vs. `p256-m`, a Cortex-M-optimized
  P-256 driver.
- **Projection:** scale laptop results via clock speed, 32-bit word size, and
  microarchitecture (~5–20×).

**Measurement laptop vs. target drone**

| | Laptop (proxy) | Pixhawk 6C (target) |
|---|---|---|
| Processor | Celeron N4500 | STM32H743 (Cortex-M7) |
| Clock | 1.1–2.8 GHz | 480 MHz |
| Word size | 64-bit | 32-bit |
| RAM | ~20 GB | 1 MB |

---

## Column 3

### Results

**Money figure — bar chart, per-operation time on laptop, generic mbed TLS (ms):**

| Operation | Time (ms) |
|---|---|
| Keygen | 0.49 |
| Sign | 0.57 |
| **Verify** | **1.77** |
| Cert | 0.55 |

*(Chart makes `Verify` tower over the other three. p256-m demoted to Future Work —
its laptop numbers can't be projected to the drone.)*

**Measured on laptop, generic mbed TLS (ms/op)**

| Operation | Time (ms) |
|---|---|
| Key generation | 0.49 |
| Signing (ECDSA) | 0.57 |
| Verification | 1.77 |
| Certificate creation | 0.55 |

**Projected to Cortex-M7** *(estimate — pending on-hardware validation)*

| Operation | Laptop | Drone ~10× | Range |
|---|---|---|---|
| Key generation | 0.49 | ~4.9 | 2.5–9.8 |
| Signing | 0.57 | ~5.7 | 2.9–11 |
| Verification | 1.77 | ~18 | 8.8–35 |
| Certificate creation | 0.55 | ~5.5 | 2.7–11 |

### Key Finding
Verification is the bottleneck — 3–4× the cost of the other operations — because
it performs two scalar multiplications, one on the variable public-key point,
which cannot use precomputation. Memory is never the binding constraint (all
artifacts < 300 B); computation time is.

### Post-Quantum Cryptography (Future)
PQC resists future quantum attacks but sharply increases key and signature sizes
(e.g., ML-DSA signature ~2420 B vs. ECDSA ~72 B) — a major challenge for
1 MB-RAM drones. Benchmarking PQC schemes is the next phase, enabling a future
comparison against ECC.

### Conclusion & Future Work
- Feasibility is an open question — projections suggest PKI is tight but
  plausible; verification is the operation to engineer around.
- Next: on-target measurement on a NUCLEO-H743 board (same STM32H743 silicon). A
  Cortex-M-optimized driver (p256-m) is slower on our laptop but is expected to
  reverse on the drone — only on-target testing can confirm.
- Goal: a drone-specific PKI design balancing resource constraints, communication
  overhead, and post-quantum security.

---

## Footer

**References**
1. mbed TLS 3.6.2, Trusted Firmware.
2. M. Pégourié-Gonnard, p256-m: a minimal P-256 implementation for Cortex-M.
3. NIST FIPS 186-5, Digital Signature Standard (ECDSA).
4. Holybro Pixhawk 6C / STMicroelectronics STM32H743 datasheet.

**Acknowledgment**
This material is based upon work supported by the National Science Foundation
under Grant No. 2244052. The collaborative REU site is approved by and at no cost
to the National Science Foundation.

---

## Still to do
- Draw/insert the three figures (placeholders above).
- Confirm NSF grant number (2244052) and whether to list a PI (Sanjaya).
- Reconcile the abstract wording flags with Jaehwan.
- Optional: add on-target NUCLEO numbers as a third bar-chart series once measured.
