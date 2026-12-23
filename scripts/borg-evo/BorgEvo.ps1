<#
.SYNOPSIS
    Shared helpers for the LDLBorg directed-evolution loop (dot-source this file).
    Used by scripts/borg-evolve.ps1 (inner A/B loop) and scripts/borg-meta.ps1 (reviewer).
#>

Set-StrictMode -Off
$script:Utf8NoBom = New-Object System.Text.UTF8Encoding($false)

# 2.9.3 race / class names (must match p_race.txt / p_class.txt)
$script:EvoRaces   = @('Human','Half-Elf','Elf','Hobbit','Gnome','Dwarf','Half-Orc','Half-Troll','Dunadan','High-Elf')
$script:EvoClasses = @('Warrior','Mage','Priest','Rogue','Ranger','Paladin')

# ---------------------------------------------------------------------------
# Paths / IO
# ---------------------------------------------------------------------------
function Get-EvoPaths([string]$RepoRoot, [string]$Variant, [string]$Borg, [string]$StateDir) {
    if ([string]::IsNullOrWhiteSpace($StateDir)) { $StateDir = Join-Path $RepoRoot 'borg-runs\evo-state' }
    New-Item -ItemType Directory -Force -Path $StateDir | Out-Null
    $p = [ordered]@{
        RepoRoot       = $RepoRoot
        Variant        = $Variant
        Borg           = $Borg
        BorgDir        = Join-Path $RepoRoot "variant\$Variant\borg\$Borg"
        InstallBorgDir = Join-Path $RepoRoot "install-out\variant\$Variant\borg\$Borg"
        BuildDll       = Join-Path $RepoRoot "build-out\variant\$Variant\borg\$Borg\borg.dll"
        StateDir       = $StateDir
        Ledger         = Join-Path $StateDir 'ledger.jsonl'
        ChampionDir    = Join-Path $StateDir 'champion'
        CandidateDir   = Join-Path $StateDir 'candidate'
        DirectiveState = Join-Path $StateDir 'directive-state.json'
        Tried          = Join-Path $StateDir 'tried-patches.json'
        Scoreboard     = Join-Path $StateDir 'scoreboard.jsonl'
        RaceClassMd    = Join-Path $StateDir 'race-class.md'
        Directives     = Join-Path $RepoRoot 'scripts\borg-evo\directives.md'
        Knowledge      = Join-Path $RepoRoot 'scripts\borg-evo\knowledge.md'
        LoopScript     = Join-Path $RepoRoot 'scripts\borg-loop.ps1'
    }
    return [PSCustomObject]$p
}

function Read-EvoText([string]$Path) {
    if (-not (Test-Path $Path)) { return $null }
    return [System.IO.File]::ReadAllText($Path, $script:Utf8NoBom)
}

function Write-EvoText([string]$Path, [string]$Text) {
    [System.IO.File]::WriteAllText($Path, $Text, $script:Utf8NoBom)
}

# Copy a backup over a file AND bump its timestamp so ninja rebuilds it.
function Restore-EvoFile([string]$Backup, [string]$Target) {
    Copy-Item $Backup $Target -Force
    (Get-Item $Target).LastWriteTime = Get-Date
}

function Get-EvoCMake {
    $cmake = Get-Command cmake -ErrorAction SilentlyContinue
    $exe = if ($cmake) { $cmake.Source } else { 'C:\msys64\mingw32\bin\cmake.exe' }
    if (-not (Test-Path $exe)) { throw "cmake not found on PATH or at $exe" }
    return $exe
}

# ---------------------------------------------------------------------------
# Build / stage
# ---------------------------------------------------------------------------
function Invoke-EvoBuild($P) {
    $cmakeExe = Get-EvoCMake
    $target = if ($P.Borg -eq 'apw292') { 'borg' } else { "borg_$($P.Borg)" }
    Push-Location $P.RepoRoot
    try {
        $out = & $cmakeExe --build --preset mingw32 --target $target 2>&1
        $ok = ($LASTEXITCODE -eq 0)
    } finally {
        Pop-Location
    }
    $text = ($out | ForEach-Object { "$_" }) -join "`n"
    $errs = @($text -split "`n" | Where-Object { $_ -match 'error|undefined reference' } | Select-Object -First 8)
    return [PSCustomObject]@{ Success = $ok; Output = $text; Errors = ($errs -join "`n") }
}

# Snapshot the built DLL + data files into an artifact directory (champion/candidate)
function Save-EvoArtifacts($P, [string]$DestDir) {
    New-Item -ItemType Directory -Force -Path $DestDir | Out-Null
    Copy-Item $P.BuildDll (Join-Path $DestDir 'borg.dll') -Force
    foreach ($f in @('borg.prf', 'borg-birth.txt')) {
        $src = Join-Path $P.BorgDir $f
        if (Test-Path $src) { Copy-Item $src (Join-Path $DestDir $f) -Force }
    }
}

# Install an artifact set into install-out so the next game launch uses it
function Install-EvoArtifacts($P, [string]$SrcDir) {
    New-Item -ItemType Directory -Force -Path $P.InstallBorgDir | Out-Null
    foreach ($f in @('borg.dll', 'borg.prf', 'borg-birth.txt')) {
        $src = Join-Path $SrcDir $f
        if (Test-Path $src) { Copy-Item $src (Join-Path $P.InstallBorgDir $f) -Force }
    }
}

# ---------------------------------------------------------------------------
# Ollama
# ---------------------------------------------------------------------------
function Resolve-EvoModel([string]$OllamaUrl, [string]$Model) {
    if (-not [string]::IsNullOrWhiteSpace($Model)) { return $Model }
    $tags = Invoke-RestMethod -Uri "$OllamaUrl/api/tags" -Method Get -TimeoutSec 15
    if (-not $tags.models -or $tags.models.Count -eq 0) { throw "No local Ollama models found at $OllamaUrl/api/tags" }
    return $tags.models[0].name
}

function Get-EvoHttpErrorBody($Err) {
    try {
        if ($Err.Exception.Response) {
            $sr = New-Object System.IO.StreamReader($Err.Exception.Response.GetResponseStream())
            $txt = $sr.ReadToEnd(); $sr.Close()
            if ($txt) { return $txt.Trim() }
        }
    } catch {}
    return ''
}

function Invoke-EvoOllama {
    param(
        [string]$OllamaUrl, [string]$Model, [string]$Prompt, [string]$System = '',
        [double]$Temperature = 0.3, [int]$NumCtx = 16384, [int]$NumPredict = 3072,
        [bool]$Json = $true, [int]$TimeoutSec = 900
    )
    $body = @{
        model   = $Model
        prompt  = $Prompt
        stream  = $false
        options = @{ temperature = $Temperature; num_ctx = $NumCtx; num_predict = $NumPredict }
    }
    if ($System) { $body.system = $System }
    if ($Json) { $body.format = 'json' }
    $bytes = $script:Utf8NoBom.GetBytes(($body | ConvertTo-Json -Depth 6))
    try {
        $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bytes -ContentType 'application/json; charset=utf-8' -TimeoutSec $TimeoutSec
        return [string]$resp.response
    } catch {
        $errBody1 = Get-EvoHttpErrorBody $_
        # Retry once with smaller context (8192) and without format=json on 4xx/5xx (often VRAM/RAM OOM on 16k ctx)
        if ($NumCtx -gt 8192) { $body.options.num_ctx = 8192 }
        if ($body.ContainsKey('format')) { $body.Remove('format') }
        $bytes2 = $script:Utf8NoBom.GetBytes(($body | ConvertTo-Json -Depth 6))
        try {
            $resp = Invoke-RestMethod -Uri "$OllamaUrl/api/generate" -Method Post -Body $bytes2 -ContentType 'application/json; charset=utf-8' -TimeoutSec $TimeoutSec
            return [string]$resp.response
        } catch {
            $errBody2 = Get-EvoHttpErrorBody $_
            $detail = if ($errBody2) { $errBody2 } elseif ($errBody1) { $errBody1 } else { $_.Exception.Message }
            throw "$($_.Exception.Message) -- $detail"
        }
    }
}

function ConvertFrom-EvoLlmJson([string]$Raw) {
    $t = $Raw.Trim()
    $t = $t -replace '^```(json)?', '' -replace '```$', ''
    $s = $t.IndexOf('{'); $e = $t.LastIndexOf('}')
    if ($s -lt 0 -or $e -le $s) { throw 'No JSON object in model output' }
    return ($t.Substring($s, $e - $s + 1) | ConvertFrom-Json)
}

# ---------------------------------------------------------------------------
# Code context
# ---------------------------------------------------------------------------
function Get-EvoFunctionContext($P, [string]$Name, [int]$MaxLines = 160, [int]$Seed = 0) {
    $srcDir = Join-Path $P.BorgDir 'src'
    $pattern = '^\s*(static\s+)?[A-Za-z_][A-Za-z0-9_\s\*]*\b' + [regex]::Escape($Name) + '\s*\('
    foreach ($f in (Get-ChildItem $srcDir -Filter 'borg*.c')) {
        $lines = [System.IO.File]::ReadAllLines($f.FullName, $script:Utf8NoBom)
        for ($i = 0; $i -lt $lines.Count; $i++) {
            if ($lines[$i] -notmatch $pattern -or $lines[$i] -match ';\s*$') { continue }
            # Brace-match the body (strings/comments stripped crudely)
            $depth = 0; $started = $false; $inComment = $false; $end = -1
            for ($j = $i; $j -lt $lines.Count -and $j -lt $i + 6000; $j++) {
                $l = $lines[$j] -replace '"(\\.|[^"\\])*"', '""' -replace "'(\\.|[^'\\])*'", "''"
                $k = 0
                while ($k -lt $l.Length) {
                    if ($inComment) {
                        $c = $l.IndexOf('*/', $k)
                        if ($c -lt 0) { $k = $l.Length } else { $inComment = $false; $k = $c + 2 }
                        continue
                    }
                    $two = if ($k + 1 -lt $l.Length) { $l.Substring($k, 2) } else { '' }
                    if ($two -eq '/*') { $inComment = $true; $k += 2; continue }
                    if ($two -eq '//') { break }
                    $ch = $l[$k]
                    if ($ch -eq '{') { $depth++; $started = $true }
                    elseif ($ch -eq '}') { $depth--; if ($started -and $depth -eq 0) { $end = $j; break } }
                    $k++
                }
                if ($end -ge 0) { break }
            }
            if ($end -lt 0) { $end = [Math]::Min($lines.Count - 1, $i + $MaxLines) }
            $total = $end - $i + 1
            $s = $i; $e = $end; $note = ''
            if ($total -gt $MaxLines) {
                # Rotate a window through long functions so successive iterations see different parts
                $span = $total - $MaxLines
                $off = if ($span -gt 0) { [int](($Seed * [Math]::Max(1, [int]($MaxLines * 0.6))) % ($span + 1)) } else { 0 }
                $s = $i + $off; $e = $s + $MaxLines - 1
                $note = " (window of a $total-line function; other parts shown in other iterations)"
            }
            $hdr = "=== FILE: src/$($f.Name) -- function $Name, lines $($s + 1)-$($e + 1)$note ==="
            return $hdr + "`n" + ($lines[$s..$e] -join "`n") + "`n"
        }
    }
    return $null
}

function Get-EvoPrfContext($P, [int]$Seed = 0, [int]$MaxLines = 140) {
    $prf = Join-Path $P.BorgDir 'borg.prf'
    $lines = [System.IO.File]::ReadAllLines($prf, $script:Utf8NoBom)
    $sb = New-Object System.Text.StringBuilder
    $flags = @($lines | Where-Object { $_ -match '^[a-z_]+\s*=\s' })
    [void]$sb.AppendLine('=== FILE: borg.prf -- flag lines (honoured in automated runs) ===')
    [void]$sb.AppendLine(($flags -join "`n"))
    $active = @()
    for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -match '^(REQ|POWER|FORMULA|CND)') { $active += $i } }
    if ($active.Count -gt 0) {
        $startIdx = $active[[int](($Seed * 97) % $active.Count)]
        $s = [Math]::Max(0, $startIdx - 3); $e = [Math]::Min($lines.Count - 1, $s + $MaxLines)
        [void]$sb.AppendLine("=== FILE: borg.prf -- lines $($s + 1)-$($e + 1) ===")
        [void]$sb.AppendLine(($lines[$s..$e] -join "`n"))
    }
    return $sb.ToString()
}

# ---------------------------------------------------------------------------
# Patch application (exact match, then whitespace-insensitive line match)
# ---------------------------------------------------------------------------
function Find-EvoUnique([string]$Content, [string]$Find, $HintRanges = $null) {
    $allExact = @()
    $pos = 0
    while ($pos -lt $Content.Length) {
        $idx = $Content.IndexOf($Find, $pos, [System.StringComparison]::Ordinal)
        if ($idx -lt 0) { break }
        $allExact += $idx
        $pos = $idx + [Math]::Max(1, $Find.Length)
    }
    if ($allExact.Count -eq 1) { return @{ Start = $allExact[0]; Length = $Find.Length; Error = $null; Fuzzy = $false } }
    if ($allExact.Count -gt 1 -and $HintRanges) {
        $inRange = @()
        foreach ($idx in $allExact) {
            $ln = ($Content.Substring(0, $idx).Split("`n")).Count
            foreach ($hr in $HintRanges) {
                if ($ln -ge $hr.StartLine -and $ln -le $hr.EndLine) { $inRange += $idx; break }
            }
        }
        if ($inRange.Count -eq 1) { return @{ Start = $inRange[0]; Length = $Find.Length; Error = $null; Fuzzy = $false } }
    }
    if ($allExact.Count -gt 1) {
        return @{ Error = 'find text matches more than one location; include more surrounding lines' }
    }
    # Whitespace-insensitive, line-anchored match
    $norm = { param($s) ($s.Trim() -replace '\s+', ' ') }
    $fl = @($Find -split "`n" | ForEach-Object { & $norm $_ })
    while ($fl.Count -gt 0 -and $fl[0] -eq '') { $fl = @($fl | Select-Object -Skip 1) }
    while ($fl.Count -gt 0 -and $fl[$fl.Count - 1] -eq '') { $fl = @($fl | Select-Object -First ($fl.Count - 1)) }
    if ($fl.Count -eq 0) { return @{ Error = 'find text is empty' } }
    $cl = $Content -split "`n"
    $cn = @($cl | ForEach-Object { & $norm $_ })
    $hits = @()
    for ($i = 0; $i -le $cn.Count - $fl.Count; $i++) {
        if ($cn[$i] -ne $fl[0]) { continue }
        $ok = $true
        for ($k = 1; $k -lt $fl.Count; $k++) { if ($cn[$i + $k] -ne $fl[$k]) { $ok = $false; break } }
        if ($ok) { $hits += $i }
    }
    if ($hits.Count -gt 1 -and $HintRanges) {
        $inRange = @()
        foreach ($h in $hits) {
            $ln = $h + 1
            foreach ($hr in $HintRanges) {
                if ($ln -ge $hr.StartLine -and $ln -le $hr.EndLine) { $inRange += $h; break }
            }
        }
        if ($inRange.Count -eq 1) { $hits = $inRange }
    }
    if ($hits.Count -eq 0) { return @{ Error = 'find text not found (copy it verbatim from the FILE CONTEXT)' } }
    if ($hits.Count -gt 1) { return @{ Error = 'find text matches more than one location; include more surrounding lines' } }
    $start = 0
    for ($i = 0; $i -lt $hits[0]; $i++) { $start += $cl[$i].Length + 1 }
    $len = 0
    for ($i = $hits[0]; $i -lt $hits[0] + $fl.Count; $i++) { $len += $cl[$i].Length + 1 }
    $len -= 1
    return @{ Start = $start; Length = $len; Error = $null; Fuzzy = $true }
}

function Resolve-EvoRelPath([string]$Rel, $P) {
    $r = ([string]$Rel).Trim().Replace('\', '/')
    $prefix = "variant/$($P.Variant)/borg/$($P.Borg)/"
    if ($r.StartsWith($prefix)) { $r = $r.Substring($prefix.Length) }
    $r = $r.TrimStart('/')
    if ($r -eq 'src/borg.prf') { $r = 'borg.prf' }
    if ($r -eq 'src/borg-birth.txt') { $r = 'borg-birth.txt' }
    return $r
}

function Test-EvoRelAllowed([string]$Rel, [string[]]$Scopes) {
    if ($Rel -match '\.\.') { return $false }
    if ($Rel -eq 'borg.prf') { return ($Scopes -contains 'prf') }
    if ($Rel -eq 'borg-birth.txt') { return ($Scopes -contains 'birth') }
    if ($Rel -match '^src/borg[a-zA-Z0-9_]*\.[ch]$') { return ($Scopes -contains 'c') }
    return $false
}

# Parse "=== FILE: <rel> ... lines S-E ===" headers from context text into file -> ranges map
function Get-EvoContextRanges([string]$ContextText) {
    $map = @{}
    if ([string]::IsNullOrEmpty($ContextText)) { return $map }
    foreach ($m in [regex]::Matches($ContextText, '=== FILE:\s*([^\s]+).*?lines\s+(\d+)-(\d+)')) {
        $f = $m.Groups[1].Value.Trim()
        if (-not $map.ContainsKey($f)) { $map[$f] = @() }
        $map[$f] += [PSCustomObject]@{ StartLine = [int]$m.Groups[2].Value; EndLine = [int]$m.Groups[3].Value }
    }
    return $map
}

# Apply LLM edits atomically. Returns Ok/Error/Files/Backups.
function Invoke-EvoApplyEdits($P, $Edits, [string[]]$Scopes, [string]$BackupDir, [int]$MaxGrowth = 8000, [int]$MaxEdits = 8, [string]$ContextText = '') {
    $res = [PSCustomObject]@{ Ok = $false; Error = ''; Files = @(); Backups = @{}; Fuzzy = $false }
    $list = @($Edits)
    if ($list.Count -eq 0) { $res.Error = 'no edits supplied'; return $res }
    if ($list.Count -gt $MaxEdits) { $res.Error = "too many edits (max $MaxEdits)"; return $res }

    $hintMap = Get-EvoContextRanges $ContextText
    $newContents = @{}; $eol = @{}
    foreach ($ed in $list) {
        $rel = Resolve-EvoRelPath ([string]$ed.file) $P
        if (-not (Test-EvoRelAllowed $rel $Scopes)) { $res.Error = "file '$rel' not allowed for scope [$($Scopes -join ',')]"; return $res }
        $find = ([string]$ed.find).Replace("`r`n", "`n")
        $repl = ([string]$ed.replace).Replace("`r`n", "`n")
        if ([string]::IsNullOrWhiteSpace($find)) { $res.Error = "empty find in $rel"; return $res }
        if ($find -eq $repl) { $res.Error = "no-op edit in $rel"; return $res }
        if ($rel -eq 'borg-birth.txt' -and ($find -match 'AUTO-COMBO' -or $repl -match 'AUTO-COMBO' -or $find -match '^\s*COMBO ' -or $repl -match '(?m)^\s*COMBO ')) {
            $res.Error = 'COMBO lines / AUTO-COMBO block are owned by the bandit; edit STATW/BLOW/MIN/GOLD instead'; return $res
        }
        $abs = Join-Path $P.BorgDir ($rel.Replace('/', '\'))
        if (-not (Test-Path $abs)) { $res.Error = "file not found: $rel"; return $res }
        if (-not $newContents.ContainsKey($rel)) {
            $orig = Read-EvoText $abs
            $eol[$rel] = $orig.Contains("`r`n")
            $newContents[$rel] = $orig.Replace("`r`n", "`n")
        }
        $hints = if ($hintMap.ContainsKey($rel)) { $hintMap[$rel] } else { $null }
        $m = Find-EvoUnique $newContents[$rel] $find $hints
        # If the model mislabeled the file (e.g. src/borg6.c instead of src/borg8.c),
        # check if 'find' matches uniquely in another allowed file from FILE CONTEXT.
        if ($m.Error -and $m.Error -match 'not found' -and $hintMap.Count -gt 0) {
            $altHits = @()
            foreach ($candRel in @($hintMap.Keys)) {
                if ($candRel -eq $rel -or -not (Test-EvoRelAllowed $candRel $Scopes)) { continue }
                $candAbs = Join-Path $P.BorgDir ($candRel.Replace('/', '\'))
                if (-not (Test-Path $candAbs)) { continue }
                $candTxt = if ($newContents.ContainsKey($candRel)) { $newContents[$candRel] } else { (Read-EvoText $candAbs).Replace("`r`n", "`n") }
                $cm = Find-EvoUnique $candTxt $find $hintMap[$candRel]
                if (-not $cm.Error) { $altHits += [PSCustomObject]@{ Rel = $candRel; Abs = $candAbs; Match = $cm } }
            }
            if ($altHits.Count -eq 1) {
                $rel = $altHits[0].Rel
                $m = $altHits[0].Match
                if (-not $newContents.ContainsKey($rel)) {
                    $orig = Read-EvoText $altHits[0].Abs
                    $eol[$rel] = $orig.Contains("`r`n")
                    $newContents[$rel] = $orig.Replace("`r`n", "`n")
                }
            }
        }
        if ($m.Error) { $res.Error = "${rel}: $($m.Error)"; return $res }
        if ($m.Fuzzy) { $res.Fuzzy = $true }
        $c = $newContents[$rel]
        $newContents[$rel] = $c.Substring(0, $m.Start) + $repl + $c.Substring($m.Start + $m.Length)
    }

    New-Item -ItemType Directory -Force -Path $BackupDir | Out-Null
    foreach ($rel in @($newContents.Keys)) {
        $abs = Join-Path $P.BorgDir ($rel.Replace('/', '\'))
        $origLen = (Get-Item $abs).Length
        $text = $newContents[$rel]
        if ($eol[$rel]) { $text = $text.Replace("`n", "`r`n") }
        if (($text.Length - $origLen) -gt $MaxGrowth) { $res.Error = "$rel grew by more than $MaxGrowth chars"; return $res }
        $newContents[$rel] = $text
    }
    foreach ($rel in @($newContents.Keys)) {
        $abs = Join-Path $P.BorgDir ($rel.Replace('/', '\'))
        $bk = Join-Path $BackupDir (($rel -replace '[\\/]', '_') + '.orig')
        Copy-Item $abs $bk -Force
        $res.Backups[$rel] = $bk
        Write-EvoText $abs $newContents[$rel]
        (Get-Item $abs).LastWriteTime = Get-Date
    }
    $res.Files = @($newContents.Keys)
    $res.Ok = $true
    return $res
}

function Undo-EvoEdits($P, $Applied) {
    foreach ($rel in $Applied.Backups.Keys) {
        Restore-EvoFile $Applied.Backups[$rel] (Join-Path $P.BorgDir ($rel.Replace('/', '\')))
    }
}

function Get-EvoEditsHash($Edits) {
    $txt = ($Edits | ForEach-Object { "$($_.file)|$($_.find)|$($_.replace)" }) -join '##'
    $sha = [System.Security.Cryptography.SHA1]::Create()
    return ([BitConverter]::ToString($sha.ComputeHash($script:Utf8NoBom.GetBytes($txt))) -replace '-', '').Substring(0, 16)
}

# ---------------------------------------------------------------------------
# Directives
# ---------------------------------------------------------------------------
function Get-EvoDirectiveState($P) {
    if (Test-Path $P.DirectiveState) {
        try { return (Get-Content $P.DirectiveState -Raw | ConvertFrom-Json) } catch {}
    }
    return [PSCustomObject]@{ focus = ''; weights = [PSCustomObject]@{}; custom = @(); updated = '' }
}

function Save-EvoDirectiveState($P, $State) {
    $State.updated = (Get-Date).ToString('s')
    Write-EvoText $P.DirectiveState ($State | ConvertTo-Json -Depth 6)
}

function Get-EvoDirectives($P) {
    $list = New-Object System.Collections.Generic.List[object]
    $cur = $null; $field = ''
    foreach ($line in (Get-Content $P.Directives)) {
        if ($line -match '^##\s+([A-Z]\d+)\s*:\s*(.+)$') {
            if ($cur) { $list.Add([PSCustomObject]$cur) }
            $cur = [ordered]@{ Id = $Matches[1]; Title = $Matches[2].Trim(); Scope = 'both'; Weight = 1.0; Status = 'active'; Anchors = @(); Brief = '' }
            $field = ''; continue
        }
        if (-not $cur) { continue }
        if ($line -match '^- (scope|weight|status|anchors|brief):\s*(.*)$') {
            $field = $Matches[1]; $v = $Matches[2].Trim()
            switch ($field) {
                'scope'   { $cur.Scope = $v.ToLower() }
                'weight'  { $w = 0.0; if ([double]::TryParse($v, [ref]$w)) { $cur.Weight = $w } }
                'status'  { $cur.Status = $v.ToLower() }
                'anchors' { $cur.Anchors = @($v -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ }) }
                'brief'   { $cur.Brief = $v }
            }
            continue
        }
        if ($field -eq 'brief' -and $line -match '^\s{2,}\S') { $cur.Brief += ' ' + $line.Trim(); continue }
        if ($line -match '^---' -or $line -match '^#') { $field = '' }
    }
    if ($cur) { $list.Add([PSCustomObject]$cur) }

    # Reviewer-added directives and weight overrides
    $st = Get-EvoDirectiveState $P
    foreach ($c in @($st.custom)) {
        if (-not $c -or -not $c.Id) { continue }
        $list.Add([PSCustomObject]@{ Id = [string]$c.Id; Title = [string]$c.Title; Scope = ([string]$c.Scope).ToLower(); Weight = [double]$c.Weight; Status = ([string]$c.Status).ToLower(); Anchors = @($c.Anchors); Brief = [string]$c.Brief })
    }
    if ($st.weights) {
        foreach ($prop in $st.weights.PSObject.Properties) {
            foreach ($d in $list) { if ($d.Id -eq $prop.Name) { $d.Weight = [double]$prop.Value } }
        }
    }
    return @($list | Where-Object { $_.Status -eq 'active' -and $_.Weight -gt 0 })
}

function Select-EvoDirective($Directives, [string]$ForceId, [string]$FocusId, $Recent) {
    if ($ForceId) {
        $d = $Directives | Where-Object { $_.Id -eq $ForceId } | Select-Object -First 1
        if ($d) { return $d }
    }
    $weights = @()
    foreach ($d in $Directives) {
        $w = [double]$d.Weight
        if ($FocusId -and $d.Id -eq $FocusId) { $w *= 3 }
        $last2 = @($Recent | Select-Object -Last 2)
        if ($last2.Count -eq 2 -and $last2[0] -eq $d.Id -and $last2[1] -eq $d.Id) { $w /= 4 }
        $weights += $w
    }
    $total = ($weights | Measure-Object -Sum).Sum
    $r = (Get-Random -Minimum 0.0 -Maximum 1.0) * $total
    for ($i = 0; $i -lt $Directives.Count; $i++) { $r -= $weights[$i]; if ($r -le 0) { return $Directives[$i] } }
    return $Directives[$Directives.Count - 1]
}

function Get-EvoScopes([string]$Scope) {
    switch ($Scope) {
        'prf'   { return @('prf') }
        'c'     { return @('c') }
        'birth' { return @('birth') }
        'all'   { return @('prf', 'c', 'birth') }
        default { return @('prf', 'c') }
    }
}

# ---------------------------------------------------------------------------
# Knowledge base (auto-deduplicated & self-compacting)
# ---------------------------------------------------------------------------
function Get-EvoKnowledgeKey([string]$Line) {
    $k = $Line.ToLowerInvariant()
    # Strip leading bullet + timestamp / insight tag
    $k = $k -replace '^\s*-\s*\[[^\]]*\]\s*', ''
    # Strip variable numeric metrics inside parentheses (e.g. candidate 89 vs champion 84)
    $k = $k -replace '\([^)]*\)', ''
    # Collapse whitespace & punctuation so near-identical hypotheses match
    $k = $k -replace '[^a-z0-9]+', ' '
    $k = $k.Trim()
    if ($k.Length -gt 90) { $k = $k.Substring(0, 90) }
    return $k
}

function Select-EvoUniqueTail([string[]]$Lines, [int]$MaxItems) {
    $seen = @{}
    $picked = New-Object System.Collections.Generic.List[string]
    for ($i = $Lines.Count - 1; $i -ge 0 -and $picked.Count -lt $MaxItems; $i--) {
        $ln = $Lines[$i]
        $key = Get-EvoKnowledgeKey $ln
        if ([string]::IsNullOrWhiteSpace($key) -or $seen.ContainsKey($key)) { continue }
        $seen[$key] = $true
        $picked.Add($ln)
    }
    $picked.Reverse()
    return @($picked)
}

function Add-EvoKnowledge($P, [string]$Line) {
    if ([string]::IsNullOrWhiteSpace($Line)) { return }
    $key = Get-EvoKnowledgeKey $Line
    if (Test-Path $P.Knowledge) {
        $recent = @(Get-Content $P.Knowledge -Tail 40 -ErrorAction SilentlyContinue)
        foreach ($r in $recent) {
            if ((Get-EvoKnowledgeKey $r) -eq $key) { return }
        }
    }
    Add-Content -Path $P.Knowledge -Value $Line -Encoding UTF8
}

function Invoke-EvoCompactKnowledge($P, [int]$MaxInsights = 12, [int]$MaxOutcomes = 30) {
    if (-not (Test-Path $P.Knowledge)) { return }
    $all = @(Get-Content $P.Knowledge)
    $cut = [Array]::IndexOf($all, '## Outcomes (auto-appended)')
    if ($cut -lt 0 -or $cut -ge $all.Count - 1) { return }
    $header = @($all[0..$cut])
    $body = @($all[($cut + 1)..($all.Count - 1)] | Where-Object { $_ -match '^- ' })
    $insights = Select-EvoUniqueTail (@($body | Where-Object { $_ -match '^- \[insight' })) $MaxInsights
    $outcomes = Select-EvoUniqueTail (@($body | Where-Object { $_ -notmatch '^- \[insight' })) $MaxOutcomes
    $out = @($header) + $insights + $outcomes
    Write-EvoText $P.Knowledge (($out -join "`n") + "`n")
}

function Get-EvoKnowledgeDigest($P, [int]$TailLines = 25) {
    if (-not (Test-Path $P.Knowledge)) { return '(empty)' }
    $all = @(Get-Content $P.Knowledge)
    $cut = [Array]::IndexOf($all, '## Outcomes (auto-appended)')
    if ($cut -lt 0) { return (($all | Select-Object -Last ($TailLines + 20)) -join "`n") }
    $head = @($all[0..$cut] | Where-Object { $_ -match '^- |^## ' })
    $body = if ($cut + 1 -lt $all.Count) { @($all[($cut + 1)..($all.Count - 1)]) } else { @() }
    $insights = Select-EvoUniqueTail (@($body | Where-Object { $_ -match '^- \[insight' })) 10
    $tail = Select-EvoUniqueTail (@($body | Where-Object { $_ -match '^- ' -and $_ -notmatch '^- \[insight' })) $TailLines
    return (@($head) + @('', 'Reviewer insights:') + $insights + @('', 'Recent experiment outcomes:') + $tail) -join "`n"
}

# ---------------------------------------------------------------------------
# Game runs
# ---------------------------------------------------------------------------
function Invoke-EvoTrial {
    param($P, [string]$SaveIn, [string]$RunDir, [int]$Seconds, [bool]$Detach = $false,
          [int]$TimeoutBuffer = 25, [bool]$Respawn = $true, [int]$MaxDeaths = 50)
    New-Item -ItemType Directory -Force -Path $RunDir | Out-Null
    & $P.LoopScript -Seconds $Seconds -Variant $P.Variant -Borg $P.Borg -Savefile $SaveIn -RunDir $RunDir `
        -Detach:$Detach -SaveProgress:$true -UpdateSavefile:$false -Build:$false -UseOllama:$false -Quiet:$true `
        -Respawn:$Respawn -Ledger $P.Ledger -MaxDeaths $MaxDeaths -TimeoutBuffer $TimeoutBuffer | Out-Null
    return (Get-EvoTrialMetrics $RunDir)
}

function Get-EvoTrialMetrics([string]$RunDir) {
    $m = [PSCustomObject]@{
        RunDir = $RunDir; Valid = $false; HasSummary = $false; Errors = ''; Alive = $false
        Reward = 0; Score = 0; ScoreStart = 0; Deaths = 0; LostScore = 0; DiedFrom = ''; CLvl = 0; DLvl = 0; MaxDLvl = 0
        Turns = 0; Race = ''; Class = ''; Name = ''; Loops = 0; MaxLoop = 0; Save = (Join-Path $RunDir 'test_save')
    }
    $err = Join-Path $RunDir 'errors.txt'
    if (Test-Path $err) { $m.Errors = (Get-Content $err -Raw).Trim() }
    $sum = Join-Path $RunDir 'summary.json'
    if (Test-Path $sum) {
        try {
            $s = Get-Content $sum -Raw | ConvertFrom-Json
            $m.HasSummary = $true
            $m.Alive = [bool]$s.alive; $m.DiedFrom = [string]$s.died_from
            $m.CLvl = [int]$s.clevel; $m.DLvl = [int]$s.dlevel; $m.MaxDLvl = [int]$s.max_dlevel
            $m.Turns = [long]$s.turns_elapsed; $m.Race = [string]$s.race; $m.Class = [string]$s.class; $m.Name = [string]$s.name
            if ($null -ne $s.run_reward) {
                $m.Reward = [long]$s.run_reward; $m.Score = [long]$s.score; $m.ScoreStart = [long]$s.score_start; $m.Deaths = [int]$s.deaths
                if ($null -ne $s.lost_score) { $m.LostScore = [long]$s.lost_score }
            } else {
                $m.Score = [long]$s.exp + 100 * [long]$s.max_dlevel
            }
        } catch {}
    }
    $log = Join-Path $RunDir 'borg.log'
    if (Test-Path $log) {
        $prev = ''; $run = 0
        foreach ($line in [System.IO.File]::ReadLines($log)) {
            if (-not $line.StartsWith('# ')) { continue }
            if ($line -match '^# (Flushing|MISS|HIT|DIED|SPELL_|Matched|There is|Tracking|Forgetting|Creating|Waiting for|Flowing toward)') { continue }
            if ($line -eq $prev) { $run++ } else {
                if ($run -ge 8) { $m.Loops++; if ($run -gt $m.MaxLoop) { $m.MaxLoop = $run } }
                $prev = $line; $run = 1
            }
        }
        if ($run -ge 8) { $m.Loops++; if ($run -gt $m.MaxLoop) { $m.MaxLoop = $run } }
    }
    $m.Valid = ($m.HasSummary -and [string]::IsNullOrWhiteSpace($m.Errors))
    return $m
}

# ---------------------------------------------------------------------------
# Lineage ledger + race/class bandit
# ---------------------------------------------------------------------------
function Read-EvoLedger($P) {
    $out = New-Object System.Collections.Generic.List[object]
    if (-not (Test-Path $P.Ledger)) { return @() }
    foreach ($line in [System.IO.File]::ReadLines($P.Ledger)) {
        if ([string]::IsNullOrWhiteSpace($line)) { continue }
        try { $out.Add(($line | ConvertFrom-Json)) } catch {}
    }
    return $out.ToArray()
}

# One observation per finished character (death/winner); living characters
# contribute their best snapshot as a censored lower bound.
# Uses a sliding window of the most recent $Window characters so obsolete
# pre-evolution generations fade out automatically while ledger.jsonl keeps full history.
function Get-EvoComboTable($Ledger, [int]$Window = 500) {
    $obs = New-Object System.Collections.Generic.List[object]
    $finishedNames = @{}
    foreach ($r in $Ledger) {
        if ($r.event -eq 'death' -or $r.event -eq 'winner') {
            $obs.Add($r); $finishedNames[[string]$r.name] = $true
        }
    }
    $bestSnap = @{}
    foreach ($r in $Ledger) {
        if ($r.event -ne 'snapshot') { continue }
        $n = [string]$r.name
        if ($finishedNames.ContainsKey($n)) { continue }
        if (-not $bestSnap.ContainsKey($n) -or [long]$r.score -gt [long]$bestSnap[$n].score) { $bestSnap[$n] = $r }
    }
    foreach ($v in $bestSnap.Values) { $obs.Add($v) }

    $recentObs = if ($Window -gt 0 -and $obs.Count -gt $Window) {
        @($obs | Sort-Object time | Select-Object -Last $Window)
    } else {
        @($obs)
    }

    $table = @{}
    foreach ($o in $recentObs) {
        $key = "$($o.race)|$($o.class)"
        if (-not $table.ContainsKey($key)) {
            $table[$key] = [PSCustomObject]@{ Race = [string]$o.race; Class = [string]$o.class; N = 0; SumLog = 0.0; Logs = (New-Object System.Collections.Generic.List[double]); Best = 0; SumDepth = 0; SumCLvl = 0; Alive = 0; Causes = @{} }
        }
        $t = $table[$key]
        $t.N++
        $lv = [Math]::Log10(1.0 + [Math]::Max(0, [double]$o.score))
        $t.SumLog += $lv
        $t.Logs.Add($lv)
        if ([long]$o.score -gt $t.Best) { $t.Best = [long]$o.score }
        $t.SumDepth += [int]$o.max_depth; $t.SumCLvl += [int]$o.max_clevel
        if ($o.event -eq 'snapshot') { $t.Alive++ } else {
            $c = [string]$o.died_from
            if ($t.Causes.ContainsKey($c)) { $t.Causes[$c]++ } else { $t.Causes[$c] = 1 }
        }
    }
    return $table
}

# Rewrite the AUTO-COMBO block of borg-birth.txt with peak-aware UCB-softmax weights.
# Blending mean(log10) with top-25% mean(log10) rewards late-scaling classes (Mages,
# Priests, Rangers, Paladins) for breakout runs instead of letting level-1 melee survival
# dominate selection.
function Update-EvoBirthCombos($P, $Table, [double]$Explore = 0.6, [double]$Tau = 0.5) {
    $birth = Join-Path $P.BorgDir 'borg-birth.txt'
    if (-not (Test-Path $birth)) { return '' }
    $totalN = 0; $sumLog = 0.0
    foreach ($t in $Table.Values) { $totalN += $t.N; $sumLog += $t.SumLog }
    $globalMean = if ($totalN -gt 0) { $sumLog / $totalN } else { 3.0 }
    $lnN = [Math]::Log([Math]::Max(2, $totalN + 1))

    # Helper: 0.5 * mean + 0.5 * top-25% mean
    $comboMetric = {
        param($t)
        $mean = $t.SumLog / $t.N
        $sorted = @($t.Logs | Sort-Object -Descending)
        $k = [Math]::Max(1, [int][Math]::Ceiling($sorted.Count * 0.25))
        $top25 = ($sorted[0..($k - 1)] | Measure-Object -Average).Average
        return @{ Mean = $mean; Top25 = $top25; Score = (0.5 * $mean + 0.5 * $top25) }
    }

    # Optimistic prior for untried combos (UCB1: every arm is tried at least once)
    $bestUcb = $globalMean
    foreach ($t in $Table.Values) {
        if ($t.N -gt 0) {
            $cm = & $comboMetric $t
            $u = $cm.Score + $Explore * [Math]::Sqrt($lnN / $t.N)
            if ($u -gt $bestUcb) { $bestUcb = $u }
        }
    }

    $rows = @()
    foreach ($r in $script:EvoRaces) {
        foreach ($c in $script:EvoClasses) {
            $key = "$r|$c"
            if ($Table.ContainsKey($key) -and $Table[$key].N -gt 0) {
                $t = $Table[$key]; $cm = & $comboMetric $t
                $ucb = $cm.Score + $Explore * [Math]::Sqrt($lnN / $t.N)
                $rows += [PSCustomObject]@{ Race = $r; Class = $c; N = $t.N; Mean = $cm.Mean; Top25 = $cm.Top25; Ucb = $ucb; Best = $t.Best; AvgDepth = [Math]::Round($t.SumDepth / $t.N, 1); AvgCLvl = [Math]::Round($t.SumCLvl / $t.N, 1) }
            } else {
                $rows += [PSCustomObject]@{ Race = $r; Class = $c; N = 0; Mean = $globalMean; Top25 = $globalMean; Ucb = $bestUcb; Best = 0; AvgDepth = 0; AvgCLvl = 0 }
            }
        }
    }
    $maxU = ($rows | Measure-Object -Property Ucb -Maximum).Maximum
    foreach ($row in $rows) {
        $w = [Math]::Exp(($row.Ucb - $maxU) / $Tau)
        # Keep a 0.15 floor so late-scaling classes stay represented as early survival improves
        $row | Add-Member -NotePropertyName Weight -NotePropertyValue ([Math]::Round([Math]::Max(0.15, $w), 3)) -Force
    }

    $block = New-Object System.Text.StringBuilder
    [void]$block.AppendLine('# BEGIN AUTO-COMBO (managed by scripts/borg-meta.ps1 -- do not hand-edit)')
    [void]$block.AppendLine("# updated $(Get-Date -Format s) from $totalN lineage observations (peak-aware UCB explore=$Explore tau=$Tau)")
    foreach ($row in ($rows | Sort-Object Weight -Descending)) {
        [void]$block.AppendLine(('COMBO {0} {1} {2}' -f $row.Race, $row.Class, $row.Weight.ToString([System.Globalization.CultureInfo]::InvariantCulture)))
    }
    [void]$block.Append('# END AUTO-COMBO')

    $text = (Read-EvoText $birth).Replace("`r`n", "`n")
    $pat = '(?s)# BEGIN AUTO-COMBO.*?# END AUTO-COMBO'
    if ($text -match $pat) { $text = [regex]::Replace($text, $pat, $block.ToString().Replace("`r`n", "`n")) }
    else { $text = $text.TrimEnd() + "`n`n" + $block.ToString().Replace("`r`n", "`n") + "`n" }
    Write-EvoText $birth $text

    # Human/LLM-readable table
    $md = New-Object System.Text.StringBuilder
    [void]$md.AppendLine("# Race/Class lineage table ($(Get-Date -Format s))")
    [void]$md.AppendLine('')
    [void]$md.AppendLine("Engine score (total_points) of every character observed; ranked by 0.5*Mean + 0.5*Top25% of log10(1+score). $totalN observations.")
    [void]$md.AppendLine('')
    [void]$md.AppendLine('| Race | Class | N | Mean log10 | Top25% log10 | Best score | Avg max depth | Avg max clvl | Next weight |')
    [void]$md.AppendLine('|---|---|---|---|---|---|---|---|---|')
    foreach ($row in ($rows | Where-Object { $_.N -gt 0 } | Sort-Object { 0.5 * $_.Mean + 0.5 * $_.Top25 } -Descending)) {
        [void]$md.AppendLine(('| {0} | {1} | {2} | {3:N2} | {4:N2} | {5} | {6} | {7} | {8} |' -f $row.Race, $row.Class, $row.N, $row.Mean, $row.Top25, $row.Best, $row.AvgDepth, $row.AvgCLvl, $row.Weight))
    }
    Write-EvoText $P.RaceClassMd $md.ToString()
    return $md.ToString()
}

function Get-EvoDeathDigest($Ledger, [int]$Last = 12) {
    $deaths = @($Ledger | Where-Object { $_.event -eq 'death' } | Select-Object -Last $Last)
    if ($deaths.Count -eq 0) { return '(no deaths recorded yet)' }
    return (($deaths | ForEach-Object { "- $($_.race) $($_.class) clvl $($_.max_clevel) maxdepth $($_.max_depth) score $($_.score): killed by $($_.died_from) at depth $($_.depth)" }) -join "`n")
}

# Prune bulky raw logs & temp saves from older completed runs while keeping all
# tiny summaries (summary.json, analysis.md, edits.json, review.json, history.md)
# and never touching evo-state/ or anything modified within $MinAgeMinutes.
function Invoke-EvoPruneRuns($P, [int]$KeepCycles = 2, [int]$MinAgeMinutes = 30) {
    $runsRoot = Join-Path $P.RepoRoot 'borg-runs'
    if (-not (Test-Path $runsRoot)) { return [PSCustomObject]@{ Files = 0; FreedMB = 0.0 } }
    $cutoff = (Get-Date).AddMinutes(-$MinAgeMinutes)
    $bulkyNames = @('borg.log', 'test_save', 'snapshot.sav', 'lineage-at-start.sav')

    # Protect the newest $KeepCycles cycle directories across all meta-* runs
    $allCycles = @(Get-ChildItem $runsRoot -Directory -Filter 'meta-*' -ErrorAction SilentlyContinue |
        ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter 'cycle-*' -ErrorAction SilentlyContinue } |
        Sort-Object LastWriteTime -Descending)
    $protected = @{}
    foreach ($c in ($allCycles | Select-Object -First $KeepCycles)) { $protected[$c.FullName] = $true }

    $removed = 0; $freed = [int64]0
    foreach ($dir in (Get-ChildItem $runsRoot -Directory -ErrorAction SilentlyContinue)) {
        if ($dir.Name -eq 'evo-state') { continue }
        if ($dir.Name -like 'meta-*') {
            foreach ($cyc in (Get-ChildItem $dir.FullName -Directory -Filter 'cycle-*' -ErrorAction SilentlyContinue)) {
                if ($protected.ContainsKey($cyc.FullName)) { continue }
                foreach ($f in (Get-ChildItem $cyc.FullName -Recurse -File -ErrorAction SilentlyContinue)) {
                    if ($bulkyNames -contains $f.Name -and $f.LastWriteTime -lt $cutoff) {
                        $sz = $f.Length
                        try { Remove-Item $f.FullName -Force -ErrorAction Stop; $removed++; $freed += $sz } catch {}
                    }
                }
            }
        } elseif ($dir.Name -match '^(20\d{6}-|evolve-)') {
            foreach ($f in (Get-ChildItem $dir.FullName -Recurse -File -ErrorAction SilentlyContinue)) {
                if ($bulkyNames -contains $f.Name -and $f.LastWriteTime -lt $cutoff) {
                    $sz = $f.Length
                    try { Remove-Item $f.FullName -Force -ErrorAction Stop; $removed++; $freed += $sz } catch {}
                }
            }
        }
    }
    return [PSCustomObject]@{ Files = $removed; FreedMB = [Math]::Round($freed / 1MB, 1) }
}
