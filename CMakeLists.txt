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
