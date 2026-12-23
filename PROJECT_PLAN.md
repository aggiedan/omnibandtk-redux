# OmnibandTk Redux — Master Project Plan

## Workflow & AI Delegation Rules
- **Version Control:** Tag every completed phase and milestone checkpoint using project SemVer (`v0.1.0-beta`, `v0.1.5-beta`, `v0.2.0-beta`, `v0.3.0-beta`, etc., through `v1.0.0`).
- **Local LLM (`antigravity-coder` via MCP):** Use for file summaries, listing `#define` macros, drafting build boilerplate, and triaging 5–10 line compiler error batches.
- **Cloud Orchestrator (Antigravity Pro):** Reserve for multi-file refactoring, cross-platform linker errors, variant porting & TNB hook wiring, and architectural planning.

---

## Phase 1: Multi-Variant Tcl/Tk 8.5.7 Baseline (`angbandplus-omnibandtk`)
*Goal: Establish a clean, reproducible Windows build of all 4 original variants using the unified Tcl/Tk 8.5.7 codebase from `angbandplus-omnibandtk`.*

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

## Phase 2: Tcl/Tk 8.6.18 Migration, SDL3 Audio & Original Variant Upgrades
*Goal: Modernize the runtime/audio/build stack on Tcl/Tk 8.6.18 + SDL3 and bring the original 4 variants to their cleanest pre-3.0 / final classic checkpoints.*

- [x] Upgrade C extensions and Tcl/Tk runtime from **8.5.7** to **8.6.18** (with **zlib 1.4**):
  - [x] Replace direct `interp->result` access with `Tcl_SetObjResult` / `Tcl_GetStringResult` APIs (`canv-widget.c`, `TclTk-dll.c`)
  - [x] Fix Tk 8.6 `CONST86` option-proc signatures, `TkFontAttributes.size` (`double` → `int`), `TkTreeCtrl` `Tcl_GetLongFromObj`, and `msgcat` 1.6 `$ns $loc` dictionary layout
  - [x] Replace legacy native `tclzip.dll` with pure-Tcl 8.6 `TclZip` using built-in `zlib` (`lib/TclZip/tclzip.tcl`)
  - [x] Automate Windows builds via `CMakeLists.txt` + `CMakePresets.json` (`mingw32` preset), removing legacy Jam/Cygwin and Tcl/Tk 8.5 leftovers
  - [x] Tag milestone: `v0.1.5-beta`
- [x] Rework audio layer with **SDL3 3.4.22 / SDL3_mixer 3.2.6**:
  - [x] Build 32-bit `SDL3.dll` and `SDL3_mixer.dll` (WAV, MP3, OGG/Vorbis, FLAC, MIDI) into `deps/SDL3/`
  - [x] Implement unified `sound-sdl3.dll` and `music-sdl3.dll` plugins and drop legacy proprietary BASS
  - [x] Tag release: `v0.2.0-beta`
- [x] Upgrade all 4 original variants to their classic checkpoints (keeping Vanilla Angband at `2.9.3` and Zangband at `2.6.2` to stay on the clean pre-3.0 architecture):
  - [x] **AngbandTk `2.9.3r1`** (Vanilla Angband `2.9.3` + `borg.dll` updated for `p_class.txt`/`c_info`)
  - [x] **KAngbandTk `2.9.3r1`** (final upstream Kangband `2.9.3r1` with plot quests and arena)
  - [x] **OAngbandTk `1.1.0r1`** (final upstream Oangband `1.1.0` with refactored combat engine, item sets, specialties, monster traps, and `Beorning` race)
  - [x] **ZAngbandTk `2.6.2r1`** (Zangband `2.6.2` with fields engine, fractal scrolling wilderness, `Ghoul` race, torchlight shading, spell/projectile animations, and full UI hook parity)
- [x] Document the variant porting workflow and mandatory TNB hook checklist in [`docs/VARIANT_PORTING.md`](docs/VARIANT_PORTING.md)
- [x] Quality-of-life UI polish (global hover-to-scroll mouse wheel, complete race/class descriptions and icons across all 4 variants)
- [x] Playtest & stabilize the 4 upgraded core variants + initial Phase 3 ports (`AnimebandTk`, `CthAngbandTk`, side-by-side `ZAngbandTk-2.4.0`) → tag **`v0.3.1-beta`**

---

## Phase 3: Variant Collection Expansion & Long-Term Playtesting (Current Focus)
*Goal: Expand OmnibandTk Redux into a rich museum/launcher of classic Angband variants using the pre-staged sources in `reference/`, followed by thorough playtesting and debugging. Backporting modern Angband features into these variants is explicitly out of scope — preserve each variant's authentic mechanics.*

*All 7 reference variant source trees below were archived from **Nick McConnell's [`AngbandPlus`](https://github.com/NickMcConnell/AngbandPlus)** repository (individual variant authors, changelogs, and original licenses will be credited in `LICENSE.md`, `README.md`, and in-game docs as each variant is integrated):*

- [x] **Steamband `0.4.1`** (`variant/SteambandTk/`, from [`AngbandPlus/tree/Steamband`](https://github.com/NickMcConnell/AngbandPlus/tree/Steamband)) — Victorian steampunk variant by Courtney Campbell (ported with dedicated `*-steam.c` adapters, 25 races, 9 classes, 225 skills, 18 new `TV_*` item types, full TNB hooks, and modular LDLBorg `ldl041s`)
- [x] **Animeband `0.6.1`** (`variant/AnimebandTk/`, from [`AngbandPlus/tree/Animeband`](https://github.com/NickMcConnell/AngbandPlus/tree/Animeband)) — anime-themed Angband 2.9.3 derivative (initial port building & launching; ready for playtesting)
- [x] **EyAngband `0.5.2`** (`variant/EyAngbandTk/`, from [`AngbandPlus/tree/EyAngband`](https://github.com/NickMcConnell/AngbandPlus/tree/EyAngband)) — revamped magic, traps, alchemy, and races (ported with dedicated `*-ey.c` adapters, 13 races, 9 classes, `INVEN_MUSIC` slot, and full TNB hook parity)
- [ ] **Sangband `1.0.2`** (`reference/sangband-1.0.2/`, [`AngbandPlus/tree/Sangband`](https://github.com/NickMcConnell/AngbandPlus/tree/Sangband)) — skill-based Angband (final release)
- [x] **D11Angband `1.1.0`** (`variant/D11AngbandTk/`, from [`AngbandPlus/tree/D11Angband`](https://github.com/NickMcConnell/AngbandPlus/tree/D11Angband)) — Underdark-themed Angband 2.9.3 derivative (ported with Drow/Drider powers, attribute training, customizable Word of Recall depth, Quick Spells, backpack storage artifact, and full TNB hook parity)
- [x] **CthAngband `4.1.0`** (`variant/CthAngbandTk/`, from [`AngbandPlus/tree/CthAngband`](https://github.com/NickMcConnell/AngbandPlus/tree/CthAngband)) — Lovecraftian skill-based variant (ported with all 27 skills, 13 templates, birth magic-school picker, Skills progress-bar tab, remapped icons across all 8 tilesets, and full TNB hook parity)
- [x] **Gumband `2.3.2`** (`variant/GumbandTk/`, [`AngbandPlus/tree/Gumband`](https://github.com/NickMcConnell/AngbandPlus/tree/Gumband)) — classic Zangband-era variant by Joseph W. Dixon & R. Dan Henry (ported with 23 races, 14 classes, `TV_AXE`, `tnb-gum.c` adapter, savefile metadata reader, and full `58/58` TNB hook parity)

*Additional staged reference variants (archived via **ArchiveRL**, L-Space, and upstream Zangband releases):*

- [ ] **CthAngband `5.0.0`** (`reference/cthangband-5.0.0/`, via **ArchiveRL**) — later Cthangband 5.x release
- [x] **Discband `0.0.5`** (`variant/DiscbandTk/`, Zangband `2.4.0` + Joel Kleitman's Discworld files from [`lspace.org/games/discband`](https://www.lspace.org/games/discband/)) — Discworld-themed Zangband `2.4.0` variant (ported atop `ZAngbandTk-2.4.0` with full tileset, audio, and TNB hook parity)
- [x] **Drangband `2.9.9`** (`variant/DrangbandTk/`, from **ArchiveRL** + [`AngbandPlus/tree/DrAngband`](https://github.com/NickMcConnell/AngbandPlus/tree/DrAngband)) — dragon-themed Angband variant (ported with 10 playable dragon races, Pixie/Yeek, Wizard class, `tnb-drang.c` adapter, and full `58/58` TNB hook parity)
- [x] **Frazband `0.4.1`** (`variant/FrazbandTk/`, via **ArchiveRL**) — Zangband `2.6.2`-based variant by Benjamin Mann (ported atop `ZAngbandTk` with new magic system, Wizardry realm, difficulty levels, improved monster AI/groups, savefile metadata parser, and full TNB hook parity)
- [ ] **Multiband `1.1.4`** (`reference/multiband-1.1.4/`, via **ArchiveRL**) — multi-classing Angband variant
- [ ] **PernAngband `5.1.1`** (`reference/pernangband-5.1.1/`, via **ArchiveRL**) — DarkGod's Pern/Tolkien variant (predecessor to ToME)
- [ ] **PsiAngband `1.3.0`** (`reference/psiangband-1.3.0/`, via **ArchiveRL**) — psionics-focused Angband variant (`Psiband`)
- [ ] **Zangband `2.2.8` / `2.7.4c` / `2.7.5-pre1`** (`reference/zangband-2.2.8/`, `reference/zangband-2.7.4c/`, `reference/zangband-2.7.5-pre1/`) — additional Zangband era milestones

- [x] Build headless Tcl smoke/regression checks across all variants (`scripts/smoke_test.ps1 -All` + `scripts/import_variant.py --audit-hooks`)
- [ ] Extended playtesting, icon/tileset mapping, and bugfixing across the full collection → tag `v0.5.0-beta`

---

## Phase 4: Future Direction (Post-Collection Decision Point)
*Once the variant collection is complete and thoroughly playtested, choose the next major track (order TBD):*

### Track A: Era-Selectable Vanilla Angband Versions (or Advancing Angband)
- [ ] Evaluate adding side-by-side selectable Vanilla Angband milestones (e.g. `Angband 2.9.3`, `Angband 3.0.9`, `Angband 3.5.1`, and/or `4.2.x` via a thin C state-adapter for `struct player *` / `struct chunk *`) rather than overwriting the classic `2.9.3` variant

### Track B: 64-Bit Native Builds & Tcl/Tk 9.x Readiness
- [ ] **64-bit native Windows (`x64`) on Tcl/Tk 8.6.18** (can be done independently of Tcl 9):
  - [ ] Audit C code for 64-bit pointer safety (`ClientData` casts → `intptr_t` / `uintptr_t` / `void *`)
  - [ ] Build 64-bit `Tcl/Tk 8.6.18`, `SDL3`, `TkTreeCtrl`, `Tkhtml 3.0`, and `x64` CMake preset
- [ ] **Tcl/Tk 9.x Migration** (deferred until Tcl 8.6.x approaches EOL or 9.x-ready `TkTreeCtrl`/`Tkhtml` are warranted):
  - [ ] Strip removed `CONST` / `CONST84` macros and update string/list lengths to `Tcl_Size`
  - [ ] Replace `~` path expansion with `file home` / `file tildeexpand`
  - [ ] Ensure strict UTF-8 encoding across all `.tcl`, `.msg`, and `lib/edit/*.txt` files
  - [ ] Update octal literals (`077` → `0o77`) and remove deprecated `case` commands
  - [ ] Upgrade `TkTreeCtrl` (2.4.x+) and `Tkhtml 3.0` for Tcl 9 compatibility

---

## Phase 5: Packaging, Cross-Platform Polish & 1.0 Release
- [ ] Standalone release packaging, documentation, and final stability pass → tag **`v1.0.0`**
