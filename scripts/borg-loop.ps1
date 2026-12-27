<#
.SYNOPSIS
    Automated build -> timed LDLBorg test run -> deterministic + local Ollama analysis loop.
.EXAMPLE
    .\scripts\borg-loop.ps1 -Seconds 30 -Savefile "Dan"
    .\scripts\borg-loop.ps1 -Seconds 60 -Savefile "Dan" -Detach:$false -Model "qwen2.5-coder:14b"
    .\scripts\borg-loop.ps1 -Seconds 20 -Build:$false -UseOllama:$false
#>
param(
    [int]$Seconds = 30,

    [string]$Variant = "AngbandTk-2.9.3",

    [string]$Borg = "ldl293",

    [string]$Savefile = "Dan",

    [bool]$Detach = $false,

    [bool]$SaveProgress = $true,

    [bool]$UpdateSavefile = $true,

    [bool]$Build = $true,

    [bool]$UseOllama = $true,

    [string]$Model = "",

    [string]$OllamaUrl = "http://127.0.0.1:11434",

    [int]$TimeoutBuffer = 25,

    # Explicit run directory (default: borg-runs\<timestamp>)
    [string]$RunDir = "",

    # Roll a new character in place (same savefile) when the borg dies
    [bool]$Respawn = $false,

    # Lineage ledger (JSONL) receiving birth/death/snapshot records
    [string]$Ledger = "",

    # Empirical power-probe log (JSONL) receiving observed racial/class action probes
    [string]$PowersLog = "",

    # Stop the run after this many deaths (respawn mode)
    [int]$MaxDeaths = 50,

    # Suppress printing the analysis report
    [bool]$Quiet = $false,

    # Testing only: simulate a death N seconds into the run (exercises respawn)
    [int]$TestDeathSeconds = 0
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$InstallOut = Join-Path $RepoRoot "install-out"
$BuildOut   = Join-Path $RepoRoot "build-out"

# 1. Optional build & fast stage into install-out
if ($Build) {
    $cmake = Get-Command cmake -ErrorAction SilentlyContinue
    $cmakeExe = if ($cmake) { $cmake.Source } else { "C:\msys64\mingw32\bin\cmake.exe" }
    if (-not (Test-Path $cmakeExe)) {
        throw "cmake not found on PATH or at $cmakeExe"
    }

    $variantTargetMap = @{
        "AngbandTk-2.8.3"  = "angbandtk283_library"
        "AngbandTk-2.9.3"  = "angbandtk293_library"
        "AnimebandTk"      = "animeband_library"
        "CthAngbandTk"     = "cthangbandtk_library"
        "D11AngbandTk"     = "d11angbandtk_library"
        "DiscbandTk"       = "discbandtk_library"
        "DrangbandTk"      = "drangbandtk_library"
        "EasybandTk"       = "easybandtk_library"
        "EyAngbandTk"      = "eyangbandtk_library"
        "FrazbandTk"       = "frazbandtk_library"
        "GumbandTk"        = "gumbandtk_library"
        "KAngbandTk"       = "kangband_library"
        "OAngbandTk"       = "oangband_library"
        "PsiAngbandTk"     = "psiangbandtk_library"
        "SangbandTk"       = "sangbandtk_library"
        "SteambandTk"      = "steambandtk_library"
        "ZAngbandTk-2.4.0" = "zangband240_library"
        "ZAngbandTk-2.6.2" = "zangband262_library"
    }
    $variantTarget = if ($variantTargetMap.ContainsKey($Variant)) { $variantTargetMap[$Variant] } else { "angbandtk293_library" }
    $borgTarget = if ($Borg -eq "apw292") { "borg" } else { "borg_$Borg" }
    Write-Host "[1/4] Building $variantTarget and $borgTarget..." -ForegroundColor Cyan
    & $cmakeExe --build --preset mingw32 --target $variantTarget $borgTarget
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed with exit code $LASTEXITCODE"
    }

    Write-Host "[2/4] Staging updated DLLs and Tcl scripts into install-out/..." -ForegroundColor Cyan
    Copy-Item (Join-Path $BuildOut "variant\$Variant\angband.dll") (Join-Path $InstallOut "variant\$Variant\angband.dll") -Force
    $borgDllSrc = Join-Path $BuildOut "variant\$Variant\borg\$Borg\borg.dll"
    $borgDstDir = Join-Path $InstallOut "variant\$Variant\borg\$Borg"
    New-Item -ItemType Directory -Force -Path $borgDstDir | Out-Null
    Copy-Item $borgDllSrc (Join-Path $borgDstDir "borg.dll") -Force
    Copy-Item (Join-Path $RepoRoot "variant\$Variant\borg\$Borg\borg.prf") (Join-Path $borgDstDir "borg.prf") -Force
    Copy-Item (Join-Path $RepoRoot "variant\$Variant\borg\$Borg\borg.tcl") (Join-Path $borgDstDir "borg.tcl") -Force
    Copy-Item (Join-Path $RepoRoot "variant\$Variant\borg\$Borg\borg.info") (Join-Path $borgDstDir "borg.info") -Force
    $birthSrc = Join-Path $RepoRoot "variant\$Variant\borg\$Borg\borg-birth.txt"
    if (Test-Path $birthSrc) { Copy-Item $birthSrc (Join-Path $borgDstDir "borg-birth.txt") -Force }
    Copy-Item (Join-Path $RepoRoot "tk\init-startup.tcl") (Join-Path $InstallOut "tk\init-startup.tcl") -Force
    Copy-Item (Join-Path $RepoRoot "tk\init-other.tcl") (Join-Path $InstallOut "tk\init-other.tcl") -Force
    Copy-Item (Join-Path $RepoRoot "tk\angband.tcl") (Join-Path $InstallOut "tk\angband.tcl") -Force
}

# 2. Prepare isolated run directory and copy savefile so the original is never modified
if ([string]::IsNullOrWhiteSpace($RunDir)) {
    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    $runDir = Join-Path $RepoRoot "borg-runs\$stamp"
} else {
    $runDir = $RunDir
}
New-Item -ItemType Directory -Force -Path $runDir | Out-Null

$srcSave = if (Test-Path $Savefile) {
    (Resolve-Path $Savefile).Path
} else {
    Join-Path $InstallOut "variant\$Variant\lib\save\$Savefile"
}
if (-not (Test-Path $srcSave)) {
    throw "Savefile not found: $srcSave"
}

$testSave = Join-Path $runDir "test_save"
Copy-Item $srcSave $testSave -Force

$logPath = Join-Path $runDir "borg.log"
$sumPath = Join-Path $runDir "summary.json"
$errDst  = Join-Path $runDir "errors.txt"
$variantErrFile = Join-Path $InstallOut "variant\$Variant\errors.txt"
$errLenBefore = if (Test-Path $variantErrFile) { (Get-Item $variantErrFile).Length } else { 0 }
$errTimeBefore = if (Test-Path $variantErrFile) { (Get-Item $variantErrFile).LastWriteTimeUtc } else { [DateTime]::MinValue }

# 3. Launch variant in automated timed Borg mode
$detachFlag = if ($Detach) { "1" } else { "0" }
$saveFlag   = if ($SaveProgress) { "1" } else { "0" }
$exePath = Join-Path $InstallOut "angband.exe"
$argsList = @(
    "-variant", $Variant,
    "-savefile", $testSave,
    "-borg", $Borg,
    "-borg-seconds", "$Seconds",
    "-borg-log", $logPath,
    "-borg-summary", $sumPath,
    "-borg-detach", $detachFlag,
    "-borg-save", $saveFlag,
    "-sound", "0",
    "-music", "0"
)

Write-Host "[3/4] Running $Variant/$Borg for ${Seconds}s on copy of '$Savefile' (detach=$detachFlag)..." -ForegroundColor Cyan
if ($Detach) {
    Write-Host "      (UI is detached for max speed -- window will appear frozen until the timer finishes; pass -Detach:`$false to watch live)" -ForegroundColor DarkGray
}
# Evolution hooks are passed to borg.dll through the inherited environment
$env:LDLBORG_RESPAWN    = if ($Respawn) { "1" } else { "0" }
$env:LDLBORG_MAX_DEATHS = "$MaxDeaths"
$env:LDLBORG_TEST_DEATH = "$TestDeathSeconds"
if ([string]::IsNullOrWhiteSpace($Ledger)) {
    Remove-Item Env:\LDLBORG_LEDGER -ErrorAction SilentlyContinue
} else {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Ledger) | Out-Null
    $env:LDLBORG_LEDGER = $Ledger
}
if ([string]::IsNullOrWhiteSpace($PowersLog)) {
    Remove-Item Env:\LDLBORG_POWERS_LOG -ErrorAction SilentlyContinue
} else {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $PowersLog) | Out-Null
    $env:LDLBORG_POWERS_LOG = $PowersLog
}

$proc = Start-Process -FilePath $exePath -ArgumentList $argsList -WorkingDirectory $InstallOut -PassThru
$hardTimeoutMs = ($Seconds + $TimeoutBuffer) * 1000
$exited = $proc.WaitForExit($hardTimeoutMs)

# Capture any new Tcl/engine errors written to variant/<Variant>/errors.txt during this run
if (Test-Path $variantErrFile) {
    $errItem = Get-Item $variantErrFile
    if ($errItem.LastWriteTimeUtc -gt $errTimeBefore -or $errItem.Length -gt $errLenBefore) {
        $allBytes = [System.IO.File]::ReadAllBytes($variantErrFile)
        $startPos = if ($allBytes.Length -gt $errLenBefore) { $errLenBefore } else { 0 }
        $newText = [System.Text.Encoding]::UTF8.GetString($allBytes, $startPos, $allBytes.Length - $startPos).Trim()
        if (-not [string]::IsNullOrWhiteSpace($newText)) {
            Set-Content -Path $errDst -Value $newText -Encoding UTF8
            Write-Warning "Engine/Tcl errors captured in $errDst"
        }
    }
}

if (-not $exited) {
    Write-Warning "Process did not exit within $($Seconds + $TimeoutBuffer)s; terminating PID $($proc.Id)."
    try { Stop-Process -Id $proc.Id -Force } catch {}
} elseif ($proc.ExitCode -ne 0) {
    Write-Warning "angband.exe exited with non-zero code $($proc.ExitCode) (0x$($proc.ExitCode.ToString('X')))"
} elseif ($SaveProgress -and $UpdateSavefile -and (Test-Path $sumPath) -and (Test-Path $testSave)) {
    Copy-Item $testSave $srcSave -Force
    Write-Host "      Updated savefile: $srcSave" -ForegroundColor DarkGray
}

# 4. Analyze run digest + query local Ollama
Write-Host "[4/4] Analyzing run artifacts in $runDir..." -ForegroundColor Cyan
$analyzeScript = Join-Path $PSScriptRoot "borg-analyze.ps1"
& $analyzeScript -RunDir $runDir -Model $Model -OllamaUrl $OllamaUrl -UseOllama:$UseOllama -Quiet:$Quiet
