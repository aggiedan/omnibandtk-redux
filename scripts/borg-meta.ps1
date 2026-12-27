<#
.SYNOPSIS
    Directed AI evolution of LDLBorg (outer / strategic loop).

    Each cycle:
      1. Learns race/class preferences from the lineage ledger (engine score of every character
         that has lived) and rewrites the AUTO-COMBO block of borg-birth.txt with a UCB bandit.
      2. Runs scripts/borg-evolve.ps1 for -ItersPerCycle paired A/B experiments, focused on the
         directive the reviewer chose last cycle.
      3. Asks the local model to review the cycle as a research lead: distil insights into the
         knowledge base, re-weight directives, optionally add a new directive, refine the
         point-buy birth rules, and pick the next focus.

.EXAMPLE
    .\scripts\borg-meta.ps1 -Cycles 20 -ItersPerCycle 8 -Seconds 60
    .\scripts\borg-meta.ps1 -Cycles 100 -ItersPerCycle 6 -Seconds 90 -Trials 2 -Model "qwen2.5-coder:32b" -NumCtx 32768
#>
param(
    [int]$Cycles = 10,
    [int]$ItersPerCycle = 8,
    [int]$Seconds = 120,
    [int]$Trials = 1,
    [int]$ConfirmTrials = 1,
    [string]$Variant = "AngbandTk-2.9.3",
    [string]$Borg = "ldl293",
    [string]$Savefile = "Dan",
    [string]$Model = "qwen2.5-coder:14b",
    [string]$OllamaUrl = "http://127.0.0.1:11434",
    [int]$NumCtx = 16384,
    [bool]$Detach = $false,
    [int]$TimeoutBuffer = 25,
    [string]$StateDir = "",
    [double]$MinGainPct = 12,
    [double]$DeathPenalty = 0.0,
    [double]$Explore = 0.6,
    [double]$Tau = 0.5,
    [int]$MaxDeaths = 50
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "borg-evo\BorgEvo.ps1")

$P = Get-EvoPaths -RepoRoot $RepoRoot -Variant $Variant -Borg $Borg -StateDir $StateDir
if (-not (Test-Path $P.BorgDir)) { throw "Borg directory not found: $($P.BorgDir)" }
$Model = Resolve-EvoModel $OllamaUrl $Model
$EvolveScript = Join-Path $PSScriptRoot "borg-evolve.ps1"

$metaStamp = Get-Date -Format "yyyyMMdd-HHmmss"
$metaDir = Join-Path $RepoRoot "borg-runs\meta-$metaStamp"
New-Item -ItemType Directory -Force -Path $metaDir | Out-Null
$metaHistory = Join-Path $metaDir "meta-history.md"
function Write-Meta([string]$t) { Add-Content -Path $metaHistory -Value $t -Encoding UTF8 }

Write-Meta "# LDLBorg Directed Evolution -- Meta Loop ($metaStamp)"
Write-Meta ""
Write-Meta "- Model: ``$Model`` (num_ctx $NumCtx) | Cycles: $Cycles x $ItersPerCycle experiments | ${Seconds}s x $Trials trials/side"
Write-Meta "- State: ``$($P.StateDir)`` | Directives: ``$($P.Directives)`` | Knowledge: ``$($P.Knowledge)``"
Write-Meta ""

Write-Host "=== LDLBorg Meta Loop: $Cycles cycles x $ItersPerCycle experiments (model=$Model) ===" -ForegroundColor Yellow
Write-Host "Meta log: $metaHistory" -ForegroundColor DarkGray

$currentSeconds = $Seconds

for ($cycle = 1; $cycle -le $Cycles; $cycle++) {
    $cycleDir = Join-Path $metaDir ("cycle-{0:D3}" -f $cycle)
    New-Item -ItemType Directory -Force -Path $cycleDir | Out-Null
    Write-Host "`n========================================================" -ForegroundColor Yellow
    Write-Host "  META CYCLE $cycle / $Cycles  (${currentSeconds}s/trial)" -ForegroundColor Yellow
    Write-Host "========================================================" -ForegroundColor Yellow

    # ---- 1. Race/class bandit + empirical power digest ----------------------
    $ledger = Read-EvoLedger $P
    $table = Get-EvoComboTable $ledger
    $rcMd = Update-EvoBirthCombos $P $table $Explore $Tau
    $powersMd = Update-EvoPowersDigest $P
    Write-Host "[Meta $cycle] Birth policy updated from $($ledger.Count) ledger records." -ForegroundColor DarkGray

    # ---- 2. Inner evolution cycle -----------------------------------------
    $st = Get-EvoDirectiveState $P
    $sbBefore = if (Test-Path $P.Scoreboard) { @(Get-Content $P.Scoreboard).Count } else { 0 }
    try {
        & $EvolveScript -Iterations $ItersPerCycle -Seconds $currentSeconds -Trials $Trials -ConfirmTrials $ConfirmTrials -Variant $Variant -Borg $Borg `
            -Savefile $Savefile -FocusDirective ([string]$st.focus) -Model $Model -OllamaUrl $OllamaUrl -NumCtx $NumCtx `
            -Detach:$Detach -TimeoutBuffer $TimeoutBuffer -StateDir $P.StateDir -SessionDir $cycleDir `
            -MinGainPct $MinGainPct -DeathPenalty $DeathPenalty -MaxDeaths $MaxDeaths
    } catch {
        Write-Warning "Evolve cycle failed: $($_.Exception.Message)"
        Write-Meta "## Cycle $cycle -- EVOLVE ERROR: $($_.Exception.Message)"; Write-Meta ""
        if ($_.Exception.Message -match 'Champion build failed') { throw }
        continue
    }

    # ---- 3. Strategic review ----------------------------------------------
    $allRows = @()
    if (Test-Path $P.Scoreboard) {
        foreach ($l in (Get-Content $P.Scoreboard)) { try { $allRows += ($l | ConvertFrom-Json) } catch {} }
    }
    $cycleRows = @($allRows | Select-Object -Skip $sbBefore)
    $cycleTxt = if ($cycleRows.Count -gt 0) {
        ($cycleRows | ForEach-Object { "- [$($_.directive)] $(if ($_.accepted) { 'KEPT' } else { 'reverted' }) cand=$([int]$_.cand_mean) champ=$([int]$_.champ_mean) score=$($_.score): $($_.hypothesis)" }) -join "`n"
    } else { "(no completed experiments this cycle -- all were rejected before A/B testing; see knowledge base)" }

    $dirs = @(Get-EvoDirectives $P)
    $dirStats = foreach ($dd in $dirs) {
        $rows = @($allRows | Where-Object { $_.directive -eq $dd.Id })
        $acc = @($rows | Where-Object { $_.accepted }).Count
        "- $($dd.Id) (weight $($dd.Weight), scope $($dd.Scope)) $($dd.Title): $($rows.Count) A/B tests, $acc kept"
    }
    $siblingSummary = Get-EvoSiblingDirectiveSummary $P
    $sharedDigest = Get-EvoSharedKnowledgeDigest $P 12
    $scoreTrend = (@($allRows | Where-Object { $null -ne $_.score } | Select-Object -Last 12 | ForEach-Object { $_.score }) -join ', ')
    $birthText = (Read-EvoText (Join-Path $P.BorgDir 'borg-birth.txt'))
    $birthRules = (($birthText -split "`n") | Where-Object { $_ -match '^(POINT_BASED|GOLD|STATW|BLOW|MIN|COMBO_DEFAULT)' }) -join "`n"

    $reviewPrompt = @"
You are the research lead directing an AI-driven evolution of LDLBorg, an automated Angband 2.9.3 player.
The only objective is engine score (total_points = max_exp + 100*max_depth) accumulated across every character
the borg plays; characters respawn in the same savefile on death, choosing race/class via a learned bandit and
stats via a point-buy optimiser driven by the birth rules below.

THIS CYCLE'S A/B EXPERIMENTS
$cycleTxt

DIRECTIVE PORTFOLIO (lifetime statistics)
$($dirStats -join "`n")

SISTER-VARIANT DIRECTIVE PERFORMANCE (read-only cross-variant signal)
$($siblingSummary.Text)

LINEAGE SCORE TREND (latest characters, oldest first): $scoreTrend

RECENT DEATHS
$(Get-EvoDeathDigest $ledger 15)

RACE/CLASS TABLE
$rcMd

CURRENT BIRTH RULES (borg-birth.txt; STATW = utility per stat_ind of FINAL stat after race+class bonuses,
BLOW = utility per melee blow at clevel 1, MIN = floor on final stat, GOLD = utility per unspent point)
$birthRules

KNOWLEDGE BASE
$(Get-EvoKnowledgeDigest $P 40)

SHARED CROSS-VARIANT KNOWLEDGE (read-only principles from sister variants)
$(if ($sharedDigest) { $sharedDigest } else { '(empty)' })

Decide the next cycle. Think beyond the original human design: which directions are paying off, which are dead
ends, what new angle should be tried? IMPORTANT:
- Short runs favor melee classes (Warriors) early on, while casters (Mages/Priests/Rangers/Paladins) scale better
  at deeper dungeon levels -- do NOT starve C-code survival/depth directives (D01-D05, D07, D09, D11, D12) in favor of
  endless borg.prf or birth-rule tweaks.
- Built-in directives (D01-D13) always keep a minimum weight of 1; custom directives are capped at 3.
Return ONLY JSON with keys:
  "summary": short assessment,
  "insights": array of 1-4 durable lessons (one sentence each) worth remembering for THIS variant,
  "shared_insights": array of 0-2 variant-agnostic strategic principles (plain English, NO C symbol names, NO item IDs) that could help OTHER Angband variants,
  "focus_directive": id of the directive to emphasise next cycle,
  "directive_weights": object mapping directive id -> weight 1..10 (custom Xxx may be 0..10),
  "new_directive": null or {"title": "...", "scope": "c|prf|both|birth", "anchors": ["borg_function", ...], "brief": "..."},
  "birth_rule_edits": array (possibly empty) of {"find": "<exact existing STATW/BLOW/MIN/GOLD line>", "replace": "<new line>"},
  "next_seconds": integer 90..300 (longer runs let characters reach deeper levels and evaluate late-scaling classes)
"@
    Set-Content -Path (Join-Path $cycleDir "review-prompt.txt") -Value $reviewPrompt -Encoding UTF8
    Write-Host "`n[Meta $cycle] Strategic review by $Model..." -ForegroundColor Magenta

    $rev = $null
    try {
        $raw = Invoke-EvoOllama -OllamaUrl $OllamaUrl -Model $Model -Prompt $reviewPrompt -Temperature 0.4 -NumCtx $NumCtx
        Set-Content -Path (Join-Path $cycleDir "review.json") -Value $raw -Encoding UTF8
        $rev = ConvertFrom-EvoLlmJson $raw
    } catch {
        Write-Warning "Review failed: $($_.Exception.Message)"
        Write-Meta "## Cycle $cycle -- review error: $($_.Exception.Message)"; Write-Meta ""
        continue
    }

    $stamp = Get-Date -Format 'yyyy-MM-dd'
    foreach ($ins in @($rev.insights)) {
        if (-not [string]::IsNullOrWhiteSpace([string]$ins)) { Add-EvoKnowledge $P "- [insight $stamp] $([string]$ins)" }
    }
    foreach ($sins in @($rev.shared_insights)) {
        if (-not [string]::IsNullOrWhiteSpace([string]$sins)) { [void](Add-EvoSharedKnowledge $P ([string]$sins)) }
    }

    $st = Get-EvoDirectiveState $P
    $known = @{}; foreach ($dd in (Get-EvoDirectives $P)) { $known[$dd.Id] = $true }
    foreach ($c in @($st.custom)) { if ($c -and $c.Id) { $known[[string]$c.Id] = $true } }
    if ($rev.focus_directive -and $known.ContainsKey([string]$rev.focus_directive)) { $st.focus = [string]$rev.focus_directive }
    if ($rev.directive_weights) {
        $w = @{}
        if ($st.weights) { foreach ($pp in $st.weights.PSObject.Properties) { $w[$pp.Name] = $pp.Value } }
        foreach ($pp in $rev.directive_weights.PSObject.Properties) {
            $v = 0.0
            if ($known.ContainsKey($pp.Name) -and [double]::TryParse([string]$pp.Value, [ref]$v)) {
                # Never let the reviewer zero out built-in directives (D01-D13) so C evolution always stays active
                $minW = if ($pp.Name -match '^D\d+$') { 1.0 } else { 0.0 }
                $w[$pp.Name] = [Math]::Max($minW, [Math]::Min(10, $v))
            }
        }
        # Gentle cross-variant boost: if a directive wins in sister variants and is under-explored locally (<5 trials), bump by +1 (capped at 10)
        foreach ($bid in $siblingSummary.Boosts.Keys) {
            if ($known.ContainsKey($bid)) {
                $localTrials = @($allRows | Where-Object { $_.directive -eq $bid }).Count
                if ($localTrials -lt 5) {
                    $curW = if ($w.ContainsKey($bid)) { [double]$w[$bid] } else { 1.0 }
                    $w[$bid] = [Math]::Min(10.0, [Math]::Round($curW + 1.0, 1))
                }
            }
        }
        $st.weights = [PSCustomObject]$w
    }
    $newDirNote = ''
    if ($rev.new_directive -and $rev.new_directive.title) {
        $custom = @($st.custom | Where-Object { $_ })
        $dup = @($custom | Where-Object { $_.Title -eq [string]$rev.new_directive.title }).Count -gt 0
        if ($custom.Count -lt 3 -and -not $dup) {
            $id = "X{0:D2}" -f ($custom.Count + 1)
            $anchors = @(@($rev.new_directive.anchors) | Where-Object { $_ -and (Get-EvoFunctionContext $P ([string]$_) 20 0) })
            $scope = ([string]$rev.new_directive.scope).ToLower()
            if ($scope -notin @('c', 'prf', 'both', 'birth')) { $scope = 'both' }
            $custom += [PSCustomObject]@{ Id = $id; Title = [string]$rev.new_directive.title; Scope = $scope; Weight = 3; Status = 'active'; Anchors = $anchors; Brief = [string]$rev.new_directive.brief }
            $st.custom = $custom
            $newDirNote = "$id $($rev.new_directive.title)"
            Add-EvoKnowledge $P "- [insight $stamp] New directive $id proposed: $($rev.new_directive.title)"
        }
    }
    Save-EvoDirectiveState $P $st

    $birthNote = ''
    $bEdits = @($rev.birth_rule_edits | Where-Object { $_ -and $_.find -and $_.replace -and ([string]$_.replace -match '^(STATW|BLOW|MIN|GOLD) ') })
    if ($bEdits.Count -gt 0) {
        $edits = @($bEdits | ForEach-Object { [PSCustomObject]@{ file = 'borg-birth.txt'; find = [string]$_.find; replace = [string]$_.replace } })
        $ap = Invoke-EvoApplyEdits -P $P -Edits $edits -Scopes @('birth') -BackupDir (Join-Path $cycleDir "birth-backup") -MaxEdits 12
        $birthNote = if ($ap.Ok) { "applied $($edits.Count) birth rule edit(s)" } else { "birth edits rejected: $($ap.Error)" }
        if ($ap.Ok) { Add-EvoKnowledge $P "- [$(Get-Date -Format 'yyyy-MM-dd HH:mm')] BIRTH rules changed by reviewer: $(($edits | ForEach-Object { $_.replace }) -join ' ; ')" }
    }

    $ns = 0
    if ([int]::TryParse([string]$rev.next_seconds, [ref]$ns) -and $ns -ge 90 -and $ns -le 300) { $currentSeconds = $ns }

    Write-Host "[Meta $cycle] $([string]$rev.summary)" -ForegroundColor Cyan
    Write-Host "[Meta $cycle] focus=$($st.focus) next_seconds=$currentSeconds $newDirNote $birthNote" -ForegroundColor Yellow

    Write-Meta "## Cycle $cycle"
    Write-Meta "- Experiments: $($cycleRows.Count) A/B tested, $(@($cycleRows | Where-Object { $_.accepted }).Count) kept"
    Write-Meta "- Review: $([string]$rev.summary)"
    Write-Meta "- Focus next: $($st.focus) | Seconds next: $currentSeconds"
    if ($newDirNote) { Write-Meta "- New directive: $newDirNote" }
    if ($birthNote) { Write-Meta "- Birth rules: $birthNote" }
    foreach ($ins in @($rev.insights)) { Write-Meta "- Insight: $ins" }
    Write-Meta ""

    # Keep knowledge.md and shared-knowledge.md deduplicated and bounded
    Invoke-EvoCompactKnowledge $P
    Invoke-EvoCompactSharedKnowledge $P

    # Prune bulky raw logs & temp saves from older completed runs (keeps summaries/history)
    $pruned = Invoke-EvoPruneRuns $P -KeepCycles 2 -MinAgeMinutes 30
    if ($pruned.Files -gt 0) {
        Write-Host "[Meta $cycle] Pruned $($pruned.Files) old log/save file(s), freed $($pruned.FreedMB) MB." -ForegroundColor DarkGray
    }
}

Write-Host "`n=== Meta loop complete. History: $metaHistory ===" -ForegroundColor Green
Write-Host "Race/class table: $($P.RaceClassMd)  |  Knowledge: $($P.Knowledge)" -ForegroundColor Green
