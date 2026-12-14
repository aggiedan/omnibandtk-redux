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
        Set-Content -Path $VariantCfg -Value $v -NoNewline

        $p = Start-Process -FilePath $Exe -WorkingDirectory $InstallDir -PassThru
        $done = $p.WaitForExit($TimeoutSeconds * 1000)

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
        } else {
            Write-Output "PASS  $v  (EXIT=0, no errors.txt)"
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
