<#
.SYNOPSIS
    Directed AI evolution of LDLBorg (inner loop).

    Each iteration:
      1. picks an active directive from scripts/borg-evo/directives.md (weighted, reviewer-biased),
      2. extracts the relevant C functions / borg.prf / borg-birth.txt as context,
      3. asks the local Ollama model for a hypothesis + up to 4 find/replace edits (JSON),
      4. applies them atomically (exact or whitespace-insensitive match), compiles C edits
         (with one LLM repair attempt on compile errors),
      5. runs a PAIRED A/B trial: champion vs candidate, each -Trials times from the SAME
         savefile snapshot, with respawn-on-death enabled,
      6. keeps the candidate only if its mean engine-score gain (run_reward from
         total_points()) beats the champion by -MinGainPct, otherwise reverts,
      7. advances the lineage savefile with the winning side's result and records the
         outcome in the knowledge base so future prompts learn from it.

.EXAMPLE
    .\scripts\borg-evolve.ps1 -Iterations 10 -Seconds 60
    .\scripts\borg-evolve.ps1 -Iterations 5 -Directive D01 -Trials 2
    .\scripts\borg-evolve.ps1 -MaxMinutes 240 -Seconds 90 -Model "qwen2.5-coder:32b" -NumCtx 32768
#>
param(
    [int]$Iterations = 10,
    [int]$MaxMinutes = 0,
    [int]$Seconds = 120,
    [int]$Trials = 1,
    [int]$ConfirmTrials = 1,
    [string]$Variant = "AngbandTk-2.9.3",
    [string]$Borg = "ldl293",
    [string]$Savefile = "Dan",
    [string]$Directive = "",
    [string]$FocusDirective = "",
    [string]$Model = "qwen2.5-coder:14b",
    [string]$OllamaUrl = "http://127.0.0.1:11434",
    [int]$NumCtx = 16384,
    [bool]$Detach = $false,
    [int]$TimeoutBuffer = 25,
    [string]$StateDir = "",
    [string]$SessionDir = "",
    [double]$MinGainPct = 12,
    [double]$DeathPenalty = 0.0,
    [bool]$Respawn = $true,
    [int]$MaxDeaths = 50,
    [int]$RepairAttempts = 3,
    [int]$CodeBudgetLines = 420
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "borg-evo\BorgEvo.ps1")

$P = Get-EvoPaths -RepoRoot $RepoRoot -Variant $Variant -Borg $Borg -StateDir $StateDir
if (-not (Test-Path $P.BorgDir)) { throw "Borg directory not found: $($P.BorgDir)" }
$Model = Resolve-EvoModel $OllamaUrl $Model

if ([string]::IsNullOrWhiteSpace($SessionDir)) {
    $SessionDir = Join-Path $RepoRoot ("borg-runs\evolve-" + (Get-Date -Format "yyyyMMdd-HHmmss"))
}
New-Item -ItemType Directory -Force -Path $SessionDir | Out-Null
$historyFile = Join-Path $SessionDir "evolve-history.md"
function Write-History([string]$t) { Add-Content -Path $historyFile -Value $t -Encoding UTF8 }

# Lineage savefile (the same savefile is reused across deaths/respawns)
$lineageSave = if (Test-Path $Savefile) { (Resolve-Path $Savefile).Path } else { Join-Path $RepoRoot "install-out\variant\$Variant\lib\save\$Savefile" }
if (-not (Test-Path $lineageSave)) { throw "Savefile not found: $lineageSave" }
Copy-Item $lineageSave (Join-Path $SessionDir "lineage-at-start.sav") -Force

Write-History "# LDLBorg Directed Evolution Session ($(Split-Path -Leaf $SessionDir))"
Write-History ""
Write-History "- Model: ``$Model`` (num_ctx $NumCtx) | Seconds/trial: $Seconds | Trials/side: $Trials | MinGain: $MinGainPct% | DeathPenalty: $DeathPenalty"
Write-History "- Lineage savefile: ``$lineageSave`` | Respawn: $Respawn | Ledger: ``$($P.Ledger)``"
Write-History ""

Write-Host "=== LDLBorg Directed Evolution ($Iterations iters, ${Seconds}s x $Trials trials/side, model=$Model) ===" -ForegroundColor Yellow
Write-Host "Session: $SessionDir" -ForegroundColor DarkGray

# ---------------------------------------------------------------------------
# Champion = current source tree, built and cached
# ---------------------------------------------------------------------------
Write-Host "[Init] Building champion borg_$Borg..." -ForegroundColor Cyan
$b = Invoke-EvoBuild $P
if (-not $b.Success) {
    Set-Content -Path (Join-Path $SessionDir "champion-build-error.txt") -Value $b.Output -Encoding UTF8
    throw "Champion build failed -- fix the tree first:`n$($b.Errors)"
}
Save-EvoArtifacts $P $P.ChampionDir
Install-EvoArtifacts $P $P.ChampionDir

$tried = @{}
if (Test-Path $P.Tried) { try { (Get-Content $P.Tried -Raw | ConvertFrom-Json).PSObject.Properties | ForEach-Object { $tried[$_.Name] = $_.Value } } catch {} }
function Save-Tried { Write-EvoText $P.Tried (([PSCustomObject]$tried) | ConvertTo-Json -Depth 3) }

$recentDirs = New-Object System.Collections.Generic.List[string]
$sessionFailures = New-Object System.Collections.Generic.List[string]
$consecFail = 0
$lastWasFormatFail = $false
$lastChamp = $null
$deadline = if ($MaxMinutes -gt 0) { (Get-Date).AddMinutes($MaxMinutes) } else { $null }
$maxIters = if ($MaxMinutes -gt 0) { [Math]::Max($Iterations, 9999) } else { $Iterations }
$kept = 0

function Get-Fitness($m) {
    if (-not $m.Valid) { return $null }
    # Mean engine-score gained per life (prevents farming the +100 depth-1 bonus via rapid deaths)
    $lives = 1.0 + [Math]::Max(0, [int]$m.Deaths)
    return ([double]$m.Reward / $lives) - ($DeathPenalty * [double]$m.LostScore)
}

function Get-Mean($vals) {
    $v = @($vals | Where-Object { $null -ne $_ })
    if ($v.Count -eq 0) { return $null }
    return ($v | Measure-Object -Average).Average
}

$systemPrompt = @"
You are an AI research engineer evolving LDLBorg, an automated player (a "borg") for Angband 2.9.3 written in C
(variant/$Variant/borg/$Borg/src/borg1.c..borg9.c) plus a rule file borg.prf and a birth policy borg-birth.txt.
The ONLY objective is the game engine's own score, total_points() = max_exp + 100*max_depth, accumulated across
every character the borg plays (characters respawn in the same savefile when they die).
Human borg authors thought in rigid threshold cascades; you are encouraged to find better formulations, but every
change must be small enough to compile and be measured in a short A/B trial.
You answer with a single JSON object and nothing else.
"@

for ($iter = 1; $iter -le $maxIters; $iter++) {
    if ($deadline -and (Get-Date) -ge $deadline) { Write-Host "Time budget reached." -ForegroundColor Yellow; break }
    $iterDir = Join-Path $SessionDir ("iter-{0:D3}" -f $iter)
    New-Item -ItemType Directory -Force -Path $iterDir | Out-Null

    # ---- 1. Directive ------------------------------------------------------
    $dirs = @(Get-EvoDirectives $P)
    if ($dirs.Count -eq 0) { throw "No active directives in $($P.Directives)" }
    $st = Get-EvoDirectiveState $P
    $focus = if ($FocusDirective) { $FocusDirective } else { [string]$st.focus }
    $d = Select-EvoDirective $dirs $Directive $focus $recentDirs
    $recentDirs.Add($d.Id)
    $scopes = Get-EvoScopes $d.Scope
    Write-Host "`n--- Iteration $iter : [$($d.Id)] $($d.Title) (scope=$($d.Scope)) ---" -ForegroundColor Yellow

    # ---- 2. Context --------------------------------------------------------
    $ctx = New-Object System.Text.StringBuilder
    $ctxSeed = Get-Random -Maximum 10000
    if ($scopes -contains 'c') {
        $anchors = @($d.Anchors)
        if ($anchors.Count -gt 0) {
            $per = [Math]::Max(80, [Math]::Min(240, [int]($CodeBudgetLines / $anchors.Count)))
            foreach ($a in $anchors) {
                $fc = Get-EvoFunctionContext $P $a $per $ctxSeed
                if ($fc) { [void]$ctx.AppendLine($fc) }
            }
        }
    }
    if ($scopes -contains 'prf') { [void]$ctx.AppendLine((Get-EvoPrfContext $P $ctxSeed)) }
    if ($scopes -contains 'birth') {
        [void]$ctx.AppendLine("=== FILE: borg-birth.txt ===")
        [void]$ctx.AppendLine((Read-EvoText (Join-Path $P.BorgDir 'borg-birth.txt')))
        if (Test-Path $P.RaceClassMd) { [void]$ctx.AppendLine((Read-EvoText $P.RaceClassMd)) }
    }
    $ledger = Read-EvoLedger $P
    $deathDigest = Get-EvoDeathDigest $ledger 10
    $knowledge = Get-EvoKnowledgeDigest $P 25
    $sharedKnowledge = Get-EvoSharedKnowledgeDigest $P 10
    $sharedBlock = if ($sharedKnowledge) {
        "`nSHARED KNOWLEDGE FROM SISTER VARIANTS (adapt concepts to THIS variant's API; never copy raw symbols)`n$sharedKnowledge`n"
    } else { '' }
    $powersBlock = ''
    if (($scopes -contains 'c') -and $P.PowersMd -and (Test-Path $P.PowersMd)) {
        $pm = Read-EvoText $P.PowersMd
        if ($pm) { $powersBlock = "`nEMPIRICALLY PROBED POWERS (observed in-game; call via borg_use_power(name, dir))`n$pm`n" }
    }
    $champLine = if ($lastChamp) {
        "Current character: $($lastChamp.Race) $($lastChamp.Class) clvl $($lastChamp.CLvl), depth $($lastChamp.DLvl) (max $($lastChamp.MaxDLvl)), engine score $($lastChamp.Score). Champion gained $($lastChamp.Reward) score in its last ${Seconds}s trial (deaths $($lastChamp.Deaths), stuck-loops $($lastChamp.Loops))."
    } else { "No champion trial yet this session." }
    $sessFail = if ($sessionFailures.Count -gt 0) { ($sessionFailures | Select-Object -Last 4) -join "`n" } else { "none" }
    $allowedFiles = @()
    if ($scopes -contains 'c') { $allowedFiles += 'src/borg*.c / src/borg*.h' }
    if ($scopes -contains 'prf') { $allowedFiles += 'borg.prf' }
    if ($scopes -contains 'birth') { $allowedFiles += 'borg-birth.txt (not COMBO lines)' }

    $prompt = @"
DIRECTIVE [$($d.Id)] $($d.Title)
$($d.Brief)

STATE
$champLine

RECENT DEATHS IN THE LINEAGE
$deathDigest

KNOWLEDGE BASE (what has been tried; do not repeat failures)
$knowledge
$sharedBlock$powersBlock
FAILED ATTEMPTS THIS SESSION
$sessFail

TASK
Propose ONE coherent experiment that serves the directive and should raise engine score per run.
- You may edit only: $($allowedFiles -join ', ').
- Provide 1 to 4 edits. Each edit's "find" must be copied VERBATIM from FILE CONTEXT below (3-25 lines, unique).
  "replace" is the full new text for that region.
- C MUST compile as strict C89 with gcc:
  * Declare ALL local/loop variables at the start of their `{ ... }` block (NEVER `for (int i = 0; ...)`).
  * Do NOT invent functions, structs, or fields. Use ONLY symbols visible in FILE CONTEXT or this verified LDL293 API:
    - Player globals: `auto_chp`, `auto_mhp`, `auto_csp`, `auto_msp`, `auto_depth`, `auto_max_depth`, `auto_race`, `auto_class`, `avoidance`, `c_y`, `c_x`, `p_ptr->lev`, `p_ptr->exp`, `p_ptr->max_exp`, `p_ptr->depth`, `p_ptr->max_depth`, `total_points()`.
    - Valid `borg_skill[...]` indices: `BI_CLEVEL`, `BI_CDEPTH`, `BI_SPEED`, `BI_HP`, `BI_SP`, `BI_FOOD`, `BI_CUR_LITE`, `BI_ARMOR`, `BI_STR`, `BI_INT`, `BI_WIS`, `BI_DEX`, `BI_CON`, `BI_BLOWS`, `BI_RECALL` (there is NO `BI_CURHP`, `BI_MAXHP`, `BI_MAXDEPTH`, `BI_MAX_EXP`, `BI_ENERGY`, `borg_race`, or `borg_class`).
    - `auto_kill` fields (`auto_kills[1..auto_kills_nxt-1]`): `r_idx`, `known`, `awake` (NOT `asleep`), `confused`, `afraid`, `stunned`, `poisoned`, `x`, `y`, `speed`, `moves` (NOT `energy`), `ranged_attack`, `power` (HP), `level`, `when` (there is NO `avoidance` member on `auto_kill`; `avoidance` is a global).
    - `req_item` fields: `depth`, `item`, `number`. `monster_blow` fields: `method`, `effect`, `d_dice`, `d_side`.
    - Direction offsets: `ddy_ddd[8]`, `ddx_ddd[8]` (NOT `ddir_ddd`). Poison flags: `RBE_POISON` (blow effect), `RF4_BR_POIS`, `RF3_IM_POIS` (there is NO `RF3_POISON`).
    - Helpers: `borg_los(y1, x1, y2, x2)` (NOT `borg_line_los`), `borg_projectable(y1, x1, y2, x2)`, `borg_danger(y, x, c)`, `borg_danger_aux(y, x, c, i)`, `borg_heal(int danger)` (takes 1 int arg!). Note: `borg_eat_food_any`, `borg_surrounded`, and `borg_happy_grid_bold` are `static` in `src/borg6.c` and cannot be called from other `.c` files.
- In borg.prf keep exact syntax ("flag = TRUE" with spaces; existing REQ/POWER/FORMULA grammar).
- Prefer changes whose effect would show up within a ${Seconds}s run.

Return JSON: {"hypothesis": "...", "rationale": "...", "edits": [{"file": "...", "find": "...", "replace": "..."}]}

FILE CONTEXT
$($ctx.ToString())
"@
    Set-Content -Path (Join-Path $iterDir "prompt.txt") -Value $prompt -Encoding UTF8

    $temp = if ($lastWasFormatFail) { 0.20 } else { [Math]::Min(0.50, 0.25 + 0.05 * $consecFail) }
    $lastWasFormatFail = $false
    Write-Host "[Iter $iter] Asking $Model (temp=$temp, prompt ~$([int]($prompt.Length / 1000))k chars)..." -ForegroundColor Cyan
    $plan = $null
    try {
        $raw = Invoke-EvoOllama -OllamaUrl $OllamaUrl -Model $Model -Prompt $prompt -System $systemPrompt -Temperature $temp -NumCtx $NumCtx
        Set-Content -Path (Join-Path $iterDir "llm-response.json") -Value $raw -Encoding UTF8
        $plan = ConvertFrom-EvoLlmJson $raw
    } catch {
        $lastWasFormatFail = $true
        $sessionFailures.Add("[$($d.Id)] model/JSON error: $($_.Exception.Message)")
        Write-Warning "Model error: $($_.Exception.Message)"
        Write-History "## Iter $iter [$($d.Id)] -- SKIPPED (model error)"; Write-History ""
        continue
    }
    $hyp = [string]$plan.hypothesis
    $edits = @($plan.edits)
    $hash = Get-EvoEditsHash $edits
    if ($tried.ContainsKey($hash)) {
        $consecFail++
        $sessionFailures.Add("[$($d.Id)] duplicate of an experiment already tried: $hyp")
        Write-Warning "Duplicate experiment -- skipped."
        Write-History "## Iter $iter [$($d.Id)] -- SKIPPED (duplicate)"; Write-History "- $hyp"; Write-History ""
        continue
    }

    # ---- 3. Apply (+ compile with repair) ---------------------------------
    $applied = Invoke-EvoApplyEdits -P $P -Edits $edits -Scopes $scopes -BackupDir (Join-Path $iterDir "backup") -ContextText ($ctx.ToString())
    if (-not $applied.Ok) {
        $lastWasFormatFail = $true
        $sessionFailures.Add("[$($d.Id)] patch rejected: $($applied.Error)")
        Write-Warning "Patch rejected: $($applied.Error)"
        Write-History "## Iter $iter [$($d.Id)] -- REJECTED (patch)"; Write-History "- $hyp"; Write-History "- $($applied.Error)"; Write-History ""
        continue
    }
    $pendingRevert = $true
    try {
    Set-Content -Path (Join-Path $iterDir "edits.json") -Value ($plan | ConvertTo-Json -Depth 6) -Encoding UTF8
    $touchesC = @($applied.Files | Where-Object { $_ -match '\.[ch]$' }).Count -gt 0

    if ($touchesC) {
        $syn = Test-EvoCEditSyntax $edits $P
        if (-not $syn.Ok) {
            Write-Warning "Pre-compile C check failed:`n$($syn.Errors)"
            $build = [PSCustomObject]@{ Success = $false; Errors = $syn.Errors; Output = '' }
        } else {
            Write-Host "[Iter $iter] Compiling ($($applied.Files -join ', '))..." -ForegroundColor Cyan
            $build = Invoke-EvoBuild $P
        }
        $attempt = 0
        while (-not $build.Success -and $attempt -lt $RepairAttempts) {
            $attempt++
            Write-Warning "Compile failed; asking model for a repair (attempt $attempt/$RepairAttempts)."
            if ($build.Output) { Set-Content -Path (Join-Path $iterDir "compile-error-$attempt.txt") -Value $build.Output -Encoding UTF8 }
            # Capture exact failing code snippets & header symbol hints BEFORE reverting edits
            $errCtx = if ($applied.Ok -and $build.Output) { Get-EvoCompileErrorContext $P $build.Output } else { '' }
            if ($applied.Ok) { Undo-EvoEdits $P $applied }
            $repairPrompt = @"
Your previous edits for directive [$($d.Id)] failed to compile.

HYPOTHESIS: $hyp

YOUR EDITS:
$(($edits | ConvertTo-Json -Depth 5))

COMPILER ERRORS:
$($build.Errors)

$errCtx

REMINDER (strict C89 + real LDL293 symbols):
- Declare all locals at the start of their `{ ... }` block (NEVER `for (int i = ...)`).
- Keep `{` and `}` counts balanced between `find` and `replace` (never leave an extra `}` or missing `{`).
- Real globals: `auto_chp`, `auto_mhp`, `auto_csp`, `auto_msp`, `auto_depth`, `auto_max_depth`, `auto_race`, `auto_class`, `avoidance`, `c_y`, `c_x`, `ddy_ddd`, `ddx_ddd`, `p_ptr->max_exp`, `total_points()`.
- Real `auto_kill` fields: `awake`, `speed`, `moves`, `power`, `level`, `x`, `y`, `r_idx` (NO `asleep`, NO `avoidance`).
- Real helpers: `borg_los(y1,x1,y2,x2)`, `borg_projectable(y1,x1,y2,x2)`, `borg_heal(int danger)`. (`borg_eat_food_any`, `borg_surrounded`, `borg_happy_grid_bold` are `static` in `src/borg6.c`.)

The files have been restored to their ORIGINAL content (the FILE CONTEXT below). Return a corrected, complete edit list
against the ORIGINAL text (copy "find" verbatim from FILE CONTEXT, NOT from the failing snippet above), same JSON shape:
{"hypothesis": "...", "rationale": "...", "edits": [...]}.

FILE CONTEXT
$($ctx.ToString())
"@
            try {
                $raw2 = Invoke-EvoOllama -OllamaUrl $OllamaUrl -Model $Model -Prompt $repairPrompt -System $systemPrompt -Temperature 0.2 -NumCtx $NumCtx
                Set-Content -Path (Join-Path $iterDir "llm-repair-$attempt.json") -Value $raw2 -Encoding UTF8
                $plan2 = ConvertFrom-EvoLlmJson $raw2
                $edits = @($plan2.edits)
                $applied = Invoke-EvoApplyEdits -P $P -Edits $edits -Scopes $scopes -BackupDir (Join-Path $iterDir "backup-r$attempt") -ContextText ($ctx.ToString())
                if (-not $applied.Ok) {
                    $build = [PSCustomObject]@{ Success = $false; Errors = "repair patch rejected: $($applied.Error)"; Output = '' }
                    continue
                }
                $syn2 = Test-EvoCEditSyntax $edits $P
                if (-not $syn2.Ok) {
                    $build = [PSCustomObject]@{ Success = $false; Errors = $syn2.Errors; Output = '' }
                    continue
                }
                $build = Invoke-EvoBuild $P
            } catch {
                $applied = [PSCustomObject]@{ Ok = $false; Files = @(); Backups = @{} }
                $build = [PSCustomObject]@{ Success = $false; Errors = "repair JSON/model error: $($_.Exception.Message)"; Output = '' }
                continue
            }
        }
        if (-not $build.Success) {
            if ($applied.Ok) { Undo-EvoEdits $P $applied }
            $pendingRevert = $false
            $consecFail++
            $tried[$hash] = "compile-fail"; Save-Tried
            $short = (($build.Errors -split "`n") | Select-Object -First 2) -join ' | '
            $sessionFailures.Add("[$($d.Id)] compile failed: $short")
            Add-EvoKnowledge $P "- [$(Get-Date -Format 'yyyy-MM-dd HH:mm')] $($d.Id) COMPILE-FAIL: $hyp -- $short"
            Write-History "## Iter $iter [$($d.Id)] -- REVERTED (compile)"; Write-History "- $hyp"; Write-History "- ``$short``"; Write-History ""
            continue
        }
    }

    # Candidate artifacts = champion + overlays
    if (Test-Path $P.CandidateDir) { Remove-Item $P.CandidateDir -Recurse -Force }
    Copy-Item $P.ChampionDir $P.CandidateDir -Recurse -Force
    if ($touchesC) { Copy-Item $P.BuildDll (Join-Path $P.CandidateDir 'borg.dll') -Force }
    foreach ($f in @('borg.prf', 'borg-birth.txt')) {
        $src = Join-Path $P.BorgDir $f
        if (Test-Path $src) { Copy-Item $src (Join-Path $P.CandidateDir $f) -Force }
    }

    # ---- 4. Paired A/B trials from the same snapshot (with 2nd-stage confirmation) ----
    $snapshot = Join-Path $iterDir "snapshot.sav"
    Copy-Item $lineageSave $snapshot -Force
    $champRuns = @(); $candRuns = @()
    for ($t = 1; $t -le $Trials; $t++) {
        Install-EvoArtifacts $P $P.ChampionDir
        Write-Host "[Iter $iter] Champion trial $t/$Trials (${Seconds}s)..." -ForegroundColor DarkCyan
        $champRuns += Invoke-EvoTrial -P $P -SaveIn $snapshot -RunDir (Join-Path $iterDir "champ-$t") -Seconds $Seconds -Detach $Detach -TimeoutBuffer $TimeoutBuffer -Respawn $Respawn -MaxDeaths $MaxDeaths
        Install-EvoArtifacts $P $P.CandidateDir
        Write-Host "[Iter $iter] Candidate trial $t/$Trials (${Seconds}s)..." -ForegroundColor DarkCyan
        $candRuns += Invoke-EvoTrial -P $P -SaveIn $snapshot -RunDir (Join-Path $iterDir "cand-$t") -Seconds $Seconds -Detach $Detach -TimeoutBuffer $TimeoutBuffer -Respawn $Respawn -MaxDeaths $MaxDeaths
    }
    $champMean = Get-Mean @($champRuns | ForEach-Object { Get-Fitness $_ })
    $candMean  = Get-Mean @($candRuns  | ForEach-Object { Get-Fitness $_ })
    $candInvalid = @($candRuns | Where-Object { -not $_.Valid }).Count

    # Stage 2 confirmation: only run extra paired trials when stage 1 looks like a win
    if ($ConfirmTrials -gt 0 -and $candInvalid -eq 0 -and $null -ne $champMean -and $null -ne $candMean) {
        $m1 = [Math]::Max(1.0, [Math]::Abs($champMean) * $MinGainPct / 100.0)
        if ($candMean -gt ($champMean + $m1)) {
            Write-Host ("[Iter $iter] Stage 1 promising ({0:N0} vs {1:N0}); running {2} confirmation trial(s)..." -f $candMean, $champMean, $ConfirmTrials) -ForegroundColor Cyan
            for ($c = 1; $c -le $ConfirmTrials; $c++) {
                $idx = $Trials + $c
                Install-EvoArtifacts $P $P.ChampionDir
                $champRuns += Invoke-EvoTrial -P $P -SaveIn $snapshot -RunDir (Join-Path $iterDir "champ-$idx") -Seconds $Seconds -Detach $Detach -TimeoutBuffer $TimeoutBuffer -Respawn $Respawn -MaxDeaths $MaxDeaths
                Install-EvoArtifacts $P $P.CandidateDir
                $candRuns  += Invoke-EvoTrial -P $P -SaveIn $snapshot -RunDir (Join-Path $iterDir "cand-$idx")  -Seconds $Seconds -Detach $Detach -TimeoutBuffer $TimeoutBuffer -Respawn $Respawn -MaxDeaths $MaxDeaths
            }
            $champMean = Get-Mean @($champRuns | ForEach-Object { Get-Fitness $_ })
            $candMean  = Get-Mean @($candRuns  | ForEach-Object { Get-Fitness $_ })
            $candInvalid = @($candRuns | Where-Object { -not $_.Valid }).Count
        }
    }

    $accept = $false
    if ($candInvalid -gt 0) {
        $verdict = "candidate crashed / produced engine errors in $candInvalid trial(s)"
    } elseif ($null -eq $champMean) {
        $accept = $true; $verdict = "champion produced no valid trial; candidate valid"
    } else {
        $margin = [Math]::Max(1.0, [Math]::Abs($champMean) * $MinGainPct / 100.0)
        $accept = ($candMean -gt $champMean + $margin)
        $verdict = ("candidate {0:N0} vs champion {1:N0} (needs > +{2:N0})" -f $candMean, $champMean, $margin)
    }

    $validChamp = @($champRuns | Where-Object { $_.Valid })
    if ($validChamp.Count -gt 0) { $lastChamp = $validChamp[0] }

    # ---- 5. Keep or revert -------------------------------------------------
    if ($accept) {
        $pendingRevert = $false
        $kept++; $consecFail = 0
        Remove-Item $P.ChampionDir -Recurse -Force
        Copy-Item $P.CandidateDir $P.ChampionDir -Recurse -Force
        $tried[$hash] = "kept"
        Write-Host "[Iter $iter] KEPT: $verdict" -ForegroundColor Green
        Add-EvoKnowledge $P "- [$(Get-Date -Format 'yyyy-MM-dd HH:mm')] $($d.Id) KEPT ($verdict; files $($applied.Files -join ',')): $hyp"
        Copy-Item (Join-Path $iterDir "edits.json") (Join-Path $P.StateDir ("accepted-{0}-{1}.json" -f (Get-Date -Format 'yyyyMMdd-HHmmss'), $d.Id)) -Force
        $winners = @($candRuns | Where-Object { $_.Valid })
    } else {
        $consecFail++
        Undo-EvoEdits $P $applied
        $pendingRevert = $false
        $tried[$hash] = "reverted"
        Write-Warning "[Iter $iter] REVERTED: $verdict"
        $sessionFailures.Add("[$($d.Id)] no gain ($verdict): $hyp")
        Add-EvoKnowledge $P "- [$(Get-Date -Format 'yyyy-MM-dd HH:mm')] $($d.Id) REVERTED ($verdict): $hyp"
        $winners = $validChamp
    }
    Save-Tried
    Install-EvoArtifacts $P $P.ChampionDir

    # ---- 6. Advance the lineage savefile (pick the run with the most progress) ----
    $adv = $winners | Where-Object { Test-Path $_.Save } | Sort-Object -Property @{Expression='Reward';Descending=$true}, @{Expression='MaxDLvl';Descending=$true}, @{Expression='Turns';Descending=$true} | Select-Object -First 1
    if (-not $adv) { $adv = @($champRuns + $candRuns) | Where-Object { $_.Valid -and (Test-Path $_.Save) } | Select-Object -First 1 }
    if ($adv) {
        Copy-Item $adv.Save $lineageSave -Force
        Write-Host ("      Lineage advanced: {0} {1} clvl {2} depth {3}/{4} score {5} (deaths this trial {6})" -f $adv.Race, $adv.Class, $adv.CLvl, $adv.DLvl, $adv.MaxDLvl, $adv.Score, $adv.Deaths) -ForegroundColor DarkGray
    }

    $row = [ordered]@{
        time = (Get-Date).ToString('s'); session = (Split-Path -Leaf $SessionDir); iter = $iter; directive = $d.Id
        accepted = $accept; champ_mean = $champMean; cand_mean = $candMean; hypothesis = $hyp
        files = @($applied.Files); score = $(if ($adv) { $adv.Score } else { $null }); deaths = (@($champRuns + $candRuns) | Measure-Object -Property Deaths -Sum).Sum
    }
    Add-Content -Path $P.Scoreboard -Value (([PSCustomObject]$row) | ConvertTo-Json -Compress -Depth 4) -Encoding UTF8

    Write-History ("## Iter {0} [{1}] -- {2}" -f $iter, $d.Id, $(if ($accept) { 'KEPT' } else { 'REVERTED' }))
    Write-History "- Hypothesis: $hyp"
    Write-History "- Files: $($applied.Files -join ', ') | $verdict"
    foreach ($r in @($champRuns + $candRuns)) {
        Write-History ("  - {0}: valid={1} reward={2} deaths={3} score={4} clvl={5} depth={6}/{7} loops={8}" -f (Split-Path -Leaf $r.RunDir), $r.Valid, $r.Reward, $r.Deaths, $r.Score, $r.CLvl, $r.DLvl, $r.MaxDLvl, $r.Loops)
    }
    Write-History ""
    } finally {
        if ($pendingRevert -and $applied -and $applied.Ok) {
            Write-Warning "[Iter $iter] Interrupted mid-trial -- reverting unaccepted edits."
            Undo-EvoEdits $P $applied
            Install-EvoArtifacts $P $P.ChampionDir
        }
    }
}

Write-Host "`n=== Evolution session complete: $kept change(s) kept. History: $historyFile ===" -ForegroundColor Green
