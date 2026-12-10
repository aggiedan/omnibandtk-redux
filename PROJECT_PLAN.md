# OmnibandTk Redux — Master Project Plan

## Workflow & AI Delegation Rules
- **Version Control:** Tag every completed phase and milestone checkpoint using project SemVer (`v0.1.0-beta`, `v0.1.5-beta`, `v0.2.0-beta`, `v0.3.0-beta`, `v0.4.0-beta`–`v0.7.0-beta`, `v1.0.0`).
- **Local LLM (`antigravity-coder` via MCP):** Use for file summaries, listing `#define` macros, drafting build boilerplate, and triaging 5–10 line compiler error batches.
- **Cloud Orchestrator (Antigravity Pro):** Reserve for multi-file refactoring, cross-platform linker errors, designing the C-to-Tcl state adapter, and architectural planning.

---

## Phase 1: Multi-Variant Tcl/Tk 8.5.7 Baseline (`angbandplus-omnibandtk`)
*Goal: Establish a clean, reproducible Windows build of all 4 variants using the unified Tcl/Tk 8.5.7 codebase from `angbandplus-omnibandtk`.*

- [x] Archive initial Tcl 8.3.3/8.5.7 shimmed attempt on branch `archive-tcl83-attempt`
- [x] Rebase `master` onto the working `angbandplus-omnibandtk` Tcl/Tk 8.5.7 codebase
- [x] Build core executable, shared DLL extensions (`common.dll`, `zlib.dll`, `tclzip.dll`, `tkhtml.dll`, `dbwin.dll`), and audio plugins
- [x] Verify all 4 variants launch and play cleanly:
  - [x] **AngbandTk** (`angband.dll` + optional `borg.dll` APWBorg)
  - [x] **ZAngbandTk** (`angband.dll`)
  - [x] **KAngbandTk** (`angband.dll` + quests/arena)
  - [x] **OAngbandTk** (`angband.dll` + OAngband combat/specialties)
- [x] Verify character creation, gameplay, tombstone, zipped character record dumps (`TclZip`), and Hall of Fame across variants
- [x] Tag release: `v0.1.0-beta`

---

## Phase 2: Tcl/Tk 8.6 Migration & SDL3 Audio Unification
*Goal: Upgrade from Tcl/Tk 8.5.7 to modern Tcl/Tk 8.6.x and replace legacy BASS/DirectSound/MCI audio backends with cross-platform `SDL3` / `SDL3_mixer`.*

- [x] Upgrade C extensions and Tcl/Tk runtime from **8.5.7** to **8.6.18** (with **zlib 1.4**):
  - [x] Replace direct `interp->result` access with `Tcl_SetObjResult` / `Tcl_GetStringResult` APIs (`canv-widget.c`, `TclTk-dll.c`)
  - [x] Fix Tk 8.6 `CONST86` option-proc signatures, `TkFontAttributes.size` (`double` → `int`), `TkTreeCtrl` `Tcl_GetLongFromObj`, and `msgcat` 1.6 `$ns $loc` dictionary layout
  - [x] Replace legacy native `tclzip.dll` with pure-Tcl 8.6 `TclZip` using built-in `zlib` (`lib/TclZip/tclzip.tcl`)
  - [x] Automate Windows builds via `CMakeLists.txt` + `CMakePresets.json` (`mingw32` preset)
  - [x] Verify full character lifecycle (birth, gameplay, tombstone, zipped character dumps, Hall of Fame) on Tcl/Tk 8.6.18
  - [x] Tag milestone: `v0.1.5-beta`
- [x] Rework audio layer with **SDL3 3.4.22 / SDL3_mixer 3.2.6**:
  - [x] Build 32-bit `SDL3.dll` and `SDL3_mixer.dll` (with built-in WAV, MP3, OGG/Vorbis, FLAC, AIFF, VOC, AU, and TiMidity MIDI decoders) into `deps/SDL3/`
  - [x] Implement unified `sound-sdl3.dll` (`src/sound/SDL3/sdl3-sound.c`) and `music-sdl3.dll` (`src/music/SDL3/sdl3-music.c`) plugins and make `sdl3` the default audio backend in Setup / `value-manager.tcl`
  - [x] Verify in-game audio playback and drop legacy proprietary BASS (`deps/src/bass24`, `src/sound/BASS-stream`, `src/music/BASS`, `lib/bass.dll`)
- [x] Tag release: `v0.2.0-beta`

---

## Phase 3: 64-Bit Native Port & Tcl/Tk 9.x Readiness
*Goal: Native 64-bit builds across Windows 11, Linux, and macOS.*

- [ ] Audit C code for 64-bit pointer safety (replace pointer-to-`long`/`int` casts in `ClientData` callbacks with `intptr_t` / `uintptr_t` / `void *`)
- [ ] Enable strict compiler warnings (`-Wall -Wextra` / `/W4`) and native `x64` targets (`CMakeLists.txt` / GNU `Makefile`)
- [ ] Prepare Tcl/Tk C API and scripts for **Tcl/Tk 9.x**:
  - [ ] Strip removed `CONST` / `CONST84` macros and update string/list lengths to `Tcl_Size`
  - [ ] Replace `~` path expansion with `file home` / `file tildeexpand`
  - [ ] Ensure strict UTF-8 encoding across all `.tcl`, `.msg`, and `lib/edit/*.txt` files
  - [ ] Update octal literals (`077` → `0o77`) and remove deprecated `case` commands
- [ ] Tag release: `v0.3.0-beta`

---

## Phase 4: Regression Harness & Incremental Engine Updates
*Goal: Advance Vanilla Angband through minor-version checkpoints without breaking the Tk frontend.*

- [ ] Build headless Tcl regression test suite using fixed RNG seeds (dungeon gen, monsters, combat, save/load)
- [x] Advance Vanilla Angband to `2.9.3` (`AngbandTk 2.9.3r1` + `borg.dll` updated for `p_class.txt`/`c_info`)
- [ ] Advance Vanilla Angband to `3.0.9` → run regression suite → tag `v0.5.0-beta`
- [ ] Advance Vanilla Angband to `3.5.1` (updating `player_type`/`object_type` accessors) → run regression suite → tag `v0.6.0-beta`
- [ ] Build thin C state-adapter layer (static pointers for active `struct player *` and `struct chunk *`) to bridge the 4.0 global-array removal
- [ ] Advance Vanilla Angband to `4.2.x` → run regression suite → tag `v0.7.0-beta`

---

## Phase 5: Feature Backporting Across Variants & 1.0 Release
*Goal: Bring modern QoL features into KAngband, OAngband, and ZAngband while preserving their unique mechanics.*

- [x] Upgrade **ZAngbandTk** from `2.4.0` to **Zangband 2.6.2** (`ZAngbandTk 2.6.2r1`: fields engine, fractal scrolling wilderness, updated `lib/` assets, and `src/common/` compatibility)
- [ ] Backport modern subsystems into **ZAngbandTk** (preserving wilderness, chaos patrons, mutations) → tag `v0.8.0-beta`
- [x] Upgrade **KAngbandTk** to final upstream **Kangband 2.9.3r1** (Angband 2.9.3 rebase: `p_class.txt`/`c_info`, `lib/quest/`, new plot quests, and 2.9.3/2.9.3r1 bugfixes)
- [ ] Backport modern subsystems into **KAngbandTk** (preserving quests, arena) → tag `v0.9.0-beta`
- [x] Upgrade **OAngbandTk** from `0.5.1` to final upstream **Oangband 1.1.0** (`OAngbandTk 1.1.0r1`: refactored combat engine `monattk.c`/`monmove.c`, externalized `lib/edit/` data files, item sets, specialties, and monster traps)
- [ ] Backport modern subsystems into **OAngbandTk** (preserving combat math, specialties) → tag `v0.9.5-rc1`
- [ ] Final cross-platform packaging, documentation, and stability pass → tag **`v1.0.0`**
