<#
.SYNOPSIS
    Stages a clean release tree (excluding DevBorgs) and packages it into dist\OmnibandTk.Redux.<Version>.zip.
.DESCRIPTION
    Uses `cmake --install --component Unspecified` so that only AngbandTk-2.8.3 and AngbandTk-2.9.3
    ship with Borg support, while all other variants' LDLBorgs (tagged COMPONENT DevBorgs) remain
    available in local dev builds and install-out.
.EXAMPLE
    .\scripts\package-release.ps1 -Version "0.4.2-beta"
.EXAMPLE
    .\scripts\package-release.ps1 -Version "0.4.2-beta" -Build
.EXAMPLE
    .\scripts\package-release.ps1 -Version "test" -StageOnly
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$Version,

    [string]$Preset = "mingw32",

    [string]$BuildDir = "",

    [switch]$Build,

    [switch]$StageOnly,

    [switch]$KeepStage
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) {
    $BuildDir = Join-Path $RepoRoot "build-out"
}

$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
$cmakeExe = if ($cmakeCmd) { $cmakeCmd.Source } else { "C:\msys64\mingw32\bin\cmake.exe" }
if (-not (Test-Path $cmakeExe)) {
    throw "cmake not found on PATH or at $cmakeExe"
}

if ($Build) {
    Write-Host "==> Configuring preset '$Preset'..."
    & $cmakeExe --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed (exit $LASTEXITCODE)" }

    Write-Host "==> Building preset '$Preset'..."
    & $cmakeExe --build --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed (exit $LASTEXITCODE)" }
}

if (-not (Test-Path (Join-Path $BuildDir "cmake_install.cmake"))) {
    throw "Build directory '$BuildDir' is not configured (missing cmake_install.cmake). Run with -Build or configure first."
}

$DistDir = Join-Path $RepoRoot "dist"
if (-not (Test-Path $DistDir)) {
    New-Item -ItemType Directory -Path $DistDir | Out-Null
}

$StageDir = Join-Path $DistDir ".stage-$Version"
if (Test-Path $StageDir) {
    Remove-Item -Recurse -Force $StageDir
}
New-Item -ItemType Directory -Path $StageDir | Out-Null

try {
    Write-Host "==> Staging release (component: Unspecified) to $StageDir..."
    & $cmakeExe --install $BuildDir --component Unspecified --prefix $StageDir
    if ($LASTEXITCODE -ne 0) { throw "CMake install failed (exit $LASTEXITCODE)" }

    foreach ($doc in @("README.md", "LICENSE.md", "CHANGELOG.md")) {
        $src = Join-Path $RepoRoot $doc
        if (Test-Path $src) {
            Copy-Item $src (Join-Path $StageDir $doc) -Force
        }
    }

    # Sanitize: remove any stray savefiles, cached configs, or ReadOnly attributes
    Get-ChildItem "$StageDir\variant\*\lib\save" -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -notin @("delete.me", ".gitkeep") } |
        Remove-Item -Force
    Get-ChildItem "$StageDir\variant\*\tk\config" -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -in @("geometry", "savefile") } |
        Remove-Item -Force
    Get-ChildItem $StageDir -Recurse -File |
        Where-Object { $_.IsReadOnly } |
        ForEach-Object { $_.IsReadOnly = $false }

    # Verify Borg policy: only AngbandTk-2.8.3 and AngbandTk-2.9.3 may ship borg/
    $allowedBorgVariants = @("AngbandTk-2.8.3", "AngbandTk-2.9.3")
    $foundBorgVariants = Get-ChildItem (Join-Path $StageDir "variant") -Directory |
        Where-Object { Test-Path (Join-Path $_.FullName "borg") } |
        Select-Object -ExpandProperty Name |
        Sort-Object

    $unexpected = $foundBorgVariants | Where-Object { $allowedBorgVariants -notcontains $_ }
    if ($unexpected) {
        throw "Unexpected borg/ directories in release stage: $($unexpected -join ', ')"
    }
    $missing = $allowedBorgVariants | Where-Object { $foundBorgVariants -notcontains $_ }
    if ($missing) {
        throw "Expected borg/ directories missing from release stage: $($missing -join ', ')"
    }

    Write-Host "==> Verified Borg policy: only $($foundBorgVariants -join ', ') include borg/."

    if ($StageOnly) {
        Write-Host "==> StageOnly specified; staged files kept at $StageDir"
        return
    }

    $ZipPath = Join-Path $DistDir "OmnibandTk.Redux.$Version.zip"
    if (Test-Path $ZipPath) {
        Remove-Item -Force $ZipPath
    }

    Write-Host "==> Creating $ZipPath..."
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::CreateFromDirectory(
        $StageDir,
        $ZipPath,
        [System.IO.Compression.CompressionLevel]::Optimal,
        $false
    )

    $sizeMB = [math]::Round((Get-Item $ZipPath).Length / 1MB, 2)
    Write-Host "==> Release archive ready: $ZipPath ($sizeMB MB)"
}
finally {
    if (-not $StageOnly -and -not $KeepStage -and (Test-Path $StageDir)) {
        Remove-Item -Recurse -Force $StageDir
    }
}
