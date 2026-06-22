#include "sha256.h"

#include <iostream>
#include <string>

// Known-answer tests from NIST FIPS 180-4 (the official SHA-256 spec).
// These digests are published by the standard, so if our implementation
// reproduces them exactly, it is provably correct on these inputs.
struct Vector {
    std::string input;
    std::string expected;   // 64-char lowercase hex
    const char* name;
};

int main() {
    const Vector vectors[] = {
        {
            "",
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
            "empty string"
        },
        {
            "abc",
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
            "\"abc\" (the canonical FIPS example)"
        },
        {
            "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
            "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
            "56-byte message (forces a 2-block hash)"
        },
    };

    int failures = 0;
    for (const Vector& v : vectors) {
        std::string got = sha256_hex(v.input);
        bool ok = (got == v.expected);
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << v.name << "\n";
        if (!ok) {
            std::cout << "        expected: " << v.expected << "\n";
            std::cout << "        got:      " << got << "\n";
            ++failures;
        }
    }

    std::cout << "\n";
    if (failures == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << failures << " TEST(S) FAILED\n";
    return 1;
}
