# Mathematical Formulation of the Four PKI Operations

> **How to read this.** **Part 1** is the plain-English intuition — the "hops on a track"
> picture you can explain cold. **Part 2** is the formal ECDSA-over-P-256 mathematics that
> backs it, with FIPS citations. Read Part 1 first, then climb into Part 2.

---

## Part 1 — Intuition (read this first)

### The one-way trapdoor everything rests on

ECC is built on a one-way operation with the *same shape* as a hash: trivial forwards,
infeasible backwards. Picture a circular track with a fixed starting point **G**. The only
move allowed is "hop forward by G." Take **d** hops and you land at a point **Q**, written

$$Q = d \cdot G.$$

- **Forward (easy):** given d, computing where you land Q is fast, even for a 256-bit d
  (a shortcut called *double-and-add*).
- **Backward (infeasible):** given the landing spot Q, *nobody can recover how many hops d
  you took.* This is the **Elliptic Curve Discrete Logarithm Problem (ECDLP)** — the single
  hard problem all four operations stand on.

This is *why* the project chooses ECC over RSA: the "can't count the hops" problem is harder
per bit than RSA's factoring problem, so the same security needs only a **256-bit** key
instead of RSA's 2048-bit — decisive on a drone with 1 MB of RAM.

### The key pair

- **Private key `d`** = how many hops you took — a secret, unpredictable random number.
- **Public key `Q = d·G`** = where you landed — published to the world.

One-wayness means publishing Q reveals nothing about d. That asymmetry is the whole
foundation of PKI.

### The four operations, as one story

1. **Key generation — create your identity.** Roll a truly random secret `d`, compute
   `Q = d·G`. The one thing that matters: `d` must be unpredictable. A guessable random
   number breaks everything without anyone solving ECDLP.

2. **Certificate creation — get someone trusted to vouch for you.** A bare key Q is just a
   number; a stranger can't tell it's *your* drone's. A **Certificate Authority (CA)** signs
   a document saying "this Q belongs to drone #57, valid until …". That's the **driver's
   license** model — trust the government (CA) and you trust the license without meeting the
   holder. Crucially, **making a certificate *is* just signing (operation 3)**, where the
   "message" is an identity document. That vouching layer is what makes it *Public-Key
   Infrastructure* rather than bare key exchange.

3. **Signing — prove you hold `d` on a specific message, without revealing `d`.** From a
   challenge M, the drone produces a signature `(r, s)` using its secret d — a **wax seal**
   only its signet ring can make, but anyone can check. Two anchors: (a) you sign `H(M)`, not
   M — the bridge from the hash document, where `z = H(M)` is the first line of the signing
   math; (b) signing mixes in a **fresh one-time random number `k`** (the *nonce*) each time.

4. **Verification — anyone with `Q` checks the signature.** Using only the *public* Q, the
   verifier recombines r, s, and the message so that the secret `d` **algebraically cancels
   out** and they land on the *exact same point* `k·G` the signer used, then checks "did I
   land where r says?" If yes, only a holder of d could have produced it; forging without d
   means solving ECDLP. (Part 2 proves this cancellation line by line.)

### The one landmine: never reuse the nonce `k`

Signing two different messages with the *same* k lets an attacker solve two simple equations
and recover the private key `d` outright — exactly how Sony's PlayStation 3 master key fell
in 2010. The fix, **deterministic ECDSA (RFC 6979)**, derives k from the private key plus the
message hash, so it stays unpredictable even when the drone's random-number generator is
weak.

### Why this drives the whole research

All four operations reduce to **one P-256 scalar multiplication (the hops) plus a modular
inverse.** So a *single* hardware question — "how fast is one P-256 scalar-multiply on the
Cortex-M7?" — governs the feasibility of the entire scheme. And since **verify does two
scalar mults to sign's one**, verification runs ~1.5–2× slower — the cost that bites a drone
checking many ground-station messages.

---

## Part 2 — The formal version

**Scope.** This document gives the formal mathematical definition of the four PKI
operations exercised by this project, as instantiated with the **Elliptic Curve Digital
Signature Algorithm (ECDSA)** over the NIST **P-256** curve. P-256 is chosen because it
delivers ~128-bit security with 256-bit keys, which keeps signatures (64 bytes) and keys
(32–33 bytes) small enough to be plausible on constrained drone hardware — the central
concern of this research.

> **Notation.** $\mathbb{F}_p$ is the finite field of integers modulo a prime $p$.
> $E(\mathbb{F}_p)$ is the group of points on an elliptic curve over that field. $G$ is a
> fixed *base point* (generator) of prime order $n$. Scalars are integers in
> $\{1,\dots,n-1\}$; "$\cdot$" between a scalar and a point denotes **scalar
> multiplication** (repeated point addition), the one-way function at the heart of ECC.

---

## 0. Cryptographic preliminaries

### 0.1 The elliptic curve group

A short Weierstrass elliptic curve over $\mathbb{F}_p$ (with $p>3$ prime) is the set of
solutions $(x,y)\in\mathbb{F}_p^2$ to

$$E:\quad y^2 \equiv x^3 + ax + b \pmod{p},$$

together with a special **point at infinity** $\mathcal{O}$ that acts as the group
identity. The curve is non-singular iff $4a^3 + 27b^2 \not\equiv 0 \pmod p$.

The points form an **abelian group** under the chord-and-tangent addition law. For
$P=(x_1,y_1)$ and $Q=(x_2,y_2)$ with $P\neq \pm Q$, the sum $P+Q=(x_3,y_3)$ is:

$$\lambda = \frac{y_2 - y_1}{x_2 - x_1}\bmod p,\qquad
x_3 = \lambda^2 - x_1 - x_2,\qquad
y_3 = \lambda(x_1 - x_3) - y_1.$$

**Point doubling** ($P=Q$, the tangent case) uses the implicit derivative:

$$\lambda = \frac{3x_1^2 + a}{2y_1}\bmod p,\qquad
x_3 = \lambda^2 - 2x_1,\qquad
y_3 = \lambda(x_1 - x_3) - y_1.$$

**Scalar multiplication** $k\cdot P = \underbrace{P+P+\cdots+P}_{k\text{ times}}$ is
computed in $O(\log k)$ group operations via double-and-add. It is the elliptic-curve
analogue of modular exponentiation.

### 0.2 The hard problem (why this is secure)

All four operations rest on the **Elliptic Curve Discrete Logarithm Problem (ECDLP)**:

> Given $G$ and $Q = d\cdot G$, recover the integer $d$.

Computing $Q$ from $d$ is cheap (double-and-add); inverting it is believed to require
$\approx \sqrt{n}$ work — about $2^{128}$ operations for P-256 — using the best known
classical attacks (Pollard's rho). This asymmetry is what makes $d$ a usable *private key*
and $Q$ a publishable *public key*. (Chapter 4, [PQC](04-post-quantum-cryptography.md),
explains why Shor's algorithm destroys this assumption on a quantum computer.)

### 0.3 The P-256 domain parameters

P-256 (a.k.a. `secp256r1` / `prime256v1`) is fixed by the sextuple
$D=(p,a,b,G,n,h)$ [NIST SP 800-186; SEC 2]:

| Parameter | Value |
|-----------|-------|
| $p$ (field prime) | $2^{256}-2^{224}+2^{192}+2^{96}-1$ |
| $a$ | $-3 \bmod p$ |
| $b$ | `0x5AC635D8 AA3A93E7 B3EBBD55 769886BC 651D06B0 CC53B0F6 3BCE3C3E 27D2604B` |
| $G_x$ | `0x6B17D1F2 E12C4247 F8BCE6E5 63A440F2 77037D81 2DEB33A0 F4A13945 D898C296` |
| $G_y$ | `0x4FE342E2 FE1A7F9B 8EE7EB4A 7C0F9E16 2BCE3357 6B315ECE CBB64068 37BF51F5` |
| $n$ (order of $G$) | `0xFFFFFFFF 00000000 FFFFFFFF FFFFFFFF BCE6FAAD A7179E84 F3B9CAC2 FC632551` |
| $h$ (cofactor) | $1$ |

Because $n$ is prime and $h=1$, every non-identity point generates the whole group, which
simplifies validity checks.

---

## Operation 1 — Key-pair generation

**Goal.** Produce a private key $d$ and the matching public key $Q$ for the drone.

**Algorithm (FIPS 186-5 §A.2, "key pair generation by testing candidates"):**

1. Generate a cryptographically random integer
$$d \xleftarrow{\$} \{1, 2, \dots, n-1\}.$$
2. Compute the public point by scalar multiplication:
$$Q = d \cdot G.$$
3. Output the key pair $(d, Q)$. The private key is the scalar $d$ (32 bytes); the public
   key is the point $Q$ (the X.509/SEC1 encoding is 65 bytes uncompressed, or 33 bytes
   compressed as $x$ plus one parity bit for $y$).

**Security hinge.** The entire system collapses if $d$ is predictable. $d$ must come from a
CSPRNG seeded with genuine entropy; a biased generator lets an attacker recover $d$ without
solving ECDLP. The single most important property is **uniform, unpredictable selection
over $[1, n-1]$.**

---

## Operation 2 — Certificate creation (CA signing)

**Goal.** Bind the drone's identity to its public key $Q$ so that a verifier who trusts the
Certificate Authority (CA) can trust $Q$ without ever having met the drone. This is what
makes it *Public-Key **Infrastructure*** rather than bare key exchange.

A certificate is a structured document — the **`TBSCertificate`** ("to-be-signed") — that
contains at least: a serial number, the issuer (CA) name, a validity window
(`notBefore`/`notAfter`), the subject (drone) name, and the subject's public key $Q$
(the `SubjectPublicKeyInfo`). The CA signs this structure with the CA's *own* private key
$d_{CA}$.

**Algorithm:**

1. Serialize the `TBSCertificate` $T$ to its DER (Distinguished Encoding Rules) byte string.
2. Sign that byte string with **Operation 3** using the CA key:
$$\sigma_{cert} = \mathrm{ECDSA\text{-}Sign}(d_{CA},\, T).$$
3. Emit the X.509 certificate as the triple
$$\text{Certificate} = \big(\,T,\ \text{AlgorithmId (ecdsa-with-SHA256)},\ \sigma_{cert}\,\big).$$

So **certificate creation *is* a digital signature** whose message happens to be a
structured identity document. The cryptographic core is identical to Operation 3; the
distinction is *what* is signed and *whose* key signs it. In this project the certificate
is **self-signed** (the drone acts as its own CA, $d_{CA}=d$) purely to benchmark the
operation's cost; a deployed AAM PKI would use a hierarchy of CA keys.

**Trust chain.** Verification later walks a chain
$\text{leaf} \leftarrow \text{intermediate CA} \leftarrow \text{root CA}$, verifying each
$\sigma_{cert}$ up to a root the verifier trusts a priori. Each link is one Operation 4.

---

## Operation 3 — Signature creation (ECDSA-Sign)

**Goal.** The drone proves possession of $d$ over a specific message $M$ (e.g., a handshake
challenge), producing a signature $(r,s)$ that anyone with $Q$ can check.

Let $H$ be a cryptographic hash (here SHA-256; see [hash functions](02-hash-functions.md)),
and let $L_n = \lceil\log_2 n\rceil = 256$ be the bit length of $n$.

**Algorithm (FIPS 186-5 §6.4.1):**

1. Compute the digest and derive the integer $z$:
$$e = H(M),\qquad z = \text{the leftmost } L_n \text{ bits of } e.$$
   (For SHA-256 with P-256, $z$ is simply the 256-bit digest interpreted as an integer.)
2. Choose a **per-message secret nonce**
$$k \xleftarrow{\$} \{1,\dots,n-1\}.$$
3. Compute the elliptic-curve point and take its $x$-coordinate mod $n$:
$$(x_1, y_1) = k\cdot G,\qquad r = x_1 \bmod n.$$
   If $r = 0$, restart at step 2.
4. Compute the signature proper:
$$s = k^{-1}\,(z + r\,d) \bmod n.$$
   If $s = 0$, restart at step 2.
5. Output the signature $(r, s)$. Each component is $< n$, so the signature is two 32-byte
   integers = **64 bytes**.

**The nonce is as sensitive as the private key.** From two signatures that reuse the same
$k$, an attacker solves two linear equations for $d$:

$$s_1 = k^{-1}(z_1 + r d),\quad s_2 = k^{-1}(z_2 + r d)
\;\Rightarrow\;
k = \frac{z_1 - z_2}{s_1 - s_2},\quad
d = \frac{s_1 k - z_1}{r} \bmod n.$$

This is exactly how the Sony PlayStation 3 ECDSA key was recovered (2010). The standard
defense is **deterministic ECDSA (RFC 6979)**, which derives $k$ pseudorandomly from
$(d, H(M))$ via HMAC, removing the dependence on a runtime RNG — valuable on an embedded
drone with weak entropy sources.

---

## Operation 4 — Signature verification (ECDSA-Verify)

**Goal.** Given the drone's public key $Q$, a message $M$, and a claimed signature
$(r,s)$, decide whether the signature is authentic.

**Algorithm (FIPS 186-5 §6.4.2):**

1. **Range check:** reject unless $r,s \in \{1,\dots,n-1\}$.
2. Recompute the digest integer $z$ exactly as in signing:
$$e = H(M),\qquad z = \text{leftmost } L_n \text{ bits of } e.$$
3. Compute the modular inverse of $s$:
$$w = s^{-1} \bmod n.$$
4. Compute the two scalar multipliers:
$$u_1 = z\,w \bmod n,\qquad u_2 = r\,w \bmod n.$$
5. Compute the verification point (a double scalar multiplication):
$$(x_1, y_1) = u_1\cdot G + u_2\cdot Q.$$
   If this is $\mathcal{O}$, reject.
6. **Accept** iff
$$r \equiv x_1 \pmod n.$$

### Why it works (correctness proof)

Substitute $Q = d\cdot G$ and expand the verification point:

$$u_1 G + u_2 Q = u_1 G + u_2 d\,G = (u_1 + u_2 d)\,G.$$

Now reduce the scalar. Since $w = s^{-1}$, $u_1 = zw$ and $u_2 = rw$:

$$u_1 + u_2 d = w\,(z + r d) = s^{-1}(z + r d).$$

From the signing equation $s = k^{-1}(z + rd)$ we get $s^{-1} = k\,(z+rd)^{-1}$, hence

$$u_1 + u_2 d = k\,(z+rd)^{-1}(z + rd) = k \pmod n.$$

Therefore the verifier recomputes exactly $k\cdot G$ — the same point the signer used in
step 3 of signing — whose $x$-coordinate mod $n$ is by definition $r$. So an honest
signature always satisfies $x_1 \bmod n = r$, and forging one without $d$ requires solving
the ECDLP. $\blacksquare$

**Cost asymmetry.** Verification needs **two** scalar multiplications (it computes
$u_1G + u_2Q$) versus **one** for signing, so on the same hardware *verify is typically
~1.5–2× slower than sign*. This matters for the drone: whichever side does more verifying
(e.g., a drone checking many ground-station messages) pays the higher cost — a point
revisited in the [hardware comparison](03-hardware-comparison.md).

---

## Summary: the four operations side by side

| Op | Inputs | Core math | Output | Dominant cost |
|----|--------|-----------|--------|---------------|
| 1. Key generation | curve $D$ | $d\xleftarrow{\$}[1,n{-}1]$, $Q=dG$ | $(d,Q)$ | 1 scalar mult |
| 2. Certificate signing | $T$, $d_{CA}$ | DER-encode, then ECDSA-Sign | X.509 cert | 1 hash + 1 sign |
| 3. Signature creation | $M$, $d$ | $r=(kG)_x$, $s=k^{-1}(z{+}rd)$ | $(r,s)$, 64 B | 1 scalar mult + 1 inv |
| 4. Verification | $M$, $(r,s)$, $Q$ | check $r=(u_1G{+}u_2Q)_x$ | accept/reject | 2 scalar mults + 1 inv |

All four reduce to **scalar multiplication on P-256 plus one modular inversion** — which is
precisely why a single hardware question ("how fast is one P-256 scalar multiply on a
Cortex-M7?") governs the feasibility of the entire scheme.

---

## References

1. NIST, **FIPS 186-5**, *Digital Signature Standard (DSS)*, February 2023 — ECDSA
   specification (§6) and key generation (§A.2).
2. NIST, **SP 800-186**, *Recommendations for Discrete Logarithm-Based Cryptography:
   Elliptic Curve Domain Parameters*, 2023 — P-256 parameters.
3. Certicom Research, **SEC 1 v2.0**, *Elliptic Curve Cryptography*, 2009, and **SEC 2
   v2.0**, *Recommended Elliptic Curve Domain Parameters*, 2010.
4. T. Pornin, **RFC 6979**, *Deterministic Usage of DSA and ECDSA*, 2013.
5. D. Hankerson, A. Menezes, S. Vanstone, *Guide to Elliptic Curve Cryptography*,
   Springer, 2004 — Algorithms 4.29 (sign) and 4.30 (verify).
6. ITU-T **X.509** / **RFC 5280**, *Internet X.509 Public Key Infrastructure Certificate
   and CRL Profile*, 2008 — `TBSCertificate` structure and chain validation.
