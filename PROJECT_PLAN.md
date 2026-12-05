# OmnibandTk Redux — Master Project Plan

## Workflow & AI Delegation Rules
- **Version Control:** Tag every completed phase and minor-version checkpoint (`v2.9.2-baseline`, `v3.0.9`, `v3.5.1`, `v4.2.x`).
- **Local LLM (`antigravity-coder` via MCP):** Use for file summaries, mapping `Jamfile` targets, listing `#define` macros, drafting `CMakeLists.txt` boilerplate, and triaging 5–10 line compiler error batches.
- **Cloud Orchestrator (Antigravity Pro):** Reserve for multi-file refactoring, cross-platform linker errors, designing the C-to-Tcl state adapter, and architectural planning.

---

## Phase 1: 32-Bit Baseline (JamTk + Tcl 8.3.3)
*Goal: Reproduce Tim Baker’s original 2001 multi-variant environment as a known-good reference build.*

- [x] Initialize local Git repository (`C:\Dev\omnibandtk-redux`) and commit source baseline
- [x] Configure 32-bit compiler toolchain matching Tcl/Tk 8.3.3 (`build.cmd` / `JamTk`)
- [x] Verify shared DLL extensions (`common.dll`, `zlib.dll`, `tclzip.dll`, `tkhtml.dll`, `dbwin.dll`) and audio plugins (`sound-directsound.dll`, `sound-nocard.dll`) compile cleanly
- [x] Compile, package (`dist/OmnibandTk`), and run **AngbandTk 2.9.2r2** with graphics
- [ ] Verify audio playback (`sound-directsound.dll`) and basic gameplay in `AngbandTk`
- [ ] Integrate **KAngbandTk**, **OAngbandTk**, and **ZAngbandTk** from `sources/` into `dist/OmnibandTk/variant/`
- [ ] Capture exact build blueprint (`jam -n -dx > build_plan.txt`)
- [ ] Tag release: `v2.9.2-baseline`

---

## Phase 2: Build System Modernization (JamTk → CMake)
*Goal: Replace Perforce Jam (`jam-2.2.5`) with CMake while maintaining identical 32-bit Tcl 8.3.3 behavior.*

- [ ] Translate `JamTk` rules (`common.dll`, `tclzip.dll`, `tkhtml.dll`, `dbwin.dll`, `sound-*.dll`, `angband.exe`, and variant `.dll` plugins) into modular `CMakeLists.txt` files using `build_plan.txt`
- [ ] Compile all 4 variants + shared DLLs via CMake (32-bit, Tcl 8.3.3)
- [ ] Verify runtime parity against `v2.9.2-baseline`
- [ ] Tag release: `v2.9.2-cmake32`

---

## Phase 3: 64-Bit Port, Tcl/Tk 9.0 & Cross-Platform Audio
*Goal: Native 64-bit builds across Windows 11, Linux, and macOS.*

- [ ] Switch CMake to `x64` native toolchains (MSVC / GCC / Apple Clang) with strict warnings (`/W4` or `-Wall -Wextra`) and `find_package(TCL REQUIRED)`
- [ ] Audit C code for 64-bit pointer safety (replace pointer-to-`long`/`int` casts in `ClientData` callbacks with `intptr_t` / `uintptr_t` / `void *`)
- [ ] Upgrade Tcl/Tk C API from 8.3.3 to 9.0 (or via 8.6 stepping stone):
  - [ ] Replace `interp->result` with `Tcl_SetResult` / `Tcl_Obj`
  - [ ] Strip removed `CONST` / `CONST84` macros
  - [ ] Update string/list lengths from `int` to `Tcl_Size`
- [ ] Update `.tcl` UI scripts for Tcl 9.0:
  - [ ] Replace `~` path expansion with `file home` / `file tildeexpand`
  - [ ] Convert legacy Windows-1252/ASCII text files to strict UTF-8
  - [ ] Update octal literals (`077` → `0o77`) and remove deprecated `case` commands
  - [ ] *(Optional)* Bundle scripts and tilesets via Tcl 9 `zipfs`
- [ ] Rework audio layer with `SDL2_mixer`:
  - [ ] Isolate `MIDAS_*` calls behind a C abstraction layer (`Sound_Init`, `Sound_LoadSample`, `Sound_PlaySample`)
  - [ ] Implement `SDL2_mixer` backend via `find_package(SDL2_mixer)` for `.WAV` and tracker music (`.MOD`, `.S3M`, `.XM`, `.IT`)
- [ ] Tag release: `v2.9.2-tcl9-x64`

---

## Phase 4: Regression Harness & Incremental Engine Updates
*Goal: Advance Vanilla Angband through minor-version checkpoints without breaking the Tk frontend.*

- [ ] Build headless Tcl regression test suite using fixed RNG seeds (dungeon gen, monsters, combat, save/load)
- [ ] Advance Vanilla Angband to `v2.9.3` → run regression suite → tag `v2.9.3`
- [ ] Advance Vanilla Angband to `v3.0.9` → run regression suite → tag `v3.0.9`
- [ ] Advance Vanilla Angband to `v3.5.1` (updating `player_type`/`object_type` accessors) → run regression suite → tag `v3.5.1`
- [ ] Build thin C state-adapter layer (static pointers for active `struct player *` and `struct chunk *`) to bridge the 4.0 global-array removal
- [ ] Advance Vanilla Angband to `v4.2.x` → run regression suite → tag `v4.2.x`

---

## Phase 5: Feature Backporting Across Variants
*Goal: Bring modern QoL features into KAngband, OAngband, and ZAngband while preserving their unique mechanics.*

- [ ] Backport modern subsystems into **ZAngbandTk** (preserving wilderness, chaos patrons, mutations) → tag `zangband-modern`
- [ ] Backport modern subsystems into **KAngbandTk** (preserving quests, arena) → tag `kangband-modern`
- [ ] Backport modern subsystems into **OAngbandTk** (preserving combat math, specialties) → tag `oangband-modern`
