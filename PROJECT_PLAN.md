# OmnibandTk Redux — Master Project Plan

## Workflow & AI Delegation Rules
- **Version Control:** Tag every completed phase and milestone checkpoint using project SemVer (`v0.1.0-beta`, `v0.2.0-beta`, `v0.3.0-beta`, `v0.4.0-beta`–`v0.7.0-beta`, `v1.0.0`).
- **Local LLM (`antigravity-coder` via MCP):** Use for file summaries, listing `#define` macros, drafting build boilerplate, and triaging 5–10 line compiler error batches.
- **Cloud Orchestrator (Antigravity Pro):** Reserve for multi-file refactoring, cross-platform linker errors, designing the C-to-Tcl state adapter, and architectural planning.

---

## Phase 1: 32-Bit Multi-Variant Baseline (GNU Make + Tcl/Tk 8.3.3)
*Goal: Reproduce Tim Baker’s original 2001–2002 multi-variant environment as a known-good reference build on modern Windows.*

- [x] Initialize local Git repository (`C:\Dev\omnibandtk-redux`) and commit source baseline
- [x] Configure 32-bit MSYS2 MinGW-w64 (`i686`) compiler toolchain matching Tcl/Tk 8.3.3 (`build.cmd` + GNU `Makefile`)
- [x] Compile shared DLL extensions (`common.dll`, `zlib.dll`, `tclzip.dll`, `tkhtml.dll`, `dbwin.dll`) and audio plugins (`sound-directsound.dll`, `sound-nocard.dll`)
- [x] Integrate and launch all 4 variants into `dist/OmnibandTk/variant/`:
  - [x] **AngbandTk 2.9.2r2** (`angband.dll` + optional `borg.dll` APWBorg)
  - [x] **ZAngbandTk 2.4.0r5** (`angband.dll` + Oct 2001 `commontk` patches)
  - [x] **KAngbandTk** (`angband.dll` + quests/arena)
  - [x] **OAngbandTk** (`angband.dll` + OAngband combat/specialties)
- [x] Verify character creation, gameplay, tombstone, zipped character record dumps (`TclZip`), and Hall of Fame across variants
- [x] Tag release: `v0.1.0-beta`

---

## Phase 2: Tcl/Tk 8.6 Layer Unification & SDL2 Audio
*Goal: Eliminate the split `tk/` vs. `CommonTk2002/tk/` script trees, drop 8.3 compatibility shims, and replace legacy DirectSound/MCI with cross-platform `SDL2_mixer`.*

- [ ] Unify variant UI scripts onto a single **Tcl/Tk 8.6** frontend tree:
  - [ ] Merge `tk/` and `CommonTk2002/tk/` differences across AngbandTk, ZAngbandTk, KAngbandTk, and OAngbandTk
  - [ ] Replace `treectrl-shim.tcl`, `spinbox`, and `panedwindow` compatibility shims with native `ttk::treeview`, `ttk::spinbox`, and `ttk::panedwindow`
  - [ ] Standardize character creation, birth options, and window geometry persistence across all 4 variants
- [ ] Rework audio layer with **SDL2 / SDL2_mixer**:
  - [ ] Isolate `MIDAS_*` / DirectSound / MCI calls behind a unified C abstraction layer (`Sound_Init`, `Sound_LoadSample`, `Sound_PlaySample`, `Music_Play`)
  - [ ] Implement `SDL2_mixer` backend for `.WAV` sound effects and tracker/MIDI music across all 4 variants
- [ ] Tag release: `v0.2.0-beta`

---

## Phase 3: 64-Bit Native Port & Tcl/Tk 9.0 (Optional CMake Migration)
*Goal: Native 64-bit builds across Windows 11, Linux, and macOS.*

- [ ] Audit C code for 64-bit pointer safety (replace pointer-to-`long`/`int` casts in `ClientData` callbacks with `intptr_t` / `uintptr_t` / `void *`)
- [ ] Enable strict compiler warnings (`-Wall -Wextra` / `/W4`) and native `x64` targets (GNU `Makefile` or `CMakeLists.txt`)
- [ ] Upgrade Tcl/Tk C API to 9.0 (or maintain clean 8.6/9.0 dual compatibility):
  - [ ] Ensure `Tcl_SetResult` / `Tcl_Obj` usage throughout (zero `interp->result` access)
  - [ ] Strip removed `CONST` / `CONST84` macros and update string/list lengths to `Tcl_Size`
- [ ] Audit `.tcl` scripts for Tcl 9.0 readiness:
  - [ ] Replace `~` path expansion with `file home` / `file tildeexpand`
  - [ ] Ensure strict UTF-8 encoding across all `.tcl`, `.msg`, and `lib/edit/*.txt` files
  - [ ] Update octal literals (`077` → `0o77`) and remove deprecated `case` commands
- [ ] Tag release: `v0.3.0-beta`

---

## Phase 4: Regression Harness & Incremental Engine Updates
*Goal: Advance Vanilla Angband through minor-version checkpoints without breaking the Tk frontend.*

- [ ] Build headless Tcl regression test suite using fixed RNG seeds (dungeon gen, monsters, combat, save/load)
- [ ] Advance Vanilla Angband to `2.9.3` → run regression suite → tag `v0.4.0-beta`
- [ ] Advance Vanilla Angband to `3.0.9` → run regression suite → tag `v0.5.0-beta`
- [ ] Advance Vanilla Angband to `3.5.1` (updating `player_type`/`object_type` accessors) → run regression suite → tag `v0.6.0-beta`
- [ ] Build thin C state-adapter layer (static pointers for active `struct player *` and `struct chunk *`) to bridge the 4.0 global-array removal
- [ ] Advance Vanilla Angband to `4.2.x` → run regression suite → tag `v0.7.0-beta`

---

## Phase 5: Feature Backporting Across Variants & 1.0 Release
*Goal: Bring modern QoL features into KAngband, OAngband, and ZAngband while preserving their unique mechanics.*

- [ ] Backport modern subsystems into **ZAngbandTk** (preserving wilderness, chaos patrons, mutations) → tag `v0.8.0-beta`
- [ ] Backport modern subsystems into **KAngbandTk** (preserving quests, arena) → tag `v0.9.0-beta`
- [ ] Backport modern subsystems into **OAngbandTk** (preserving combat math, specialties) → tag `v0.9.5-rc1`
- [ ] Final cross-platform packaging, documentation, and stability pass → tag **`v1.0.0`**
