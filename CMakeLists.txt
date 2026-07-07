# Build recipe for the drone-PKI benchmarks.
# Run with:  cmake -S . -B cmake-build -G "MinGW Makefiles"  &&  cmake --build cmake-build
cmake_minimum_required(VERSION 3.16)
project(drone_pki_bench C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)   # optimized build, like our -O2 by hand
endif()

# Export compile_commands.json so VS Code's IntelliSense knows every include path
# (fixes the "cannot open source file mbedtls/..." squiggles — editor-only, not a build error).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# --- Build flavor: generic baseline vs p256-m accelerated ---------------------
# ON  -> P-256 ops go through PSA into the p256-m driver (Cortex-M-style build)
# OFF -> generic mbedtls_ecp bignum path (the baseline we compare against)
# Use separate build dirs per flavor so A/B runs never share stale objects:
#   cmake -S . -B cmake-build        -G "MinGW Makefiles"
#   cmake -S . -B cmake-build-p256m  -G "MinGW Makefiles" -DENABLE_P256M=ON
option(ENABLE_P256M "Build with the p256-m accelerated P-256 driver" OFF)
if(ENABLE_P256M)
  # mbed TLS's own CMake honors this cache var and adds it as a PUBLIC compile
  # definition on its libraries, so it propagates to everything that links them.
  set(MBEDTLS_USER_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/configs/p256m_user_config.h"
      CACHE FILEPATH "" FORCE)
  # The second config (trims PSA's wanted curves to secp256r1 so p256-m counts
  # as "complete" acceleration). mbed TLS has no cache var for this one, so we
  # inject it as a directory-wide define — it reaches the mbed TLS targets
  # because FetchContent adds them as a subdirectory below us.
  add_compile_definitions(
    MBEDTLS_PSA_CRYPTO_USER_CONFIG_FILE="${CMAKE_CURRENT_SOURCE_DIR}/configs/p256m_psa_user_config.h")
endif()

# --- Dependency: mbed TLS ----------------------------------------------------
# The same lightweight C crypto library that runs on the Pixhawk's Cortex-M7.
# Skip its own tests and sample programs so only the libraries build (much faster).
set(ENABLE_TESTING  OFF CACHE BOOL "" FORCE)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  mbedtls
  # Local copy (downloaded via PowerShell to dodge CMake's missing CA bundle on Windows).
  # URL_HASH makes CMake verify the file's SHA-256 before using it — integrity check.
  URL ${CMAKE_CURRENT_SOURCE_DIR}/deps/mbedtls-3.6.2.tar.bz2
  URL_HASH SHA256=8b54fb9bcf4d5a7078028e0520acddefb7900b3e66fec7f7175bb5b7d85ccdca
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  # Only build mbed TLS libs that our targets actually link (mbedcrypto,
  # mbedx509). Without this, a plain "cmake --build" also builds the TLS
  # library, which fails under GCC 15's -Werror (unterminated-string-init).
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(mbedtls)

# --- Our targets -------------------------------------------------------------
# From-scratch SHA-256: correctness test + timing benchmark (no dependencies).
add_executable(test_sha256       src/test_sha256.cpp      src/sha256.cpp)
add_executable(benchmark_sha256  src/benchmark_sha256.cpp src/sha256.cpp)

# The PKI benchmark. Links only mbedx509 + mbedcrypto (NOT the mbedtls TLS lib),
# so the TLS networking code that won't compile under GCC 15 never gets built.
add_executable(benchmark_pki src/benchmark_pki.cpp)
target_link_libraries(benchmark_pki PRIVATE mbedx509 mbedcrypto)

# --- Per-stage benchmarks (one executable per PKI operation) ------------------
# Shared setup (RNG/PSA init, key-gen helper) compiled ONCE into a small lib,
# so the four stages don't each recompile it. bench_timer.h is header-only.
# Each stage is standalone so it can be timed / footprint-measured in isolation
# on the Cortex-M7 (docs/03 §5b).
add_library(bench_common STATIC src/bench_common.cpp)
target_link_libraries(bench_common PUBLIC mbedx509 mbedcrypto)
target_include_directories(bench_common PUBLIC src)

foreach(stage keygen)   # sign verify cert added as each stage file lands
  add_executable(stage_${stage} src/stage_${stage}.cpp)
  target_link_libraries(stage_${stage} PRIVATE bench_common)
endforeach()

# --- Tests --------------------------------------------------------------------
# Registers the SHA-256 self-test with CTest, so "ctest --test-dir <build-dir>"
# is the one-command answer to "does everything still pass?".
# (This is OUR testing switch; mbed TLS's was already forced OFF above.)
enable_testing()
add_test(NAME sha256_selftest COMMAND test_sha256)
