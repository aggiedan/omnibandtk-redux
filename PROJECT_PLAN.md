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
- [x] Verify all 4 original variants launch and play cleanly (`AngbandTk`, `ZAngbandTk`, `KAngbandTk`, `OAngbandTk`)
- [x] Verify character creation, gameplay, tombstone, zipped character record dumps (`TclZip`), and Hall of Fame across variants
- [x] Tag release: `v0.1.0-beta`

---

## Phase 2: Tcl/Tk 8.6.18 Migration, SDL3 Audio & Core Variant Upgrades
*Goal: Modernize the runtime, audio, and build stack on Tcl/Tk 8.6.18 + SDL3 and bring the original 4 variants to their cleanest pre-3.0 / final classic checkpoints.*

- [x] **Tcl/Tk 8.6.18 & zlib 1.4 Migration** → tag `v0.1.5-beta`
  - [x] Migrate `interp->result` to `Tcl_SetObjResult` / `Tcl_GetStringResult`, fix Tk 8.6 `CONST86` / `TkFontAttributes.size` / `TkTreeCtrl` / `msgcat` 1.6 APIs
  - [x] Replace native `tclzip.dll` with pure-Tcl 8.6 `TclZip` (`lib/TclZip/tclzip.tcl`)
  - [x] Automate Windows builds with `CMakeLists.txt` + `CMakePresets.json` (`mingw32` preset)
- [x] **Cross-Platform SDL3 Audio** → tag `v0.2.0-beta`
  - [x] Build 32-bit `SDL3 3.4.22` and `SDL3_mixer 3.2.6` into `deps/SDL3/`
  - [x] Implement unified `sound-sdl3.dll` and `music-sdl3.dll` plugins, removing proprietary BASS
- [x] **Core Variant Checkpoints** → tag `v0.3.1-beta`
  - [x] **AngbandTk `2.9.3r1`** — Vanilla Angband `2.9.3` + `borg.dll` (`apw292` / `ldl293`)
  - [x] **KAngbandTk `2.9.3r1`** — Final Kangband `2.9.3r1` with plot quests and arena
  - [x] **OAngbandTk `1.1.0r1`** — Final OAngband `1.1.0` with refactored combat, item sets, specialties, and monster traps
  - [x] **ZAngbandTk `2.6.2r1`** — ZAngband `2.6.2` with fields engine, scrolling wilderness, torchlight, and full UI hook parity
- [x] Document porting workflow & mandatory TNB hook checklist in [`docs/VARIANT_PORTING.md`](docs/VARIANT_PORTING.md)
- [x] Global QoL polish (hover-to-scroll mouse wheel, complete race/class descriptions & icons)

---

## Phase 3: Variant Collection Expansion & Playtesting *(Current Focus)*
*Goal: Expand OmnibandTk Redux into a comprehensive museum and launcher of classic Angband variants—ordered progressively from Nick McConnell's [`AngbandPlus`](http://nickmcconnell.github.io/AngbandPlus/) catalog plus ArchiveRL/upstream checkpoints. Preserve each variant's authentic mechanics and credit individual authors/licenses in `LICENSE.md`, `README.md`, and in-game docs.*

### Completed Phase 3 Ports *(14 New + 4 Core = 18 Playable Variants)*

| Variant | Version | Baseline / Source | Highlights |
| :--- | :--- | :--- | :--- |
| **AngbandTk-2.8.3** | `2.8.3r1` | Angband `2.8.3` | Side-by-side classic Vanilla Angband `2.8.3` checkpoint & 2.8.x drop-in baseline (`58/58` hooks, `ldl283`) |
| **AnimebandTk** | `0.6.1` | Angband `2.9.3` (`AngbandPlus`) | Anime-themed variant, custom races/classes/items |
| **CthAngbandTk** | `4.1.0` | ZAngband (`AngbandPlus`) | Lovecraftian skill-based engine, 27 skills, 13 templates, Skills tab |
| **D11AngbandTk** | `1.1.0` | Angband `2.9.3` (`AngbandPlus`) | Underdark theme, Drow/Drider powers, Quick Spells, backpack artifact |
| **DiscbandTk** | `0.0.5` | ZAngband `2.4.0` (`lspace.org`) | Discworld-themed variant ported atop `ZAngbandTk-2.4.0` |
| **DrangbandTk** | `2.9.9` | Angband `2.9.x` (`ArchiveRL`/`AngbandPlus`) | 10 playable dragon races, breath weapons, 6 ring slots, `58/58` hooks |
| **EasybandTk** | `2.3.0` | Angband `2.9.2` | Beginner-friendly variant, `PowPlayer`/`Snip` races, auto-squelch, `58/58` hooks, `ldl230` |
| **EyAngbandTk** | `0.5.2` | Angband `2.9.x` (`AngbandPlus`) | Revamped magic, traps, alchemy, `INVEN_MUSIC` slot, `*-ey.c` adapters |
| **FrazbandTk** | `0.4.1` | ZAngband `2.6.2` (`ArchiveRL`) | New magic system, Wizardry realm, difficulty levels, improved AI |
| **GumbandTk** | `2.3.2` | ZAngband (`AngbandPlus`) | 23 races, 14 classes, 7 magic realms, psyche, `58/58` hooks |
| **PsiAngbandTk** | `1.3.0` | Angband `2.9.2` (`ArchiveRL`) | Psionicist class, Psionic Foci, trap kits, Bookstore, force walls, `58/58` hooks, `ldl130` |
| **SangbandTk** | `1.0.2` | Angband `3.0.x` (`AngbandPlus`) | Classless 36-skill / 65-talent system, `58/58` hooks (**3.0.x anchor**) |
| **SteambandTk** | `0.4.1` | Angband `2.9.x` (`AngbandPlus`) | Victorian steampunk, 25 races, 225 skills, 18 new `TV_*`, `*-steam.c` |
| **ZAngbandTk-2.4.0** | `2.4.0r7` | ZAngband `2.4.0` | Side-by-side classic ZAngband `2.4.0` checkpoint |

- [x] Automated headless smoke tests & hook auditing (`scripts/smoke_test.ps1 -All` + `scripts/import_variant.py --audit-hooks`)
- [x] 15-variant collection & modular LDLBorg milestone → tag **`v0.4.0-beta`**

---

### AngbandPlus 6-Wave Expansion Roadmap

| Wave | Focus | Anchor / Baseline | Scope |
| :---: | :--- | :--- | :--- |
| **1** | Immediate Drop-Ins | Existing 2.8.3/2.9.3, OAngband, ZAngband, CthAngband, EyAngband adapters | Side-by-side Angband `2.8.3` + staged & classic forks |
| **2** | 3.0.x Pure-C Variants | `SangbandTk 1.0.2` *(complete)* | Side-by-side Angband `3.0.9` + 10 post-2.9.3 pure-C variants |
| **3** | Hengband → PosChengband Dynasty | New `HengbandTk` C-to-Tk bridge | 11 variants (highest-ROI new trunk) |
| **4** | Lua-Embedded Variants (PernAngband → ToME 2 & ZAngband 2.7+) | `ZAngbandTk-2.4.0` + `reference/pernangband-5.1.1/` | 10+ variants (incremental Lua-to-Tcl bridge) |
| **5** | Modernized 3.1+ / 4.x C Codebases | New modern-Angband adapter (`struct player`/`chunk`) | 7+ modern variants *(aligns with Phase 4 Track A)* |
| **6** | Heavy Custom-UI Standalone Forks | Custom Tcl windows | 2 variants (`Sil`, `Sil-Q`) |

---

#### Wave 1: Immediate Drop-Ins *(Exact Existing Baselines)*
*Fork directly off wired engines; porting is mostly `k_info`/`r_info` parsing, birth options, and light `tnb-*.c` adjustments.*

- **Vanilla 2.7.x – 2.9.x Sub-Tree** *(Template: `AngbandTk 2.9.3` / `D11AngbandTk` / `DrangbandTk`)*
  - [x] **Angband `2.8.3`** *(side-by-side `AngbandTk-2.8.3`)* — classic 2.8.3 milestone & drop-in baseline for 2.8.x forks
  - [ ] **EricAngband `2.8.3`** *(staged: `reference/ericangband-2.8.3/`)* — pure-C `2.8.3` drop-in with built-in borg sources
  - [ ] **Goingband `2.8.3`** *(staged: `reference/goingband-2.8.3/`)* — pure-C `2.8.3` drop-in
  - [ ] **GWAngband `2.8.3v3`** *(staged: `reference/gwangband-2.8.3/`)* — pure-C `2.8.3` drop-in
  - [ ] **Ingband `0.2.0`** *(staged: `reference/ingband-0.2.0/`)* — pure-C `2.8.2`/`2.8.3` drop-in
  - [ ] **JLE Angband `2.9.3`** *(staged: `reference/jleangband-2.9.3/`)* — pure-C `2.9.3` drop-in (`13` edit files)
  - [ ] **Multiband `1.1.4`** *(staged: `reference/multiband-1.1.4/`)* — multi-classing Angband `2.9.2` variant
  - [x] **PsiAngband `1.3.0`** *(ported to `variant/PsiAngbandTk/`)* — psionics-focused variant (`Psiband`) with Psionicist class, Psionic Foci, trap kits, Bookstore, `58/58` hooks, `ldl130`
  - [ ] **2.8.x / 2.9.x Drop-Ins:**
    - `Jackband`, `Minimal`, `MJBand`, `Neoband`, `NewAngband`, `NewArtAngband`, `NTAngband`, `NuAngband`, `PAngband`, `PCAngband`, `PrfnoffAngband`, `PziAngband`
    - `QAngband`, `QuAngband`, `Questband`, `Quickband`, `RandomBand`, `Rangband`, `RobertAngband`, `SBFband`, `STAngband`, `TeamAngband`, `TinyAngband`, `Weird`, `Yin-YAngband`

- **OAngband Sub-Tree** *(Template: `OAngbandTk 1.1.0`)*
  - [ ] **FAangband** (early 0.x builds forked from OAngband `0.7.0`; modern `1.4.4` is in Wave 5), **FAangbandCE**, **Craftband** (OAngband / 3.0.x crafting fork)

- **ZAngband 2.1.x – 2.6.x & CthAngband Sub-Trees** *(Template: `ZAngbandTk`, `GumbandTk`, `CthAngbandTk`)*
  - [ ] **ZAngband `2.2.8`** *(staged: `reference/zangband-2.2.8/`)* → **GSNband `2.1`**
  - [ ] **CthAngband `5.0.0`** *(staged: `reference/cthangband-5.0.0/` — flat dir layout, capitalized filenames)* → **Hellband `0.8.8`**, **sCthangband**, **CatHAngband**
  - [ ] **Other Pure-C ZAngband Forks:** `Anquestria`, `Borgband`, `Diabloband`, `Dungeon City`, `DvEband`, `Kamband`, `SillyBand`, `Touhou Angband`, `XBand`

- **EyAngband Sub-Tree** *(Template: `EyAngbandTk 0.5.2`)*
  - [ ] **FayAngband `1.1.1`** *(staged: `reference/fayangband-1.1.1/`)* — EyAngband-style `cmd-*.c` pure-C fork ("Tough but Fairy": proficiencies, critical wounds, tactical range)
  - [ ] **Halls of Mist `1.3.2`** — direct EyAngband fork; reuse `*-ey.c` hooks and add custom subwindow/status bars for transparent combat math

---

#### Wave 2: 3.0.x Pure-C Variants *(Unlocked by `SangbandTk`)*
*`Sangband 1.0.2` already provides the 3.0.x `p_ptr`/`op_ptr` and squelch hooks for the remaining post-2.9.3 pure-C variants.*

- [x] **Sangband `1.0.2`** *(3.0.x anchor — completed in `variant/SangbandTk/`)*
- [ ] **GilAngband `0.1.0`** — Vanilla 3.0.5 + Monster Lite + squelch *(lightest 3.0.x testbed)*
- [ ] **NPPAngband** — Vanilla 3.0.x major variant with quests, monster lore, and squelch
  - [ ] **Posband `0.9.9`** *(staged: `reference/posband-0.9.9/`)* — Vanilla `3.0.3` / `NPPAngband 0.3.1` pure-C fork (`0.9.9a1`, monster possession & gzip savefiles)
- [ ] **DaJAngband** — Vanilla 3.0.x
- [ ] **Unangband** — Vanilla 3.0.x *(complex terrain/ecology; strong stress test for 3.0.x TNB hooks)*
  - [ ] **Friendband `0.0.1`** *(staged: `reference/friendband-0.0.1/`)* — forked from `Unangband 0.6.6` (3.0.x pure-C)
- [ ] **Ironband** — Vanilla 3.0.x
- [ ] **Chocolate Angband** — Vanilla 3.0.x / 3.1.x
- [ ] **Angband `3.0.9`** *(side-by-side `AngbandTk-3.0.9`)* — classic 3.0.9 milestone & drop-in baseline for 3.0.9 forks
- [ ] **eband `3.0.9ef2`** *(staged: `reference/eband/`)* — Vanilla `3.0.9` pure-C fork *(port after `Angband 3.0.9`)*
- [ ] **BAngband** — *(port after `Angband 3.0.9`; note: staged `reference/bangband/` is Sean Marsh's pre-2.7 Moria-era C source with no `defines.h` or `lib/edit/*.txt`)*

---

#### Wave 3: The Hengband → PosChengband Dynasty *(11 Variants)*
*Pure-C ZAngband 2.2.x fork (no Lua). Building one `HengbandTk` bridge unlocks 10 major descendants.*

- [ ] **Hengband** — parent C-to-Tk bridge (dual Japanese/English `_()` macros & expanded equipment slots)
- [ ] **Direct Hengband Forks:** `XAngband`, `Entroband`, `TOband` (Tactics Ogre), `Zaiband`, `Chengband`
- [ ] **PosChengband `7.3.5`** *(staged: `reference/poschengband-7.3.5/` — `212` C / `70` H files, `84` edit files, custom `c-str`/`c-vec` containers)* — merges Posband monster possession + Chengband *(requires dynamic equipment-slot layout in Tk for monster forms)*
- [ ] **PosChengband Descendants:** `ComPosband`, `RePosband`, `Oposband`, `FrogComposband`

---

#### Wave 4: Lua-Embedded Variants *(PernAngband → ToME 2 & ZAngband 2.7+)*
*Chronological porting atop `ZAngbandTk-2.4.0` / `ZAngbandTk 2.6.2` lets us build the Lua-to-Tcl bridge incrementally.*

- [ ] **ZAngband `2.7.4c` / `2.7.5-pre1`** *(staged: `reference/zangband-2.7.4c/`, `reference/zangband-2.7.5-pre1/` — embedded Lua)* → **PrfnoffZangband**, **Z+Angband**, **Zceband**
- [ ] **PernAngband `5.1.1`** *(staged: `reference/pernangband-5.1.1/`)* — build atop `ZAngbandTk-2.4.0`
- [ ] **ToME `2.3.x`** — evolved directly from PernAngband 5.x
- [ ] **ToME 2 Forks:** `Conglomoband`, `ToME-ah`, `ToME-SX`, `TFork`, `FuryBand` (ToME 2 + Theme + T-Plus)

---

#### Wave 5: Modernized 3.1+ / 4.x C Codebases *(7+ Variants)*
*Uses heavily refactored modern Angband C (`ui-*.c`, `z-rand.c`, restructured `struct player` / `struct chunk`); requires a dedicated modern-Angband adapter.*

- [ ] **Angband (`3.1+` / `4.x`)** & **Angband64** / **Angband65** / **Angband-tr**
- [ ] **Jackalband `0.1.1`** *(staged: `reference/jackalband-0.1.1/`)* — forked from `Angband 4.2.0` (`190` C / `178` H files, reworked blows & weapon weights)
- [ ] **FAangband `1.4.4`** *(staged: `reference/fangband/`)* — modern 3.x OAngband/FAangband C codebase (`109` C / `94` H files)
  - [ ] **Ponyband `0.3.0`** *(staged: `reference/ponyband-0.3.0/`)* — forked from `FAangband 1.2.6` (`104` C / `89` H files, modern 3.x C codebase)
- [ ] **Xygos** — modern Angband 4.x sci-fi fork by Nick McConnell
- [ ] **AlexAngband** — later 3.x / 4.x fork

---

#### Wave 6: Heavy Custom-UI Standalone Forks *(2 Variants)*
*Heavily rewritten combat, stealth, grid visibility, and UI panels requiring custom Tcl windows.*

- [ ] **Sil** & **Sil-Q** — forked from NPPAngband

---

### Phase 3 Milestone
- [ ] Extended playtesting, icon/tileset mapping, and bugfixing across the collection → tag **`v0.5.0-beta`**

---

## Phase 4: Future Direction *(Post-Collection Decision Point)*
*Once the variant collection is thoroughly playtested, prioritize the next major track:*

### Track A: Era-Selectable Vanilla Angband Milestones
- [ ] Maintain side-by-side selectable Vanilla Angband checkpoints (`2.8.3`, `2.9.3`, `3.0.9`, `3.5.1`, and/or `4.2.x` via a thin C state-adapter for `struct player *` / `struct chunk *`) rather than overwriting classic versions

### Track B: 64-Bit Native Builds & Tcl/Tk 9.x Readiness
- [ ] **64-bit native Windows (`x64`) on Tcl/Tk 8.6.18** *(independent of Tcl 9)*
  - [ ] Audit C code for 64-bit pointer safety (`ClientData` casts → `intptr_t` / `uintptr_t` / `void *`)
  - [ ] Build 64-bit `Tcl/Tk 8.6.18`, `SDL3`, `TkTreeCtrl`, `Tkhtml 3.0`, and add `x64` CMake preset
- [ ] **Tcl/Tk 9.x Migration** *(deferred until Tcl 8.6.x approaches EOL or 9.x-ready extensions are warranted)*
  - [ ] Strip removed `CONST` / `CONST84` macros and update string/list lengths to `Tcl_Size`
  - [ ] Replace `~` path expansion with `file home` / `file tildeexpand`
  - [ ] Ensure strict UTF-8 encoding across all `.tcl`, `.msg`, and `lib/edit/*.txt` files
  - [ ] Update octal literals (`077` → `0o77`) and remove deprecated `case` commands
  - [ ] Upgrade `TkTreeCtrl` (2.4.x+) and `Tkhtml 3.0` for Tcl 9 compatibility

---

## Phase 5: Packaging, Cross-Platform Polish & 1.0 Release
- [ ] Standalone release packaging, documentation, and final stability pass → tag **`v1.0.0`**
