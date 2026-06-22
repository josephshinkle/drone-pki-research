# Hash Functions, In Depth

> **How to read this.** **Part 1** is the plain-English intuition — read it first; it is
> what you should be able to explain cold. **Part 2** is the formal, FIPS-cited treatment —
> the rigor that backs every claim in Part 1. Start at the top and climb.

---

## Part 1 — Intuition (read this first)

Every one of the four PKI operations signs a **hash** of its input, never the raw bytes. So
before any elliptic-curve math, you have to understand the one primitive everything else
stands on: the cryptographic hash.

### A hash is a *fingerprint* for data

A hash function takes **any** input — one byte or a 4 GB video — and produces a
**fixed-size** output (SHA-256 always gives 256 bits = 32 bytes). Think of a human
fingerprint: a person is large and complex, but their fingerprint is small, fixed-size, and
unique to them — and you can't rebuild the person from the print. The input is the person;
the digest is the fingerprint.

### It is one-way (you can't reverse it)

Computing the fingerprint from the data is fast. Going the other way — finding *any* input
that produces a given fingerprint — would mean guessing inputs and hashing them until one
matches, about 2^256 tries for SHA-256. That is more than the number of atoms in the
observable universe, so reversal isn't merely "hard," it's infeasible forever with classical
computers. **A hash is not encryption:** encryption is reversible *with a key*; a hash has
no key and is deliberately lossy, so there is nothing to reverse *to*.

### No two inputs should collide

A **collision** is two different inputs with the *same* fingerprint. A good hash makes
finding one infeasible — and this is the property PKI leans on hardest. The surprise (proved
in §1.1 below) is that collision resistance is only "half" the bits: SHA-256 gives 256-bit
one-wayness but only **128-bit** collision resistance. Intuition: it's far easier to find
*any two* people in a room who share a birthday than to find someone matching *your specific*
birthday. Same math — the "birthday bound."

### One bit in, half the bits flip (avalanche)

Flip a single input bit and about 50% of the output bits flip, unpredictably:
`hash("drone")` and `hash("Drone")` look completely unrelated. This is what makes the
fingerprint *sensitive* — an attacker can't nudge the input to steer the output.

### Why PKI signs the fingerprint, not the document

This is the reason hashes come first in the learning ladder. To sign a message or a
certificate, you don't run the curve math on the raw bytes — you **hash first, then sign the
256-bit digest**. Two reasons:

- **Practical:** the signature math operates on one fixed-size number; the hash shrinks *any*
  message down to that size.
- **Security:** signing raw structured data lets an attacker exploit the math's algebra to
  forge signatures; signing a hash destroys that structure.

So every signature in this project is really sign(H(M)). **Break the hash and you can forge
the signature without ever touching the elliptic curve** — which is exactly why the security
of the whole scheme is *bounded by* the hash (the Flame malware did this for real, forging a
Microsoft certificate via a broken MD5 hash; see §1.2).

> **The one sentence that links to the next document:** *ECDSA signs z = H(M), not M.* That
> z is the very first line of the signing math in
> [the PKI formulation](01-pki-mathematical-formulation.md) — so the hash is not a side
> topic, it is the input to everything that follows.

---

## Part 2 — The formal version

**Why this document exists.** Every one of the four PKI operations signs a *hash* of its
input, never the raw bytes. ECDSA signs the integer $z$ derived from $H(M)$; a certificate
signs $H(\texttt{TBSCertificate})$. The security of the whole signature scheme is therefore
**bounded by the security of the hash function** — break the hash and you can forge
signatures without ever touching the elliptic-curve math. This document defines what a
cryptographic hash is, proves the relevant bounds, dissects SHA-256 at the round level, and
explains exactly where hashing sits inside PKI.

---

## 1. Definition and security properties

A **cryptographic hash function** is a deterministic map

$$H : \{0,1\}^* \rightarrow \{0,1\}^{\ell}$$

from arbitrary-length input to a fixed $\ell$-bit **digest** (for SHA-256, $\ell=256$). To
be cryptographically useful it must satisfy three core properties:

| Property | Informal statement | Best generic attack | SHA-256 strength |
|----------|--------------------|--------------------|------------------|
| **Preimage resistance** | Given $h$, hard to find any $M$ with $H(M)=h$ | brute force, $2^{\ell}$ | $2^{256}$ |
| **Second-preimage resistance** | Given $M_1$, hard to find $M_2\neq M_1$ with $H(M_2)=H(M_1)$ | $2^{\ell}$ | $2^{256}$ |
| **Collision resistance** | Hard to find *any* $M_1\neq M_2$ with $H(M_1)=H(M_2)$ | birthday, $2^{\ell/2}$ | $2^{128}$ |

Two further behavioral properties matter in practice:

- **Avalanche effect:** flipping one input bit flips ~50% of output bits, with no
  detectable correlation. The output should be statistically indistinguishable from random.
- **Efficiency:** $H$ must be fast to compute in one direction (there is no "inverse";
  hashing is intentionally lossy/non-invertible — it is *not* encryption and has no key).

### 1.1 The birthday bound (why collision resistance is only $2^{\ell/2}$)

Collision resistance is weaker than preimage resistance by a square root, and this is
unavoidable. If we draw $q$ random digests from a space of size $N=2^{\ell}$, the
probability that two coincide is approximately

$$\Pr[\text{collision}] \approx 1 - e^{-q(q-1)/2N}.$$

This crosses $\tfrac12$ when $q \approx 1.177\sqrt{N} = 1.177\cdot 2^{\ell/2}$. So a
256-bit hash gives only **128-bit** collision resistance — which is *why* SHA-256 is paired
with P-256: both target the same ~128-bit security level, and over-building either one is
wasted cost (a real concern on a power-budgeted drone).

### 1.2 Security status of the common functions

| Function | Digest | Construction | Status |
|----------|--------|--------------|--------|
| MD5 | 128-bit | Merkle–Damgård | **Broken** — practical collisions (2004) |
| SHA-1 | 160-bit | Merkle–Damgård | **Broken** — `SHAttered` collision (2017) |
| SHA-256 / SHA-512 | 256/512-bit | Merkle–Damgård | Secure; FIPS 180-4 |
| SHA-3 (Keccak) | 224–512-bit | Sponge | Secure; FIPS 202 |

> **Why "broken" matters for PKI:** a hash collision lets an attacker craft two different
> certificates with the *same* digest. The CA signs the innocuous one; the signature is
> equally valid on the malicious one. This is precisely how the **Flame** malware (2012)
> forged a Microsoft code-signing certificate via an MD5 chosen-prefix collision. PKI must
> use collision-resistant hashes.

---

## 2. Construction paradigm A: Merkle–Damgård (SHA-2)

SHA-256 builds a function on arbitrary-length input out of a fixed-size **compression
function** $f:\{0,1\}^{256}\times\{0,1\}^{512}\rightarrow\{0,1\}^{256}$ by chaining.

```
            M1            M2            M3
            │             │             │
   IV ──►[ f ]──► H1 ──►[ f ]──► H2 ──►[ f ]──► H3 = digest
```

**Merkle–Damgård strengthening:** the input is padded so that its *length* is encoded in
the final block (see §3.1). The Merkle–Damgård theorem then guarantees: *if $f$ is
collision-resistant, so is the full hash $H$.* This reduces the security of an
arbitrary-length hash to the security of one fixed-size primitive.

---

## 3. SHA-256 at the round level

SHA-256 maintains a 256-bit **state** of eight 32-bit words $(a,b,c,d,e,f,g,h)$, processes
the message in **512-bit blocks**, and runs **64 rounds** per block. All arithmetic is mod
$2^{32}$. (This is exactly the algorithm implemented from scratch in `src/sha256.cpp`.)

### 3.1 Padding

To make the input a whole number of 512-bit blocks, given a message of $L$ bits:

1. append a single `1` bit;
2. append $k$ `0` bits, where $k$ is the smallest non-negative solution of
   $L + 1 + k \equiv 448 \pmod{512}$;
3. append $L$ as a **64-bit big-endian** integer.

Encoding the length in the padding is the Merkle–Damgård strengthening that defeats trivial
collisions between messages of different lengths.

### 3.2 Initial state and round constants

- The eight initial words $H_0^{(0)}\dots H_7^{(0)}$ are the first 32 bits of the
  fractional parts of $\sqrt{p}$ for the first eight primes $p=2,3,5,7,11,13,17,19$
  (e.g., $H_0^{(0)} = \texttt{0x6a09e667}$).
- The 64 round constants $K_0\dots K_{63}$ are the first 32 bits of the fractional parts of
  $\sqrt[3]{p}$ for the first 64 primes.

These **"nothing-up-my-sleeve" numbers** are chosen so the designers demonstrably could not
have embedded a backdoor — the constants are forced by a public mathematical recipe.

### 3.3 Logical functions

Per 32-bit words, with $\text{ROTR}^n$ = right rotate and $\text{SHR}^n$ = right shift:

$$\text{Ch}(x,y,z) = (x \wedge y) \oplus (\lnot x \wedge z) \quad\text{(bitwise "choose")}$$
$$\text{Maj}(x,y,z) = (x \wedge y) \oplus (x \wedge z) \oplus (y \wedge z) \quad\text{(bitwise "majority")}$$
$$\Sigma_0(x) = \text{ROTR}^{2}(x)\oplus\text{ROTR}^{13}(x)\oplus\text{ROTR}^{22}(x)$$
$$\Sigma_1(x) = \text{ROTR}^{6}(x)\oplus\text{ROTR}^{11}(x)\oplus\text{ROTR}^{25}(x)$$
$$\sigma_0(x) = \text{ROTR}^{7}(x)\oplus\text{ROTR}^{18}(x)\oplus\text{SHR}^{3}(x)$$
$$\sigma_1(x) = \text{ROTR}^{17}(x)\oplus\text{ROTR}^{19}(x)\oplus\text{SHR}^{10}(x)$$

### 3.4 Message schedule

Each 512-bit block is split into sixteen 32-bit words $M_0\dots M_{15}$ and expanded to
sixty-four words:

$$W_t = \begin{cases}
M_t & 0\le t \le 15\\[4pt]
\sigma_1(W_{t-2}) + W_{t-7} + \sigma_0(W_{t-15}) + W_{t-16} & 16\le t\le 63
\end{cases}$$

### 3.5 Compression (one of 64 rounds)

Initialize $(a,\dots,h)$ from the current hash value, then for $t=0\dots63$:

$$T_1 = h + \Sigma_1(e) + \text{Ch}(e,f,g) + K_t + W_t$$
$$T_2 = \Sigma_0(a) + \text{Maj}(a,b,c)$$
$$h\leftarrow g,\; g\leftarrow f,\; f\leftarrow e,\; e\leftarrow d + T_1,\;
d\leftarrow c,\; c\leftarrow b,\; b\leftarrow a,\; a\leftarrow T_1 + T_2$$

After 64 rounds, add the working variables back into the state (the Davies–Meyer
feed-forward that makes $f$ one-way):

$$H_i^{(\text{new})} = H_i^{(\text{old})} + \{a,b,c,d,e,f,g,h\}_i \pmod{2^{32}}.$$

The final digest is the concatenation $H_0\|H_1\|\dots\|H_7$.

---

## 4. Construction paradigm B: the sponge (SHA-3 / Keccak)

SHA-3 uses a fundamentally different design — a **sponge** — standardized after a public
competition (2007–2015) specifically so the world would not depend on the single
Merkle–Damgård family if it were ever broken.

A sponge has a $b = r + c$ bit state ($r$ = *rate*, $c$ = *capacity*) and a fixed
permutation $\mathfrak{f}$ (Keccak-$f$[1600]):

- **Absorb:** XOR $r$-bit message blocks into the state, applying $\mathfrak{f}$ after each.
- **Squeeze:** read out $r$-bit chunks, applying $\mathfrak{f}$ between them, until $\ell$
  bits are produced.

The capacity $c$ never interacts with input/output directly and provides the security
margin ($\approx 2^{c/2}$ collision resistance). The structural payoff is in §5.

---

## 5. Length-extension: a structural flaw and its fix

Merkle–Damgård hashes (MD5, SHA-1, **SHA-256**) leak a dangerous property: the final
digest *is* the full internal state. So given $H(M)$ and $\text{len}(M)$ — **without knowing
$M$** — an attacker can compute $H(M \,\|\, \text{pad} \,\|\, M')$ for chosen $M'$ by
resuming the compression from the published digest.

This breaks naive "keyed hash" MACs of the form $H(\text{secret}\,\|\,\text{message})$.
Two defenses:

- **HMAC** [RFC 2104], the standard fix, nests two hashes:
  $\text{HMAC}(K,M) = H\big((K\oplus opad)\,\|\,H((K\oplus ipad)\,\|\,M)\big)$.
  The outer hash hides the internal state, so length extension fails.
- **SHA-3 is immune by construction:** the hidden capacity $c$ means the digest is *not*
  the full state, so there is nothing to resume from.

For a drone authentication protocol, HMAC-SHA-256 is the right primitive for message
integrity codes and for the deterministic-nonce derivation of RFC 6979 — never a bare
`H(key‖msg)`.

---

## 6. Where hashing lives inside PKI

Hashing is not a side-show in PKI; it appears at every layer:

1. **Hash-then-sign.** ECDSA signs $z = H(M)$, not $M$. This (a) lets fixed-size signature
   math cover arbitrary-length messages, and (b) is mandatory for security — signing raw
   messages enables existential forgery via the group's algebraic structure.
2. **Certificates.** A CA signs $H(\texttt{TBSCertificate})$. Collision resistance is what
   stops the Flame-style forged-certificate attack (§1.2).
3. **Certificate fingerprints.** Certs and public keys are identified/pinned by their
   SHA-256 fingerprint — a compact, collision-resistant handle for a large structure.
4. **HMAC / KDFs.** Session-key derivation (HKDF) and message authentication are hash-built.
5. **Merkle trees.** Certificate Transparency logs and many revocation schemes hash pairs
   of nodes up to a single root, so $O(\log N)$ hashes prove membership in an $N$-leaf log.
   (The same Merkle structure underlies the SLH-DSA post-quantum signature in
   [Chapter 4](04-post-quantum-cryptography.md).)

---

## 7. Relevance to constrained drone hardware

- SHA-256 is **cheap relative to ECDSA**: one P-256 scalar multiplication costs roughly as
  much as hashing several kilobytes. In the signature pipeline the hash is rarely the
  bottleneck — the elliptic-curve math is.
- Modern x86 (including this project's **Celeron N4500**, Tremont microarchitecture) exposes
  the **SHA extensions** (`sha256rnds2`, etc.), executing two SHA-256 rounds per
  instruction. A Cortex-M7 drone controller has **no such instructions** and runs the
  64-round loop in software — one reason the laptop-vs-drone gap (see
  [hardware comparison](03-hardware-comparison.md)) is large even for the "cheap" hash step.
- Memory: SHA-256's state is tiny (~256 bytes of working set), so unlike some PQC hashes it
  poses no RAM problem on a 1 MB controller. The constraint is **cycles**, not memory.

---

## References

1. NIST, **FIPS 180-4**, *Secure Hash Standard (SHS)*, 2015 — SHA-256 specification,
   constants, padding, and round function.
2. NIST, **FIPS 202**, *SHA-3 Standard: Permutation-Based Hash and Extendable-Output
   Functions*, 2015 — Keccak sponge construction.
3. H. Krawczyk, M. Bellare, R. Canetti, **RFC 2104**, *HMAC: Keyed-Hashing for Message
   Authentication*, 1997.
4. R. Merkle, *A Certified Digital Signature*, CRYPTO '89 — the Merkle–Damgård and Merkle
   tree constructions.
5. M. Stevens et al., *The first collision for full SHA-1* (`SHAttered`), CRYPTO 2017.
6. NIST, **SP 800-107 Rev. 1**, *Recommendation for Applications Using Approved Hash
   Algorithms*, 2012 — security-strength guidance and the birthday bound.
