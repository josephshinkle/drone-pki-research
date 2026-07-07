// PKI operation benchmark (C++ / mbed TLS), mirroring benchmarks/pki_benchmark.py
// but using the same crypto library that runs on the Pixhawk's Cortex-M7.
//
// Operation 1 of 4: Key-pair generation (P-256). More operations added next.

#include <mbedtls/pk.h>          // mbedtls_pk_context: a generic public-key handle
#include <mbedtls/ecp.h>         // elliptic-curve key generation
#include <mbedtls/entropy.h>     // real OS entropy (the RNG seed)
#include <mbedtls/ctr_drbg.h>    // the CSPRNG that stretches that seed
#include <mbedtls/sha256.h>      // SHA-256, to hash the message before signing
#include <mbedtls/x509_crt.h>    // X.509 certificate writing
#include <psa/crypto.h>          // PSA API — needed to init the p256-m driver path

#include <chrono>
#include <cstring>
#include <iostream>

// Generate one fresh P-256 key pair into `key`. Returns 0 on success.
// (mbedtls functions return 0 = OK, or a negative error code — C has no exceptions.)
static int generate_key(mbedtls_pk_context* key, mbedtls_ctr_drbg_context* rng) {
    mbedtls_pk_init(key);  // init the empty context

    // Declare that this key is an elliptic-curve key.
    int rc = mbedtls_pk_setup(key, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
    if (rc != 0) return rc;

    // The actual work: pick a random d in [1, n-1] and compute Q = d*G on P-256.
    // This single call IS "Operation 1" from your math doc. It draws its
    // randomness from the CSPRNG we pass in (mbedtls_ctr_drbg_random + rng).
    return mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1,
                               mbedtls_pk_ec(*key),
                               mbedtls_ctr_drbg_random, rng);
}

int main() {
    // ---- 1. Build the cryptographically secure RNG: entropy -> CTR_DRBG ----
    mbedtls_entropy_context  entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_entropy_init(&entropy);     // init
    mbedtls_ctr_drbg_init(&ctr_drbg);   // init

    const char* pers = "drone_pki_benchmark";  // a label mixed into the seed
    int rc = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                                   reinterpret_cast<const unsigned char*>(pers),
                                   std::strlen(pers));
    if (rc != 0) {
        std::cerr << "RNG seed failed: -0x" << std::hex << -rc << "\n";
        return 1;
    }

    // When built with MBEDTLS_USE_PSA_CRYPTO, pk_sign/pk_verify dispatch through
    // PSA (and, if enabled, the p256-m accelerator). PSA must be initialized
    // first or those calls fail. No-op for the generic (non-PSA) baseline build.
#if defined(MBEDTLS_USE_PSA_CRYPTO)
    if (psa_crypto_init() != PSA_SUCCESS) {
        std::cerr << "psa_crypto_init failed\n";
        return 1;
    }
#endif

    // ---- 2. Correctness sanity check: make one key, confirm it worked ----
    mbedtls_pk_context probe;
    rc = generate_key(&probe, &ctr_drbg);
    if (rc != 0) {
        std::cerr << "key gen failed: -0x" << std::hex << -rc << "\n";
        return 1;
    }
    std::cout << "Key generation works (P-256, "
              << static_cast<int>(mbedtls_pk_get_bitlen(&probe)) << "-bit key)\n";
    mbedtls_pk_free(&probe);  // free — matches the init inside generate_key

    // ---- 3. Benchmark: time many key generations, same stopwatch as SHA ----
    const int iterations = 5000;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        mbedtls_pk_context key;
        generate_key(&key, &ctr_drbg);
        mbedtls_pk_free(&key);   // free every iteration, or we leak 5000 keys
    }
    auto end = std::chrono::high_resolution_clock::now();

    double total_ms = std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << "\nKey Pair Generation (P-256)\n";
    std::cout << "  Iterations: " << iterations << "\n";
    std::cout << "  Average:    " << (total_ms / iterations) << " ms\n";

    // ---- 4. Make one key pair to reuse for signing (and later verifying) ----
    mbedtls_pk_context key;
    rc = generate_key(&key, &ctr_drbg);
    if (rc != 0) { std::cerr << "bench key gen failed\n"; return 1; }

    // The handshake message the drone signs (same string as the Python benchmark).
    const char*  message     = "DRONE_A_HANDSHAKE_CHALLENGE_2026_AAM_AUTH_PROTOCOL";
    const size_t message_len = std::strlen(message);

    // ---- 5. Benchmark: signature creation = hash the message, then ECDSA-sign ----
    {
        unsigned char hash[32];                              // room for z = H(M)
        unsigned char sig[MBEDTLS_PK_SIGNATURE_MAX_SIZE];    // room for (r,s) DER
        size_t        sig_len = 0;
        const int iters = 5000;

        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iters; ++i) {
            // Step 1 (Block 1): z = H(M).  is224=0 selects SHA-256, not SHA-224.
            mbedtls_sha256(reinterpret_cast<const unsigned char*>(message),
                           message_len, hash, 0);
            // Step 2 (Block 2): ECDSA picks nonce k internally, writes (r,s) to sig.
            mbedtls_pk_sign(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                            sig, sizeof(sig), &sig_len,
                            mbedtls_ctr_drbg_random, &ctr_drbg);
        }
        auto t1 = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "\nSignature Creation (ECDSA P-256 + SHA-256)\n";
        std::cout << "  Iterations: " << iters << "\n";
        std::cout << "  Signature:  " << sig_len << " bytes\n";
        std::cout << "  Average:    " << (ms / iters) << " ms\n";
    }

    // ---- 6. Benchmark: signature verification ----
    {
        unsigned char hash[32];
        unsigned char sig[MBEDTLS_PK_SIGNATURE_MAX_SIZE];
        size_t        sig_len = 0;

        // Make ONE valid signature first, then time verifying it over and over.
        mbedtls_sha256(reinterpret_cast<const unsigned char*>(message),
                       message_len, hash, 0);
        mbedtls_pk_sign(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                        sig, sizeof(sig), &sig_len,
                        mbedtls_ctr_drbg_random, &ctr_drbg);

        const int iters = 5000;
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iters; ++i) {
            // Block 2: recompute u1*G + u2*Q from (r,s) and the public key Q,
            // then check its x-coordinate equals r. Two scalar mults here.
            mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash),
                              sig, sig_len);
        }
        auto t1 = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "\nSignature Verification (ECDSA P-256)\n";
        std::cout << "  Iterations: " << iters << "\n";
        std::cout << "  Average:    " << (ms / iters) << " ms\n";
    }

    // ---- 7. Benchmark: certificate creation (self-signed X.509) ----
    {
        unsigned char buf[2048];               // the encoded certificate lands here
        unsigned char serial[] = { 0x01 };     // certificate serial number
        size_t cert_len = 0;
        const int iters = 2000;

        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < iters; ++i) {
            mbedtls_x509write_cert crt;
            mbedtls_x509write_crt_init(&crt);
            // --- fill in the identity document's fields ---
            mbedtls_x509write_crt_set_version(&crt, MBEDTLS_X509_CRT_VERSION_3);
            mbedtls_x509write_crt_set_md_alg(&crt, MBEDTLS_MD_SHA256);
            mbedtls_x509write_crt_set_subject_key(&crt, &key);   // contains public key Q
            mbedtls_x509write_crt_set_issuer_key(&crt, &key);    // self-signed: issuer = subject
            mbedtls_x509write_crt_set_subject_name(&crt, "CN=Drone-A");
            mbedtls_x509write_crt_set_issuer_name(&crt, "CN=Drone-A");
            mbedtls_x509write_crt_set_serial_raw(&crt, serial, sizeof(serial));
            mbedtls_x509write_crt_set_validity(&crt, "20260101000000", "20270101000000");
            // --- the real work: DER-encode the document AND ECDSA-sign it ---
            int n = mbedtls_x509write_crt_der(&crt, buf, sizeof(buf),
                                              mbedtls_ctr_drbg_random, &ctr_drbg);
            if (n > 0) cert_len = static_cast<size_t>(n);
            mbedtls_x509write_crt_free(&crt);
        }
        auto t1 = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "\nCertificate Creation (self-signed X.509)\n";
        std::cout << "  Iterations:  " << iters << "\n";
        std::cout << "  Certificate: " << cert_len << " bytes\n";
        std::cout << "  Average:     " << (ms / iters) << " ms\n";
    }

    // ---- 8. Tear down (every free matches an init) ----
    mbedtls_pk_free(&key);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);
    return 0;
}
