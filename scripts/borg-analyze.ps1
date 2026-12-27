<#
.SYNOPSIS
    Deterministic digest + local Ollama LLM analyzer for LDLBorg runs.
.EXAMPLE
    .\scripts\borg-analyze.ps1 -RunDir ".\borg-runs\20261218-103000"
    .\scripts\borg-analyze.ps1 -RunDir ".\borg-runs\20261218-103000" -Model "qwen2.5-coder:14b"
    .\scripts\borg-analyze.ps1 -RunDir ".\borg-runs\20261218-103000" -UseOllama:$false
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$RunDir,

    [string]$Model = "",

    [string]$OllamaUrl = "http://127.0.0.1:11434",

    [bool]$UseOllama = $true,

    [bool]$Quiet = $false
)

$ErrorActionPreference = "Stop"

$logPath = Join-Path $RunDir "borg.log"
$sumPath = Join-Path $RunDir "summary.json"
$errPath = Join-Path $RunDir "errors.txt"
$outPath = Join-Path $RunDir "analysis.md"

$summary = $null
if (Test-Path $sumPath) {
    $summary = Get-Content $sumPath -Raw | ConvertFrom-Json
}

$lines = @()
if (Test-Path $logPath) {
    $lines = Get-Content $logPath
}

$totalLines = $lines.Count
$noteLines = New-Object System.Collections.Generic.List[string]
$msgLines  = New-Object System.Collections.Generic.List[string]
$keyCount  = 0

foreach ($line in $lines) {
    if ($line.StartsWith("# ")) {
        $noteLines.Add($line)
    } elseif ($line.StartsWith("& Msg ")) {
        $msgLines.Add($line)
    } elseif ($line.StartsWith("& Key ")) {
        $keyCount++
    }
}

# Detect consecutive repeated # note sequences (classic stuck-loop signature)
$loops = New-Object System.Collections.Generic.List[object]
$prevNote = ""
$runLen = 0
foreach ($n in $noteLines) {
    # Skip routine flush/combat/tracking messages when measuring action loops
    if ($n -eq "# Flushing keypress buffer") { continue }
    if ($n -match "^# (MISS_BY|HIT_BY|HIT|MISS|DIED|SPELL_|Matched|There is|Tracking|Forgetting|Creating)") { continue }
    if ($n -eq $prevNote) {
        $runLen++
    } else {
        if ($runLen -ge 5) {
            $loops.Add([PSCustomObject]@{ Count = $runLen; Note = $prevNote })
        }
        $prevNote = $n
        $runLen = 1
    }
}
if ($runLen -ge 5) {
    $loops.Add([PSCustomObject]@{ Count = $runLen; Note = $prevNote })
}

$topNotes = $noteLines | Group-Object | Sort-Object Count -Descending | Select-Object -First 15
$topMsgs  = $msgLines  | Group-Object | Sort-Object Count -Descending | Select-Object -First 15
$tailLines = if ($totalLines -gt 60) { $lines[($totalLines - 60)..($totalLines - 1)] } else { $lines }

$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine("# LDLBorg Run Analysis")
[void]$sb.AppendLine("")
[void]$sb.AppendLine("- **Run Directory:** ``$RunDir``")

if ($summary) {
    [void]$sb.AppendLine("- **Borg:** ``$($summary.borg)`` | **Stop Reason:** ``$($summary.stop_reason)`` | **Elapsed:** $($summary.elapsed_seconds)s")
    [void]$sb.AppendLine("- **Character:** $($summary.name) ($($summary.race) $($summary.class)) | **CLvl:** $($summary.clevel) | **DLvl:** $($summary.dlevel) (Max: $($summary.max_dlevel))")
    [void]$sb.AppendLine("- **Turns:** $($summary.turns_start) -> $($summary.turns_end) (**+$($summary.turns_elapsed)**) | **HP:** $($summary.hp)/$($summary.max_hp) | **Gold:** $($summary.gold) | **Exp:** $($summary.exp)")
    [void]$sb.AppendLine("- **Alive:** $($summary.alive) | **Position:** ($($summary.y), $($summary.x)) | **Died From:** ``$($summary.died_from)``")
    if ($null -ne $summary.run_reward) {
        [void]$sb.AppendLine("- **Engine Score:** $($summary.score) (start $($summary.score_start)) | **Run Reward:** $($summary.run_reward) | **Deaths/Respawns:** $($summary.deaths) | **Best Char Score:** $($summary.best_char_score)")
    }
} else {
    [void]$sb.AppendLine("- **Summary:** *(summary.json not found -- process may have crashed or timed out)*")
}

$noteCount = $noteLines.Count
$msgCount  = $msgLines.Count
[void]$sb.AppendLine("- **Log Stats:** $totalLines lines ($noteCount Borg notes, $keyCount keypresses, $msgCount game messages)")
[void]$sb.AppendLine("")

if (Test-Path $errPath) {
    $errContent = (Get-Content $errPath -Raw).Trim()
    if (-not [string]::IsNullOrWhiteSpace($errContent)) {
        [void]$sb.AppendLine("## Engine / Tcl Errors Captured (errors.txt)")
        [void]$sb.AppendLine('```text')
        [void]$sb.AppendLine($errContent)
        [void]$sb.AppendLine('```')
        [void]$sb.AppendLine("")
    }
}

[void]$sb.AppendLine("## Detected Consecutive Loops (>= 5 repeats)")
if ($loops.Count -eq 0) {
    [void]$sb.AppendLine("None detected.")
} else {
    foreach ($l in ($loops | Sort-Object Count -Descending | Select-Object -First 10)) {
        [void]$sb.AppendLine("- **$($l.Count)x** ``$($l.Note)``")
    }
}
[void]$sb.AppendLine("")

[void]$sb.AppendLine("## Top 15 Borg Decisions / Notes")
foreach ($item in $topNotes) {
    [void]$sb.AppendLine("- **$($item.Count)x** ``$($item.Name)``")
}
[void]$sb.AppendLine("")

[void]$sb.AppendLine("## Top 15 Game Messages")
if ($topMsgs.Count -eq 0) {
    [void]$sb.AppendLine("*(none)*")
} else {
    foreach ($item in $topMsgs) {
        [void]$sb.AppendLine("- **$($item.Count)x** ``$($item.Name)``")
    }
}
[void]$sb.AppendLine("")

[void]$sb.AppendLine("## Last 60 Lines of borg.log")
[void]$sb.AppendLine('```text')
foreach ($t in $tailLines) {
    [void]$sb.AppendLine($t)
}
[void]$sb.AppendLine('```')

$digest = $sb.ToString()

if ($UseOllama) {
    try {
        if ([string]::IsNullOrWhiteSpace($Model)) {
            $tagsResp = Invoke-RestMethod -Uri "$OllamaUrl/api/tags" -Method Get -TimeoutSec 5
            if ($tagsResp.models -and $tagsResp.models.Count -gt 0) {
                $Model = $tagsResp.models[0].name
            }
        }

        if (-not [string]::IsNullOrWhiteSpace($Model)) {
            Write-Host "Querying local Ollama ($Model)..." -ForegroundColor Cyan
            $prompt = @"
You are an expert C developer maintaining LDLBorg (a fork of APWBorg for Angband 2.9.3 / OmnibandTk Redux in variant/AngbandTk-2.9.3/borg/ldl293/src/borg1.c..borg9.c and borg.prf).

Analyze the following automated Borg test run digest and provide:
1. **Behavior Summary**: What the Borg accomplished (turns, exploration, combat, shopping, deaths).
2. **Bugs / Loops / Stalls**: Identify any infinite loops, wasted turns, bad decisions, or UI/prompt mismatches.
3. **Likely Source Locations**: Point to the specific borg*.c module(s) or borg.prf rules responsible.
4. **Top 1-3 Concrete Improvements**: Specific, minimal, testable code or borg.prf changes for the next iteration.

Keep the response concise and actionable.

---
$digest
"@
            $body = @{
                model  = $Model
                prompt = $prompt
                stream = $false
            } | ConvertTo-Json -Depth 4
            $bodyBytes = [System.Text.Encoding]::UTF8.GetBytes($body)

            $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bodyBytes -ContentType "application/json; charset=utf-8" -TimeoutSec 180
            [void]$sb.AppendLine("")
            [void]$sb.AppendLine("## Local Ollama Analysis ($Model)")
            [void]$sb.AppendLine("")
            [void]$sb.AppendLine($resp.response)
        } else {
            [void]$sb.AppendLine("")
            [void]$sb.AppendLine("## Local Ollama Analysis")
            [void]$sb.AppendLine("*Skipped: no local models returned by $OllamaUrl/api/tags.*")
        }
    } catch {
        Write-Warning "Ollama analysis skipped ($($_.Exception.Message))"
        [void]$sb.AppendLine("")
        [void]$sb.AppendLine("## Local Ollama Analysis")
        [void]$sb.AppendLine("*Skipped: could not reach Ollama at $OllamaUrl ($($_.Exception.Message)).*")
    }
}

$finalReport = $sb.ToString()
Set-Content -Path $outPath -Value $finalReport -Encoding UTF8
if (-not $Quiet) {
    Write-Host ""
    Write-Host $finalReport
}
Write-Host "Saved analysis report to: $outPath" -ForegroundColor Green
