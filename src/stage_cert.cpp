// Stage 4 of 4: self-signed X.509 certificate creation (P-256 + SHA-256).
//
// Same template. The timed body builds a fresh certificate writer, fills the
// identity fields, then does the real work: DER-encode the document AND
// ECDSA-sign it. Everything is created and freed inside the loop so each
// iteration measures a full, independent certificate issuance.

#include "bench_common.h"
#include "bench_timer.h"

#include <mbedtls/pk.h>
#include <mbedtls/x509_crt.h>
#include <cstdio>

BENCH_STAGE_ENTRY {   // main() on host; run_benchmark() on the drone (see bench_common.h)
    bench::Crypto crypto;
    if (crypto.init() != 0) return 1;

    // Setup (un-timed): the key that is both subject and issuer (self-signed).
    mbedtls_pk_context key;
    if (bench::generate_key(&key, &crypto.ctr_drbg) != 0) {
        std::printf("setup key generation failed\n");
        return 1;
    }

    unsigned char buf[2048];              // encoded certificate lands here
    unsigned char serial[] = { 0x01 };    // certificate serial number
    size_t        cert_len = 0;

    bench::run("Certificate creation (X.509)", 2000, [&] {
        mbedtls_x509write_cert crt;
        mbedtls_x509write_crt_init(&crt);
        mbedtls_x509write_crt_set_version(&crt, MBEDTLS_X509_CRT_VERSION_3);
        mbedtls_x509write_crt_set_md_alg(&crt, MBEDTLS_MD_SHA256);
        mbedtls_x509write_crt_set_subject_key(&crt, &key);   // public key Q
        mbedtls_x509write_crt_set_issuer_key(&crt, &key);    // self-signed
        mbedtls_x509write_crt_set_subject_name(&crt, "CN=Drone-A");
        mbedtls_x509write_crt_set_issuer_name(&crt, "CN=Drone-A");
        mbedtls_x509write_crt_set_serial_raw(&crt, serial, sizeof(serial));
        mbedtls_x509write_crt_set_validity(&crt, "20260101000000", "20270101000000");
        // The real work: DER-encode the document and ECDSA-sign it.
        int n = mbedtls_x509write_crt_der(&crt, buf, sizeof(buf),
                                          mbedtls_ctr_drbg_random, &crypto.ctr_drbg);
        if (n > 0) cert_len = static_cast<size_t>(n);
        mbedtls_x509write_crt_free(&crt);
    });
    std::printf("  certificate: %zu bytes\n", cert_len);

    mbedtls_pk_free(&key);
    crypto.free();
    return 0;
}
