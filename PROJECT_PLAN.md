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
| **AngbandTk-2.8.3** | `2.8.3r3` | Angband `2.8.3` | Side-by-side classic Vanilla Angband `2.8.3` checkpoint & 2.8.x drop-in baseline (`58/58` hooks, `ldl283`) (**9/9 playtest verified**) |
| **AnimebandTk** | `0.6.1r5` | Angband `2.9.3` (`AngbandPlus`) | Anime-themed variant, custom races/classes/items |
| **CthAngbandTk** | `4.1.0r5` | ZAngband (`AngbandPlus`) | Lovecraftian skill-based engine, 27 skills, 13 templates, Skills tab |
| **D11AngbandTk** | `1.1.0r3` | Angband `2.9.3` (`AngbandPlus`) | Underdark theme, Drow/Drider powers, Quick Spells, backpack artifact (**9/9 playtest verified**) |
| **DiscbandTk** | `0.0.5r3` | ZAngband `2.4.0` (`lspace.org`) | Discworld-themed variant ported atop `ZAngbandTk-2.4.0` (**9/9 playtest verified**) |
| **DrangbandTk** | `2.9.9r3` | Angband `2.9.x` (`ArchiveRL`/`AngbandPlus`) | 10 playable dragon races, breath weapons, 6 ring slots, `58/58` hooks |
| **EasybandTk** | `2.3.0r3` | Angband `2.9.2` | Beginner-friendly variant, `PowPlayer`/`Snip` races, auto-squelch, `58/58` hooks (**9/9 playtest verified**) |
| **EyAngbandTk** | `0.5.2r3` | Angband `2.9.x` (`AngbandPlus`) | Revamped magic, traps, alchemy, `INVEN_MUSIC` slot, `*-ey.c` adapters |
| **FrazbandTk** | `0.4.1r3` | ZAngband `2.6.2` (`ArchiveRL`) | Native Tk New Magic system, Wizardry & Morphism realms, difficulty levels, improved AI (**9/9 playtest verified**) |
| **GumbandTk** | `2.3.2r3` | ZAngband (`AngbandPlus`) | 23 races, 14 classes, 7 magic realms, psyche, `58/58` hooks |
| **PsiAngbandTk** | `1.3.0r3` | Angband `2.9.2` (`ArchiveRL`) | Psionicist class, Psionic Foci, trap kits, Bookstore, force walls, `58/58` hooks |
| **SangbandTk** | `1.0.2r3` | Angband `3.0.x` (`AngbandPlus`) | Classless 36-skill / 65-talent system, `58/58` hooks *(classless 3.0.x outlier; `Angband 3.0.9b` is the true 3.0.x anchor)* |
| **SteambandTk** | `0.4.1r4` | Angband `2.9.x` (`AngbandPlus`) | Victorian steampunk, 25 races, 225 skills, 18 new `TV_*`, `*-steam.c` (**9/9 playtest verified**) |
| **ZAngbandTk-2.4.0** | `2.4.0r8` | ZAngband `2.4.0` | Side-by-side classic ZAngband `2.4.0` checkpoint (**9/9 playtest verified**) |

- [x] Automated headless smoke tests & hook auditing (`scripts/smoke_test.ps1 -All` + `scripts/import_variant.py --audit-hooks`)
- [x] 15-variant collection & modular LDLBorg milestone → tag **`v0.4.0-beta`**
- [x] 18-variant collection, capability refactor, tileset parity, deep smoke tests & 7-variant playtest checkpoint (`AngbandTk-2.8.3`, `AngbandTk-2.9.3`, `KAngbandTk`, `OAngbandTk`, `SteambandTk`, `ZAngbandTk-2.4.0`, `ZAngbandTk-2.6.2`) → tag **`v0.4.1-beta`**
- [x] Playtest Passes #11–#14 (11/18 playtested: `+ D11AngbandTk`, `DiscbandTk`, `EasybandTk`, `FrazbandTk`), 18-variant `birth-tnb.c` audit, native Frazband New Magic & Z262 Squelch, Assign ASCII, and clean `DevBorgs` release packaging → tag **`v0.4.2-beta`**

---

### Pre-Port #19 Gate: Architecture Hardening, Tileset Parity & Playtesting *(Active Priority)*
*Pause new variant ports until the shared frontend, tooling, tilesets, and all 18 existing ports are hardened and playtested. This prevents `#ifdef` collapse and copy-paste debt from compounding across the remaining ~90 variants.*

1. **Capability-Based Frontend Refactor (`src/common/` & `tk/`):**
   - [x] Introduce per-variant `ldl-config.h` capability macros (`LDL_SOUND_1ARG`, `LDL_LORE_IN_R_INFO`, `LDL_LORE_NO_R_PREFIX`, `LDL_HAS_SKILLS`, `LDL_STATIC_RACE_INFO`, `LDL_STATIC_CLASS_INFO`, `LDL_HAS_BUILDINGS`, `LDL_HAS_Z_SUBSYSTEMS`, `LDL_OPT_STYLE`, etc.) + `src/common/ldl-config-defaults.h`, replacing compound variant-name `#if defined(...)` chains across 15 `src/common/*.c` files, `tnb.h`, `sound.h`, and converting flag-existence guards in `r_info.c` / `mon_memory.c` to `#ifdef RF*`
   - [x] Consolidate remaining shared adapter helpers (`macro_delete`, `store_cost`, `sense_chance`, `keyword_term_color`, `item_tester_hook_cast`/`study`) into `src/common/util-tnb.c` defaults (guarded by `LDL_CUSTOM_*` macros), fix `GumbandTk` `store_cost()` signature mismatch, remove dead `objcmd_building`/`get_virtues` stubs, and consolidate 10 duplicated `*_sound_bridge` functions into shared `ldl_sound_bridge()` in `src/common/sound.c`
   - [x] Update `src/common/setting.c` to use `LDL_OPT_STYLE`, a single unified `ldl_compat_defaults[]` table, and dynamic on-demand auto-registration in `Setting_FromObj()` instead of per-variant `*_compat[]` tables
   - [x] Consolidate shared LDLBorg scaffold boilerplate (`src/common/borg_probe.h` and `src/common/borg_ldl_core.h`, eliminating 17 duplicate `borg_probe.h` copies and shrinking 16 variant `borg_*.c` files to thin macro adapters; defer wiring LDLBorg on new ports until after playtesting)
2. **Tileset Assignment Audit & Remapping (13 Phase-3 Ports):**
   - [x] Add a `*-assign` vs. `r_info`/`k_info`/`f_info` (and `monster`/`object`/`terrain`) index-drift checker and multi-donor name/symbol auto-mapper (`--audit-tiles` / `--remap-tiles`) to `scripts/import_variant.py` (integrated into `--audit-hooks`)
   - [x] Remap copied vanilla `*-assign` tilesets across all 11 divergent Phase-3 ports (`SteambandTk`, `SangbandTk`, `EyAngbandTk`, `EasybandTk`, `GumbandTk`, `AnimebandTk`, `DiscbandTk`, `DrangbandTk`, `PsiAngbandTk`, `FrazbandTk`, `D11AngbandTk`) and verify `AngbandTk-2.8.3` (`0` drifted/stale) + 18/18 smoke tests PASS
3. **Deepen Automated Verification (`scripts/smoke_test.ps1`):**
   - [x] Upgrade headless smoke tests from startup/exit-only to a full **birth → move/step → character dump → save → `savefile_info` → reload** cycle per variant (`.\scripts\smoke_test.ps1 -All -Deep`, verified 18/18 PASS alongside 18/18 fast startup PASS), catching and fixing 20+ real gameplay/save/reload bugs across all 18 variants (including missing `mode` arg in `fd_make()` across 10 variants, `EyAngbandTk` town vault & sound table OOB crashes, `ZAngbandTk`/`FrazbandTk`/`GumbandTk` `validate_bg()` & home dump crashes, `KAngbandTk` duplicate checksum, `GumbandTk` reload hang, and `OAngbandTk`/`D11AngbandTk`/`SangbandTk`/`SteambandTk`/`EasybandTk`/`PsiAngbandTk` birth/flavor/equipment bugs)
4. **Structured Playtest Pass Across All 18 Variants (11/18 Complete):**
   - [ ] Playtest remaining 7 Tier 3 Phase-3 ports (`AnimebandTk`, `CthAngbandTk`, `DrangbandTk`, `EyAngbandTk`, `GumbandTk`, `PsiAngbandTk`, `SangbandTk`) covering birth/point-buy, town/stores, dungeon transitions (`g_cave_hgt`/`wid`), spells/skills/powers, save/load, and death/tombstone
   - [ ] Tag stabilized 18-variant checkpoint → **`v0.5.0-beta`** before resuming Wave 1 / Wave 2 ports

---

### AngbandPlus 6-Wave Expansion Roadmap

> **Porting Order & Difficulty Key** *(reevaluated after each completed anchor port to maximize reuse)*:
> - **`#1`, `#2`, …** — Recommended porting order **within each wave** (lowest number = do next; accounts for both ease and anchor reuse).
> - **`[1/10]` – `[10/10]`** — Perceived porting difficulty right now (`1–2` = trivial pure-C drop-in atop an existing template, `3–4` = easy pure-C fork, `5–6` = moderate pure-C / `3.0.9`/`3.1.x` `cmd-*`/`ui-*` anchor or major subsystem, `7–8` = hard Lua bridge / `4.x` adapter / `PosChengband` dynamic UI / pre-2.7 Moria-era C, `9–10` = C++/Qt/Boost rewrite or heavily custom standalone UI).

| Wave | Focus | Anchor / Baseline | Scope |
| :---: | :--- | :--- | :--- |
| **1** | Immediate Drop-Ins | Existing 2.8.3/2.9.3, OAngband, ZAngband, CthAngband, EyAngband adapters | 40 pure-C classic forks (no Lua, no `ui-*`, zero cross-wave blockers) |
| **2** | 3.0.x / 3.1.x Pure-C Variants | New `AngbandTk-3.0.9` (`3.0.9b`) anchor *(do first in Wave 2)* | 20 variants: `3.0.9b` + 11 `cmd-*`/`ui-*` forks (Sub-tree 2A) & 8 early `3.0.x` forks (Sub-tree 2B) |
| **3** | Hengband → PosChengband Dynasty | New `HengbandTk` C-to-Tk bridge | 10 pure-C Hengband-tree variants (highest-ROI new trunk) |
| **4** | Lua-Embedded Variants (3.0.x Lua, ZAngband 2.7+, PernAngband → ToME 2) | `AlexAngband` testbed + `ZAngbandTk-2.4.0` / `ZAngbandTk-2.6.2` | 13 variants (incremental Lua-to-Tcl bridge) |
| **5** | Modernized 4.x `gamedata` C Codebases | New `Angband 4.2.3` adapter (`struct player`/`struct chunk`) | 4 modern `4.x` variants *(aligns with Phase 4 Track A)* |
| **6** | Outliers: Heavy Custom-UI, Pre-2.7 Moria-Era & C++ Rewrites | Custom Tcl windows / Moria-era C / C++ bridge | 7 variants (`Sil`/`Sil-Q`, `PCAngband`/`QAngband`/`BAngband`, `NPPAngband 8.0.5`/`ToME-ah`) |

---

#### Wave 1: Immediate Drop-Ins *(40 Variants — Exact Existing Baselines)*
*Fork directly off wired pure-C engines (no Lua, no `3.0.9+` `ui-*` framework); porting is mostly `k_info`/`r_info` parsing, birth options, and light `ldl-*.c` adjustments. Numbered `#1`–`#40` in recommended Wave 1 order (sorted easiest-first within each sub-tree).*

- **Vanilla 2.7.x – 2.9.x Sub-Tree** *(Template: `AngbandTk-2.8.3` / `AngbandTk-2.9.3` / `D11AngbandTk` / `DrangbandTk`)*
  - [x] **Angband `2.8.3`** *(side-by-side `AngbandTk-2.8.3`)* — classic 2.8.3 milestone & drop-in baseline for 2.8.x forks
  - [x] **PsiAngband `1.3.0`** *(ported to `variant/PsiAngbandTk/`)* — psionics-focused variant (`Psiband`) with Psionicist class, Psionic Foci, trap kits, Bookstore, `58/58` hooks, `ldl130`
  - [ ] **#1 `[1/10]` Goingband `2.8.3`** *(staged: `reference/goingband-2.8.3/`)* — pure-C `2.8.3` drop-in (`53` C / `15` H, `6` edit files)
  - [ ] **#2 `[1/10]` GWAngband `2.8.3v3`** *(staged: `reference/gwangband-2.8.3/`)* — pure-C `2.8.3` drop-in (`54` C / `15` H, `6` edit files)
  - [ ] **#3 `[1/10]` Ingband `0.2.0`** *(staged: `reference/ingband-0.2.0/`)* — pure-C `2.8.2`/`2.8.3` drop-in (`52` C / `15` H, `6` edit files)
  - [ ] **#4 `[1/10]` MJBand `2.8.3`** *(staged: `reference/mjband/`)* — Vanilla `2.8.3` pure-C drop-in (`52` C / `15` H, `6` edit files); classic 2.8.3 gameplay tweaks
  - [ ] **#5 `[1/10]` Yin-YAngband `2.8.3`** *(staged: `reference/yin-yangband/`)* — Vanilla `2.8.3` pure-C drop-in (`52` C / `15` H, `6` edit files); light/dark themed 2.8.3 fork
  - [ ] **#6 `[1/10]` EricAngband `2.8.3`** *(staged: `reference/ericangband-2.8.3/`)* — pure-C `2.8.3` drop-in (`61` C / `16` H, `6` edit files) with built-in borg sources
  - [ ] **#7 `[1/10]` JLE Angband `2.9.3`** *(staged: `reference/jleangband-2.9.3/`)* — pure-C `2.9.3` drop-in (`59` C / `19` H, `13` edit files)
  - [ ] **#8 `[2/10]` Chocolate Angband `2.8.2`** *(staged: `reference/chocolateangband/`)* — Vanilla `2.8.2` pure-C drop-in (`51` C / `15` H, `6` edit files); classic-feel streamlined Angband
  - [ ] **#9 `[2/10]` QuAngband `2.8.2`** *(staged: `reference/quangband/`)* — Vanilla `2.8.2` pure-C drop-in (`56` C / `17` H, `6` edit files); classic 2.8.2 gameplay tweaks
  - [ ] **#10 `[2/10]` PziAngband `2.8.1`** *(staged: `reference/pziangband/`)* — Vanilla `2.8.1` pure-C drop-in (`53` C / `17` H, `6` edit files); lightweight 2.8.x tweak fork
  - [ ] **#11 `[2/10]` Rangband `1.05`** *(staged: `reference/rangband/`)* — Vanilla `2.8.x` pure-C drop-in (`54` C / `16` H, `6` edit files); classic 2.8.x variant
  - [ ] **#12 `[2/10]` TeamAngband `2.9.0`** *(staged: `reference/teamangband/`)* — Vanilla `2.9.0` pure-C drop-in (`54` C / `15` H, `6` edit files); community/team patchset variant
  - [ ] **#13 `[2/10]` PrfnoffAngband `2.9.1`** *(staged: `reference/prfnoffangband/`)* — Vanilla `2.9.1` pure-C drop-in (`55` C / `15` H, `12` edit files); Ben Harrison / Prfnoff patchset variant
  - [ ] **#14 `[2/10]` Weird `2.9.1`** *(staged: `reference/weird/`)* — Vanilla `2.9.1` pure-C drop-in (`55` C / `15` H, `11` edit files); quirky/experimental 2.9.1 fork
  - [ ] **#15 `[2/10]` RobertAngband `2.8.3`** *(staged: `reference/robertangband/`)* — Vanilla `2.8.3` pure-C drop-in (`67` C / `17` H, `6` edit files); improved monster AI and artifacts
  - [ ] **#16 `[2/10]` PAngband `0.1.1`** *(staged: `reference/pangband/`)* — Vanilla `2.8.3` pure-C fork (`62` C / `15` H, `28` edit files); early 2.8.3-based variant with expanded edit files
  - [ ] **#27 `[3/10]` Angband64 `2.7.10`** *(staged: `reference/angband64/`)* — Vanilla `2.7.10` pure-C fork (`59` C / `16` H, `cmd1..cmd6`, `0` Lua, `8` edit files); classic 2.7.x C
  - [ ] **#28 `[3/10]` Multiband `1.1.4`** *(staged: `reference/multiband-1.1.4/`)* — multi-classing Angband `2.9.2` pure-C variant (`57` C / `17` H, `11` edit files)
  - [ ] **#29 `[3/10]` TinyAngband `2.8.1`** *(staged: `reference/tinyangband/`)* — Vanilla `2.8.1` pure-C fork (`65` C / `21` H, `17` edit files); compact, faster-paced Angband
  - [ ] **#30 `[3/10]` SBFband `2.8.1`** *(staged: `reference/sbfband/`)* — Vanilla `2.8.1` pure-C fork (`66` C / `17` H, `40` edit files); expanded 2.8.x variant with large edit set
  - [ ] **#31 `[3/10]` NewAngband** *(staged: `reference/newangband/`)* — Vanilla `2.8.x` / `2.9.x` pure-C fork (`63` C / `22` H, `38` edit files); expanded content and edit files
  - [ ] **#32 `[4/10]` STAngband `0.8.5`** *(staged: `reference/stangband/`)* — Vanilla `2.8.x` pure-C fork (`79` C / `23` H, `14` edit files); Star Trek / customizable-artifact themed variant
  - [ ] **#33 `[4/10]` RandomBand `0.4.1`** *(staged: `reference/randomband/`)* — Vanilla `2.8.1` pure-C fork (`81` C / `23` H, `25` edit files); procedural random monsters, items, and artifact generation
  - [ ] **#34 `[4/10]` NTAngband `2.8.1`** *(staged: `reference/ntangband/`)* — Vanilla `2.8.1` pure-C fork (`83` C / `17` H, `38` edit files); expanded 2.8.x variant with extra edit data

- **ZAngband 2.1.x – 2.6.x & CthAngband Sub-Trees** *(Template: `ZAngbandTk-2.4.0`, `ZAngbandTk-2.6.2`, `GumbandTk`, `CthAngbandTk`)*
  - [ ] **#17 `[1/10]` ZAngband `2.2.8`** *(staged: `reference/zangband-2.2.8/`)* — classic ZAngband `2.2.x` pure-C baseline (`70` C / `21` H, `52` edit files)
  - [ ] **#18 `[2/10]` Zceband** *(staged: `reference/zceband/`)* — ZAngband pure-C fork (`52` C / `34` H, `0` Lua, `6` edit files)
  - [ ] **#19 `[2/10]` PrfnoffZangband** *(staged: `reference/prfnoffzangband/`)* — ZAngband `2.x` pure-C fork (`71` C / `17` H, `0` Lua, `51` edit files)
  - [ ] **#20 `[2/10]` GSNband `2.1`** *(staged: `reference/gsnband/`)* — ZAngband `2.2.x` pure-C fork (`57` C / `16` H, `51` edit files); GSN's expanded ZAngband with quests
  - [ ] **#21 `[2/10]` Hellband `0.8.8`** *(staged: `reference/hellband/`)* — CthAngband pure-C fork (`51` C / `21` H, `6` edit files); Dante's *Inferno* themed variant
  - [ ] **#22 `[2/10]` sCthangband `1.0.18`** *(staged: `reference/scthangband/`)* — CthAngband pure-C fork (`63` C / `17` H, `13` edit files); streamlined/rebalanced CthAngband
  - [ ] **#23 `[2/10]` DvEband `1.0.1`** *(staged: `reference/dveband/`)* — ZAngband-era pure-C fork (`52` C / `16` H, `6` edit files); gameplay and balance overhaul
  - [ ] **#24 `[2/10]` SillyBand `2.8.3`** *(staged: `reference/sillyband/`)* — Vanilla/ZAngband `2.8.3` pure-C fork (`52` C / `15` H, `6` edit files); humorous/parody items and monsters
  - [ ] **#25 `[2/10]` Diabloband `0.0.3`** *(staged: `reference/diabloband/`)* — ZAngband-era pure-C fork (`56` C / `18` H, `11` edit files); *Diablo*-inspired items and progression
  - [ ] **#26 `[2/10]` Dungeon City `0.1.0`** *(staged: `reference/dungeoncity/`)* — ZAngband-era pure-C fork (`57` C / `19` H, `9` edit files); urban/multi-town dungeon crawl
  - [ ] **#35 `[3/10]` CthAngband `5.0.0`** *(staged: `reference/cthangband-5.0.0/` — flat dir layout, capitalized filenames)* — Lovecraftian ZAngband descendant (`50` C / `19` H)
  - [ ] **#36 `[3/10]` Borgband `2.9.2`** *(staged: `reference/borgband/`)* — ZAngband/Angband `2.9.2` pure-C fork (`66` C / `18` H, `11` edit files); built around Borg AI automation
  - [ ] **#37 `[4/10]` XBand `0.5.0`** *(staged: `reference/xband/`)* — ZAngband `2.x` pure-C fork (`79` C / `25` H, `10` edit files); X-themed variant with random artifacts

- **EyAngband Sub-Tree** *(Template: `EyAngbandTk 0.5.2`)*
  - [ ] **#38 `[3/10]` FayAngband `1.1.1`** *(staged: `reference/fayangband-1.1.1/`)* — EyAngband-style `cmd-*.c` pure-C fork ("Tough but Fairy": proficiencies, critical wounds, tactical range)
  - [ ] **#39 `[4/10]` Halls of Mist `1.3.2`** *(staged: `reference/hallsofmist/`)* — EyAngband pure-C fork (`63` C / `19` H, `19` edit files); reuse `*-ey.c` hooks + transparent combat-math status bars

- **OAngband Sub-Tree** *(Template: `OAngbandTk 1.1.0`)*
  - [ ] **#40 `[4/10]` FAangbandCE `1.1.6`** *(staged: `reference/faangbandce/`)* — FAangband `1.1.6` pure-C fork (`76` C / `30` H, classic `cmd1..cmd6` + `cmd0`); older compact First Age Angband build

---

#### Wave 2: 3.0.x / 3.1.x Pure-C Variants *(20 Variants — Anchor: `Angband 3.0.9b`)*
*Port Vanilla `Angband 3.0.9b` first as the clean 3.0.x/3.1.x anchor (`SangbandTk 1.0.2` is a classless custom-skill outlier and should not be used as a general 3.0.x template). Split into Sub-tree 2A (`3.0.9b`/`3.1.x`/`3.2.x` `cmd-*`/`ui-*` forks unlocked directly by `#1 Angband 3.0.9b`) and Sub-tree 2B (early `3.0.x` pure-C forks without `ui-*`). Numbered `#1`–`#20` in recommended Wave 2 order.*

- [x] **Sangband `1.0.2`** *(completed in `variant/SangbandTk/` — classless 3.0.x outlier)*

- **Sub-tree 2A: `3.0.9b` / `3.1.x` / `3.2.x` (`cmd0` + `cmd-*` + `ui-*`, `lib/edit` + `defines.h`)** *(12 Variants)*
  - [ ] **#1 `[5/10]` Angband `3.0.9b`** *(staged: `reference/angband-3.0.9b/`, side-by-side `AngbandTk-3.0.9`)* — Vanilla `3.0.9b` pure-C anchor (`88` C / `39` H, `cmd-*`/`ui-*`, `14` edit files); **highest-ROI anchor—unlocks all 11 forks below**
  - [ ] **#2 `[5/10]` Minimal `1.0.0`** *(staged: `reference/minimal/`)* — Vanilla `3.0.9`/`3.1.x` pure-C fork (`82` C / `36` H, `cmd-*`/`ui-*`, `15` edit files; *→ `[3/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#3 `[5/10]` Quickband `2.0.6`** *(staged: `reference/quickband/`)* — `NPPAngband` / `3.1.x` pure-C fork (`86` C / `50` H, `cmd-*`/`ui-*`, `15` edit files; *→ `[3/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#4 `[5/10]` Jackband `3.1.2`** *(staged: `reference/jackband/`)* — Vanilla `3.1.x` pure-C fork (`94` C / `58` H, `cmd-*`/`ui-*`, `15` edit files; *→ `[3/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#5 `[5/10]` Angband65** *(staged: `reference/angband65/`)* — Vanilla `3.x` pure-C fork (`94` C / `53` H, `cmd-*`/`ui-*`, `14` edit files; *→ `[3/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#6 `[5/10]` Zaiband `3.0.9-alpha`** *(staged: `reference/zaiband/`)* — Hengband / `3.0.9` pure-C fork (`97` C / `51` H, `cmd-*`/`ui-*`, `13` edit files; *→ `[3/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#7 `[6/10]` Craftband `0.2`** *(staged: `reference/craftband/`)* — OAngband / `3.1.0` pure-C fork (`93` C / `51` H, `cmd-*`/`ui-*`, `14` edit files; *→ `[4/10]` after `#1 Angband 3.0.9b`*); item crafting & material quality
  - [ ] **#8 `[6/10]` FAangband `1.4.4`** *(staged: `reference/faangband/` & `reference/fangband/` — identical release)* — OAngband-descended First Age Angband (`109` C / `94` H, `cmd-*`/`ui-*`, `21` edit files; *→ `[4/10]` after `#1 Angband 3.0.9b`*)
    - [ ] **#9 `[6/10]` Ponyband `0.3.0`** *(staged: `reference/ponyband-0.3.0/`)* — forked from `FAangband 1.2.6` (`104` C / `89` H, `cmd-*`/`ui-*`; *→ `[2/10]` after `#8 FAangband 1.4.4`*)
  - [ ] **#10 `[6/10]` RePosband `0.6.3`** *(staged: `reference/reposband/`)* — Posband/PosChengband `3.1.x`-style pure-C fork (`100` C / `80` H, `cmd-*`/`ui-*`, `16` edit files; *→ `[4/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#11 `[6/10]` Neoband `0.8.1`** *(staged: `reference/neoband/`)* — Vanilla `3.1.x` pure-C fork (`119` C / `81` H, `cmd-*`/`ui-*`, `16` edit files; *→ `[4/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#12 `[7/10]` Anquestria `3.2.0`** *(staged: `reference/anquestria/`)* — Modern `3.2.x` pure-C fork (`144` C / `100` H, `cmd-*`/`ui-*`, `30` edit files; *→ `[5/10]` after `#1 Angband 3.0.9b`*); *My Little Pony* themed variant

- **Sub-tree 2B: Early `3.0.x` Pure-C *(Pre-`ui-*`, `cmd1..cmd6` / `cmd0`)* *(8 Variants)***
  - [ ] **#13 `[3/10]` GilAngband `0.1.0`** *(staged: `reference/gilangband/`)* — Vanilla `3.0.5` pure-C fork (`63` C / `19` H, `13` edit files); Monster Lite + squelch *(lightest 3.0.x testbed)*
  - [ ] **#14 `[3/10]` Touhou Angband `3.0.9`** *(staged: `reference/touhouangband/`)* — Classic `cmd1..cmd6` + `cmd0` pure-C `3.0.9` fork (`61` C / `22` H, `14` edit files); *Touhou Project* themed races, spells, and uniques
  - [ ] **#15 `[4/10]` Ironband** *(staged: `reference/ironband/`)* — Vanilla `3.0.x` pure-C fork (`67` C / `19` H, `15` edit files); ironman-focused dungeon crawl with no town/recall
  - [ ] **#16 `[4/10]` eband `3.0.9ef2`** *(staged: `reference/eband/`)* — Vanilla `3.0.9` pure-C fork (`83` C / `28` H, `cmd0`; *→ `[2/10]` after `#1 Angband 3.0.9b`*)
  - [ ] **#17 `[5/10]` DaJAngband `1.3.5`** *(staged: `reference/dajangband/`)* — Vanilla `3.0.x` pure-C fork (`63` C / `24` H, `cmd0`, `18` edit files); heavily expanded classes, spells, alchemy, and monster behavior
  - [ ] **#18 `[6/10]` Posband `0.9.9`** *(staged: `reference/posband-0.9.9/`)* — Vanilla `3.0.3` / `NPPAngband 0.3.1` pure-C fork (`51` C / `17` H, `cmd-*.c`, monster possession & gzip savefiles)
  - [ ] **#19 `[6/10]` Unangband `0.7.0-pre1`** *(staged: `reference/unangband/`)* — Vanilla `3.0.x` pure-C fork (`63` C / `23` H, `25` edit files); complex terrain, ecology, and quests
    - [ ] **#20 `[4/10]` Friendband `0.0.1`** *(staged: `reference/friendband-0.0.1/`)* — forked from `Unangband 0.6.6` (3.0.x pure-C; *→ `[2/10]` after `#19 Unangband`*)

---

#### Wave 3: The Hengband → PosChengband Dynasty *(10 Variants)*
*Pure-C ZAngband 2.2.x fork (no Lua). Building `#1 Hengband` unlocks the entire tree. Numbered `#1`–`#10` in recommended Wave 3 order.*

- [ ] **#1 `[6/10]` Hengband** *(staged: `reference/hengband/`)* — ZAngband `2.2.x` pure-C anchor (`74` C / `25` H, `56` edit files); parent C-to-Tk bridge with dual Japanese/English `_()` macros & expanded equipment slots
- [ ] **#2 `[4/10]` XAngband** *(staged: `reference/xangband/`)* — Hengband pure-C fork (`71` C / `21` H, `52` edit files; *→ `[2/10]` after `#1 Hengband`*); rebalanced Hengband with streamlined classes
- [ ] **#3 `[4/10]` Entroband `1.2`** *(staged: `reference/entroband/`)* — Hengband pure-C fork (`74` C / `23` H, `55` edit files; *→ `[2/10]` after `#1 Hengband`*); adds new races, classes, realms, and quests
- [ ] **#4 `[6/10]` Questband** *(staged: `reference/questband/`)* — ZAngband/Hengband-style pure-C fork (`74` C / `23` H, `55` edit files; *→ `[3/10]` after `#1 Hengband`*)
- [ ] **#5 `[5/10]` TOband2 `1.2`** *(staged: `reference/toband/`)* — Hengband pure-C fork (`67` C / `22` H, `70` edit files; *→ `[3/10]` after `#1 Hengband`*); *Tactics Ogre* class-change and alignment system
- [ ] **#6 `[6/10]` Chengband** *(staged: `reference/chengband/`)* — Hengband pure-C fork (`123` C / `29` H, `56` edit files; *→ `[4/10]` after `#1 Hengband`*); stepping stone to PosChengband
- [ ] **#7 `[8/10]` PosChengband `7.3.5`** *(staged: `reference/poschengband-7.3.5/` — `212` C / `70` H, `84` edit files, custom `c-str`/`c-vec` containers)* — merges Posband monster possession + Chengband *(requires dynamic equipment-slot layout in Tk)*
- [ ] **#8 `[7/10]` ComPosband `7.1.2`** *(staged: `reference/composband/`)* — PosChengband pure-C fork (`198` C / `51` H, `93` edit files; *→ `[3/10]` after `#7 PosChengband`*)
- [ ] **#9 `[7/10]` Oposband `0.3.6`** *(staged: `reference/oposband/`)* — PosChengband pure-C fork (`214` C / `52` H, `113` edit files; *→ `[3/10]` after `#7 PosChengband`*)
- [ ] **#10 `[8/10]` FrogComposband `7.1.2-salmiak`** *(staged: `reference/frogcomposband/`)* — ComPosband pure-C fork (`212` C / `52` H, `112` edit files; *→ `[4/10]` after `#7 PosChengband`*)

---

#### Wave 4: Lua-Embedded Variants *(13 Variants — 3.0.x Lua, ZAngband 2.7+, PernAngband → ToME 2)*
*Start with `#1 AlexAngband` (`5` Lua / `7` `.pkg`) as the lightest Lua-to-Tcl bridge testbed, then progress through `3.0.x`/ZAngband Lua forks and `PernAngband` → `ToME 2`. Numbered `#1`–`#13` in recommended Wave 4 order.*

- [ ] **#1 `[6/10]` AlexAngband `3.0`** *(staged: `reference/alexangband/`)* — Vanilla `3.0.x` fork (`68` C / `22` H, `5` Lua / `7` `.pkg`, `13` edit files); **lightest Lua testbed—ideal first Lua-to-Tcl bridge**
- [ ] **#2 `[7/10]` Kamband `2.8.2`** *(staged: `reference/kamband/`)* — ZAngband `2.x` fork (`89` C / `42` H, `25` Lua, `8` edit files; *→ `[3/10]` after Lua bridge*); pets, gods, quests
- [ ] **#3 `[7/10]` NewArtAngband `3.0.3`** *(staged: `reference/newartangband/`)* — Vanilla `3.0.3` fork (`101` C / `48` H, `27` Lua, `13` edit files; *→ `[3/10]` after Lua bridge*)
- [ ] **#4 `[7/10]` NuAngband `1.0.1`** *(staged: `reference/nuangband/`)* — Vanilla `3.0.x` fork (`101` C / `48` H, `24` Lua, `13` edit files; *→ `[3/10]` after Lua bridge*)
- [ ] **#5 `[7/10]` CatHAngband `3.0.3`** *(staged: `reference/cathangband/`)* — CthAngband / Angband `3.0.3` fork (`100` C / `49` H, `27` Lua, `13` edit files; *→ `[3/10]` after Lua bridge*)
- [ ] **#6 `[7/10]` ZAngband `2.7.4c` / `2.7.5-pre1`** *(staged: `reference/zangband-2.7.4c/`, `reference/zangband-2.7.5-pre1/` — `138`–`143` C, `23`–`24` Lua, `8`–`9` `.pkg`)* — ZAngband 2.7+ wilderness & embedded Lua anchor
- [ ] **#7 `[7/10]` Z+Angband** *(staged: `reference/zplusangband/`)* — ZAngband `2.7.x` fork (`129` C / `60` H, `24` Lua, `11` edit files; *→ `[3/10]` after `#6 ZAngband 2.7.x`*)
- [ ] **#8 `[7/10]` PernAngband `5.1.1`** *(staged: `reference/pernangband-5.1.1/`)* — ZAngband `2.4.0` + Lua fork (`131` C / `48` H, `26` Lua, `9` `.pkg`); incremental Lua-to-Tcl bridge anchor atop `ZAngbandTk-2.4.0`
- [ ] **#9 `[8/10]` ToME `2.3.5`** *(staged: `reference/tome/`)* — PernAngband `5.x` descendant (`145` C / `57` H, `81` Lua, `10` `.pkg`, `38` edit files; *→ `[5/10]` after `#8 PernAngband`*); *Tales of Middle-earth* anchor
- [ ] **#10 `[7/10]` ToME-SX `2.3.5`** *(staged: `reference/tome-sx/`)* — ToME 2 fork (`145` C / `57` H, `87` Lua, `38` edit files; *→ `[2/10]` after `#9 ToME 2.3.5`*)
- [ ] **#11 `[7/10]` Conglomoband** *(staged: `reference/conglomoband/`)* — ToME 2 fork (`131` C / `48` H, `26` Lua, `29` edit files; *→ `[3/10]` after `#9 ToME 2.3.5`*)
- [ ] **#12 `[7/10]` TFork `0.2`** *(staged: `reference/tfork/`)* — ToME 2 fork (`135` C / `57` H, `80` Lua, `38` edit files; *→ `[3/10]` after `#9 ToME 2.3.5`*)
- [ ] **#13 `[8/10]` FuryBand** *(staged: `reference/furyband/`)* — ToME 2 + Theme + T-Plus fork (`186` C / `86` H, `129` Lua, `66` edit files; *→ `[5/10]` after `#9 ToME 2.3.5`*)

---

#### Wave 5: Modernized 4.x `gamedata` C Codebases *(4 Variants — Anchor: `Angband 4.2.3`)*
*Uses heavily refactored modern Angband `4.x` C (`lib/gamedata`, no `defines.h`, `ui-*.c`, restructured `struct player` / `struct chunk`); requires a dedicated modern-Angband adapter. Numbered `#1`–`#4` in recommended Wave 5 order.*

- [ ] **#1 `[8/10]` Angband `4.2.3`** *(staged: `reference/angband-latest/`)* — Modern Vanilla Angband `4.x` pure-C anchor (`220` C / `191` H, `44` gamedata files); primary Wave 5 `struct player`/`struct chunk` adapter anchor
- [ ] **#2 `[7/10]` Angband-tr `0.1`** *(staged: `reference/angband-tr/`)* — Modern Angband `4.1.0` pure-C fork (`187` C / `175` H, `35` gamedata files; *→ `[3/10]` after `#1 Angband 4.2.3`*)
- [ ] **#3 `[7/10]` Jackalband `0.1.1`** *(staged: `reference/jackalband-0.1.1/`)* — forked from `Angband 4.2.0` (`190` C / `178` H; *→ `[3/10]` after `#1 Angband 4.2.3`*; reworked blows & weapon weights)
- [ ] **#4 `[8/10]` Xygos `0.0.3`** *(staged: `reference/xygos/`)* — Modern Angband `4.x` pure-C sci-fi fork by Nick McConnell (`216` C / `192` H, `50` gamedata files; *→ `[5/10]` after `#1 Angband 4.2.3`*)

---

#### Wave 6: Outliers — Heavy Custom-UI, Pre-2.7 Moria-Era & C++ Rewrites *(7 Variants)*
*Non-standard architectures that sit outside the main C-adapter lineage: heavily custom UI panels, pre-2.7 Moria-era C without `defines.h`/`lib/edit`, and C++ rewrites. Numbered `#1`–`#7` in recommended Wave 6 order.*

- **Pre-2.7 Moria-Era C** *(no `defines.h` or `lib/edit/*.txt`)*
  - [ ] **#1 `[8/10]` PCAngband** *(staged: `reference/pcangband/`)* — Pre-2.7 Moria-era pure-C source (`42` C / `5` H); classic PC Angband port
  - [ ] **#2 `[8/10]` QAngband** *(staged: `reference/qangband/`)* — Pre-2.7 Moria-era pure-C source (`42` C / `5` H; *→ `[3/10]` after `#1 PCAngband`*); early PC Angband fork
  - [ ] **#3 `[8/10]` BAngband** *(staged: `reference/bangband/`)* — Sean Marsh's pre-2.7 Moria-era pure-C source (`41` C / `5` H; *→ `[3/10]` after `#1 PCAngband`*)

- **Heavy Custom-UI Standalone Forks**
  - [ ] **#4 `[9/10]` Sil `1.3.0`** *(staged: `reference/sil/`)* — NPPAngband pure-C fork (`51` C / `19` H, `13` edit files); Tolkien First Age tactical stealth/combat roguelike with custom UI panels, skill trees, and forging
  - [ ] **#5 `[9/10]` Sil-Q `1.5.0-beta2`** *(staged: `reference/sil-q/`)* — Sil pure-C fork (`51` C / `20` H, `13` edit files; *→ `[2/10]` after `#4 Sil 1.3.0`*); active community continuation of Sil

- **C++ Rewrites**
  - [ ] **#6 `[9/10]` NPPAngband `8.0.5`** *(staged: `reference/nppangband/`)* — Modern C++/Qt rewrite (`0` C / `115` CPP / `54` H, `25` edit files; sourcing an older pure-C 3.0.x release would move this to Wave 2 at `[3/10]`)
  - [ ] **#7 `[9/10]` ToME-ah** *(staged: `reference/tome-ah/`)* — ToME 2 C++/Boost rewrite (`8` C / `111` CPP / `19` H, `94` edit files); AnonymousHero's modernized C++ fork removing Lua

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

---

## Backlog / Random To-Dos
- [ ] **Unify Race/Class/Title Accessors Across `src/common/` (Multiband-Ready Refactor)**
  - [ ] **Unify `CLASS_NAME(i)` / `RACE_NAME(i)` Table Lookups:** Define unconditional accessors in `src/common/tnb.h` driven by `LDL_STATIC_CLASS_INFO` / `LDL_STATIC_RACE_INFO` to replace variant-name `#ifdef` chains across `interp1.c`, `bind.c`, `file_character.c`, `savefile.c`, `savefile-z.c`, and `borg_ldl_core.h`
  - [ ] **Zero-Arg Player Attribute Macros:** Define overridable `PLAYER_CLASS_NAME()`, `PLAYER_RACE_NAME()`, and `PLAYER_TITLE()` macros (overridable in `ldl-config.h`) so call sites never touch `p_ptr->pclass` directly — cleanly supporting Multiband `1.1.4` (`p_ptr->pclass[]`, `best_class()`), Sangband, and CthAngband
  - [ ] **Remove Blind `(char *)` Casts:** Replace blind `(char *)` casts on struct fields with `const char *` / typed inline helpers so `u32b` string-table offset mismatches (like OAngband's `"J"` bug) fail at compile time
  - [ ] **Guard `mapClass` in Tcl Icon Assignment:** Update `tk/config/adamNN-common` to guard `mapClass([angband player class])` with `[info exists ...]` and a safe fallback (supporting combined multiclass strings like `"War/Mag"`)
  - [ ] **Add Smoke-Test Assertion:** Extend `scripts/smoke_test.ps1` to verify `[angband player class]` and `[angband player race]` against `[angband info class_name]` / `race_name`
- [x] **Choose Variant Window Description Pane (`tk/boot.tcl`):**
  - [x] Significantly enlarge the Choose Variant window to accommodate a side/bottom description pane alongside the variant list
  - [x] Display a concise description of each variant when it receives focus/selection or a mouse-over (`<Motion>`/`<Leave>`) event (matching the hover-help pattern used in Options/Birth Options)
- [ ] **Targeting Projection-Path & Blast-Radius Preview (`PROJECT_HINT` / `angtk_project_hint`):**
  - [ ] **Tier 1 — Line-of-Fire Path Preview (All Variants):** Revive and generalize Tim Baker's `#ifdef PROJECT_HINT` overlay in `src/common/widget.c` (with a toggleable Tk option) to highlight the live `rad = 0` projection path from the player to the target cursor during `*` targeting / `get_aim_dir()`, showing clear vs. blocked shots with zero per-spell plumbing
  - [ ] **Tier 2 — Blast-Radius Preview:** Wire `angtk_project_hint(1, rad, flg)` into ball/beam spells, wands, rods, staves, activations, and racial/class powers across frozen legacy variants to preview affected AoE tiles live while aiming
- [ ] **Birth Architecture & Post-Birth Smoke-Test Hardening (`src/common/birth-tnb.c`, `ldl-config.h`, `scripts/smoke_test.ps1`):**
  - [ ] **Delegate Birth Logic via `LDL_CUSTOM_BIRTH_LOGIC`:** Allow new (and refactored) variants to keep upstream `birth.c` compiled (with only the terminal UI loop `#if 0`'d) and call their pure `player_wipe`/`get_stats`/`get_extra`/`get_ahw`/`get_history`/`get_money`/`player_outfit`/`init_quests` functions from `birth-tnb.c`, eliminating `#ifdef` drift
  - [ ] **Replace Silent `#else` Fallthroughs in `birth-tnb.c`:** Gate shared `birth-tnb.c` paths behind explicit `ldl-config.h` capability macros (`LDL_HAS_START_ITEMS`, `LDL_CUSTOM_GET_MONEY`, etc.) so new ports fail at compile time rather than silently inheriting vanilla Angband/ZAngband defaults
  - [ ] **Post-Birth Smoke-Test Invariants (`scripts/smoke_test.ps1 -Deep`):** Assert non-empty history, non-zero HP/SP/gold, non-zero fuel (`pval > 0` or `timeout > 0`) on starting light sources, expected starting food/gear, and `choose-game.tcl` savefile display version matching `version.txt`
- [ ] **Optional Upstream Birth UI & Feature Parity (Deferred from 18-Variant `birth-tnb.c` Audit):**
  - [ ] **`FrazbandTk`:** Expose `difficulty_level` selection (currently `50`) and `ironman_moria` quest loading (`qm_info.txt` / `q_moria_info.txt`) in the Tk birth wizard *(`USE_NEW_MAGIC` / `TV_SPELLBOOK` / `get_player_start_spells()` completed in `v0.4.2-beta`)*
  - [ ] **`AnimebandTk`:** Expose `p_ptr->pgroove` (Groove selection) and `p_ptr->what_game_type` in the Tk birth wizard (currently defaults to `G_FIRE` / `0`)
  - [ ] **`SangbandTk`:** Port Sangband's full racial `bg[]` history charts, randomized mean-reverting HP rolls (`get_extra()`), and full `player_wipe(TRUE)` cave/seed reset
  - [ ] **`EyAngbandTk`:** Support EyAngband's 6–15 / 55-point point-based birth screen, deterministic average HP when `!adult_random_hp`, auto-wield of starting gear, and `!adult_retain_squelch` reset
  - [ ] **`CthAngbandTk`:** Add upstream starting skill random bonuses (`+rand_int(10/5/3)`) in `cth_init_starting_skills()` and randomized starting spellbook selection when multiple arcane skills are > 0
