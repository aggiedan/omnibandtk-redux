<#
.SYNOPSIS
    Hands-off local Ollama evolution loop for LDLBorg:
    run -> digest -> extract code context -> Ollama JSON patch -> compile gate -> benchmark -> keep or auto-revert.
.EXAMPLE
    .\scripts\borg-evolve.ps1 -Iterations 5 -Seconds 30
    .\scripts\borg-evolve.ps1 -Iterations 10 -Seconds 45 -Scope "prf" -Model "qwen2.5-coder:14b"
    .\scripts\borg-evolve.ps1 -Iterations 5 -Seconds 30 -Scope "both" -Savefile "Dan"
#>
param(
    [int]$Iterations = 5,

    [int]$MaxMinutes = 0,

    [int]$Seconds = 30,

    [string]$Variant = "AngbandTk",

    [string]$Borg = "ldl293",

    [string]$Savefile = "Dan",

    [ValidateSet("prf", "c", "both")]
    [string]$Scope = "prf",

    [string]$Model = "",

    [string]$OllamaUrl = "http://127.0.0.1:11434",

    [bool]$Detach = $false,

    [bool]$ContinueSave = $true,

    [int]$TimeoutBuffer = 25
)

$ErrorActionPreference = "Stop"
$RepoRoot   = Split-Path -Parent $PSScriptRoot
$InstallOut = Join-Path $RepoRoot "install-out"
$BuildOut   = Join-Path $RepoRoot "build-out"
$BorgDir    = Join-Path $RepoRoot "variant\$Variant\borg\$Borg"
$LoopScript = Join-Path $PSScriptRoot "borg-loop.ps1"

if (-not (Test-Path $BorgDir)) {
    throw "Borg directory not found: $BorgDir"
}

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
$cmakeExe = if ($cmake) { $cmake.Source } else { "C:\msys64\mingw32\bin\cmake.exe" }
if (-not (Test-Path $cmakeExe)) {
    throw "cmake not found on PATH or at $cmakeExe"
}

# Resolve Ollama model upfront
if ([string]::IsNullOrWhiteSpace($Model)) {
    $tagsResp = Invoke-RestMethod -Uri "$OllamaUrl/api/tags" -Method Get -TimeoutSec 10
    if (-not $tagsResp.models -or $tagsResp.models.Count -eq 0) {
        throw "No local Ollama models found at $OllamaUrl/api/tags"
    }
    $Model = $tagsResp.models[0].name
}

$sessionStamp = Get-Date -Format "yyyyMMdd-HHmmss"
$sessionDir   = Join-Path $RepoRoot "borg-runs\evolve-$sessionStamp"
New-Item -ItemType Directory -Force -Path $sessionDir | Out-Null
$historyFile  = Join-Path $sessionDir "evolve-history.md"

function Write-History([string]$text) {
    Add-Content -Path $historyFile -Value $text -Encoding UTF8
}

function Get-RunMetrics([string]$runDir) {
    $sumPath = Join-Path $runDir "summary.json"
    $logPath = Join-Path $runDir "borg.log"
    $anaPath = Join-Path $runDir "analysis.md"
    $errPath = Join-Path $runDir "errors.txt"

    $m = [PSCustomObject]@{
        RunDir       = $runDir
        HasSummary   = $false
        HasErrors    = $false
        ErrorsText   = ""
        DiedFrom     = ""
        Alive        = $false
        TurnsElapsed = 0
        Exp          = 0
        Gold         = 0
        CLvl         = 0
        DLvl         = 0
        MaxDLvl      = 0
        LoopCount    = 0
        MaxLoopLen   = 0
        Score        = -1000000
        AnalysisText = ""
    }

    if (Test-Path $anaPath) {
        $m.AnalysisText = Get-Content $anaPath -Raw
    }
    if (Test-Path $errPath) {
        $et = (Get-Content $errPath -Raw).Trim()
        if (-not [string]::IsNullOrWhiteSpace($et)) {
            $m.HasErrors = $true
            $m.ErrorsText = $et
        }
    }

    if (Test-Path $logPath) {
        $prev = ""
        $runLen = 0
        foreach ($line in (Get-Content $logPath)) {
            if (-not $line.StartsWith("# ")) { continue }
            if ($line -eq "# Flushing keypress buffer") { continue }
            if ($line -match "^# (MISS_BY|HIT_BY|HIT|MISS|DIED|SPELL_|Matched|There is|Tracking|Forgetting|Creating|Waiting for |Flowing toward )") { continue }
            if ($line -eq $prev) {
                $runLen++
            } else {
                if ($runLen -ge 8) {
                    $m.LoopCount++
                    if ($runLen -gt $m.MaxLoopLen) { $m.MaxLoopLen = $runLen }
                }
                $prev = $line
                $runLen = 1
            }
        }
        if ($runLen -ge 8) {
            $m.LoopCount++
            if ($runLen -gt $m.MaxLoopLen) { $m.MaxLoopLen = $runLen }
        }
    }

    if (Test-Path $sumPath) {
        $s = Get-Content $sumPath -Raw | ConvertFrom-Json
        $m.HasSummary   = $true
        $m.Alive        = [bool]$s.alive
        $m.DiedFrom     = [string]$s.died_from
        $m.TurnsElapsed = [int]$s.turns_elapsed
        $m.Exp          = [long]$s.exp
        $m.Gold         = [long]$s.gold
        $m.CLvl         = [int]$s.clevel
        $m.DLvl         = [int]$s.dlevel
        $m.MaxDLvl      = [int]$s.max_dlevel

        # Composite score: survival first, penalize loops heavily, reward progress
        $score = 0
        if ($m.Alive) { $score += 100000 }
        $score -= ($m.LoopCount * 10000)
        $score -= ($m.MaxLoopLen * 500)
        $score += [Math]::Min($m.TurnsElapsed, 20000)
        $score += ($m.MaxDLvl * 200)
        $score += [int]($m.Exp / 100)
        $m.Score = $score
    }

    return $m
}

function Invoke-SingleBorgRun([bool]$doBuild, [string]$savePath, [bool]$updateOriginal = $false) {
    $before = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^\d{8}-\d{6}$' } | Select-Object -ExpandProperty Name)
    & $LoopScript -Seconds $Seconds -Variant $Variant -Borg $Borg -Savefile $savePath -Detach:$Detach -SaveProgress:$true -UpdateSavefile:$updateOriginal -Build:$doBuild -UseOllama:$false -TimeoutBuffer $TimeoutBuffer | Out-Null
    $after = @(Get-ChildItem (Join-Path $RepoRoot "borg-runs") -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^\d{8}-\d{6}$' } | Sort-Object Name -Descending)
    $newest = $after | Where-Object { $before -notcontains $_.Name } | Select-Object -First 1
    if (-not $newest) { $newest = $after | Select-Object -First 1 }
    return (Get-RunMetrics $newest.FullName)
}

function Get-CodeContext([string]$runDir, [string]$editScope, [int]$iterIndex) {
    $sb = New-Object System.Text.StringBuilder

    if ($editScope -eq "prf" -or $editScope -eq "both") {
        $prfPath = Join-Path $BorgDir "borg.prf"
        if (Test-Path $prfPath) {
            $allPrf = [System.IO.File]::ReadAllLines($prfPath, (New-Object System.Text.UTF8Encoding($false)))
            if ($allPrf.Count -le 120) {
                $offset = 0
                $endIdx = [Math]::Max(0, $allPrf.Count - 1)
            } else {
                # Focus on active rule/weight lines (skip long header comment blocks)
                $ruleStarts = @(38, 350, 470, 590, 710, 830, 950, 1065)
                $offset = $ruleStarts[($iterIndex - 1) % $ruleStarts.Count]
                if ($offset -ge $allPrf.Count) { $offset = 0 }
                $endIdx = [Math]::Min($allPrf.Count - 1, $offset + 115)
            }
            [void]$sb.AppendLine("=== FILE: borg.prf (lines $($offset + 1)-$($endIdx + 1)) ===")
            [void]$sb.AppendLine(($allPrf[$offset..$endIdx] -join "`n"))
            [void]$sb.AppendLine("")
        }
    }

    if ($editScope -eq "c" -or $editScope -eq "both") {
        $logPath = Join-Path $runDir "borg.log"
        $snippetsAdded = 0
        $seenFiles = @{}

        if (Test-Path $logPath) {
            # Pick distinctive # note prefixes from the log, rotating offset each iteration
            $allTopNotes = @(Get-Content $logPath |
                Where-Object { $_.StartsWith("# ") -and $_ -notmatch "^# (Flushing|Installing|Removing|Auto-test|Loc:|Matched|There is|There was|Tracking|Forgetting|Creating|HIT|MISS|DIED|SPELL_)" } |
                Group-Object | Sort-Object Count -Descending | Select-Object -First 20)

            $cFiles = Get-ChildItem (Join-Path $BorgDir "src") -Filter "borg*.c"
            if ($allTopNotes.Count -gt 0) {
                $rot = ($iterIndex - 1) % $allTopNotes.Count
                $rotatedNotes = @($allTopNotes[$rot..($allTopNotes.Count - 1)]) + $(if ($rot -gt 0) { @($allTopNotes[0..($rot - 1)]) } else { @() })
                foreach ($tn in $rotatedNotes) {
                    if ($snippetsAdded -ge 3) { break }
                    $phrase = $tn.Name.Substring(2)
                    if ($phrase.Length -gt 24) { $phrase = $phrase.Substring(0, 24) }
                    $phrase = ($phrase -split "[':]")[0].Trim()
                    if ($phrase.Length -lt 6) { continue }

                    $hit = Select-String -Path $cFiles -Pattern $phrase -SimpleMatch -ErrorAction SilentlyContinue | Select-Object -First 1
                    if ($hit) {
                        $relName = "src/" + (Split-Path -Leaf $hit.Path)
                        $key = "$relName`:$($hit.LineNumber)"
                        if (-not $seenFiles.ContainsKey($key)) {
                            $seenFiles[$key] = $true
                            $allLines = Get-Content $hit.Path
                            $startIdx = [Math]::Max(0, $hit.LineNumber - 25)
                            $endIdx   = [Math]::Min($allLines.Count - 1, $hit.LineNumber + 30)
                            [void]$sb.AppendLine("=== FILE: $relName (lines $($startIdx + 1)-$($endIdx + 1)) ===")
                            [void]$sb.AppendLine(($allLines[$startIdx..$endIdx] -join "`n"))
                            [void]$sb.AppendLine("")
                            $snippetsAdded++
                        }
                    }
                }
            }
        }
    }

    return $sb.ToString()
}

function Build-AndStageBorg() {
    $borgTarget = if ($Borg -eq "apw292") { "borg" } else { "borg_$Borg" }
    $output = & $cmakeExe --build --preset mingw32 --target $borgTarget 2>&1
    $ok = ($LASTEXITCODE -eq 0)
    if ($ok) {
        $dstDir = Join-Path $InstallOut "variant\$Variant\borg\$Borg"
        Copy-Item (Join-Path $BuildOut "variant\$Variant\borg\$Borg\borg.dll") (Join-Path $dstDir "borg.dll") -Force
        Copy-Item (Join-Path $BorgDir "borg.prf") (Join-Path $dstDir "borg.prf") -Force
    }
    return [PSCustomObject]@{
        Success = $ok
        Output  = ($output -join "`n")
    }
}

Write-History "# LDLBorg Autonomous Evolution Session ($sessionStamp)"
Write-History ""
Write-History "- **Variant:** ``$Variant`` | **Borg:** ``$Borg`` | **Scope:** ``$Scope``"
Write-History "- **Model:** ``$Model`` | **Iterations:** $Iterations | **Seconds/Run:** $Seconds | **Savefile:** ``$Savefile``"
Write-History ""

Write-Host "=== LDLBorg Autonomous Evolution ($Iterations iterations, ${Seconds}s/run, model=$Model, scope=$Scope) ===" -ForegroundColor Yellow
Write-Host "Session log: $historyFile" -ForegroundColor DarkGray

$origSavePath = if (Test-Path $Savefile) {
    (Resolve-Path $Savefile).Path
} else {
    Join-Path $InstallOut "variant\$Variant\lib\save\$Savefile"
}
$sessionDeadline = if ($MaxMinutes -gt 0) { (Get-Date).AddMinutes($MaxMinutes) } else { $null }
$maxIters = if ($MaxMinutes -gt 0 -and $Iterations -eq 5) { 9999 } else { $Iterations }

Write-Host "`n[Baseline] Running initial build + benchmark..." -ForegroundColor Cyan
$activeSave = $origSavePath
$best = Invoke-SingleBorgRun -doBuild:$true -savePath $activeSave -updateOriginal:$ContinueSave
if (-not $best.HasSummary) {
    throw "Baseline run failed to produce summary.json (runDir=$($best.RunDir)). Aborting evolution."
}
if ($ContinueSave -and $best.Alive -and (Test-Path (Join-Path $best.RunDir "test_save"))) {
    $activeSave = Join-Path $best.RunDir "test_save"
}

Write-Host ("Baseline: Alive={0} Turns=+{1} Exp={2} DLvl={3} Loops={4} Score={5}" -f $best.Alive, $best.TurnsElapsed, $best.Exp, $best.DLvl, $best.LoopCount, $best.Score) -ForegroundColor Green
Write-History "## Baseline"
Write-History ("- Run: ``{0}`` | Alive: {1} | Turns: +{2} | Exp: {3} | DLvl: {4} | Loops: {5} | Score: {6}" -f $best.RunDir, $best.Alive, $best.TurnsElapsed, $best.Exp, $best.DLvl, $best.LoopCount, $best.Score)
Write-History ""

$recentFailures = New-Object System.Collections.Generic.List[string]
$postMortems    = New-Object System.Collections.Generic.List[string]
$postMortemFile = Join-Path $sessionDir "postmortems.md"
$deathCounts    = @{}
$triedKeys      = New-Object System.Collections.Generic.List[string]
$triedPatches   = @{}
$consecutiveRejects = 0

for ($iter = 1; $iter -le $maxIters; $iter++) {
    if ($sessionDeadline -and (Get-Date) -ge $sessionDeadline) {
        Write-Host "`nReached MaxMinutes ($MaxMinutes min) time budget. Stopping evolution session." -ForegroundColor Yellow
        break
    }
    $iterDir = Join-Path $sessionDir ("iter-{0:D2}" -f $iter)
    New-Item -ItemType Directory -Force -Path $iterDir | Out-Null
    $iterLabel = if ($sessionDeadline) { "$iter (until $($sessionDeadline.ToString('HH:mm')))" } else { "$iter / $maxIters" }
    Write-Host "`n--- Iteration $iterLabel ---" -ForegroundColor Yellow

    $codeCtx = Get-CodeContext -runDir $best.RunDir -editScope $Scope -iterIndex $iter
    $temp = [Math]::Min(0.75, 0.25 + ($consecutiveRejects * 0.08))

    # If Ollama keeps repeating duplicate patches, explicitly assign a fresh parameter line to tune
    $forcedLineNote = ""
    if ($consecutiveRejects -ge 2 -and ($Scope -eq "prf" -or $Scope -eq "both")) {
        $prfPath = Join-Path $BorgDir "borg.prf"
        if (Test-Path $prfPath) {
            $paramLines = @([System.IO.File]::ReadAllLines($prfPath, (New-Object System.Text.UTF8Encoding($false))) |
                Where-Object { $_ -match '^[A-Za-z0-9_]+\s*=\s*.+$' })
            if ($paramLines.Count -gt 0) {
                $pick = $paramLines[($iter + $consecutiveRejects) % $paramLines.Count]
                $forcedLineNote = "MANDATORY TARGET FOR THIS ITERATION: You MUST edit this exact line in borg.prf (choose a meaningfully different value than before):`n$pick"
            }
        }
    }
    $failNote = if ($recentFailures.Count -gt 0) {
        "Previous failed/reverted attempts to avoid repeating:`n" + (($recentFailures | Select-Object -Last 3) -join "`n")
    } else {
        "None yet."
    }

    $postMortemNote = if ($postMortems.Count -gt 0) {
        "CRITICAL POST-MORTEMS FROM RECENT DEATHS / ERRORS (prioritize preventing these!):`n" + (($postMortems | Select-Object -Last 2) -join "`n---`n")
    } else {
        "No deaths or engine errors recorded in this session."
    }

    $repeatDeathLines = @()
    foreach ($dk in $deathCounts.Keys) {
        if ($deathCounts[$dk] -ge 2) {
            $repeatDeathLines += "- Died $($deathCounts[$dk])x to '$dk'"
        }
    }
    $repeatDeathNote = if ($repeatDeathLines.Count -gt 0) {
        $recentKeysStr = if ($triedKeys.Count -gt 0) { (($triedKeys | Select-Object -Last 6 | Sort-Object -Unique) -join ", ") } else { "none" }
        "REPEATED DEATH PATTERN ALERT (TRY SOMETHING DIFFERENT!):`n" +
        ($repeatDeathLines -join "`n") + "`n" +
        "Parameters already tried recently: $recentKeysStr`n" +
        "ACTION REQUIRED: Previous tweaks did NOT prevent this repeated death. You MUST tune a DIFFERENT parameter (for example: retreat_hp_pct, max_monster_hp_pct, heal_hp_pct, avoid_uniques_below_hp, hp_per_depth, borg_fight_sleeping, or borg_plays_risky) with a meaningful change!"
    } else {
        ""
    }

    $allowedDesc = switch ($Scope) {
        "prf"  { "ONLY 'borg.prf'" }
        "c"    { "ONLY files matching 'src/borg*.c' or 'src/borg*.h'" }
        "both" { "'borg.prf' OR files matching 'src/borg*.c' / 'src/borg*.h'" }
    }

    $prompt = @"
You are tuning LDLBorg (a fork of APWBorg for Angband 2.9.3) by adjusting weights, thresholds, or flags.
Goal: Make ONE small, safe, single-line or few-line weight/threshold tuning change to improve survival, depth progression, combat efficiency, or resource/item valuation.

RULES:
- You may edit $allowedDesc (relative to variant/$Variant/borg/$Borg/).
- In borg.prf, ALWAYS preserve the exact syntax (e.g. a single space after '=' for boolean options, and valid POWER_/REQ_ syntax).
- 'find' MUST be copied CHARACTER-FOR-CHARACTER VERBATIM (1-5 lines) from the FILE CONTEXT below so an exact match succeeds.
- Do NOT edit comments or blank lines; change an actual weight, threshold, or setting value.
- Return ONLY a JSON object with keys: "file", "rationale", "find", "replace".

$failNote

$postMortemNote

$repeatDeathNote

$forcedLineNote

LATEST RUN DIGEST:
$($best.AnalysisText)

FILE CONTEXT:
$codeCtx
"@

    Write-Host "[Iter $iter] Asking Ollama ($Model, temp=$temp) for a targeted patch..." -ForegroundColor Cyan
    $bodyObj = @{
        model   = $Model
        prompt  = $prompt
        format  = "json"
        stream  = $false
        options = @{ temperature = $temp }
    }
    $bodyBytes = [System.Text.Encoding]::UTF8.GetBytes(($bodyObj | ConvertTo-Json -Depth 4))

    $patch = $null
    try {
        try {
            $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bodyBytes -ContentType "application/json; charset=utf-8" -TimeoutSec 240
        } catch {
            # Read Ollama error body for diagnostics; retry once without format="json" on 400
            $errBody = ""
            if ($_.Exception.Response) {
                try {
                    $sr = New-Object System.IO.StreamReader($_.Exception.Response.GetResponseStream())
                    $errBody = $sr.ReadToEnd()
                    $sr.Close()
                } catch {}
            }
            if ($errBody) { Write-Warning "Ollama 1st attempt failed: $errBody" }
            $bodyObj.Remove("format")
            $bodyBytes2 = [System.Text.Encoding]::UTF8.GetBytes(($bodyObj | ConvertTo-Json -Depth 4))
            $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bodyBytes2 -ContentType "application/json; charset=utf-8" -TimeoutSec 240
        }

        $rawText = [string]$resp.response
        Set-Content -Path (Join-Path $iterDir "ollama-raw.json") -Value $rawText -Encoding UTF8
        # Extract JSON object if wrapped in markdown fences or prose
        $jsonText = $rawText.Trim()
        if ($jsonText -match '(?s)\{.*\}') {
            $jsonText = $Matches[0]
        }
        $patch = $jsonText | ConvertFrom-Json
    } catch {
        $errDetail = $_.Exception.Message
        if ($_.Exception.Response) {
            try {
                $sr = New-Object System.IO.StreamReader($_.Exception.Response.GetResponseStream())
                $rb = $sr.ReadToEnd()
                $sr.Close()
                if ($rb) { $errDetail = "$errDetail -- $rb" }
            } catch {}
        }
        $msg = "Iter $iter skipped: Ollama request/JSON parse error ($errDetail)"
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- SKIPPED (Ollama error)"
        Write-History "- $msg"
        Write-History ""
        continue
    }

    $relFile   = [string]$patch.file
    $rationale = [string]$patch.rationale
    $findStr   = [string]$patch.find
    $replStr   = [string]$patch.replace

    # Normalize slashes and validate scope/path safety
    $relFile = $relFile.Trim().Replace("\", "/")
    $validFile = $false
    if ($relFile -notmatch '\.\.' -and -not $relFile.StartsWith("/")) {
        if ($relFile -eq "borg.prf" -and ($Scope -eq "prf" -or $Scope -eq "both")) { $validFile = $true }
        if ($relFile -match '^src/borg[a-zA-Z0-9_]*\.[ch]$' -and ($Scope -eq "c" -or $Scope -eq "both")) { $validFile = $true }
    }

    if (-not $validFile -or [string]::IsNullOrEmpty($findStr) -or ($findStr -eq $replStr)) {
        $consecutiveRejects++
        $msg = "Iter $iter rejected: invalid patch target '$relFile' or empty/no-op find/replace."
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- REJECTED (invalid patch)"
        Write-History "- File: ``$relFile`` | Rationale: $rationale"
        Write-History "- Reason: $msg"
        Write-History ""
        continue
    }

    $patchKey = "$relFile|$findStr|$replStr"
    if ($triedPatches.ContainsKey($patchKey)) {
        $consecutiveRejects++
        $msg = "Iter $iter skipped: duplicate patch already tried on $relFile (propose a DIFFERENT change)."
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- SKIPPED (duplicate patch)"
        Write-History "- File: ``$relFile`` | Rationale: $rationale"
        Write-History ""
        continue
    }
    $editedParamKey = ""
    if ($findStr -match '^\s*([A-Za-z0-9_]+)\s*=') {
        $editedParamKey = $Matches[1]
    }
    if ($repeatDeathLines.Count -gt 0 -and -not [string]::IsNullOrEmpty($editedParamKey) -and $triedKeys.Count -gt 0 -and $triedKeys[$triedKeys.Count - 1] -eq $editedParamKey) {
        $consecutiveRejects++
        $msg = "Iter $iter skipped: parameter '$editedParamKey' was just tried without stopping repeated death -- pick a DIFFERENT parameter."
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- SKIPPED (same parameter during repeated death)"
        Write-History "- File: ``$relFile`` | Key: ``$editedParamKey`` | Rationale: $rationale"
        Write-History ""
        continue
    }
    $triedPatches[$patchKey] = $true
    if (-not [string]::IsNullOrEmpty($editedParamKey)) {
        $triedKeys.Add($editedParamKey)
    }

    $targetPath = Join-Path $BorgDir ($relFile.Replace("/", "\"))
    if (-not (Test-Path $targetPath)) {
        $msg = "Iter $iter rejected: target file does not exist ($targetPath)."
        Write-Warning $msg
        $recentFailures.Add($msg)
        continue
    }

    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    $origContent = [System.IO.File]::ReadAllText($targetPath, $utf8NoBom)
    # Support CRLF/LF matching cleanly
    $findNorm = $findStr.Replace("`r`n", "`n")
    $replNorm = $replStr.Replace("`r`n", "`n")
    $useCrlf  = $origContent.Contains("`r`n")
    $contentNorm = $origContent.Replace("`r`n", "`n")

    $firstIdx = $contentNorm.IndexOf($findNorm, [System.StringComparison]::Ordinal)
    if ($firstIdx -lt 0) {
        $msg = "Iter $iter rejected: 'find' block not found verbatim in $relFile."
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- REJECTED (find mismatch)"
        Write-History "- File: ``$relFile`` | Rationale: $rationale"
        Write-History ""
        continue
    }
    $secondIdx = $contentNorm.IndexOf($findNorm, $firstIdx + $findNorm.Length, [System.StringComparison]::Ordinal)
    if ($secondIdx -ge 0) {
        $msg = "Iter $iter rejected: 'find' block matched multiple locations in $relFile."
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- REJECTED (ambiguous find)"
        Write-History "- File: ``$relFile`` | Rationale: $rationale"
        Write-History ""
        continue
    }

    # Backup original file before modifying
    $backupPath = Join-Path $iterDir ("backup_" + (Split-Path -Leaf $targetPath))
    Copy-Item $targetPath $backupPath -Force

    $newNorm = $contentNorm.Substring(0, $firstIdx) + $replNorm + $contentNorm.Substring($firstIdx + $findNorm.Length)
    $newContent = if ($useCrlf) { $newNorm.Replace("`n", "`r`n") } else { $newNorm }
    if (($newContent.Length - $origContent.Length) -gt 4096) {
        $consecutiveRejects++
        $msg = "Iter $iter rejected: patch grew $relFile by more than 4KB."
        Write-Warning $msg
        $recentFailures.Add($msg)
        continue
    }
    [System.IO.File]::WriteAllText($targetPath, $newContent, $utf8NoBom)

    Set-Content -Path (Join-Path $iterDir "patch.txt") -Value "FILE: $relFile`nRATIONALE: $rationale`n--- FIND ---`n$findStr`n--- REPLACE ---`n$replStr`n" -Encoding UTF8
    Write-Host "[Iter $iter] Applied patch to $relFile`: $rationale" -ForegroundColor Cyan

    # Compile gate (for C/H edits) and stage into install-out
    if ($relFile -match '\.[ch]$') {
        Write-Host "[Iter $iter] Compiling borg_$Borg..." -ForegroundColor Cyan
        $buildRes = Build-AndStageBorg
        if (-not $buildRes.Success) {
            Copy-Item $backupPath $targetPath -Force
            Set-Content -Path (Join-Path $iterDir "compile-error.txt") -Value $buildRes.Output -Encoding UTF8
            $shortErr = ($buildRes.Output -split "`n" | Where-Object { $_ -match "error:" } | Select-Object -First 3) -join " | "
            $msg = "Iter $iter compile FAILED on $relFile (reverted): $shortErr"
            Write-Warning $msg
            $recentFailures.Add($msg)
            Write-History "## Iteration $iter -- REVERTED (compile failed)"
            Write-History "- File: ``$relFile`` | Rationale: $rationale"
            Write-History "- Error: ``$shortErr``"
            Write-History ""
            continue
        }
    } else {
        $dstPrf = Join-Path $InstallOut "variant\$Variant\borg\$Borg\borg.prf"
        Copy-Item $targetPath $dstPrf -Force
    }

    # Benchmark gate
    Write-Host "[Iter $iter] Running ${Seconds}s benchmark (save=$(Split-Path -Leaf $activeSave))..." -ForegroundColor Cyan
    $cand = Invoke-SingleBorgRun -doBuild:$false -savePath $activeSave

    $keep = $true
    $verdictReason = "clean run, score $($cand.Score) vs best $($best.Score)"
    if ($cand.HasErrors) {
        $keep = $false
        $verdictReason = "engine/Tcl errors recorded in errors.txt"
    } elseif (-not $cand.HasSummary) {
        $keep = $false
        $verdictReason = "no summary.json (crash or timeout)"
    } elseif ($best.Alive -and -not $cand.Alive) {
        $keep = $false
        $verdictReason = "character died ($($cand.DiedFrom)) at DLvl $($cand.DLvl)"
    } elseif (-not $cand.Alive -and $cand.Score -le $best.Score) {
        $keep = $false
        $verdictReason = "still died ($($cand.DiedFrom)) with no score improvement ($($cand.Score) <= $($best.Score))"
    } elseif ($cand.MaxLoopLen -ge 25 -or $cand.LoopCount -gt 15) {
        $keep = $false
        $verdictReason = "stuck loop detected (loops=$($cand.LoopCount), maxLen=$($cand.MaxLoopLen))"
    } elseif (-not $ContinueSave -and $cand.Score -lt ($best.Score - 2000)) {
        $keep = $false
        $verdictReason = "score regressed ($($cand.Score) vs $($best.Score))"
    }

    # Preserve death / error post-mortems so future iterations learn from mistakes even after rollback
    if ($cand.HasErrors -or -not $cand.HasSummary -or -not $cand.Alive) {
        if (-not $cand.Alive -and -not [string]::IsNullOrWhiteSpace($cand.DiedFrom)) {
            if ($deathCounts.ContainsKey($cand.DiedFrom)) {
                $deathCounts[$cand.DiedFrom]++
            } else {
                $deathCounts[$cand.DiedFrom] = 1
            }
            if ($deathCounts[$cand.DiedFrom] -ge 2) {
                Write-Host "      Repeated death pattern detected: $($deathCounts[$cand.DiedFrom])x '$($cand.DiedFrom)' -- forcing strategy change on next iteration." -ForegroundColor Red
            }
        }
        $pm = New-Object System.Text.StringBuilder
        [void]$pm.AppendLine("### Post-Mortem: Iteration $iter ($verdictReason)")
        [void]$pm.AppendLine("- Patch tested: ``$relFile`` -- $rationale")
        [void]$pm.AppendLine("- Run: ``$($cand.RunDir)`` | Alive: $($cand.Alive) | DiedFrom: ``$($cand.DiedFrom)`` | DLvl: $($cand.DLvl)")
        if ($cand.HasErrors) {
            [void]$pm.AppendLine("- Captured errors.txt:")
            [void]$pm.AppendLine($cand.ErrorsText)
        }
        $candLog = Join-Path $cand.RunDir "borg.log"
        if (Test-Path $candLog) {
            $tail = Get-Content $candLog -Tail 30 -ErrorAction SilentlyContinue
            if ($tail) {
                [void]$pm.AppendLine("- Final 30 lines of borg.log before failure:")
                [void]$pm.AppendLine(($tail -join "`n"))
            }
        }
        $pmText = $pm.ToString()
        $postMortems.Add($pmText)
        Add-Content -Path $postMortemFile -Value "$pmText`n" -Encoding UTF8
        Write-Host "      Recorded post-mortem in $postMortemFile" -ForegroundColor Magenta
    }

    # Always advance character progress on healthy alive runs so the borg explores new areas
    if ($ContinueSave -and $cand.HasSummary -and -not $cand.HasErrors -and $cand.Alive -and $cand.TurnsElapsed -gt 0 -and (Test-Path (Join-Path $cand.RunDir "test_save"))) {
        $activeSave = Join-Path $cand.RunDir "test_save"
        Copy-Item $activeSave $origSavePath -Force
        Write-Host "      Synced progress back to $origSavePath" -ForegroundColor DarkGray
    }

    if ($keep) {
        $consecutiveRejects = 0
        Write-Host ("[Iter $iter] KEPT! Alive={0} Turns=+{1} Exp={2} DLvl={3} Loops={4} Score={5} ({6})" -f $cand.Alive, $cand.TurnsElapsed, $cand.Exp, $cand.DLvl, $cand.LoopCount, $cand.Score, $verdictReason) -ForegroundColor Green
        $best = $cand
        Write-History "## Iteration $iter -- KEPT"
    } else {
        $consecutiveRejects++
        Copy-Item $backupPath $targetPath -Force
        if ($relFile -match '\.[ch]$') {
            Build-AndStageBorg | Out-Null
        } else {
            Copy-Item $targetPath (Join-Path $InstallOut "variant\$Variant\borg\$Borg\borg.prf") -Force
        }
        $msg = "Iter $iter REVERTED ($verdictReason): $relFile -- $rationale"
        Write-Warning $msg
        $recentFailures.Add($msg)
        Write-History "## Iteration $iter -- REVERTED ($verdictReason)"
    }

    Write-History "- File: ``$relFile`` | Rationale: $rationale"
    Write-History ("- Run: ``{0}`` | Alive: {1} | Turns: +{2} | Exp: {3} | DLvl: {4} | Loops: {5} | Score: {6}" -f $cand.RunDir, $cand.Alive, $cand.TurnsElapsed, $cand.Exp, $cand.DLvl, $cand.LoopCount, $cand.Score)
    Write-History ""
}

Write-Host "`n=== Evolution Session Complete ===" -ForegroundColor Yellow
Write-Host ("Final Best: Alive={0} Turns=+{1} Exp={2} DLvl={3} Loops={4} Score={5}" -f $best.Alive, $best.TurnsElapsed, $best.Exp, $best.DLvl, $best.LoopCount, $best.Score) -ForegroundColor Green
Write-Host "Full history: $historyFile" -ForegroundColor Cyan
