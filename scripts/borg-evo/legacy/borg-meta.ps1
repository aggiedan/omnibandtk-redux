<#
.SYNOPSIS
    Two-tier autonomous Borg meta-loop:
    Runs borg-evolve.ps1 for N iterations (default 100), then asks local Ollama to perform a
    strategic review, optionally patch & recompile C code (with compile + smoke-test rollback gates),
    and launch the next evolve cycle automatically.
.EXAMPLE
    .\scripts\borg-meta.ps1 -Variant "CthAngbandTk" -Borg "ldl410" -Cycles 5 -ItersPerCycle 100 -Seconds 45
    .\scripts\borg-meta.ps1 -Variant "AngbandTk" -Borg "ldl293" -Cycles 3 -ItersPerCycle 100 -Seconds 60
#>
param(
    [int]$Cycles = 5,

    [int]$ItersPerCycle = 100,

    [int]$Seconds = 45,

    [string]$Variant = "CthAngbandTk",

    [string]$Borg = "ldl410",

    [string]$Savefile = "Dan",

    [string]$Model = "",

    [string]$OllamaUrl = "http://127.0.0.1:11434",

    [bool]$Detach = $false,

    [int]$TimeoutBuffer = 25
)

$ErrorActionPreference = "Stop"
$RepoRoot     = Split-Path -Parent $PSScriptRoot
$InstallOut   = Join-Path $RepoRoot "install-out"
$BuildOut     = Join-Path $RepoRoot "build-out"
$BorgDir      = Join-Path $RepoRoot "variant\$Variant\borg\$Borg"
$EvolveScript = Join-Path $PSScriptRoot "borg-evolve.ps1"
$LoopScript   = Join-Path $PSScriptRoot "borg-loop.ps1"
$utf8NoBom    = New-Object System.Text.UTF8Encoding($false)

if (-not (Test-Path $BorgDir)) {
    throw "Borg directory not found: $BorgDir"
}

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
$cmakeExe = if ($cmake) { $cmake.Source } else { "C:\msys64\mingw32\bin\cmake.exe" }
if (-not (Test-Path $cmakeExe)) {
    throw "cmake not found on PATH or at $cmakeExe"
}

if ([string]::IsNullOrWhiteSpace($Model)) {
    $tagsResp = Invoke-RestMethod -Uri "$OllamaUrl/api/tags" -Method Get -TimeoutSec 10
    if (-not $tagsResp.models -or $tagsResp.models.Count -eq 0) {
        throw "No local Ollama models found at $OllamaUrl/api/tags"
    }
    $Model = $tagsResp.models[0].name
}

$metaStamp   = Get-Date -Format "yyyyMMdd-HHmmss"
$metaDir     = Join-Path $RepoRoot "borg-runs\meta-$metaStamp"
New-Item -ItemType Directory -Force -Path $metaDir | Out-Null
$metaHistory = Join-Path $metaDir "meta-history.md"

function Write-Meta([string]$text) {
    Add-Content -Path $metaHistory -Value $text -Encoding UTF8
}

function Build-AndStageBorgDll() {
    $borgTarget = if ($Borg -eq "apw292") { "borg" } else { "borg_$Borg" }
    $out = & $cmakeExe --build --preset mingw32 --target $borgTarget 2>&1
    $ok = ($LASTEXITCODE -eq 0)
    if ($ok) {
        $dstDir = Join-Path $InstallOut "variant\$Variant\borg\$Borg"
        Copy-Item (Join-Path $BuildOut "variant\$Variant\borg\$Borg\borg.dll") (Join-Path $dstDir "borg.dll") -Force
        Copy-Item (Join-Path $BorgDir "borg.prf") (Join-Path $dstDir "borg.prf") -Force
    }
    return [PSCustomObject]@{ Success = $ok; Output = ($out -join "`n") }
}

function Get-StrategicCodeContext([string]$evolveDir) {
    $sb = New-Object System.Text.StringBuilder
    $srcDir = Join-Path $BorgDir "src"
    $cFiles = @(Get-ChildItem $srcDir -Filter "borg*.c" -ErrorAction SilentlyContinue)

    # For compact native Borgs (like ldl410's borg_cth.c), include key decision functions directly
    if ($cFiles.Count -eq 1) {
        $f = $cFiles[0]
        $lines = [System.IO.File]::ReadAllLines($f.FullName, $utf8NoBom)
        $rel = "src/" + $f.Name
        # Include survival, combat, town, explore, and danger functions (trim boilerplate)
        $startIdx = 0
        for ($i = 0; $i -lt $lines.Count; $i++) {
            if ($lines[$i] -match "monster_is_too_dangerous|borg_check_survival") {
                $startIdx = [Math]::Max(0, $i - 5)
                break
            }
        }
        $endIdx = [Math]::Min($lines.Count - 1, $startIdx + 380)
        [void]$sb.AppendLine("=== FILE: $rel (lines $($startIdx + 1)-$($endIdx + 1)) ===")
        [void]$sb.AppendLine(($lines[$startIdx..$endIdx] -join "`n"))
        [void]$sb.AppendLine("")
    } else {
        # Multi-file Borg (like ldl293): grep post-mortem notes into src/borg*.c
        $pmPath = Join-Path $evolveDir "postmortems.md"
        $snippets = 0
        if (Test-Path $pmPath) {
            $pmNotes = @(Get-Content $pmPath | Where-Object { $_ -match "^# " } | Select-Object -Last 10)
            foreach ($n in $pmNotes) {
                if ($snippets -ge 3) { break }
                $phrase = ($n.Substring(2) -split "[':]")[0].Trim()
                if ($phrase.Length -lt 6) { continue }
                $hit = Select-String -Path $cFiles -Pattern $phrase -SimpleMatch -ErrorAction SilentlyContinue | Select-Object -First 1
                if ($hit) {
                    $allLines = [System.IO.File]::ReadAllLines($hit.Path, $utf8NoBom)
                    $sIdx = [Math]::Max(0, $hit.LineNumber - 25)
                    $eIdx = [Math]::Min($allLines.Count - 1, $hit.LineNumber + 35)
                    $rel = "src/" + (Split-Path -Leaf $hit.Path)
                    [void]$sb.AppendLine("=== FILE: $rel (lines $($sIdx + 1)-$($eIdx + 1)) ===")
                    [void]$sb.AppendLine(($allLines[$sIdx..$eIdx] -join "`n"))
                    [void]$sb.AppendLine("")
                    $snippets++
                }
            }
        }
    }

    return $sb.ToString()
}

Write-Meta "# LDLBorg Strategic Meta-Loop ($metaStamp)"
Write-Meta ""
Write-Meta "- **Variant:** ``$Variant`` | **Borg:** ``$Borg`` | **Model:** ``$Model``"
Write-Meta "- **Cycles:** $Cycles | **Iters/Cycle:** $ItersPerCycle | **Base Seconds/Run:** $Seconds | **Savefile:** ``$Savefile``"
Write-Meta ""

$currentScope   = "prf"
$currentSeconds = $Seconds
$metaLessons    = New-Object System.Collections.Generic.List[string]

Write-Host "=== LDLBorg Meta-Loop: $Cycles cycles x $ItersPerCycle iterations ($Variant/$Borg, model=$Model) ===" -ForegroundColor Yellow
Write-Host "Meta log: $metaHistory" -ForegroundColor DarkGray

for ($cycle = 1; $cycle -le $Cycles; $cycle++) {
    $cycleDir = Join-Path $metaDir ("cycle-{0:D2}" -f $cycle)
    New-Item -ItemType Directory -Force -Path $cycleDir | Out-Null

    Write-Host "`n========================================================" -ForegroundColor Yellow
    Write-Host "  META CYCLE $cycle / $Cycles  (scope=$currentScope, iters=$ItersPerCycle, ${currentSeconds}s/run)" -ForegroundColor Yellow
    Write-Host "========================================================" -ForegroundColor Yellow

    # 1. Run Tier-1 evolve cycle
    $beforeEvolves = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -Filter "evolve-*" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name)
    & $EvolveScript -Iterations $ItersPerCycle -Seconds $currentSeconds -Variant $Variant -Borg $Borg -Savefile $Savefile -Scope $currentScope -Model $Model -OllamaUrl $OllamaUrl -Detach:$Detach -ContinueSave:$true -TimeoutBuffer $TimeoutBuffer
    $afterEvolves = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -Filter "evolve-*" -ErrorAction SilentlyContinue | Sort-Object Name -Descending)
    $latestEvolve = $afterEvolves | Where-Object { $beforeEvolves -notcontains $_.Name } | Select-Object -First 1
    if (-not $latestEvolve) { $latestEvolve = $afterEvolves | Select-Object -First 1 }

    # 2. Digest the completed cycle's history + post-mortems
    $histPath = Join-Path $latestEvolve.FullName "evolve-history.md"
    $pmPath   = Join-Path $latestEvolve.FullName "postmortems.md"

    $histTail = if (Test-Path $histPath) { (Get-Content $histPath -Tail 80) -join "`n" } else { "(no history)" }
    $pmTail   = if (Test-Path $pmPath)   { (Get-Content $pmPath -Tail 80) -join "`n" } else { "(no post-mortems)" }
    $prfText  = [System.IO.File]::ReadAllText((Join-Path $BorgDir "borg.prf"), $utf8NoBom)
    if ($prfText.Length -gt 2500) { $prfText = $prfText.Substring(0, 2500) + "`n...(truncated)" }

    $codeCtx = Get-StrategicCodeContext -evolveDir $latestEvolve.FullName
    $lessonsStr = if ($metaLessons.Count -gt 0) { ($metaLessons | Select-Object -Last 4) -join "`n" } else { "None yet." }

    # 3. Ask Ollama for a Strategic Review & Next-Cycle Decision
    $prompt = @"
You are the senior C architect reviewing a completed $ItersPerCycle-iteration optimization cycle of LDLBorg ($Variant/$Borg).

Review the cycle results, post-mortems, current borg.prf, and C code below, and decide the single best strategic move before launching the next $ItersPerCycle-iteration cycle.

You may choose ONE action:
1. "patch_c"  -- Make ONE targeted, syntactically valid C fix in src/borg*.c to solve a recurring death, loop, or strategic weakness that borg.prf alone cannot fix. We will compile it and run a smoke test; if it fails, it will be auto-reverted.
2. "tune_prf" -- No C change needed right now; continue tuning borg.prf weights/thresholds.

RULES:
- If action is "patch_c", "file" MUST be relative to variant/$Variant/borg/$Borg/ (e.g. "src/borg_cth.c"), and "find" MUST match VERBATIM from the C CODE CONTEXT below (3-20 lines).
- "next_scope" should be "prf" or "both".
- "next_seconds" should be an integer between 30 and 120.
- Return ONLY a JSON object with keys:
  "summary", "action", "next_scope", "next_seconds", "file", "rationale", "find", "replace".

PREVIOUS META LESSONS:
$lessonsStr

CYCLE HISTORY (tail):
$histTail

POST-MORTEMS (tail):
$pmTail

CURRENT borg.prf:
$prfText

C CODE CONTEXT:
$codeCtx
"@

    Write-Host "`n[Meta Cycle $cycle] Asking Ollama ($Model) for strategic review..." -ForegroundColor Magenta
    $bodyObj = @{
        model   = $Model
        prompt  = $prompt
        format  = "json"
        stream  = $false
        options = @{ temperature = 0.3 }
    }
    $bodyBytes = $utf8NoBom.GetBytes(($bodyObj | ConvertTo-Json -Depth 4))

    $decision = $null
    try {
        $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bodyBytes -ContentType "application/json; charset=utf-8" -TimeoutSec 300
        $raw = [string]$resp.response
        Set-Content -Path (Join-Path $cycleDir "meta-decision.json") -Value $raw -Encoding UTF8
        $jsonText = $raw.Trim()
        if ($jsonText -match '(?s)\{.*\}') { $jsonText = $Matches[0] }
        $decision = $jsonText | ConvertFrom-Json
    } catch {
        Write-Warning "Meta review failed ($($_.Exception.Message)); continuing with scope=prf."
        Write-Meta "## Cycle $cycle -- REVIEW ERROR"
        Write-Meta "- Evolve dir: ``$($latestEvolve.FullName)`` | Error: $($_.Exception.Message)"
        Write-Meta ""
        continue
    }

    $summaryTxt = [string]$decision.summary
    $action     = ([string]$decision.action).Trim().ToLower()
    $nextScope  = ([string]$decision.next_scope).Trim().ToLower()
    $nextSecs   = 0
    [void][int]::TryParse([string]$decision.next_seconds, [ref]$nextSecs)
    if ($nextScope -in @("prf", "c", "both")) { $currentScope = $nextScope }
    if ($nextSecs -ge 30 -and $nextSecs -le 120) { $currentSeconds = $nextSecs }

    Write-Host "[Meta Cycle $cycle] Review: $summaryTxt" -ForegroundColor Cyan
    Write-Host "[Meta Cycle $cycle] Decision: action=$action | next_scope=$currentScope | next_seconds=$currentSeconds" -ForegroundColor Yellow

    Write-Meta "## Cycle $cycle"
    Write-Meta "- **Evolve Dir:** ``$($latestEvolve.FullName)``"
    Write-Meta "- **Review:** $summaryTxt"
    Write-Meta "- **Action:** ``$action`` | **Next Scope:** ``$currentScope`` | **Next Seconds:** $currentSeconds"

    # 4. If Ollama chose "patch_c", apply with full backup + compile + smoke-test rollback gates
    if ($action -eq "patch_c") {
        $relFile   = ([string]$decision.file).Trim().Replace("\", "/")
        $rationale = [string]$decision.rationale
        $findStr   = [string]$decision.find
        $replStr   = [string]$decision.replace

        $valid = ($relFile -notmatch '\.\.' -and $relFile -match '^src/borg[a-zA-Z0-9_]*\.[ch]$' -and -not [string]::IsNullOrEmpty($findStr) -and ($findStr -ne $replStr))
        $targetPath = if ($valid) { Join-Path $BorgDir ($relFile.Replace("/", "\")) } else { "" }

        if ($valid -and (Test-Path $targetPath)) {
            $origContent = [System.IO.File]::ReadAllText($targetPath, $utf8NoBom)
            $useCrlf = $origContent.Contains("`r`n")
            $contentNorm = $origContent.Replace("`r`n", "`n")
            $findNorm = $findStr.Replace("`r`n", "`n")
            $replNorm = $replStr.Replace("`r`n", "`n")

            $idx1 = $contentNorm.IndexOf($findNorm, [System.StringComparison]::Ordinal)
            $idx2 = if ($idx1 -ge 0) { $contentNorm.IndexOf($findNorm, $idx1 + $findNorm.Length, [System.StringComparison]::Ordinal) } else { -1 }

            if ($idx1 -ge 0 -and $idx2 -lt 0) {
                $backupPath = Join-Path $cycleDir ("backup_" + (Split-Path -Leaf $targetPath))
                Copy-Item $targetPath $backupPath -Force
                $newNorm = $contentNorm.Substring(0, $idx1) + $replNorm + $contentNorm.Substring($idx1 + $findNorm.Length)
                $newContent = if ($useCrlf) { $newNorm.Replace("`n", "`r`n") } else { $newNorm }
                [System.IO.File]::WriteAllText($targetPath, $newContent, $utf8NoBom)
                Set-Content -Path (Join-Path $cycleDir "c-patch.txt") -Value "FILE: $relFile`nRATIONALE: $rationale`n--- FIND ---`n$findStr`n--- REPLACE ---`n$replStr`n" -Encoding UTF8

                Write-Host "[Meta Cycle $cycle] Compiling C patch to $relFile..." -ForegroundColor Cyan
                $buildRes = Build-AndStageBorgDll
                if (-not $buildRes.Success) {
                    Copy-Item $backupPath $targetPath -Force
                    Build-AndStageBorgDll | Out-Null
                    $shortErr = ($buildRes.Output -split "`n" | Where-Object { $_ -match "error:" } | Select-Object -First 3) -join " | "
                    Write-Warning "C patch failed to compile (reverted): $shortErr"
                    $metaLessons.Add("Cycle $cycle C patch on $relFile FAILED compile: $shortErr")
                    Write-Meta "- **C Patch:** REVERTED (compile error: ``$shortErr``)"
                } else {
                    # Run a 20s smoke test to verify no crash or errors.txt
                    Write-Host "[Meta Cycle $cycle] Running 20s smoke test on patched borg.dll..." -ForegroundColor Cyan
                    $beforeRuns = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^\d{8}-\d{6}$' } | Select-Object -ExpandProperty Name)
                    & $LoopScript -Seconds 20 -Variant $Variant -Borg $Borg -Savefile $Savefile -Detach:$true -SaveProgress:$false -UpdateSavefile:$false -Build:$false -UseOllama:$false -TimeoutBuffer $TimeoutBuffer | Out-Null
                    $afterRuns = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^\d{8}-\d{6}$' } | Sort-Object Name -Descending)
                    $smokeRun = $afterRuns | Where-Object { $beforeRuns -notcontains $_.Name } | Select-Object -First 1

                    $smokeOk = ($smokeRun -and (Test-Path (Join-Path $smokeRun.FullName "summary.json")) -and -not (Test-Path (Join-Path $smokeRun.FullName "errors.txt")))
                    if ($smokeOk) {
                        Write-Host "[Meta Cycle $cycle] C patch PASSED compile + smoke test! Keeping change." -ForegroundColor Green
                        $metaLessons.Add("Cycle $cycle C patch on $relFile KEPT: $rationale")
                        Write-Meta "- **C Patch:** KEPT (``$relFile`` -- $rationale)"
                    } else {
                        Copy-Item $backupPath $targetPath -Force
                        Build-AndStageBorgDll | Out-Null
                        Write-Warning "C patch failed 20s smoke test (reverted)."
                        $metaLessons.Add("Cycle $cycle C patch on $relFile REVERTED (failed smoke test): $rationale")
                        Write-Meta "- **C Patch:** REVERTED (failed 20s smoke test)"
                    }
                }
            } else {
                Write-Warning "C patch 'find' block did not match uniquely in $relFile (skipped)."
                Write-Meta "- **C Patch:** SKIPPED (find mismatch in ``$relFile``)"
            }
        } else {
            Write-Warning "Invalid C patch target '$relFile' (skipped)."
            Write-Meta "- **C Patch:** SKIPPED (invalid target ``$relFile``)"
        }
    }

    Write-Meta ""
}

Write-Host "`n=== Meta-Loop Complete! Full review history: $metaHistory ===" -ForegroundColor Green
