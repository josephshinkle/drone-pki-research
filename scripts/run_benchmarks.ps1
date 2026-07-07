# A/B benchmark runner: generic mbed TLS baseline vs p256-m accelerated build.
#
# Usage (from the repo root):
#   powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
#
# For each flavor it: configures (no-op if unchanged), builds, runs the combined
# benchmark_pki AND the four per-stage executables, and saves everything under
# results\. Ends with a per-stage x per-flavor summary table. The SHA-256
# self-test runs once via CTest before any benchmarking, so numbers from a
# broken build never make it into the results.

$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot   # script lives in repo\scripts\

# Write text as UTF-8 without BOM. PowerShell 5.1's Tee-Object/Out-File default
# to UTF-16, which makes the committed results\ files unreadable in git diffs.
function Save-Utf8($path, $lines) {
    $enc = New-Object System.Text.UTF8Encoding($false)   # $false = no BOM
    [System.IO.File]::WriteAllLines($path, [string[]]$lines, $enc)
}

# Run an executable: echo its output live, save it (UTF-8), return the lines.
function Invoke-Bench($exe, $out) {
    $lines = & $exe
    $lines | ForEach-Object { Write-Host $_ }
    Save-Utf8 $out $lines
    return $lines
}

# name -> (build dir, extra configure flags)
$flavors = @(
    @{ Name = "generic"; Dir = "cmake-build";       Flags = @() },
    @{ Name = "p256m";   Dir = "cmake-build-p256m"; Flags = @("-DENABLE_P256M=ON") }
)

# The four per-stage executables (one PKI operation each).
$stageNames = "keygen", "sign", "verify", "cert"

$resultsDir = Join-Path $repo "results"
New-Item -ItemType Directory -Force $resultsDir | Out-Null

# summary[stage][flavor] = avg ms/op, filled in as we run each stage.
$summary = [ordered]@{}
foreach ($s in $stageNames) { $summary[$s] = @{} }

# ---- Build every flavor first ------------------------------------------------
foreach ($f in $flavors) {
    $buildDir = Join-Path $repo $f.Dir
    Write-Host "`n=== [$($f.Name)] configure + build ===" -ForegroundColor Cyan

    cmake -S $repo -B $buildDir -G "MinGW Makefiles" @($f.Flags)
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] configure failed" }

    cmake --build $buildDir -j
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] build failed" }
}

# ---- Gate on correctness before timing anything ------------------------------
# (Test only needs one flavor - our from-scratch SHA-256 is identical in both.)
Write-Host "`n=== SHA-256 self-test (CTest) ===" -ForegroundColor Cyan
ctest --test-dir (Join-Path $repo "cmake-build") --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "SHA-256 self-test failed - not benchmarking a broken build" }

# ---- Run the combined benchmark + the four stages, per flavor ----------------
foreach ($f in $flavors) {
    $bin = Join-Path $repo $f.Dir

    Write-Host "`n=== [$($f.Name)] benchmark_pki (combined) ===" -ForegroundColor Cyan
    Invoke-Bench (Join-Path $bin "benchmark_pki.exe") (Join-Path $resultsDir "$($f.Name).txt") | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] benchmark_pki run failed" }

    foreach ($s in $stageNames) {
        Write-Host "`n=== [$($f.Name)] stage_$s ===" -ForegroundColor Cyan
        $out   = Join-Path $resultsDir "stage_${s}_$($f.Name).txt"
        $lines = Invoke-Bench (Join-Path $bin "stage_$s.exe") $out
        if ($LASTEXITCODE -ne 0) { throw "[$($f.Name)] stage_$s run failed" }

        # Pull "avg=<number>" out of the stage's output for the summary table.
        foreach ($ln in $lines) {
            if ($ln -match 'avg=([\d.]+)') { $summary[$s][$f.Name] = [double]$matches[1] }
        }
    }
}

# ---- Per-stage summary table (console + results\stages_summary.txt) ----------
$tbl  = @()
$tbl += "Per-stage average (ms/op)   -   generic vs p256-m"
$tbl += ("{0,-10} {1,12} {2,12} {3,14}" -f "stage", "generic", "p256m", "p256m/generic")
$tbl += ("-" * 50)
foreach ($s in $stageNames) {
    $g = $summary[$s]["generic"]
    $p = $summary[$s]["p256m"]
    $ratio = if ($g -gt 0) { "{0:N2}x" -f ($p / $g) } else { "n/a" }
    $tbl += ("{0,-10} {1,12:N4} {2,12:N4} {3,14}" -f $s, $g, $p, $ratio)
}

Write-Host ""
$tbl | ForEach-Object { Write-Host $_ }
Save-Utf8 (Join-Path $resultsDir "stages_summary.txt") $tbl

Write-Host "`nDone. Raw per-run output + stages_summary.txt saved under results\" -ForegroundColor Green
Write-Host "Next: copy the summary into docs\03-hardware-comparison.md"
