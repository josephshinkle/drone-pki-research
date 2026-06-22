# Study Plan — Drone PKI Research Weekend

**Goal:** Complete all 5 deliverables *and understand them well enough to explain/defend them*
by **Monday 8:00 AM EST**.

**Your starting point:** New to crypto, learning PKI, know the 4 PKI steps conceptually.
So we build **intuition first, formal math second** — never see a concept cold.

**Rhythm:** Light setup tonight (Sat). One big guided push **Sunday**. Fallback triage if
Sunday runs short (see bottom).

---

## The learning order (Approach A: the "ladder")

We do the deliverables in *dependency order*, so each one stands on the last:

| Step | Deliverable | Why it's here | File |
|------|-------------|---------------|------|
| 1 | **Hash functions** | Simplest primitive, no elliptic curves yet. Everything else signs a hash. | `02-hash-functions.md` |
| 2 | **The 4 PKI steps (math)** | ECDSA signs a *hash*, so step 1 must come first. | `01-pki-mathematical-formulation.md` |
| 3 | **C++ implementation** | You cement the math by *building* it. Hand-writing SHA-256 is the best way to truly get step 1. | `src/` |
| 4 | **Hardware comparison** | Run the benchmarks, measure, fill the table. Concrete payoff after the theory. | `03-hardware-comparison.md` |
| 5 | **PQC (post-quantum)** | The "what's next / why it matters" capstone — lands best once you know what it replaces. | `04-post-quantum-cryptography.md` |

### The per-deliverable loop (every step uses this)

1. **Teach the intuition** — plain English + analogies, no jargon dump.
2. **Build the artifact together** — write/restructure the doc or code with you following along.
3. **Explain-back checkpoint** — you explain it back to me in ~2 minutes, in your own words.
   I ask one or two "why" questions. *This is the step that makes it defensible Monday.*

If an explain-back is shaky, we slow down and re-teach before moving on. Better to nail 3
deliverables than to skim 5.

---

## Doc strategy: layered, intuition-first

The two docs already drafted (`01` math, `02` hashes) are written at an **advanced,
FIPS-cited level** — great as the *destination*, too dense as a *starting point*. We'll
**restructure each into two layers in the same file:**

- **Part 1 — Intuition** (plain English, analogies, the "why"). What you read first and
  explain back.
- **Part 2 — The formal version** (the current cited math). What you grow into and cite.

So you start at the top of Part 1 and climb. You can defend Part 1 cold; Part 2 is the
rigor backing it up.

---

## Schedule

### Tonight (Sat, light — ~30–45 min, optional)
- [ ] Set up the C++ build (CMake + mbedTLS via FetchContent) so Sunday has zero toolchain friction.
- [ ] Run the existing `benchmarks/pki_benchmark.py` once — see the 4 operations time out for real.
- [ ] Skim (don't study) the two drafted docs just to know what's there.

### Sunday (the big push — guided, in order)
Rough blocks; we flex as needed:

- **Block 1 — Hashes (step 1).** Restructure `02` intuition-first, teach it, explain-back.
- **Block 2 — PKI math (step 2).** Restructure `01` intuition-first, teach the 4 steps, explain-back.
- **Block 3 — C++ (step 3).** Build SHA-256 from scratch + mbedTLS ECDSA for all 4 ops; compile, run, explain-back.
- **Block 4 — Hardware table (step 4).** Run both benchmarks, record laptop specs, build the comparison + feasibility table.
- **Block 5 — PQC (step 5).** Teach what PQC is, why it threatens drones specifically, write `04`, explain-back.
- **Wrap.** Update README index, final read-through, commit everything.

---

## Fallback triage (if Sunday runs short)

If by **mid-afternoon Sunday** we're behind: lock in **steps 1–3 fully** (hashes, math, C++
— the gradeable technical core), then write **steps 4–5 as lighter summaries** rather than
deep treatments. We decide this consciously at the checkpoint, not by accident.

---

## What "done" looks like per deliverable

| Deliverable | Done when... |
|-------------|--------------|
| 1. PKI math | `01` restructured intuition-first; you can explain each of the 4 steps and why verify works. |
| 2. Hash functions | `02` restructured; you can state the 3 security properties and roughly how SHA-256 chews a block. |
| 3. C++ code | `src/` compiles and runs; SHA-256 self-test passes; ≥2 (we're doing all 4) PKI ops benchmarked. |
| 4. Hardware table | `03` has real laptop specs, Pixhawk/Cortex-M7 specs, and a feasibility verdict. |
| 5. PQC | `04` explains PQC, the quantum threat, NIST standards, and the size/perf impact on drones. |
