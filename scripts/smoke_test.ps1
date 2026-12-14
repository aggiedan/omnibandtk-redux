<#
.SYNOPSIS
    Headless startup smoke test for OmnibandTk variants in install-out/.
.EXAMPLE
    .\scripts\smoke_test.ps1 AnimebandTk
    .\scripts\smoke_test.ps1 -All
#>
param(
    [Parameter(Position = 0)]
    [string]$Variant,
    [switch]$All,
    [switch]$CleanRaw,
    [int]$WaitSeconds = 3,
    [int]$TimeoutSeconds = 15
)

$Root = Split-Path -Parent $PSScriptRoot
$InstallDir = Join-Path $Root "install-out"
$Exe = Join-Path $InstallDir "angband.exe"
$StartupTcl = Join-Path $InstallDir "tk\init-startup.tcl"
$VariantCfg = Join-Path $InstallDir "tk\config\variant"
$ErrFile = Join-Path $InstallDir "errors.txt"

if (-not (Test-Path $Exe)) {
    Write-Error "Not found: $Exe (run cmake --install build-out first)"
    exit 1
}

if ($All) {
    $Variants = Get-ChildItem (Join-Path $InstallDir "variant") -Directory |
        Where-Object { Test-Path (Join-Path $_.FullName "angband.dll") } |
        Select-Object -ExpandProperty Name | Sort-Object
} elseif ($Variant) {
    $Variants = @($Variant)
} else {
    Write-Error "Specify a variant name or -All"
    exit 1
}

$OrigStartup = Get-Content -Raw $StartupTcl
$HadVariantCfg = Test-Path $VariantCfg
$OrigVariantCfg = if ($HadVariantCfg) { Get-Content -Raw $VariantCfg } else { $null }
$Failed = 0

try {
    $WaitMs = $WaitSeconds * 1000
    Add-Content $StartupTcl "`nafter $WaitMs { exit 0 }"

    foreach ($v in $Variants) {
        if (Test-Path $ErrFile) { Remove-Item $ErrFile -Force }
        $EditDir = Join-Path $InstallDir "variant\$v\lib\edit"
        $DataDir = Join-Path $InstallDir "variant\$v\lib\data"
        if ($CleanRaw -and (Test-Path $DataDir)) {
            Get-ChildItem $DataDir -Filter "*.raw" -ErrorAction SilentlyContinue | Remove-Item -Force
        }
        Set-Content -Path $VariantCfg -Value $v -NoNewline

        $p = Start-Process -FilePath $Exe -WorkingDirectory $InstallDir -PassThru
        $done = $p.WaitForExit($TimeoutSeconds * 1000)

        $rawCount = if (Test-Path $DataDir) {
            (Get-ChildItem $DataDir -Filter "*.raw" -ErrorAction SilentlyContinue | Measure-Object).Count
        } else { 0 }
        $hasLimitsTxt = Test-Path (Join-Path $EditDir "limits.txt")
        $hasLimitsRaw = Test-Path (Join-Path $DataDir "limits.raw")
        $rawMissing = (Test-Path $EditDir) -and (($rawCount -lt 5) -or ($hasLimitsTxt -and -not $hasLimitsRaw))

        if (-not $done) {
            $p.Kill()
            Write-Output "FAIL  $v  (TIMEOUT after ${TimeoutSeconds}s)"
            $Failed++
        } elseif ($p.ExitCode -ne 0) {
            Write-Output "FAIL  $v  (EXIT=$($p.ExitCode))"
            $Failed++
        } elseif (Test-Path $ErrFile) {
            Write-Output "FAIL  $v  (errors.txt present)"
            $Failed++
        } elseif ($rawMissing) {
            Write-Output "FAIL  $v  (init_angband incomplete: only $rawCount .raw files in lib/data)"
            $Failed++
        } else {
            Write-Output "PASS  $v  (EXIT=0, no errors.txt, $rawCount .raw files)"
        }

        if (Test-Path $ErrFile) {
            Write-Output "--- errors.txt ($v) ---"
            Get-Content $ErrFile | Select-Object -First 25
            Write-Output "-----------------------"
        }
    }
} finally {
    Set-Content -Path $StartupTcl -Value $OrigStartup -NoNewline
    if ($HadVariantCfg) {
        Set-Content -Path $VariantCfg -Value $OrigVariantCfg -NoNewline
    } elseif (Test-Path $VariantCfg) {
        Remove-Item $VariantCfg -Force
    }
}

exit $Failed
