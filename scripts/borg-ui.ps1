<#
.SYNOPSIS
    GUI launcher for LDLBorg evolution and test scripts (borg-meta, borg-evolve, borg-loop).
    Auto-discovers variants, borgs, savefiles, directives, and local Ollama models.

.EXAMPLE
    .\scripts\borg-ui.ps1
#>
param(
    [switch]$SelfTest
)

$ErrorActionPreference = 'Stop'
$RepoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'borg-evo\BorgEvo.ps1')

$SettingsPath = Join-Path $RepoRoot 'borg-runs\evo-state\ui-settings.json'

# ---------------------------------------------------------------------------
# Discovery helpers
# ---------------------------------------------------------------------------
function Get-UiVariantsAndBorgs {
    $map = [ordered]@{}
    $varRoot = Join-Path $RepoRoot 'variant'
    if (Test-Path $varRoot) {
        foreach ($v in (Get-ChildItem $varRoot -Directory | Sort-Object Name)) {
            $borgRoot = Join-Path $v.FullName 'borg'
            if (-not (Test-Path $borgRoot)) { continue }
            $borgs = @(Get-ChildItem $borgRoot -Directory | Where-Object {
                (Test-Path (Join-Path $_.FullName 'borg.info')) -or (Test-Path (Join-Path $_.FullName 'src'))
            } | Sort-Object Name | ForEach-Object { $_.Name })
            if ($borgs.Count -gt 0) { $map[$v.Name] = $borgs }
        }
    }
    return $map
}

function Get-UiSavefiles([string]$Variant) {
    $dir = Join-Path $RepoRoot "install-out\variant\$Variant\lib\save"
    if (-not (Test-Path $dir)) { return @('Dan') }
    $saves = @(Get-ChildItem $dir -File -ErrorAction SilentlyContinue | Where-Object {
        $_.Extension -notin @('.bkp', '.txt', '.old', '.bak', '.sav') -and $_.Name -ne 'remove.txt'
    } | Sort-Object LastWriteTime -Descending | ForEach-Object { $_.Name })
    if ($saves.Count -eq 0) { return @('Dan') }
    return $saves
}

function Get-UiDirectives {
    $items = New-Object System.Collections.Generic.List[string]
    $items.Add('(Auto - weighted)')
    $dirFile = Join-Path $RepoRoot 'scripts\borg-evo\directives.md'
    if (Test-Path $dirFile) {
        foreach ($line in (Get-Content $dirFile)) {
            if ($line -match '^##\s+([A-Z]\d+)\s*:\s*(.+)$') {
                $items.Add("$($Matches[1]): $($Matches[2].Trim())")
            }
        }
    }
    return @($items)
}

function Get-UiOllamaModels([string]$OllamaUrl) {
    $models = New-Object System.Collections.Generic.List[string]
    try {
        $tags = Invoke-RestMethod -Uri "$($OllamaUrl.TrimEnd('/'))/api/tags" -Method Get -TimeoutSec 2
        if ($tags.models) {
            foreach ($m in ($tags.models | Sort-Object name)) { $models.Add([string]$m.name) }
        }
    } catch {}
    if ($models.Count -eq 0) {
        $models.Add('qwen2.5-coder:14b')
        $models.Add('qwen2.5-coder:32b')
        $models.Add('qwen2.5-coder:7b')
    }
    return @($models)
}

function Format-PsArg([string]$Value) {
    if ($Value -match '[\s"''`\$]') { return "'" + ($Value -replace "'", "''") + "'" }
    return $Value
}

function Build-UiCommand($Cfg) {
    $scriptRel = switch ($Cfg.Mode) {
        'meta'   { '.\scripts\borg-meta.ps1' }
        'evolve' { '.\scripts\borg-evolve.ps1' }
        'loop'   { '.\scripts\borg-loop.ps1' }
        default  { '.\scripts\borg-meta.ps1' }
    }
    $args = New-Object System.Collections.Generic.List[string]
    $args.Add($scriptRel)

    if ($Cfg.Mode -eq 'meta') {
        $args.Add("-Cycles $($Cfg.Cycles)")
        $args.Add("-ItersPerCycle $($Cfg.Iterations)")
        $args.Add("-Seconds $($Cfg.Seconds)")
        $args.Add("-Trials $($Cfg.Trials)")
        $args.Add("-ConfirmTrials $($Cfg.ConfirmTrials)")
        $args.Add("-MinGainPct $($Cfg.MinGainPct)")
        if ([double]$Cfg.DeathPenalty -ne 0.0) { $args.Add("-DeathPenalty $($Cfg.DeathPenalty)") }
        $args.Add("-MaxDeaths $($Cfg.MaxDeaths)")
        $args.Add("-NumCtx $($Cfg.NumCtx)")
        $args.Add("-Model $(Format-PsArg $Cfg.Model)")
        if ($Cfg.OllamaUrl -ne 'http://127.0.0.1:11434') { $args.Add("-OllamaUrl $(Format-PsArg $Cfg.OllamaUrl)") }
        if ($Cfg.Detach) { $args.Add('-Detach:$true') } else { $args.Add('-Detach:$false') }
    } elseif ($Cfg.Mode -eq 'evolve') {
        $args.Add("-Iterations $($Cfg.Iterations)")
        if ([int]$Cfg.MaxMinutes -gt 0) { $args.Add("-MaxMinutes $($Cfg.MaxMinutes)") }
        $args.Add("-Seconds $($Cfg.Seconds)")
        $args.Add("-Trials $($Cfg.Trials)")
        $args.Add("-ConfirmTrials $($Cfg.ConfirmTrials)")
        $args.Add("-MinGainPct $($Cfg.MinGainPct)")
        if ([double]$Cfg.DeathPenalty -ne 0.0) { $args.Add("-DeathPenalty $($Cfg.DeathPenalty)") }
        $args.Add("-RepairAttempts $($Cfg.RepairAttempts)")
        $args.Add("-MaxDeaths $($Cfg.MaxDeaths)")
        $args.Add("-NumCtx $($Cfg.NumCtx)")
        $args.Add("-Model $(Format-PsArg $Cfg.Model)")
        if ($Cfg.Directive -and $Cfg.Directive -match '^([A-Z]\d+):') { $args.Add("-Directive $($Matches[1])") }
        if ($Cfg.OllamaUrl -ne 'http://127.0.0.1:11434') { $args.Add("-OllamaUrl $(Format-PsArg $Cfg.OllamaUrl)") }
        if ($Cfg.Detach) { $args.Add('-Detach:$true') } else { $args.Add('-Detach:$false') }
        if (-not $Cfg.Respawn) { $args.Add('-Respawn:$false') }
    } else {
        $args.Add("-Seconds $($Cfg.Seconds)")
        if ($Cfg.Detach) { $args.Add('-Detach:$true') } else { $args.Add('-Detach:$false') }
        if ($Cfg.Build) { $args.Add('-Build:$true') } else { $args.Add('-Build:$false') }
        if ($Cfg.UseOllama) {
            $args.Add('-UseOllama:$true')
            if ($Cfg.Model) { $args.Add("-Model $(Format-PsArg $Cfg.Model)") }
        } else {
            $args.Add('-UseOllama:$false')
        }
        if ($Cfg.Respawn) { $args.Add('-Respawn:$true'); $args.Add("-MaxDeaths $($Cfg.MaxDeaths)") }
        if ($Cfg.OllamaUrl -ne 'http://127.0.0.1:11434') { $args.Add("-OllamaUrl $(Format-PsArg $Cfg.OllamaUrl)") }
    }

    $args.Add("-Variant $(Format-PsArg $Cfg.Variant)")
    $args.Add("-Borg $(Format-PsArg $Cfg.Borg)")
    $args.Add("-Savefile $(Format-PsArg $Cfg.Savefile)")
    return ($args -join ' ')
}

if ($SelfTest) {
    $vb = Get-UiVariantsAndBorgs
    $dirs = Get-UiDirectives
    $saves = Get-UiSavefiles 'AngbandTk-2.9.3'
    $cmd = Build-UiCommand ([PSCustomObject]@{
        Mode = 'meta'; Variant = 'AngbandTk-2.9.3'; Borg = 'ldl293'; Savefile = 'Dan'
        Model = 'qwen2.5-coder:14b'; OllamaUrl = 'http://127.0.0.1:11434'; NumCtx = 16384
        Cycles = 20; Iterations = 8; MaxMinutes = 0; Seconds = 120; Trials = 1; ConfirmTrials = 1
        MinGainPct = 12; DeathPenalty = 0; RepairAttempts = 3; MaxDeaths = 50
        Directive = '(Auto - weighted)'; Detach = $false; Respawn = $true; Build = $true; UseOllama = $true
    })
    Write-Output "Variants: $(($vb.Keys) -join ', ')"
    Write-Output "AngbandTk-2.9.3 borgs: $(($vb['AngbandTk-2.9.3']) -join ', ')"
    Write-Output "AngbandTk-2.9.3 saves: $($saves -join ', ')"
    Write-Output "Directives count: $($dirs.Count)"
    Write-Output "Sample cmd: $cmd"
    return
}

# ---------------------------------------------------------------------------
# Windows Forms UI
# ---------------------------------------------------------------------------
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()

$vbMap = Get-UiVariantsAndBorgs
$saved = $null
if (Test-Path $SettingsPath) {
    try { $saved = Get-Content $SettingsPath -Raw | ConvertFrom-Json } catch {}
}

$form = New-Object System.Windows.Forms.Form
$form.Text = 'OmnibandTk Borg Evolution Launcher'
$form.Size = New-Object System.Drawing.Size(720, 660)
$form.MinimumSize = New-Object System.Drawing.Size(700, 640)
$form.StartPosition = 'CenterScreen'
$form.Font = New-Object System.Drawing.Font('Segoe UI', 9.5)

$y = 14
function Add-Label([string]$Text, [int]$X, [int]$Y, [int]$W = 125) {
    $l = New-Object System.Windows.Forms.Label
    $l.Text = $Text; $l.Location = New-Object System.Drawing.Point($X, ($Y + 3)); $l.Size = New-Object System.Drawing.Size($W, 22)
    $form.Controls.Add($l); return $l
}
function Add-Combo([int]$X, [int]$Y, [int]$W = 200, [bool]$DropDownList = $true) {
    $c = New-Object System.Windows.Forms.ComboBox
    $c.Location = New-Object System.Drawing.Point($X, $Y); $c.Size = New-Object System.Drawing.Size($W, 25)
    $c.DropDownStyle = if ($DropDownList) { 'DropDownList' } else { 'DropDown' }
    $form.Controls.Add($c); return $c
}
function Add-Num([int]$X, [int]$Y, [decimal]$Min, [decimal]$Max, [decimal]$Val, [int]$Dec = 0, [decimal]$Inc = 1, [int]$W = 90) {
    $n = New-Object System.Windows.Forms.NumericUpDown
    $n.Location = New-Object System.Drawing.Point($X, $Y); $n.Size = New-Object System.Drawing.Size($W, 25)
    $n.Minimum = $Min; $n.Maximum = $Max; $n.DecimalPlaces = $Dec; $n.Increment = $Inc
    $n.Value = [Math]::Max($Min, [Math]::Min($Max, $Val))
    $form.Controls.Add($n); return $n
}
function Add-Check([string]$Text, [int]$X, [int]$Y, [bool]$Checked, [int]$W = 155) {
    $cb = New-Object System.Windows.Forms.CheckBox
    $cb.Text = $Text; $cb.Location = New-Object System.Drawing.Point($X, $Y); $cb.Size = New-Object System.Drawing.Size($W, 24)
    $cb.Checked = $Checked
    $form.Controls.Add($cb); return $cb
}

# ---- Row 1: Presets ----
Add-Label 'Quick Presets:' 16 $y 105 | Out-Null
$btnPreQuick = New-Object System.Windows.Forms.Button
$btnPreQuick.Text = 'Quick Test (30s)'; $btnPreQuick.Location = New-Object System.Drawing.Point(130, ($y - 1)); $btnPreQuick.Size = New-Object System.Drawing.Size(130, 27)
$form.Controls.Add($btnPreQuick)

$btnPreStd = New-Object System.Windows.Forms.Button
$btnPreStd.Text = 'Standard Evo (10x8)'; $btnPreStd.Location = New-Object System.Drawing.Point(270, ($y - 1)); $btnPreStd.Size = New-Object System.Drawing.Size(145, 27)
$form.Controls.Add($btnPreStd)

$btnPreNight = New-Object System.Windows.Forms.Button
$btnPreNight.Text = 'Overnight Meta (100x8)'; $btnPreNight.Location = New-Object System.Drawing.Point(425, ($y - 1)); $btnPreNight.Size = New-Object System.Drawing.Size(165, 27)
$form.Controls.Add($btnPreNight)

# ---- Row 2: Mode ----
$y += 38
Add-Label 'Run Mode:' 16 $y 105 | Out-Null
$cbMode = Add-Combo 130 $y 310 $true
[void]$cbMode.Items.Add('Meta Evolution (borg-meta.ps1)')
[void]$cbMode.Items.Add('Inner Evolution (borg-evolve.ps1)')
[void]$cbMode.Items.Add('Single Test Run (borg-loop.ps1)')
$cbMode.SelectedIndex = 0

# ---- Row 3: Variant / Borg ----
$y += 36
Add-Label 'Variant:' 16 $y 105 | Out-Null
$cbVariant = Add-Combo 130 $y 195 $true
foreach ($k in $vbMap.Keys) { [void]$cbVariant.Items.Add($k) }
if ($cbVariant.Items.Count -eq 0) { [void]$cbVariant.Items.Add('AngbandTk-2.9.3') }

Add-Label 'Borg:' 355 $y 65 | Out-Null
$cbBorg = Add-Combo 425 $y 255 $true

# ---- Row 4: Savefile ----
$y += 36
Add-Label 'Savefile:' 16 $y 105 | Out-Null
$cbSave = Add-Combo 130 $y 455 $false
$btnBrowseSave = New-Object System.Windows.Forms.Button
$btnBrowseSave.Text = 'Browse...'; $btnBrowseSave.Location = New-Object System.Drawing.Point(595, ($y - 1)); $btnBrowseSave.Size = New-Object System.Drawing.Size(85, 27)
$form.Controls.Add($btnBrowseSave)

# ---- Row 5: Ollama Model / Refresh ----
$y += 36
Add-Label 'Ollama Model:' 16 $y 105 | Out-Null
$cbModel = Add-Combo 130 $y 310 $false
$btnRefreshModels = New-Object System.Windows.Forms.Button
$btnRefreshModels.Text = 'Refresh'; $btnRefreshModels.Location = New-Object System.Drawing.Point(450, ($y - 1)); $btnRefreshModels.Size = New-Object System.Drawing.Size(75, 27)
$form.Controls.Add($btnRefreshModels)

Add-Label 'NumCtx:' 535 $y 60 | Out-Null
$cbCtx = Add-Combo 598 $y 82 $false
foreach ($ctxOpt in @('8192', '16384', '32768', '65536')) { [void]$cbCtx.Items.Add($ctxOpt) }
$cbCtx.Text = '16384'

# ---- Row 6: Directive (evolve mode) ----
$y += 36
$lblDir = Add-Label 'Directive:' 16 $y 105
$cbDirective = Add-Combo 130 $y 550 $true
foreach ($d in (Get-UiDirectives)) { [void]$cbDirective.Items.Add($d) }
$cbDirective.SelectedIndex = 0

# ---- Row 7-10: Numeric parameters ----
$y += 40
$lblCycles = Add-Label 'Cycles:' 16 $y 110
$numCycles = Add-Num 130 $y 1 1000 10

$lblIters = Add-Label 'Iters / Cycle:' 250 $y 100
$numIters = Add-Num 355 $y 1 1000 8

$lblSec = Add-Label 'Seconds / Trial:' 475 $y 110
$numSec = Add-Num 590 $y 10 3600 120 0 10

$y += 34
$lblTrials = Add-Label 'Trials / Side:' 16 $y 110
$numTrials = Add-Num 130 $y 1 20 1

$lblConfirm = Add-Label 'Confirm Trials:' 250 $y 100
$numConfirm = Add-Num 355 $y 0 20 1

$lblGain = Add-Label 'Min Gain %:' 475 $y 110
$numGain = Add-Num 590 $y 0 200 12 1 1

$y += 34
$lblRepair = Add-Label 'Repair Attempts:' 16 $y 110
$numRepair = Add-Num 130 $y 0 10 3

$lblMaxDeaths = Add-Label 'Max Deaths:' 250 $y 100
$numMaxDeaths = Add-Num 355 $y 1 500 50

$lblMaxMin = Add-Label 'Max Minutes (0=off):' 475 $y 115
$numMaxMin = Add-Num 590 $y 0 1440 0 0 15

$y += 34
$lblDeathPen = Add-Label 'Death Penalty:' 16 $y 110
$numDeathPen = Add-Num 130 $y 0 10 0 2 0.1

Add-Label 'Ollama URL:' 250 $y 100 | Out-Null
$tbOllama = New-Object System.Windows.Forms.TextBox
$tbOllama.Text = 'http://127.0.0.1:11434'
$tbOllama.Location = New-Object System.Drawing.Point(355, $y); $tbOllama.Size = New-Object System.Drawing.Size(325, 25)
$form.Controls.Add($tbOllama)

# ---- Row 11: Checkboxes ----
$y += 36
$chkDetach   = Add-Check 'Detach (headless)' 130 $y $false 145
$chkRespawn  = Add-Check 'Respawn on death' 285 $y $true 145
$chkBuild    = Add-Check 'Build first (loop)' 440 $y $true 125
$chkOllama   = Add-Check 'Use Ollama (loop)' 570 $y $true 130

# ---- Row 12: Live Command Preview ----
$y += 36
Add-Label 'Command Preview:' 16 $y 150 | Out-Null
$y += 24
$tbPreview = New-Object System.Windows.Forms.TextBox
$tbPreview.Location = New-Object System.Drawing.Point(16, $y)
$tbPreview.Size = New-Object System.Drawing.Size(668, 72)
$tbPreview.Multiline = $true; $tbPreview.ReadOnly = $true; $tbPreview.ScrollBars = 'Vertical'
$tbPreview.Font = New-Object System.Drawing.Font('Consolas', 9)
$tbPreview.BackColor = [System.Drawing.Color]::FromArgb(245, 246, 248)
$form.Controls.Add($tbPreview)

# ---- Row 13: Action Buttons ----
$y += 86
$btnCopy = New-Object System.Windows.Forms.Button
$btnCopy.Text = 'Copy Command'; $btnCopy.Location = New-Object System.Drawing.Point(16, $y); $btnCopy.Size = New-Object System.Drawing.Size(130, 34)
$form.Controls.Add($btnCopy)

$btnLaunch = New-Object System.Windows.Forms.Button
$btnLaunch.Text = 'Launch in Terminal'; $btnLaunch.Location = New-Object System.Drawing.Point(494, $y); $btnLaunch.Size = New-Object System.Drawing.Size(190, 34)
$btnLaunch.Font = New-Object System.Drawing.Font('Segoe UI', 9.5, [System.Drawing.FontStyle]::Bold)
$form.Controls.Add($btnLaunch)

$lblStatus = New-Object System.Windows.Forms.Label
$lblStatus.Text = ''; $lblStatus.Location = New-Object System.Drawing.Point(160, ($y + 8)); $lblStatus.Size = New-Object System.Drawing.Size(320, 22)
$lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
$form.Controls.Add($lblStatus)

# ---------------------------------------------------------------------------
# State sync & event handlers
# ---------------------------------------------------------------------------
$getModeKey = {
    switch ($cbMode.SelectedIndex) {
        0 { 'meta' }
        1 { 'evolve' }
        2 { 'loop' }
        default { 'meta' }
    }
}

$getConfig = {
    [PSCustomObject]@{
        Mode           = (& $getModeKey)
        Variant        = [string]$cbVariant.Text
        Borg           = [string]$cbBorg.Text
        Savefile       = [string]$cbSave.Text
        Model          = [string]$cbModel.Text
        OllamaUrl      = [string]$tbOllama.Text.Trim()
        NumCtx         = [int]($(if ($cbCtx.Text -match '^\d+$') { $cbCtx.Text } else { 16384 }))
        Directive      = [string]$cbDirective.Text
        Cycles         = [int]$numCycles.Value
        Iterations     = [int]$numIters.Value
        Seconds        = [int]$numSec.Value
        Trials         = [int]$numTrials.Value
        ConfirmTrials  = [int]$numConfirm.Value
        MinGainPct     = [double]$numGain.Value
        RepairAttempts = [int]$numRepair.Value
        MaxDeaths      = [int]$numMaxDeaths.Value
        MaxMinutes     = [int]$numMaxMin.Value
        DeathPenalty   = [double]$numDeathPen.Value
        Detach         = [bool]$chkDetach.Checked
        Respawn        = [bool]$chkRespawn.Checked
        Build          = [bool]$chkBuild.Checked
        UseOllama      = [bool]$chkOllama.Checked
    }
}

$updateUi = {
    $m = & $getModeKey
    $isMeta   = ($m -eq 'meta')
    $isEvolve = ($m -eq 'evolve')
    $isLoop   = ($m -eq 'loop')

    $numCycles.Enabled    = $isMeta;   $lblCycles.Enabled   = $isMeta
    $numIters.Enabled     = ($isMeta -or $isEvolve); $lblIters.Enabled = ($isMeta -or $isEvolve)
    $lblIters.Text        = if ($isMeta) { 'Iters / Cycle:' } else { 'Iterations:' }
    $numTrials.Enabled    = ($isMeta -or $isEvolve); $lblTrials.Enabled  = ($isMeta -or $isEvolve)
    $numConfirm.Enabled   = ($isMeta -or $isEvolve); $lblConfirm.Enabled = ($isMeta -or $isEvolve)
    $numGain.Enabled      = ($isMeta -or $isEvolve); $lblGain.Enabled    = ($isMeta -or $isEvolve)
    $numDeathPen.Enabled  = ($isMeta -or $isEvolve); $lblDeathPen.Enabled = ($isMeta -or $isEvolve)
    $cbDirective.Enabled  = $isEvolve; $lblDir.Enabled      = $isEvolve
    $numRepair.Enabled    = $isEvolve; $lblRepair.Enabled   = $isEvolve
    $numMaxMin.Enabled    = $isEvolve; $lblMaxMin.Enabled   = $isEvolve
    $cbCtx.Enabled        = ($isMeta -or $isEvolve)
    $chkRespawn.Enabled   = ($isEvolve -or $isLoop)
    $chkBuild.Enabled     = $isLoop
    $chkOllama.Enabled    = $isLoop

    $tbPreview.Text = Build-UiCommand (& $getConfig)
}

$refreshVariantChildren = {
    $v = [string]$cbVariant.Text
    $prevBorg = [string]$cbBorg.Text
    $cbBorg.Items.Clear()
    if ($vbMap.Contains($v)) {
        foreach ($b in $vbMap[$v]) { [void]$cbBorg.Items.Add($b) }
    }
    if ($cbBorg.Items.Count -gt 0) {
        if ($prevBorg -and $cbBorg.Items.Contains($prevBorg)) { $cbBorg.SelectedItem = $prevBorg }
        elseif ($cbBorg.Items.Contains('ldl293')) { $cbBorg.SelectedItem = 'ldl293' }
        else { $cbBorg.SelectedIndex = 0 }
    }

    $prevSave = [string]$cbSave.Text
    $cbSave.Items.Clear()
    foreach ($s in (Get-UiSavefiles $v)) { [void]$cbSave.Items.Add($s) }
    if ($prevSave -and $cbSave.Items.Contains($prevSave)) { $cbSave.Text = $prevSave }
    elseif ($cbSave.Items.Count -gt 0) { $cbSave.SelectedIndex = 0 }
    & $updateUi
}

$refreshModels = {
    $prev = [string]$cbModel.Text
    $cbModel.Items.Clear()
    foreach ($m in (Get-UiOllamaModels $tbOllama.Text)) { [void]$cbModel.Items.Add($m) }
    if ($prev -and $cbModel.Items.Contains($prev)) { $cbModel.Text = $prev }
    elseif ($cbModel.Items.Contains('qwen2.5-coder:14b')) { $cbModel.Text = 'qwen2.5-coder:14b' }
    elseif ($cbModel.Items.Count -gt 0) { $cbModel.SelectedIndex = 0 }
    & $updateUi
}

# Populate initial values
if ($saved -and $saved.Variant -and $cbVariant.Items.Contains($saved.Variant)) { $cbVariant.SelectedItem = $saved.Variant }
elseif ($cbVariant.Items.Contains('AngbandTk-2.9.3')) { $cbVariant.SelectedItem = 'AngbandTk-2.9.3' }
else { $cbVariant.SelectedIndex = 0 }
& $refreshVariantChildren
& $refreshModels

# Restore saved settings if present
if ($saved) {
    if ($saved.Mode -eq 'evolve') { $cbMode.SelectedIndex = 1 } elseif ($saved.Mode -eq 'loop') { $cbMode.SelectedIndex = 2 } else { $cbMode.SelectedIndex = 0 }
    if ($saved.Borg -and $cbBorg.Items.Contains($saved.Borg)) { $cbBorg.SelectedItem = $saved.Borg }
    if ($saved.Savefile) { $cbSave.Text = [string]$saved.Savefile }
    if ($saved.Model) { $cbModel.Text = [string]$saved.Model }
    if ($saved.OllamaUrl) { $tbOllama.Text = [string]$saved.OllamaUrl }
    if ($saved.NumCtx) { $cbCtx.Text = [string]$saved.NumCtx }
    if ($saved.Directive -and $cbDirective.Items.Contains($saved.Directive)) { $cbDirective.SelectedItem = $saved.Directive }
    try {
        if ($null -ne $saved.Cycles)         { $numCycles.Value    = [decimal]$saved.Cycles }
        if ($null -ne $saved.Iterations)     { $numIters.Value     = [decimal]$saved.Iterations }
        if ($null -ne $saved.Seconds)        { $numSec.Value       = [decimal]$saved.Seconds }
        if ($null -ne $saved.Trials)         { $numTrials.Value    = [decimal]$saved.Trials }
        if ($null -ne $saved.ConfirmTrials)  { $numConfirm.Value   = [decimal]$saved.ConfirmTrials }
        if ($null -ne $saved.MinGainPct)     { $numGain.Value      = [decimal]$saved.MinGainPct }
        if ($null -ne $saved.RepairAttempts) { $numRepair.Value    = [decimal]$saved.RepairAttempts }
        if ($null -ne $saved.MaxDeaths)      { $numMaxDeaths.Value = [decimal]$saved.MaxDeaths }
        if ($null -ne $saved.MaxMinutes)     { $numMaxMin.Value    = [decimal]$saved.MaxMinutes }
        if ($null -ne $saved.DeathPenalty)   { $numDeathPen.Value  = [decimal]$saved.DeathPenalty }
        if ($null -ne $saved.Detach)         { $chkDetach.Checked  = [bool]$saved.Detach }
        if ($null -ne $saved.Respawn)        { $chkRespawn.Checked = [bool]$saved.Respawn }
        if ($null -ne $saved.Build)          { $chkBuild.Checked   = [bool]$saved.Build }
        if ($null -ne $saved.UseOllama)      { $chkOllama.Checked  = [bool]$saved.UseOllama }
    } catch {}
}
& $updateUi

# Wire events
$cbVariant.Add_SelectedIndexChanged($refreshVariantChildren)
$btnRefreshModels.Add_Click({ & $refreshModels; $lblStatus.Text = 'Refreshed Ollama models.' })
$btnBrowseSave.Add_Click({
    $ofd = New-Object System.Windows.Forms.OpenFileDialog
    $initDir = Join-Path $RepoRoot "install-out\variant\$($cbVariant.Text)\lib\save"
    if (Test-Path $initDir) { $ofd.InitialDirectory = $initDir }
    if ($ofd.ShowDialog() -eq 'OK') { $cbSave.Text = $ofd.FileName; & $updateUi }
})

$btnPreQuick.Add_Click({
    $cbMode.SelectedIndex = 2; $numSec.Value = 30; $chkBuild.Checked = $true; $chkOllama.Checked = $true; $chkRespawn.Checked = $false
    & $updateUi; $lblStatus.Text = 'Loaded Quick Test preset.'
})
$btnPreStd.Add_Click({
    $cbMode.SelectedIndex = 0; $numCycles.Value = 10; $numIters.Value = 8; $numSec.Value = 120; $numTrials.Value = 1; $numConfirm.Value = 1
    & $updateUi; $lblStatus.Text = 'Loaded Standard Evo preset.'
})
$btnPreNight.Add_Click({
    $cbMode.SelectedIndex = 0; $numCycles.Value = 100; $numIters.Value = 8; $numSec.Value = 120; $numTrials.Value = 1; $numConfirm.Value = 2
    & $updateUi; $lblStatus.Text = 'Loaded Overnight Meta preset.'
})

foreach ($ctrl in @($cbMode, $cbBorg, $cbDirective)) { $ctrl.Add_SelectedIndexChanged($updateUi) }
foreach ($ctrl in @($cbSave, $cbModel, $cbCtx, $tbOllama)) { $ctrl.Add_TextChanged($updateUi) }
foreach ($ctrl in @($numCycles, $numIters, $numSec, $numTrials, $numConfirm, $numGain, $numRepair, $numMaxDeaths, $numMaxMin, $numDeathPen)) { $ctrl.Add_ValueChanged($updateUi) }
foreach ($ctrl in @($chkDetach, $chkRespawn, $chkBuild, $chkOllama)) { $ctrl.Add_CheckedChanged($updateUi) }

$saveSettings = {
    $dir = Split-Path -Parent $SettingsPath
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
    Write-EvoText $SettingsPath ((& $getConfig) | ConvertTo-Json -Depth 4)
}

$btnCopy.Add_Click({
    & $saveSettings
    [System.Windows.Forms.Clipboard]::SetText($tbPreview.Text)
    $lblStatus.Text = 'Copied command to clipboard.'
})

$btnLaunch.Add_Click({
    & $saveSettings
    $cmd = $tbPreview.Text
    Start-Process powershell.exe -WorkingDirectory $RepoRoot -ArgumentList @('-NoExit', '-ExecutionPolicy', 'Bypass', '-Command', $cmd)
    $lblStatus.Text = 'Launched in a new PowerShell window.'
})

[void]$form.ShowDialog()
