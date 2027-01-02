# OmnibandTk Redux — Release Process

Standard end-to-end checklist for cutting and publishing an **OmnibandTk Redux** release. Point any future session to this file with the target version (e.g., *"Follow `docs/RELEASE_PROCESS.md` to release `v0.4.2-beta`"*).

---

## Naming Conventions

| Item | Format | Example |
| :--- | :--- | :--- |
| **Git Tag** | `vX.Y.Z-beta` (through `v1.0.0`) | `v0.4.1-beta` |
| **GitHub Release Title** | `OmnibandTk Redux vX.Y.Z-beta` | `OmnibandTk Redux v0.4.1-beta` |
| **Release Zip Path** | `dist/OmnibandTk.Redux.X.Y.Z-beta.zip` *(gitignored)* | `dist/OmnibandTk.Redux.0.4.1-beta.zip` |
| **Release Status** | Marked as **Latest** (`--latest`) | `Latest` |

---

## Step 1 — Audit Changes & Advance Variant TK Release Numbers (`rN`)

1. Identify the previous release tag (`git tag -l --sort=-v:refname | Select-Object -First 5`).
2. List all variants whose files were modified since the previous release tag (`$prevTag`):
   ```powershell
   git diff --name-only $prevTag | ForEach-Object {
       if ($_ -match '^variant/([^/]+)/') { $matches[1] }
   } | Sort-Object -Unique
   ```
3. Compare every variant's `variant/<Variant>/version.txt` against `$prevTag`:
   ```powershell
   Get-ChildItem -Path variant\*\version.txt | ForEach-Object {
       $var = $_.Directory.Name
       $cur = (Get-Content $_.FullName -Raw).Trim()
       $old = (git show "${prevTag}:variant/$var/version.txt" 2>$null)
       if ($old) { $old = ($old -join ' ').Trim() } else { $old = 'NEW' }
       Write-Output ("{0,-18} | {1}: {2,-10} | cur: {3,-10}" -f $var, $prevTag, $old, $cur)
   }
   ```
4. For every variant whose code was touched since `$prevTag` and whose `rN` suffix in `variant/<Variant>/version.txt` has **not** already been incremented since `$prevTag`, advance `rN` → `r(N+1)`.
5. Verify that all `variant/*/version.txt` values match the versions listed in `README.md`, `PROJECT_PLAN.md`, and `docs/PLAYTEST_CHECKLIST.md`.

---

## Step 2 — Update Internal & Project Documentation

### Project Documentation
- **`CHANGELOG.md`**:
  - Ensure all recent changes/playtest passes are documented under `## [Unreleased]`.
  - Promote `## [Unreleased]` to `## [vX.Y.Z-beta] — YYYY-MM-DD` and leave a fresh `## [Unreleased]` header at the top.
- **`README.md`**:
  - Update the `## Current Release:` banner to `vX.Y.Z-beta`, update variant counts/versions, and highlight major changes.
- **`PROJECT_PLAN.md`**:
  - Add/check off the `vX.Y.Z-beta` milestone entry and keep variant versions in sync.
- **`docs/PLAYTEST_CHECKLIST.md`**:
  - Ensure playtest matrix checkmarks and issue log entries are current.

### Internal / In-Game Documentation & UI Strings
Run `git grep -n "<prev-version>" -- tk/ src/ README.md PROJECT_PLAN.md` to catch any remaining version strings, then update:
- **`tk/boot.tcl`**:
  - Update window title and welcome banner version strings to `vX.Y.Z-beta`.
  - Ensure `Boot::VariantTested` includes every variant that has passed the 9/9 playtest checklist.
- **`tk/about.tcl`**:
  - Update all `(OmnibandTk Redux vX.Y.Z-beta)` headers and verify every installed variant has a dedicated credit block.
- **`tk/doc/about.html`**:
  - Update all `vX.Y.Z-beta` version/copyright strings.
- **`tk/doc/change-log.txt`**:
  - Append entries for any undocumented recent passes plus a `.type feature` release summary for `vX.Y.Z-beta`.
- **`variant/<Variant>/tk/doc/changes.html`**:
  - For any variant whose `version.txt` is newer than the top heading in its `changes.html`, prepend a concise entry summarizing its changes since the last release. *(Watch out for duplicate historical `<a name="...">` anchors further down in older files.)*

---

## Step 3 — Build, Install & Verify

1. Build and install into `install-out/` using the MSYS2 MINGW32 toolchain:
   ```powershell
   $env:PATH = "C:\msys64\mingw32\bin;" + $env:PATH
   cmake --build --preset mingw32
   cmake --install build-out
   ```
2. Run the full deep lifecycle smoke test suite and confirm **all variants PASS**:
   ```powershell
   .\scripts\smoke_test.ps1 -All -Deep
   ```

---

## Step 4 — Commit, Tag & Push to GitHub

1. Check `git status` and make sure no untracked scratch files (e.g., temporary notes) are staged accidentally.
2. Stage tracked changes, commit, create an annotated tag, and push both `master` and the tag:
   ```powershell
   git add -u
   # (also git add any intentionally new tracked files)
   git commit -m "Release vX.Y.Z-beta: <concise summary>"
   git tag -a vX.Y.Z-beta -m "OmnibandTk Redux vX.Y.Z-beta: <concise summary>"
   git push origin master
   git push origin vX.Y.Z-beta
   ```

---

## Step 5 — Package Clean Release Zip into `dist/`

Always stage from a **fresh** `cmake --install` prefix (never zip `install-out/` directly) using `scripts/package-release.ps1`. The script:
1. Installs only the default `Unspecified` CMake component (`cmake --install build-out --component Unspecified --prefix <stage>`), which **excludes `COMPONENT DevBorgs`** so that only `AngbandTk-2.8.3` (`ldl283`) and `AngbandTk-2.9.3` (`apw292`, `ldl293`) ship with `borg/`. All other variants' LDLBorgs stay in local dev builds and `install-out/` only.
2. Copies `README.md`, `CHANGELOG.md`, and `LICENSE.md` into the release root.
3. Sanitizes the stage (removes stray savefiles, cached `geometry`/`savefile` configs, and `ReadOnly` attributes).
4. Verifies the Borg shipping policy (fails if any variant other than `AngbandTk-2.8.3` or `AngbandTk-2.9.3` has a `borg/` folder, or if either of those two is missing it).
5. Packages the clean tree into `dist/OmnibandTk.Redux.X.Y.Z-beta.zip` and removes the temporary staging directory.

```powershell
# Package from an already-built build-out (Step 3):
.\scripts\package-release.ps1 -Version "X.Y.Z-beta"

# Or reconfigure, build, and package in one step:
.\scripts\package-release.ps1 -Version "X.Y.Z-beta" -Build
```

Verify the zip exists in `dist/`, contains all expected variants, and `git status` remains clean (`dist/` is gitignored).

---

## Step 6 — Publish GitHub Release & Mark as Latest

1. Prepare concise Markdown release notes (highlights, new/playtested variants, major fixes, Windows installation instructions).
2. Create the GitHub release, upload `dist/OmnibandTk.Redux.X.Y.Z-beta.zip`, and mark it as **Latest**:
   ```powershell
   gh release create vX.Y.Z-beta "dist\OmnibandTk.Redux.X.Y.Z-beta.zip" `
       --title "OmnibandTk Redux vX.Y.Z-beta" `
       --latest `
       --notes-file <path-to-notes.md>
   ```
3. Confirm with `gh release list -L 3` that `vX.Y.Z-beta` is published and marked `Latest`.
