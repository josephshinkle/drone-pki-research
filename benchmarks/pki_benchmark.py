"""
PKI Operation Benchmarking Script
-----------------------------------
Benchmarks core PKI operations using ECC (P-256 curve) — the lightweight
elliptic curve standard suitable for resource-constrained devices.

Operations benchmarked:
  1. Key Pair Generation (private/public key generation)
  2. Certificate Creation/Signing (self-signed X.509 certificate)
  3. Digital Signature Creation (signing a message)
  4. Digital Signature Verification (verifying a message)

These results represent performance on a standard laptop CPU.
Compare against Pixhawk 6C specs (Arm Cortex-M7 @ 480MHz, 1MB RAM)
to estimate feasibility on constrained drone hardware.
"""

import time
import statistics
import platform
import datetime

from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec


# Number of iterations per operation for averaging
ITERATIONS = 100

# Message to sign/verify (simulates a drone identity/handshake message)
MESSAGE = b"DRONE_A_HANDSHAKE_CHALLENGE_2026_AAM_AUTH_PROTOCOL"


def benchmark(func, iterations=ITERATIONS):
    """Run func() `iterations` times, return list of elapsed times in ms."""
    times = []
    for _ in range(iterations):
        start = time.perf_counter()
        func()
        end = time.perf_counter()
        times.append((end - start) * 1000)  # convert to ms
    return times


def summarize(name, times):
    avg = statistics.mean(times)
    mn = min(times)
    mx = max(times)
    stdev = statistics.stdev(times) if len(times) > 1 else 0.0
    print(f"\n{name}")
    print(f"  Average: {avg:.4f} ms")
    print(f"  Min:     {mn:.4f} ms")
    print(f"  Max:     {mx:.4f} ms")
    print(f"  StdDev:  {stdev:.4f} ms")
    return {"operation": name, "avg_ms": avg, "min_ms": mn, "max_ms": mx, "stdev_ms": stdev}


def key_generation():
    private_key = ec.generate_private_key(ec.SECP256R1())
    return private_key


def build_certificate(private_key):
    subject = issuer = x509.Name([
        x509.NameAttribute(NameOID.COMMON_NAME, u"Drone-A"),
    ])
    cert = (
        x509.CertificateBuilder()
        .subject_name(subject)
        .issuer_name(issuer)
        .public_key(private_key.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(datetime.datetime.now(datetime.timezone.utc))
        .not_valid_after(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(days=30))
        .sign(private_key, hashes.SHA256())
    )
    return cert


def sign_message(private_key, message=MESSAGE):
    signature = private_key.sign(
        message,
        ec.ECDSA(hashes.SHA256())
    )
    return signature


def verify_signature(public_key, signature, message=MESSAGE):
    try:
        public_key.verify(signature, message, ec.ECDSA(hashes.SHA256()))
        return True
    except Exception:
        return False


def main():
    print("=" * 60)
    print("PKI Benchmarking — ECC (P-256 / secp256r1)")
    print("=" * 60)
    print(f"\nSystem: {platform.processor() or platform.machine()}")
    print(f"Python: {platform.python_version()}")
    print(f"Iterations per test: {ITERATIONS}")

    results = []

    # 1. Key Generation
    results.append(summarize("1. Key Pair Generation", benchmark(key_generation)))

    # Pre-generate a key pair for remaining tests
    private_key = ec.generate_private_key(ec.SECP256R1())
    public_key = private_key.public_key()

    # 2. Certificate Creation
    results.append(summarize(
        "2. Certificate Creation (self-signed X.509)",
        benchmark(lambda: build_certificate(private_key))
    ))

    # 3. Signature Creation
    results.append(summarize(
        "3. Digital Signature Creation",
        benchmark(lambda: sign_message(private_key))
    ))

    # Pre-generate a signature for verification benchmark
    signature = sign_message(private_key)

    # 4. Signature Verification
    results.append(summarize(
        "4. Digital Signature Verification",
        benchmark(lambda: verify_signature(public_key, signature))
    ))

    # Summary table
    print("\n" + "=" * 60)
    print("SUMMARY TABLE")
    print("=" * 60)
    print(f"{'Operation':<40} {'Avg (ms)':>10}")
    print("-" * 52)
    for r in results:
        print(f"{r['operation']:<40} {r['avg_ms']:>10.4f}")
    print("=" * 60)


if __name__ == "__main__":
    main()