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
    if ([string]::IsNullOrWhiteSpace($StateDir)) {
        if (($Variant -eq 'AngbandTk-2.9.3' -or $Variant -eq 'AngbandTk') -and $Borg -eq 'ldl293') {
            $StateDir = Join-Path $RepoRoot 'borg-runs\evo-state'
        } else {
            $StateDir = Join-Path $RepoRoot "borg-runs\evo-state-$Variant-$Borg"
        }
    }
    New-Item -ItemType Directory -Force -Path $StateDir | Out-Null
    $borgDir = Join-Path $RepoRoot "variant\$Variant\borg\$Borg"
    $p = [ordered]@{
        RepoRoot        = $RepoRoot
        Variant         = $Variant
        Borg            = $Borg
        BorgDir         = $borgDir
        InstallBorgDir  = Join-Path $RepoRoot "install-out\variant\$Variant\borg\$Borg"
        BuildDll        = Join-Path $RepoRoot "build-out\variant\$Variant\borg\$Borg\borg.dll"
        StateDir        = $StateDir
        Ledger          = Join-Path $StateDir 'ledger.jsonl'
        ChampionDir     = Join-Path $StateDir 'champion'
        CandidateDir    = Join-Path $StateDir 'candidate'
        DirectiveState  = Join-Path $StateDir 'directive-state.json'
        Tried           = Join-Path $StateDir 'tried-patches.json'
        Scoreboard      = Join-Path $StateDir 'scoreboard.jsonl'
        RaceClassMd     = Join-Path $StateDir 'race-class.md'
        PowersObserved  = Join-Path $StateDir 'powers-observed.jsonl'
        PowersMd        = Join-Path $StateDir 'powers.md'
        VariantAnchors  = Join-Path $borgDir 'evo-anchors.json'
        Directives      = Join-Path $RepoRoot 'scripts\borg-evo\directives.md'
        Knowledge       = Join-Path $RepoRoot 'scripts\borg-evo\knowledge.md'
        SharedKnowledge = Join-Path $RepoRoot 'scripts\borg-evo\shared-knowledge.md'
        LoopScript      = Join-Path $RepoRoot 'scripts\borg-loop.ps1'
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
    $rawErrs = @($text -split "`n" | Where-Object { $_ -match '\berror:|undefined reference' })
    $dedup = New-Object System.Collections.Generic.List[string]
    $counts = @{}
    $order = New-Object System.Collections.Generic.List[string]
    foreach ($ln in $rawErrs) {
        $norm = ($ln -replace ':\d+:\d+:', ':L:C:').Trim()
        if (-not $counts.ContainsKey($norm)) {
            $counts[$norm] = [PSCustomObject]@{ First = $ln.Trim(); Count = 1 }
            $order.Add($norm)
        } else {
            $counts[$norm].Count++
        }
    }
    foreach ($k in ($order | Select-Object -First 12)) {
        $entry = $counts[$k]
        if ($entry.Count -gt 1) { $dedup.Add("$($entry.First)  [+$($entry.Count - 1) more identical]") }
        else { $dedup.Add($entry.First) }
    }
    return [PSCustomObject]@{ Success = $ok; Output = $text; Errors = ($dedup -join "`n") }
}

# ---------------------------------------------------------------------------
# C syntax pre-flight & compiler-error context extraction (for LLM repair)
# ---------------------------------------------------------------------------
function Get-EvoCBraceDelta([string]$Code) {
    $clean = [regex]::Replace($Code, '/\*[\s\S]*?\*/', ' ')
    $clean = [regex]::Replace($clean, '//[^\n]*', '')
    $clean = [regex]::Replace($clean, '"(\\.|[^"\\])*"', '""')
    $clean = [regex]::Replace($clean, "'(\\.|[^'\\])*'", "''")
    $delta = 0
    foreach ($ch in $clean.ToCharArray()) {
        if ($ch -eq '{') { $delta++ }
        elseif ($ch -eq '}') { $delta-- }
    }
    return $delta
}

function Test-EvoCEditSyntax($Edits, $P) {
    $issues = New-Object System.Collections.Generic.List[string]
    foreach ($ed in @($Edits)) {
        $rel = Resolve-EvoRelPath ([string]$ed.file) $P
        if ($rel -notmatch '\.[ch]$') { continue }
        $find = ([string]$ed.find).Replace("`r`n", "`n")
        $repl = ([string]$ed.replace).Replace("`r`n", "`n")
        $df = Get-EvoCBraceDelta $find
        $dr = Get-EvoCBraceDelta $repl
        if ($df -ne $dr) {
            $issues.Add("${rel}: brace mismatch -- 'find' has net $df braces ('{' minus '}'), but 'replace' has net $dr. Check every '{' and '}' in your replacement.")
        }
        # Catch C99 for-loop initial declarations (borg_ldl293 compiles with -std=gnu89)
        $forPat = '\bfor\s*\(\s*(?:int|s16b|s32b|u16b|u32b|byte|bool|double|float|char|long|short|unsigned|signed|size_t)\s+[A-Za-z_]'
        foreach ($ln in ($repl -split "`n")) {
            if ($ln -match $forPat -and $find -notmatch [regex]::Escape($ln.Trim())) {
                $issues.Add("${rel}: C89 violation -- move loop variable declaration out of 'for (...)' to the top of its '{ ... }' block: $($ln.Trim())")
                break
            }
        }
    }
    return [PSCustomObject]@{ Ok = ($issues.Count -eq 0); Errors = ($issues -join "`n") }
}

# Build a compact diagnostic bundle from the CURRENT (failing, pre-undo) files + real headers.
function Get-EvoCompileErrorContext($P, [string]$BuildOutput) {
    if ([string]::IsNullOrWhiteSpace($BuildOutput)) { return '' }
    $sb = New-Object System.Text.StringBuilder
    $srcDir = Join-Path $P.BorgDir 'src'
    $varSrcDir = Join-Path $P.RepoRoot "variant\$($P.Variant)\src"

    # 1. Numbered code snippets around failing lines (max 4 unique file+line clusters)
    $locs = New-Object System.Collections.Generic.List[object]
    $seenLoc = @{}
    foreach ($m in [regex]::Matches($BuildOutput, '(?m)([A-Za-z]:[^:\r\n]+\.[ch]):(\d+):\d+:\s*error:\s*(.+)$')) {
        $fp = $m.Groups[1].Value.Trim()
        $ln = [int]$m.Groups[2].Value
        $bucket = "$fp|$([int]($ln / 8))"
        if ($seenLoc.ContainsKey($bucket)) { continue }
        $seenLoc[$bucket] = $true
        $locs.Add([PSCustomObject]@{ Path = $fp; Line = $ln; Msg = $m.Groups[3].Value.Trim() })
        if ($locs.Count -ge 4) { break }
    }
    if ($locs.Count -gt 0) {
        [void]$sb.AppendLine('FAILING CODE SNIPPETS (from your edited file, before revert):')
        foreach ($loc in $locs) {
            if (-not (Test-Path $loc.Path)) { continue }
            $lines = [System.IO.File]::ReadAllLines($loc.Path, $script:Utf8NoBom)
            $s = [Math]::Max(0, $loc.Line - 6)
            $e = [Math]::Min($lines.Count - 1, $loc.Line + 5)
            $leaf = Split-Path -Leaf $loc.Path
            [void]$sb.AppendLine("--- src/$leaf around line $($loc.Line) ($($loc.Msg)) ---")
            for ($i = $s; $i -le $e; $i++) {
                $mark = if (($i + 1) -eq $loc.Line) { '>>>' } else { '   ' }
                [void]$sb.AppendLine(('{0} {1,5}: {2}' -f $mark, ($i + 1), $lines[$i]))
            }
        }
    }

    # 2. Automatic header/symbol lookup for missing members, undeclared identifiers, and static functions
    $hints = New-Object System.Collections.Generic.List[string]
    $hdrFiles = @()
    if (Test-Path $srcDir) { $hdrFiles += @(Get-ChildItem $srcDir -Filter 'borg*.h' -ErrorAction SilentlyContinue) }
    foreach ($vh in @('types.h', 'defines.h', 'externs.h')) {
        $p2 = Join-Path $varSrcDir $vh
        if (Test-Path $p2) { $hdrFiles += (Get-Item $p2) }
    }

    # 2a. Struct member errors: "'auto_kill' has no member named 'asleep'"
    $seenStruct = @{}
    foreach ($m in [regex]::Matches($BuildOutput, "'([A-Za-z_][A-Za-z0-9_]*)'\s+has no member named\s+'([A-Za-z_][A-Za-z0-9_]*)'")) {
        $st = $m.Groups[1].Value
        if ($seenStruct.ContainsKey($st)) { continue }
        $seenStruct[$st] = $true
        foreach ($hf in $hdrFiles) {
            $ht = Read-EvoText $hf.FullName
            if (-not $ht) { continue }
            $sm = [regex]::Match($ht, "(?s)struct\s+$st\s*\{[^\}]{1,2500}\}\s*;")
            if (-not $sm.Success) { $sm = [regex]::Match($ht, "(?s)typedef\s+struct\s+[A-Za-z0-9_]*\s*\{[^\}]{1,2500}\}\s*$st\s*;") }
            if ($sm.Success) {
                $bodyLines = @($sm.Value -split "`r?`n" | Select-Object -First 32)
                $hints.Add("Actual definition of '$st' (from $($hf.Name)):`n" + ($bodyLines -join "`n"))
                break
            }
        }
    }

    # 2b. Undeclared identifiers: "'RF3_POISON' undeclared"
    $seenSym = @{}
    foreach ($m in [regex]::Matches($BuildOutput, "'([A-Za-z_][A-Za-z0-9_]*)'\s+undeclared")) {
        $sym = $m.Groups[1].Value
        if ($sym.Length -lt 3 -or $seenSym.ContainsKey($sym)) { continue }
        $seenSym[$sym] = $true
        $parts = @($sym -split '_' | Where-Object { $_.Length -ge 2 })
        $prefix = if ($parts.Count -ge 2) { $parts[0] + '_' } else { '' }
        $stem = if ($parts.Count -ge 2) { $parts[$parts.Count - 1] } elseif ($sym.Length -ge 4) { $sym.Substring(0, [Math]::Min(6, $sym.Length)) } else { $sym }
        $shortStem = if ($stem.Length -ge 4) { $stem.Substring(0, 4) } else { $stem }
        $matches = @()
        # Prefer same-prefix matches (e.g. RF3_*, BI_*) first, then broader stem matches
        if ($prefix) {
            foreach ($hf in $hdrFiles) {
                $found = Select-String -Path $hf.FullName -Pattern ("(#define|extern)\s+[^\r\n]*" + [regex]::Escape($prefix) + "[^\r\n]*" + [regex]::Escape($shortStem)) -ErrorAction SilentlyContinue | Select-Object -First 4
                foreach ($x in $found) { $matches += "  [$($hf.Name)] $($x.Line.Trim())" }
                if ($matches.Count -ge 6) { break }
            }
        }
        if ($matches.Count -lt 6) {
            foreach ($hf in $hdrFiles) {
                $found = Select-String -Path $hf.FullName -Pattern ("(#define|extern)\s+[^\r\n]*" + [regex]::Escape($stem)) -ErrorAction SilentlyContinue | Select-Object -First 4
                foreach ($x in $found) {
                    $lineOut = "  [$($hf.Name)] $($x.Line.Trim())"
                    if ($matches -notcontains $lineOut) { $matches += $lineOut }
                }
                if ($matches.Count -ge 8) { break }
            }
        }
        if ($matches.Count -gt 0) {
            $hints.Add("Real symbols related to '$sym' (do NOT invent '$sym'):`n" + (($matches | Select-Object -First 8) -join "`n"))
        }
    }

    # 2c. Linker undefined reference: check if function is static in another borg*.c
    $seenRef = @{}
    foreach ($m in [regex]::Matches($BuildOutput, "undefined reference to [``'""]([A-Za-z_][A-Za-z0-9_]*)[``'""]")) {
        $fn = $m.Groups[1].Value
        if ($seenRef.ContainsKey($fn)) { continue }
        $seenRef[$fn] = $true
        $hit = Select-String -Path (Join-Path $srcDir 'borg*.c') -Pattern ("^\s*static\s+[^\r\n]*\b" + [regex]::Escape($fn) + "\s*\(") -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($hit) {
            $hints.Add("'$fn' is declared 'static' in src/$(Split-Path -Leaf $hit.Path) (line $($hit.LineNumber)) -- you CANNOT call it from another .c file.")
        }
    }

    if ($hints.Count -gt 0) {
        [void]$sb.AppendLine('')
        [void]$sb.AppendLine('VERIFIED CODEBASE HINTS FOR THESE ERRORS:')
        foreach ($h in $hints) { [void]$sb.AppendLine($h) }
    }
    return $sb.ToString().TrimEnd()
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
                # When windowed mid-function, include the signature & local declarations as reference so the LLM sees what's in scope
                if ($off -gt 0) {
                    $sigEnd = $i
                    $seenOpen = $false
                    for ($k = $i; $k -lt [Math]::Min($s, $i + 35); $k++) {
                        $tl = $lines[$k].Trim()
                        if ($tl -match '\{') { $seenOpen = $true }
                        if ($seenOpen -and $k -gt $i + 1 -and ($tl -eq '' -or $tl -match '^(if|for|while|switch|return|borg_|/\* Note|/\* Examine|/\* Check)\b')) {
                            $sigEnd = $k - 1
                            break
                        }
                        $sigEnd = $k
                    }
                    $sigBlock = "/* [REFERENCE ONLY -- function signature & locals, lines $($i + 1)-$($sigEnd + 1); edit only the window below] */`n" + ($lines[$i..$sigEnd] -join "`n") + "`n/* ... (lines $($sigEnd + 2)-$s omitted) ... */`n"
                    $hdr = "=== FILE: src/$($f.Name) -- function $Name, lines $($s + 1)-$($e + 1)$note ==="
                    return $hdr + "`n" + $sigBlock + ($lines[$s..$e] -join "`n") + "`n"
                }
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
    # Optional per-variant anchor overrides (variant/<Variant>/borg/<Borg>/evo-anchors.json)
    if ($P.VariantAnchors -and (Test-Path $P.VariantAnchors)) {
        try {
            $va = Get-Content $P.VariantAnchors -Raw | ConvertFrom-Json
            if ($va.directives) {
                foreach ($prop in $va.directives.PSObject.Properties) {
                    foreach ($d in $list) {
                        if ($d.Id -eq $prop.Name) { $d.Anchors = @($prop.Value | ForEach-Object { [string]$_ }) }
                    }
                }
            }
        } catch {}
    }
    # Only activate D13 (innate powers) when this variant has empirically observed powers
    $hasPowers = ($P.PowersObserved -and (Test-Path $P.PowersObserved) -and (Get-Item $P.PowersObserved).Length -gt 0)
    return @($list | Where-Object { $_.Status -eq 'active' -and $_.Weight -gt 0 -and ($_.Id -ne 'D13' -or $hasPowers) })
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
# Cross-variant shared knowledge (code-free, zero-dependency transfer)
# ---------------------------------------------------------------------------
function Test-EvoSharedInsightClean([string]$Text) {
    if ([string]::IsNullOrWhiteSpace($Text)) { return $false }
    if ($Text.Length -lt 20 -or $Text.Length -gt 320) { return $false }
    # Reject variant-specific C symbols, struct derefs, file paths, or borg.prf item/formula IDs
    if ($Text -match '\b(BI_[A-Z0-9_]+|RF\d_[A-Z0-9_]+|RBE_[A-Z0-9_]+|SV_[A-Z0-9_]+|TV_[A-Z0-9_]+|ITEM\d+|FORMULA\d+|POWER_CLASS\d+|REQ_CLASS\d+)\b') { return $false }
    if ($Text -match 'src/borg[a-z0-9_]*\.[ch]|->') { return $false }
    return $true
}

function Add-EvoSharedKnowledge($P, [string]$Insight) {
    if (-not $P.SharedKnowledge) { return $false }
    $clean = ($Insight -replace '\s+', ' ').Trim()
    if (-not (Test-EvoSharedInsightClean $clean)) { return $false }
    $stamp = Get-Date -Format 'yyyy-MM-dd'
    $line = "- [$($P.Variant) $stamp] $clean"
    $key = Get-EvoKnowledgeKey $line
    if (-not (Test-Path $P.SharedKnowledge)) {
        Write-EvoText $P.SharedKnowledge "# Cross-Variant Borg Evolution Shared Knowledge`n`n## Shared Principles`n"
    }
    $existing = @(Get-Content $P.SharedKnowledge -ErrorAction SilentlyContinue)
    foreach ($r in $existing) {
        if ($r -match '^- ' -and (Get-EvoKnowledgeKey $r) -eq $key) { return $false }
    }
    Add-Content -Path $P.SharedKnowledge -Value $line -Encoding UTF8
    return $true
}

function Invoke-EvoCompactSharedKnowledge($P, [int]$MaxItems = 25) {
    if (-not $P.SharedKnowledge -or -not (Test-Path $P.SharedKnowledge)) { return }
    $all = @(Get-Content $P.SharedKnowledge)
    $cut = [Array]::IndexOf($all, '## Shared Principles')
    if ($cut -lt 0 -or $cut -ge $all.Count - 1) { return }
    $header = @($all[0..$cut])
    $body = @($all[($cut + 1)..($all.Count - 1)] | Where-Object { $_ -match '^- ' })
    $kept = Select-EvoUniqueTail $body $MaxItems
    Write-EvoText $P.SharedKnowledge ((@($header) + $kept) -join "`n") + "`n"
}

function Get-EvoSharedKnowledgeDigest($P, [int]$MaxItems = 12) {
    if (-not $P.SharedKnowledge -or -not (Test-Path $P.SharedKnowledge)) { return '' }
    $all = @(Get-Content $P.SharedKnowledge)
    $cut = [Array]::IndexOf($all, '## Shared Principles')
    $body = if ($cut -ge 0 -and $cut + 1 -lt $all.Count) { @($all[($cut + 1)..($all.Count - 1)] | Where-Object { $_ -match '^- ' }) } else { @($all | Where-Object { $_ -match '^- ' }) }
    if ($body.Count -eq 0) { return '' }
    $tail = Select-EvoUniqueTail $body $MaxItems
    return ($tail -join "`n")
}

# ---------------------------------------------------------------------------
# Cross-variant directive prioritization (read-only sibling scoreboard scan)
# ---------------------------------------------------------------------------
function Get-EvoSiblingDirectiveSummary($P) {
    $runsRoot = Join-Path $P.RepoRoot 'borg-runs'
    $curResolved = (Resolve-Path $P.StateDir -ErrorAction SilentlyContinue)
    $curPath = if ($curResolved) { $curResolved.Path.TrimEnd('\').ToLowerInvariant() } else { $P.StateDir.TrimEnd('\').ToLowerInvariant() }
    $byDir = @{}
    $siblings = @()
    if (Test-Path $runsRoot) {
        foreach ($d in (Get-ChildItem $runsRoot -Directory -Filter 'evo-state*' -ErrorAction SilentlyContinue)) {
            if ($d.FullName.TrimEnd('\').ToLowerInvariant() -eq $curPath) { continue }
            $sbPath = Join-Path $d.FullName 'scoreboard.jsonl'
            if (-not (Test-Path $sbPath)) { continue }
            $siblings += $d.Name
            foreach ($line in [System.IO.File]::ReadLines($sbPath)) {
                if ([string]::IsNullOrWhiteSpace($line)) { continue }
                try {
                    $row = $line | ConvertFrom-Json
                    $id = [string]$row.directive
                    if ($id -notmatch '^D\d+$') { continue }
                    if (-not $byDir.ContainsKey($id)) { $byDir[$id] = [PSCustomObject]@{ Id = $id; Trials = 0; Kept = 0 } }
                    $byDir[$id].Trials++
                    if ($row.accepted) { $byDir[$id].Kept++ }
                } catch {}
            }
        }
    }
    if ($byDir.Count -eq 0) {
        return [PSCustomObject]@{ Siblings = @(); Text = '(no sister-variant scoreboards yet)'; Boosts = @{} }
    }
    $lines = New-Object System.Collections.Generic.List[string]
    $boosts = @{}
    foreach ($entry in ($byDir.Values | Sort-Object { if ($_.Trials -gt 0) { $_.Kept / $_.Trials } else { 0 } } -Descending)) {
        $rate = if ($entry.Trials -gt 0) { [Math]::Round(100.0 * $entry.Kept / $entry.Trials, 1) } else { 0.0 }
        $lines.Add("- $($entry.Id): $($entry.Kept)/$($entry.Trials) kept ($rate%) across sister variants")
        if ($entry.Kept -ge 2 -and $rate -ge 25.0) { $boosts[$entry.Id] = 1.5 }
    }
    return [PSCustomObject]@{ Siblings = $siblings; Text = ($lines -join "`n"); Boosts = $boosts }
}

# ---------------------------------------------------------------------------
# Empirical power probing digest (powers-observed.jsonl -> powers.md)
# ---------------------------------------------------------------------------
function Update-EvoPowersDigest($P) {
    if (-not $P.PowersObserved -or -not (Test-Path $P.PowersObserved)) { return '' }
    $groups = @{}
    foreach ($line in [System.IO.File]::ReadLines($P.PowersObserved)) {
        if ([string]::IsNullOrWhiteSpace($line)) { continue }
        try { $r = $line | ConvertFrom-Json } catch { continue }
        $key = "$($r.menu_key)|$($r.key)|$($r.name)"
        if (-not $groups.ContainsKey($key)) {
            $groups[$key] = [PSCustomObject]@{
                MenuKey = [string]$r.menu_key; Key = [string]$r.key; Name = [string]$r.name
                Races = (New-Object System.Collections.Generic.HashSet[string])
                Classes = (New-Object System.Collections.Generic.HashSet[string])
                N = 0; Cost = [int]$r.cost; NeedsDir = $false; NeedsItem = $false
                SumDHp = 0.0; SumDSp = 0.0; SumDPos = 0.0; SumDMon = 0.0; Deaths = 0
                Msgs = (New-Object System.Collections.Generic.List[string])
            }
        }
        $g = $groups[$key]
        $g.N++
        if ($r.race)  { [void]$g.Races.Add([string]$r.race) }
        if ($r.class) { [void]$g.Classes.Add([string]$r.class) }
        if ($r.needs_dir)  { $g.NeedsDir = $true }
        if ($r.needs_item) { $g.NeedsItem = $true }
        $g.SumDHp  += [double]$r.d_hp
        $g.SumDSp  += [double]$r.d_sp
        $g.SumDPos += [double]$r.d_pos
        $g.SumDMon += [double]$r.d_mon_dmg
        if ($r.died) { $g.Deaths++ }
        foreach ($m in @($r.msgs)) {
            $ms = ([string]$m).Trim()
            if ($ms -and $g.Msgs.Count -lt 3 -and -not $g.Msgs.Contains($ms)) { $g.Msgs.Add($ms) }
        }
    }
    if ($groups.Count -eq 0) { return '' }

    $md = New-Object System.Text.StringBuilder
    [void]$md.AppendLine("# Empirically Probed Powers ($($P.Variant) / $($P.Borg), $(Get-Date -Format s))")
    [void]$md.AppendLine('')
    [void]$md.AppendLine('Observed directly from in-game menus and safe/combat probes (no game source read). Call via `borg_use_power(name, dir)`.')
    [void]$md.AppendLine('')
    [void]$md.AppendLine('| Power | Menu/Key | Cost | Prompt | Inferred Role | Probes | Avg dHP | Avg dSP | Avg dPos | Avg MonDmg | Deaths | Sample Messages |')
    [void]$md.AppendLine('|---|---|---|---|---|---:|---:|---:|---:|---:|---:|---|')
    foreach ($g in ($groups.Values | Sort-Object Name)) {
        $dHp  = [Math]::Round($g.SumDHp / $g.N, 1)
        $dSp  = [Math]::Round($g.SumDSp / $g.N, 1)
        $dPos = [Math]::Round($g.SumDPos / $g.N, 1)
        $dMon = [Math]::Round($g.SumDMon / $g.N, 1)
        $promptStr = if ($g.NeedsItem) { 'item (skip)' } elseif ($g.NeedsDir) { 'dir' } else { 'none' }
        $role = if ($g.Deaths -gt 0 -or $dHp -le -15) { 'hazard' }
                elseif ($dMon -gt 0) { 'attack' }
                elseif ($dHp -gt 5) { 'heal' }
                elseif ($dPos -ge 2) { 'escape/move' }
                elseif (($g.Msgs -join ' ') -match 'hero|berserk|haste|resist|shield|bless|protect|strength|fast') { 'buff' }
                else { 'utility' }
        $msgSample = (($g.Msgs -join '; ') -replace '\|', '/')
        [void]$md.AppendLine("| $($g.Name) | $($g.MenuKey)+$($g.Key) | $($g.Cost) | $promptStr | $role | $($g.N) | $dHp | $dSp | $dPos | $dMon | $($g.Deaths) | $msgSample |")
    }
    $out = $md.ToString()
    Write-EvoText $P.PowersMd $out
    return $out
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
        -Respawn:$Respawn -Ledger $P.Ledger -PowersLog $P.PowersObserved -MaxDeaths $MaxDeaths -TimeoutBuffer $TimeoutBuffer | Out-Null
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
        $obs.ToArray()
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
