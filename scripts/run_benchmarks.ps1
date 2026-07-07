# A/B benchmark runner: generic mbed TLS baseline vs p256-m accelerated build.
#
# Usage (from the repo root):
#   powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
#
# For each flavor it: configures (no-op if unchanged), builds, and runs
# benchmark_pki, saving output under results\. The SHA-256 self-test runs
# once via CTest before any benchmarking, so numbers from a broken build
# never make it into the results.

$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot   # script lives in repo\scripts\

# name -> (build dir, extra configure flags)
$flavors = @(
    @{ Name = "generic"; Dir = "cmake-build";       Flags = @() },
    @{ Name = "p256m";   Dir = "cmake-build-p256m"; Flags = @("-DENABLE_P256M=ON") }
)

$resultsDir = Join-Path $repo "results"
New-Item -ItemType Directory -Force $resultsDir | Out-Null

foreach ($f in $flavors) {
    $buildDir = Join-Path $repo $f.Dir
    Write-Host "`n=== [$($f.Name)] configure + build ===" -ForegroundColor Cyan

    cmake -S $repo -B $buildDir -G "MinGW Makefiles" @($f.Flags)
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] configure failed" }

    cmake --build $buildDir -j
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] build failed" }
}

# Gate on correctness before timing anything (test only needs one flavor —
# our from-scratch SHA-256 is identical in both).
Write-Host "`n=== SHA-256 self-test (CTest) ===" -ForegroundColor Cyan
ctest --test-dir (Join-Path $repo "cmake-build") --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "SHA-256 self-test failed - not benchmarking a broken build" }

foreach ($f in $flavors) {
    $exe = Join-Path $repo "$($f.Dir)\benchmark_pki.exe"
    $out = Join-Path $resultsDir "$($f.Name).txt"
    Write-Host "`n=== [$($f.Name)] benchmark_pki ===" -ForegroundColor Cyan

    & $exe | Tee-Object -FilePath $out
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] benchmark run failed" }
}

Write-Host "`nDone. Outputs saved to results\generic.txt and results\p256m.txt" -ForegroundColor Green
Write-Host "Next: copy the numbers into docs\03-hardware-comparison.md"
