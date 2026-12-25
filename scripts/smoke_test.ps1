<#
.SYNOPSIS
    Headless startup and deep lifecycle smoke test for OmnibandTk variants in install-out/.
.EXAMPLE
    .\scripts\smoke_test.ps1 AnimebandTk
    .\scripts\smoke_test.ps1 -All
    .\scripts\smoke_test.ps1 -All -Deep
#>
param(
    [Parameter(Position = 0)]
    [string]$Variant,
    [switch]$All,
    [switch]$CleanRaw,
    [switch]$Deep,
    [int]$WaitSeconds = 3,
    [int]$TimeoutSeconds = 20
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

function Clear-SmokeEnv {
    foreach ($k in @("OMNIBAND_SMOKE_MODE", "OMNIBAND_SMOKE_SAVE", "OMNIBAND_SMOKE_DUMP", "OMNIBAND_SMOKE_RESULT")) {
        [Environment]::SetEnvironmentVariable($k, $null, "Process")
    }
}

try {
    if (-not $Deep) {
        $WaitMs = $WaitSeconds * 1000
        Add-Content $StartupTcl "`nafter $WaitMs { exit 0 }"
    }

    foreach ($v in $Variants) {
        $VarErrFile = Join-Path $InstallDir "variant\$v\errors.txt"
        if (Test-Path $ErrFile) { Remove-Item $ErrFile -Force }
        if (Test-Path $VarErrFile) { Remove-Item $VarErrFile -Force }
        $EditDir = Join-Path $InstallDir "variant\$v\lib\edit"
        $DataDir = Join-Path $InstallDir "variant\$v\lib\data"
        if ($CleanRaw -and (Test-Path $DataDir)) {
            Get-ChildItem $DataDir -Filter "*.raw" -ErrorAction SilentlyContinue | Remove-Item -Force
        }
        Set-Content -Path $VariantCfg -Value $v -NoNewline

        if (-not $Deep) {
            Clear-SmokeEnv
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
        } else {
            # Deep lifecycle test: birth -> move/turn -> character dump -> save -> savefile_info -> reload
            $SaveDir = Join-Path $InstallDir "variant\$v\lib\save"
            if (-not (Test-Path $SaveDir)) { New-Item -ItemType Directory -Path $SaveDir -Force | Out-Null }
            $SavePath = Join-Path $SaveDir "SmokHero"
            $DumpPath = Join-Path $SaveDir "SmokHero.dump.txt"
            $Res1Path = Join-Path $SaveDir "SmokHero.res1.json"
            $Res2Path = Join-Path $SaveDir "SmokHero.res2.json"
            $Trace1Path = "$Res1Path.trace"
            $Trace2Path = "$Res2Path.trace"
            foreach ($f in @($SavePath, $DumpPath, $Res1Path, $Res2Path, $Trace1Path, $Trace2Path)) {
                if (Test-Path $f) { Remove-Item $f -Force }
            }

            $failReason = $null
            try {
                # Phase 1: Birth -> Step -> Dump -> Save & Quit
                [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_MODE", "birth_save_dump", "Process")
                [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_SAVE", ($SavePath -replace '\\', '/'), "Process")
                [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_DUMP", ($DumpPath -replace '\\', '/'), "Process")
                [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_RESULT", ($Res1Path -replace '\\', '/'), "Process")

                $p1 = Start-Process -FilePath $Exe -WorkingDirectory $InstallDir -PassThru
                $done1 = $p1.WaitForExit($TimeoutSeconds * 1000)
                if (-not $done1) {
                    $p1.Kill()
                    $failReason = "Phase1 TIMEOUT after ${TimeoutSeconds}s"
                } elseif ($p1.ExitCode -ne 0) {
                    $failReason = "Phase1 EXIT=$($p1.ExitCode)"
                } elseif (Test-Path $ErrFile) {
                    $failReason = "Phase1 errors.txt present"
                } elseif (-not (Test-Path $Res1Path)) {
                    $failReason = "Phase1 missing result JSON (birth/game did not complete)"
                } else {
                    $r1 = Get-Content -Raw $Res1Path | ConvertFrom-Json
                    if ($r1.cave_hgt -le 0 -or $r1.cave_wid -le 0) {
                        $failReason = "Phase1 invalid cave dims ($($r1.cave_hgt)x$($r1.cave_wid))"
                    } elseif ($r1.turn1 -le $r1.turn0) {
                        $failReason = "Phase1 turn did not advance ($($r1.turn0)->$($r1.turn1))"
                    } elseif ($r1.dump_ok -ne 1 -or -not (Test-Path $DumpPath) -or (Get-Item $DumpPath).Length -lt 100) {
                        $failReason = "Phase1 character dump failed ($($r1.dump_err))"
                    } elseif (-not (Test-Path $SavePath) -or (Get-Item $SavePath).Length -lt 50) {
                        $failReason = "Phase1 savefile missing or empty"
                    }
                }

                # Phase 2: savefile_info + Reload
                if (-not $failReason) {
                    [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_MODE", "reload_verify", "Process")
                    [Environment]::SetEnvironmentVariable("OMNIBAND_SMOKE_RESULT", ($Res2Path -replace '\\', '/'), "Process")

                    $p2 = Start-Process -FilePath $Exe -ArgumentList @("-savefile", ($SavePath -replace '\\', '/')) -WorkingDirectory $InstallDir -PassThru
                    $done2 = $p2.WaitForExit($TimeoutSeconds * 1000)
                    if (-not $done2) {
                        $p2.Kill()
                        $failReason = "Phase2 TIMEOUT after ${TimeoutSeconds}s"
                    } elseif ($p2.ExitCode -ne 0) {
                        $failReason = "Phase2 EXIT=$($p2.ExitCode)"
                    } elseif (Test-Path $ErrFile) {
                        $failReason = "Phase2 errors.txt present"
                    } elseif (-not (Test-Path $Res2Path)) {
                        $failReason = "Phase2 missing result JSON (reload did not complete)"
                    } else {
                        $r2 = Get-Content -Raw $Res2Path | ConvertFrom-Json
                        if ($r2.sf_ok -ne 1) {
                            $failReason = "Phase2 savefile_info failed ($($r2.sf_err))"
                        } elseif ($r2.cave_hgt -le 0 -or $r2.cave_wid -le 0) {
                            $failReason = "Phase2 invalid cave dims ($($r2.cave_hgt)x$($r2.cave_wid))"
                        } elseif ($r2.turn -lt $r1.turn1) {
                            $failReason = "Phase2 turn regressed ($($r2.turn) < $($r1.turn1))"
                        } else {
                            Write-Output "PASS  $v  (birth=$($r1.race)/$($r1.class) cave=$($r1.cave_hgt)x$($r1.cave_wid) turn=$($r1.turn0)->$($r1.turn1)->$($r2.turn) dump=$((Get-Item $DumpPath).Length)B sf='$($r2.sf_race)/$($r2.sf_class)/L$($r2.sf_level)')"
                        }
                    }
                }

                if ($failReason) {
                    Write-Output "FAIL  $v  ($failReason)"
                    foreach ($tp in @($Trace1Path, $Trace2Path)) {
                        if (Test-Path $tp) {
                            Write-Output "  trace ($(Split-Path -Leaf $tp)): $((Get-Content $tp | Select-Object -Last 4) -join ' | ')"
                        }
                    }
                    $Failed++
                }
            } finally {
                Clear-SmokeEnv
                foreach ($f in @($SavePath, $DumpPath, $Res1Path, $Res2Path, $Trace1Path, $Trace2Path)) {
                    if (Test-Path $f) { Remove-Item $f -Force -ErrorAction SilentlyContinue }
                }
            }
        }

        if (Test-Path $ErrFile) {
            Write-Output "--- errors.txt ($v) ---"
            Get-Content $ErrFile | Select-Object -First 25
            Write-Output "-----------------------"
        }
        if (Test-Path $VarErrFile) {
            Write-Output "--- variant/$v/errors.txt ---"
            Get-Content $VarErrFile | Select-Object -First 25
            Write-Output "-----------------------------"
        }
    }
} finally {
    Clear-SmokeEnv
    if (-not $Deep) {
        Set-Content -Path $StartupTcl -Value $OrigStartup -NoNewline
    }
    if ($HadVariantCfg) {
        Set-Content -Path $VariantCfg -Value $OrigVariantCfg -NoNewline
    } elseif (Test-Path $VariantCfg) {
        Remove-Item $VariantCfg -Force
    }
}

exit $Failed
