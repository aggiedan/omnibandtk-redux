# Changelog

All notable changes to **OmnibandTk Redux** are documented in this file.
In-game changelogs are also available under **Help → Changes** in each variant (`variant/*/tk/doc/changes.html`) and in `tk/doc/change-log.txt`.

## [Unreleased]

### Tileset Assignment Audit & Remapping (11 Phase-3 Ports)
- Added `--audit-tiles` and `--remap-tiles` (plus `--all` support and `--audit-hooks` integration) to `scripts/import_variant.py`, parsing both `terrain`/`object`/`monster.txt` and `f_info`/`k_info`/`r_info.txt` (including `EasybandTk`'s auto-incrementing `N:<name>` and `G:::w` colon-symbol syntax) against a 6-donor canonical sprite atlas (`AngbandTk`, `ZAngbandTk`, `ZAngbandTk-2.4.0`, `KAngbandTk`, `OAngbandTk`, `CthAngbandTk`).
- Remapped all `*-assign` tileset files (`dg32`, `dg32+iso`, `adam`, `adam+orig`, `original32`, `ascii*`) across 11 Phase-3 variants (`SteambandTk`, `SangbandTk`, `EyAngbandTk`, `EasybandTk`, `GumbandTk`, `AnimebandTk`, `DiscbandTk`, `DrangbandTk`, `PsiAngbandTk`, `FrazbandTk`, `D11AngbandTk`), eliminating 1,160+ out-of-range entries and thousands of drifted/stale monster, object, and feature sprite collisions (e.g., swapped staircases in `SteambandTk`/`EyAngbandTk`/`SangbandTk`, shifted monster tables in `EasybandTk`/`GumbandTk`/`SangbandTk`/`EyAngbandTk`), and verified `AngbandTk-2.8.3` (`0` drifted/stale) and 18/18 smoke tests PASS.

### Capability-Based Frontend Refactor & Shared LDLBorg Core
- **Per-Variant Capability Config (`tnb-config.h` + `src/common/tnb-config-defaults.h`):**
  - Added explicit `variant/<Name>/src/tnb-config.h` capability headers for all 18 variants and centralized defaults in `src/common/tnb-config-defaults.h`, replacing 56 compound `#if defined(...)` variant-name chains across 15 `src/common/*.c` files with capability macros (`TNB_HAS_BUILDINGS`, `TNB_HAS_Z_SUBSYSTEMS`, `TNB_HAS_Z262_AREA`, `TNB_HAS_SKILLS`, `TNB_SOUND_1ARG`, `TNB_OPT_STYLE`, etc.) and converting ~60 monster-flag guards in `r_info.c` / `mon_memory.c` to `#ifdef RF*`.
- **Unified Settings, Sound Bridge & Shared Adapter Helpers:**
  - Replaced per-variant `*_compat[]` option tables in `src/common/setting.c` with `TNB_OPT_STYLE`, a single shared `tnb_compat_defaults[]` table, and dynamic on-demand auto-registration in `Setting_FromObj()`.
  - Consolidated 10 duplicated `*_sound_bridge()` functions into a single `tnb_sound_bridge()` in `src/common/sound.c` + `src/common/sound.h`.
  - Moved duplicated `keyword_term_color[16]`, `macro_delete()`, `store_cost()`, `item_tester_hook_cast()`, `item_tester_hook_study()`, and `sense_chance()` helpers from 13 `variant/*/src/tnb-*.c` files into `src/common/util-tnb.c` (guarded by `TNB_CUSTOM_*` macros), removed dead `objcmd_building()`/`get_virtues()` stubs, and fixed a latent `store_cost()` return-type mismatch bug in `GumbandTk`.
- **Shared LDLBorg Core (`src/common/borg_probe.h` + `src/common/borg_ldl_core.h`):**
  - Consolidated 17 identical per-variant `borg_probe.h` copies into `src/common/borg_probe.h` and extracted the shared 750-line modular LDLBorg core into `src/common/borg_ldl_core.h`, shrinking 16 variant `borg_*.c` files into 7–20 line macro adapters (removing ~21,500 lines of duplication across the repository and fixing copy-pasted `"AngbandTk 2.8.3"` version strings in `EasybandTk` and `PsiAngbandTk`).

### SangbandTk Interactive Skill Advancement Dialog & SteambandTk Skills Tab
- **SangbandTk (`1.0.2r2`):**
  - Enabled the **Character Window → Skills** tab (`NSCharacterWindow::hook_skills` in `tk/character-window.tcl`) backed by `angband player skills` in `src/common/interp1.c`, with an **Advance Skills (`S`)...** toolbar button.
  - Built a native interactive Tk **Skill Advancement** dialog (`tk/sang-skills.tcl`, `NSSangSkills::Open`) hooked directly into `do_cmd_skills()` (`variant/SangbandTk/src/skills.c`) via `angband player sang_skills <list|status|begin|raise|fix|reduce|commit>`: displays unspent XP, current/max power, realm/oath status, all 27 active skills with progress bars and XP costs, `+1%` / `+5%` / `-1%` / `Fix` controls, keyboard shortcuts (`+`, `-`, `!`, arrows, `Enter`, `Esc`), native Tk warning confirmations (`can_raise_skill_confirm` / `realm_check`), and a Tk Magic Realm picker (`choose_realm`).
- **SteambandTk (`0.4.1r2`):**
  - Enabled the **Character Window → Skills** tab (`NSCharacterWindow::hook_skills` in `tk/character-window.tcl`) backed by `angband player skills` in `src/common/interp1.c`, displaying active `p_ptr->skills[]` ranks against `SK_MAX_POWER` (`20`).

### Build & Install Cleanup
- Excluded `tk/config/variant` from `CMakeLists.txt` install staging and added an `INSTALL (CODE ...)` step to remove any stale `tk/config/variant` from `install-out/` on rebuild (and ignored `tk/config/variant` in `.gitignore`), ensuring a fresh install always opens the variant chooser instead of launching a sticky default variant.

### All-Variant Birth & Options Setting Audit (10 Variants)
- Audited `NSBirth`, `NSBirthOptions`, and all 11 pages of `NSOptions::GetPage` across all 18 ported variants and fixed every missing setting in `src/common/setting.c`:
  - **SangbandTk (`1.0.2r2`):** Aliased Sangband's native `op_ptr->opt[]` options (`birth_auto_roller` → `OPT_birth_autoroll`, `birth_ironman` → `OPT_ironman_play`, `smart_cheat` → `OPT_birth_smart_cheat`, `auto_haggle` → `OPT_never_haggle`, `floor_query_flag` → `OPT_query_floor`, `view_perma_grids` → `OPT_remember_seen_grids`, `view_torch_grids` → `OPT_torch_light`, `hilite_player` → `OPT_highlight_player`) and registered remaining `ANGBANDTK` birth/options compat booleans.
  - **SteambandTk (`0.4.1r2`):** Registered 19 missing `ANGBANDTK` birth/options compat booleans (`birth_point_based`, `birth_auto_roller`, `birth_maximize`, `birth_rand_artifacts`, and 15 `NSOptions` settings).
  - **AngbandTk-2.8.3 (`2.8.3r1`) & DrangbandTk (`2.9.9r2`):** Wired `birth_point_based` and `birth_auto_roller` to `ang283_*` / `drang_*` variables and registered the remaining 6 `birth_*` compat booleans.
  - **GumbandTk (`2.3.2r2`):** Wired `easy_floor`, `point_based`, and `autoroller` to their real `tnb-gum.c` variables and registered 25 missing `ZANGBANDTK` birth/options compat booleans.
  - **PsiAngbandTk (`1.3.0r1`) & EasybandTk (`2.3.0r1`):** Registered `birth_rand_artifacts` (commented out via `#if 0` in PsiAngband) plus 6 missing `NSOptions` compat booleans (`remember_recall`, `pickup_similar`, `easy_sense`, `verify_destroy_junk`, `verify_mana`, `easy_ring`).
  - **EyAngbandTk (`0.5.2r2`):** Added missing `birth_rand_artifacts`, `smart_monsters`, `smart_packs`, and `cheat_xtra` to `ey_compat[]`.
  - **FrazbandTk (`0.4.1r2`):** Added missing `munchkin_death` to `z262_compat[]`.
  - **OAngbandTk (`1.1.0r4`):** Aliased `cheat_peek` to `SettingProc_cheat` index `0` (`OPT_cheat_peek`, compensating for upstream Oangband 1.1.0's `"cheat_peak"` typo in `tables.c`).

### Birth Descriptions Audit & Porting Auditor
- Audited all 18 ported variants against active `[variant ...]` blocks in `tk/msgs/birth/en.msg` and fixed 21 missing or space-broken race/class descriptions across 5 variants:
  - **AnimebandTk:** Added missing `D_Sentai` and `D_Cosplayer` class descriptions.
  - **DrangbandTk:** Added missing `D_Yeek` race description and fixed all 10 dragon race keys (`{D_* Dragon}` → `D_*Dragon` with `*` replacing spaces so `tk/birth.tcl`'s `[mc D_$race]` lookup matches at runtime).
  - **GumbandTk:** Fixed `{D_Oager Uv}` → `D_Oager*Uv`.
  - **PsiAngbandTk:** Added missing `D_Kobold` race description.
  - **SteambandTk:** Added missing `D_Adventurer` class description, fixed `{D_Daoine Sidhe}`, `{D_Seelie Fae}`, `{D_Unseelie Fae}`, `{D_Old One}`, and `{D_Dashing Hussar}` to use `*` instead of spaces, normalized `{D_Gentleman/Lady}` → `D_Gentleman/Lady`, and added `Dashing*Hussar` display label for Recommended Classes.
- Updated `docs/VARIANT_PORTING.md` (Sections E & F) with the `*` space-encoding and multi-word class display label rules, and upgraded `scripts/import_variant.py --audit-hooks` to automatically verify `tk/msgs/birth/en.msg` (including `p_info.txt`, nested `if/else` variant blocks, braced keys, and multi-word class labels) on every port audit.

### Project Plan & Reference Audit
- Updated `PROJECT_PLAN.md` to schedule side-by-side **Angband `3.0.9`** (`AngbandTk-3.0.9`) in Wave 2, move **BAngband** after the `3.0.9` port, remove lost/unavailable variants (`FFVIIband`, `Gerband`, `GSN2band`, `Smutiband`, `Flavorband`, `Cryptband`), and reclassify staged references based on source inspection.
- Audited all 20 unported reference sources currently staged in `reference/` (excluding `angband-2.9.2` baseline):
  - **Wave 1 pure-C drop-ins (9):** `ericangband-2.8.3` (`2.8.3`), `goingband-2.8.3` (`2.8.3`), `gwangband-2.8.3` (`2.8.3v3`), `ingband-0.2.0` (`2.8.2`/`2.8.3`), `jleangband-2.9.3` (`2.9.3`), `multiband-1.1.4` (`2.9.2`), `zangband-2.2.8` (ZAngband `2.2.8`), `cthangband-5.0.0` (flat dir, `5.0.0`), `fayangband-1.1.1` (EyAngband-style `cmd-*.c`).
  - **Wave 2 (3.0.x pure-C, 3):** `eband` (`3.0.9ef2`), `friendband-0.0.1` (`Unangband 0.6.6` base), `posband-0.9.9` (`PosBand 0.9.9a1`, Vanilla `3.0.3` / `NPPAngband 0.3.1` pure-C with monster possession & gzip savefiles; reclassified from Wave 3).
  - **Wave 3 (Hengband → PosChengband dynasty, 1):** `poschengband-7.3.5` (`7.3.5`, `212` C / `70` H files, `84` edit files, dynamic equipment slots & custom `c-str`/`c-vec` containers).
  - **Wave 4 (Lua-embedded, 3):** `pernangband-5.1.1`, `zangband-2.7.4c`, `zangband-2.7.5-pre1`.
  - **Wave 5 (modernized 3.x/4.x C, 3):** `fangband` (`FAangband 1.4.4`, `109` C / `94` H files), `ponyband-0.3.0` (`FAangband 1.2.6` fork, `104` C / `89` H files; reclassified from Wave 1), `jackalband-0.1.1` (`Angband 4.2.0` fork, `190` C / `178` H files; reclassified from Wave 1).
  - **Pre-2.7 Moria-era C (1):** `bangband` (no `defines.h` or `lib/edit/*.txt`, classic `create.c`/`creature.c` layout).

### PsiAngbandTk 1.3.0r1
- **New Variant Port:** Ported **PsiAngband `1.3.0`** (Aram Harrow, Matthias Kurzke, Jonathan Ellis, and Mawende's psionics-focused Angband `2.9.2`-based variant featuring the `Psionicist` class, Psionic Foci (`TV_PSI_BOOK`), monster trap kits (`TV_TRAPKIT`, `p` command), Bookstore (`STORE_BOOK`, 9 stores), force walls (`FEAT_FORCE_WALL`), `TR1_SENSING`, psionic resistances/metapsionics, and psionic monster attacks, archived via `ArchiveRL`) into `variant/PsiAngbandTk/` (`psiangbandtk_library`, `version.txt` = `1.3.0r1`):
  - Three-way merged all `EasybandTk` (`2.9.2`) TNB hooks onto PsiAngband `1.3.0`, added `variant/PsiAngbandTk/src/tnb-psi.c` (`psi_sound_bridge()`, `r_info_flags`, `sense_chance()`, `macro_delete()`, `store_cost()`, `init_translate_visuals()`), wired Tk Book/Choice window hooks in `cmd5.c` and Psionic Focus `sval / 3` mapping in `src/common/interp1.c`, and added `PSIANGBANDTK` guards in shared `src/common/` (`tnb.h`, `sound.h`, `birth-tnb.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `struct.c`).
  - Registered `PSIANGBANDTK` across `tk/init-startup.tcl`, `tk/value-manager.tcl` (`TV_PSI_BOOK`, `TV_TRAPKIT`), `tk/config/adamNN-common`, `tk/config/dg32-common` (`Psionicist` class icon), and `tk/msgs/birth/en.msg` (`D_Psionicist`), added `FEAT_FORCE_WALL` (`64`) to `tk/config/feature`, wired all `58/58` TNB engine hooks (`0` config warnings) and modular **LDLBorg (`ldl130`)** (`variant/PsiAngbandTk/borg/ldl130/` + `scripts/borg-loop.ps1`), and verified clean `.raw` generation (`11 .raw` files) and all-variant smoke tests.

### EasybandTk 2.3.0r1
- **New Variant Port:** Ported **Easyband `2.3.0`** (Andres Zanzani's beginner-friendly Angband `2.9.2`-based variant featuring the `PowPlayer` and `Snip` races, auto-squelch (`squelch.c`), Blood of Life (`allow_one_death`), quick commands (`K` Identify, `J` Cure All, `^T` Time detection), expanded monster spells/flags (`RF3_HURT_*`, `RF4_ARROW_5`, `RF4_BR_WATE`, `RF6_BA_LITE`, `RF6_BA_WIND`, `RF6_BR_WIND`, `RF6_DOOR`, `RF6_S_ANIMALS`, `RBM_EXPLODE`), and extra bows/scrolls/staves) into `variant/EasybandTk/` (`easybandtk_library`, `version.txt` = `2.3.0r1`):
  - Added `variant/EasybandTk/src/tnb-easy.c` (`easy_sound_bridge()`, `r_info_flags`, `sense_chance()`, `macro_delete()`, `store_cost()`) and wired `EASYBANDTK` guards in shared `src/common/` (`tnb.h`, `sound.h`, `birth-tnb.c`, `file_character.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `struct.c`) for 2.9.2's `class_info[]`/`magic_info[]`, 1-arg `look_mon_desc()`/`sound()`, 2-arg `identify_random_gen()`, and Easyband's custom `RF4_*`/`RF6_*`/`RBM_EXPLODE` monster flags while preserving `2.9.2` savefile/edit compatibility.
  - Registered `EASYBANDTK` across `tk/init-startup.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg` (`PowPlayer` and `Snip` icons & descriptions), added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) into `lib/user/pref.prf`, wired all `58/58` TNB engine hooks (`0` config warnings) and modular **LDLBorg (`ldl230`)** (`variant/EasybandTk/borg/ldl230/` + `scripts/borg-loop.ps1`), and verified clean `.raw` generation (`11 .raw` files) and smoke tests.

### AngbandTk-2.8.3 2.8.3r1
- **New Side-by-Side Classic Variant Port:** Ported **Vanilla Angband `2.8.3`** (Ben Harrison's classic pre-2.9.x milestone) as side-by-side `variant/AngbandTk-2.8.3/` (`angbandtk283_library`, `version.txt` = `2.8.3r1`), serving as both an era-selectable Vanilla checkpoint alongside `AngbandTk 2.9.3r1` and a drop-in baseline for 2.8.x variants:
  - Added `variant/AngbandTk-2.8.3/src/tnb-283.c` (`ang283_sound_bridge()`, `ang283_bg[]` 10-race birth history table, compat option bools) and wired `ANGBANDTK283` guards in shared `src/common/` (`tnb.h`, `sound.h`, `birth-tnb.c`, `file_character.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `savefile.c`, `setting.c`, `struct.c`) for 2.8.3's static `race_info[]`/`class_info[]`/`magic_info[]`/`player_title[][]`, embedded monster lore (`r_info[n].r_*`), static `MAX_*` limits, `p_ptr->cheat[]`, `high_score`, and 1-arg `look_mon_desc()` / `sound()`.
  - Wired all `58/58` TNB engine hooks across `z-term.c`, `init2.c`, `generate.c`, `cave.c`, `dungeon.c`, `xtra1.c`, `util.c`, `object1.c`, `cmd2.c`, `cmd3.c`, `cmd4.c`, `files.c`, `store.c`, `spells1.c`, and `xtra2.c` (with `0` tile/feature config warnings), added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) into `lib/user/pref.prf`, and wired modular **LDLBorg (`ldl283`)** (`variant/AngbandTk-2.8.3/borg/ldl283/` + `scripts/borg-loop.ps1`).

### LDLBorg Automated Startup & `-more-` Prompt Parity (12 Variants)
- Added `LDLBORG_AUTO` confirmation bypass in `enter_borg_mode()` / `verify_borg_mode()` (`src/dungeon.c`) and `inkey_hack != NULL || getenv("LDLBORG_AUTO") != NULL` auto-flush in `msg_flush()` (`src/util.c`) across all 12 remaining variants (matching `AngbandTk`, `CthAngbandTk`, and `D11AngbandTk`), preventing the borg from stalling on the initial "The game will not be scored if you use borg commands" `-more-` / confirmation prompt:
  - `AnimebandTk 0.6.1r4`, `DiscbandTk 0.0.5r2`, `DrangbandTk 2.9.9r2`, `EyAngbandTk 0.5.2r2`, `FrazbandTk 0.4.1r2`, `GumbandTk 2.3.2r2`, `KAngbandTk 2.9.3r2`, `OAngbandTk 1.1.0r4`, `SangbandTk 1.0.2r2`, `SteambandTk 0.4.1r2`, `ZAngbandTk 2.6.2r4`, `ZAngbandTk-2.4.0 2.4.0r7`.
- Fixed Windows PowerShell 5.1 `ArgumentException` (`@($obs)` on `Generic.List[object]`) in `scripts/borg-evo/BorgEvo.ps1` (`Get-EvoComboTable`) when running on a variant with `<= 500` ledger records.

## [v0.4.0-beta] — 2026-12-23

### SangbandTk 1.0.2r1
- **New Variant Port:** Ported **Sangband `1.0.2`** (Leon Marrick's Skills Angband variant featuring classless skill-based progression across 36 skills and 65 talents, 14 races including Dúnadan, Dark-Elf, Giant, Ent, Drúedain, and Beorning, 4 magic realms, forging/alchemy/infusion essences, oaths, quests, and weather, archived via `AngbandPlus`) into `variant/SangbandTk/`:
  - Built dedicated Sangband adapters (`tnb-sang.c`, `savefile-sang.c`, `r_info-sang.c`, `mon_memory-sang.c`, `describe-sang.c`) and wired `SANGBANDTK` guards in shared `src/common/` (`tnb.h`, `bind.c`, `birth-tnb.c`, `debug.c`, `file_character.c`, `icon1.c`, `interp1.c`, `interp2.c`, `main-tnb.c`, `setting.c`, `struct.c`, `town.c`) for Sangband's classless `p_ptr->power` progression, `flags_pval1..3`, `artifact_index`/`ego_item_index`, `l_list` monster lore, 8 new `TV_*` item types (`TV_COMPONENT`, `TV_PARCHMENT`, `TV_SLING`, `TV_CROSSBOW`, `TV_NATURE_BOOK`, `TV_DARK_BOOK`, `TV_ESSENCE`, `TV_POUCH`), 1-arg `sound()` bridge, and blank `"  "` option filtering.
  - Registered `SANGBANDTK` across `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg`, updated `variant/SangbandTk/tk/doc/contents` to Sangband's native help/tutorial docs, wired modular **LDLBorg (`ldl102`)** (`variant/SangbandTk/borg/ldl102/` + `scripts/borg-loop.ps1`), achieved `58/58` TNB hook audit with `0` config warnings, and verified clean `.raw` generation (`9 .raw` files) and all-variant smoke tests across all 15 variants.

### SteambandTk 0.4.1r1
- **New Variant Port:** Ported **Steamband `0.4.1`** (Courtney Campbell's Victorian steampunk Angband variant featuring 25 races including Automaton and Steam-Mecha, 9 classes, 225 skills, firearms/tonics/mechanisms/ray guns/apparatuses/steamware, wound points, and Wonderland mode, archived via `AngbandPlus`) into `variant/SteambandTk/`:
  - Built dedicated Steamband adapters (`tnb-steam.c`, `savefile-steam.c`, `r_info-steam.c`, `mon_memory-steam.c`, `describe-steam.c`) and wired `STEAMBANDTK` guards in shared `src/common/` (`tnb.h`, `birth-tnb.c`, `debug.c`, `file_character.c`, `icon1.c`, `icon2.c`, `interp1.c`, `interp2.c`, `struct.c`, `widget.c`) for Steamband's 6 stats (`MUS`/`AGI`/`VIG`/`SCH`/`EGO`/`CHR`), `INVEN_GUN`/`INVEN_LEG` equipment slots, 18 new `TV_*` item types, `flags_pval1..3`, `res[RS_MAX]` percentile resistances, skill/wound-point birth initialization, 1-arg `sound()` bridge, and byte-exact savefile metadata parser.
  - Registered `STEAMBANDTK` across `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg` (adding all 24 new races and 7 new classes), added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) and Steamband help/FAQ TOC (`variant/SteambandTk/tk/doc/contents`), wired modular **LDLBorg (`ldl041s`)** (`variant/SteambandTk/borg/ldl041s/` + `scripts/borg-loop.ps1`), and verified clean `.raw` generation (`13 .raw` files) and all-variant smoke tests across all 14 variants.

### GumbandTk 2.3.2r1
- **New Variant Port:** Ported **Gumband `2.3.2`** (Joseph W. Dixon & R. Dan Henry's classic Zangband-based variant featuring 23 races, 14 classes including Weaponmaster, Archer, and Beastmaster, 7 magic realms, 4 mutation sets, psyche, and `TV_AXE`, archived via `AngbandPlus`) into `variant/GumbandTk/`:
  - Adapted shared `src/common/` (`tnb.h`, `birth-tnb.c`, `const.c`, `debug.c`, `describe.c`, `file_character.c`, `icon1.c`, `icon2.c`, `interp1.c`, `interp2.c`, `main-tnb.c`, `map.c`, `mon_memory.c`, `r_info.c`, `savefile-z.c`, `struct.c`, `town.c`) and added `variant/GumbandTk/src/tnb-gum.c` for Gumband's Zangband 2.2-era fixed array sizes, `o->note` inscriptions, `SM_FRIEND` pets, `TV_AXE`, 14-class starting outfits, 23-race birth charts, 1-arg `sound()` bridge, and byte-accurate Gumband savefile metadata reader.
  - Registered `GUMBANDTK` across `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg` (adding all 8 new races and 3 new classes), added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) and Gumband help TOC (`variant/GumbandTk/tk/doc/contents`), wired **LDLBorg (`ldl232`)** (`variant/GumbandTk/borg/ldl232/`), and verified `58/58` TNB hooks, clean `.raw` generation (`6 .raw` files), and all-variant smoke tests.

### FrazbandTk 0.4.1r1
- **New Variant Port:** Ported **Frazband `0.4.1`** (Benjamin Mann's Zangband `2.6.2`-based variant featuring the new magic system, Wizardry realm, difficulty levels, improved monster AI/groups, and Sauron/Morgoth main quests, archived via **ArchiveRL**) into `variant/FrazbandTk/`:
  - Three-way merged all `ZAngbandTk` (`2.6.2`) TNB hooks onto Frazband `0.4.1` (`ZANGBANDTK` + `ZANGBAND_262` + `FRAZBANDTK`, with `tnb-z262.c`), wired Frazband-specific `src/common/` adapters (`birth-tnb.c`, `debug.c`, `describe.c`, `file_character.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `savefile-z.c`, `tnb.h`) for `TV_WIZARDRY_BOOK`/`TV_SPELLBOOK`/`TV_SPELL_SCROLL`, `RF3_PLANT`/`RF4_S_HI_DEMON`/`RF6_S_SPECIAL`, 2-arg `item_activation()`, 9-arg `place_monster_aux()`, `CHEAT_MAX=7`, Frazband birth initializers, and Frazband savefile metadata parsing.
  - Registered `FRAZBANDTK` and the `Wizardry` realm across `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/color.tcl`, `tk/birth.tcl`, `tk/about.tcl`, and `tk/msgs/birth/en.msg`, added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) and `newmagic.txt` in `variant/FrazbandTk/tk/doc/contents`, wired **LDLBorg (`ldl041`)** (`variant/FrazbandTk/borg/ldl041/`), and verified clean `.raw` generation (`5 .raw` files) and all-variant smoke tests.

### LDLBorg & Directed AI Borg Evolution
- **LDLBorg (`ldl293` & `ldl410`):**
  - Forked and adapted Dr. Andrew White's `apw292` APWBorg into **LDLBorg (`ldl293`)** for **AngbandTk `2.9.3`** (`variant/AngbandTk/borg/ldl293/`, selectable alongside classic `apw292` under **Options → Borg**), and added initial **LDLBorg (`ldl410`)** support for **CthAngbandTk `4.1.0`** (`variant/CthAngbandTk/borg/ldl410/` + `variant/CthAngbandTk/angband.def`).
  - Added engine-score reward telemetry (`total_points()`), per-character JSONL ledger logging, Tk `borg.prf` option support in automated runs, in-place respawn on death (`LDLBORG_RESPAWN=1`), and exhaustive 2.9.3 point-buy birth optimization (`borg_bp_point_buy()` + `borg-birth.txt`).
- **Two-Tier Directed AI Evolution Loop (`scripts/borg-evo/`, `scripts/borg-*.ps1`):**
  - Built a local-Ollama-powered directed evolution harness for `ldl293` featuring a human-editable research agenda (`scripts/borg-evo/directives.md`, `D01`–`D10`), a persistent shared lab notebook (`scripts/borg-evo/knowledge.md`), and atomic C/config patching with automatic compiler-error repair (`scripts/borg-evo/BorgEvo.ps1`).
  - Added an inner paired A/B trial runner (`scripts/borg-evolve.ps1`) that evaluates candidate changes against the champion from identical savefile snapshots, and an outer meta-reviewer (`scripts/borg-meta.ps1`) that updates race/class UCB-softmax bandit weights, distills insights, re-weights directives, and proposes new custom directives.

### DrangbandTk 2.9.9r1
- **New Variant Port:** Ported **DrAngband `2.9.9`** (Aaron Mandelbaum, Tom Morton, and Dr. Andrew White's dragon-themed Angband variant, combining `ArchiveRL` source with `lib/` assets from Nick McConnell's `AngbandPlus` `DrAngband` branch) into `variant/DrangbandTk/`:
  - Adapted shared `src/common/` (`tnb.h`, `birth-tnb.c`, `debug.c`, `describe.c`, `file_character.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `savefile.c`, `setting.c`, `sound.h`, `struct.c`) and added `variant/DrangbandTk/src/tnb-drang.c` for DrAngband's 2.8.3/2.9.2 static race/class/magic tables (`race_info`, `class_info`, `magic_info`, `player_title`), embedded monster lore (`r_info[n]`), 6-argument `apply_magic()`, `drang_bg[]` 22-race birth history table, 1-arg `sound()` bridge, and `ANGBANDTK` compat option settings.
  - Added DrAngband's 12 new races (`Pixie`, `Yeek`, and 10 Dragon races: `Crystal`, `Copper`, `Bronze`, `Gold`, `Pseudo`, `Multi-Hued`, `Red`, `White`, `Blue`, `Green Dragon`) and `Wizard` class across `tk/init-startup.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg`.
  - Wired all `58/58` TNB hooks across `z-term.c`, `init2.c`, `dungeon.c`, `generate.c`, `cave.c`, `xtra1.c`, `xtra2.c`, `util.c`, `object1.c`, `files.c`, `store.c`, `cmd2.c`, `cmd3.c`, `cmd4.c`, `cmd5.c`, and `spells1.c`, added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`), and verified clean `.raw` generation (`6 .raw` files) and all-variant smoke tests.

### EyAngbandTk 0.5.2r1
- **New Variant Port:** Ported **EyAngband `0.5.2`** (Eytan Zweig's revamped magic, traps, alchemy, and races variant, archived via `AngbandPlus`) into `variant/EyAngbandTk/`:
  - Built dedicated EyAngband adapters (`tnb-ey.c`, `savefile-ey.c`, `r_info-ey.c`, `mon_memory-ey.c`, `describe-ey.c`) for EyAngband's `z_info` maxima, separate `lr_list`/`lu_list` monster lore, `u_info`/`s_info` uniques & ego-monsters, `s_flags1..3` spell flags, percentage resistance array (`res[]`), 11-skill array (`SK_*`), and `INVEN_MUSIC` Bard instrument slot.
  - Added EyAngband's 8 new item `TV_*` types (`TV_BLUNT`, `TV_BODY_ARMOR`, `TV_HEADGEAR`, `TV_LITE_SPECIAL`, `TV_MUSIC`, `TV_POWDER`, `TV_QUEST`, `TV_TALISMAN`), 9 new races (`Grippli`, `Lizardman`, `Rattikin`, `Felpurr`, `Ursa`, `Vargr`, `Kyrrus`, `Angel`, `Demon`), and 4 new classes (`Thief`, `Spellsword`, `Mystic`, `Bard`) across `src/common/`, `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg`.
  - Wired all TNB engine hooks across `z-term.c`, `init2.c`, `dungeon.c`, `generate.c`, `xtra1.c`, `xtra2.c`, `cave.c`, `effects.c`, `util.c`, `object1.c`, `store.c`, `files.c`, `cmd-item.c`, `cmd-know.c`, `cmd-misc.c`, `cmd-util.c`, `cmd-attk.c`, and `spells1.c`, added Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`) and EyAngband help TOC (`tk/doc/contents`), and verified clean `.raw` generation (`19 .raw` files) and all-variant smoke tests.

### DiscbandTk 0.0.5r1
- **New Variant Port:** Ported **Discband `0.0.5`** (Joel Kleitman's Discworld-themed Zangband `2.4.0` total-conversion mod from `lspace.org/games/discband/`) into `variant/DiscbandTk/`:
  - Built atop the battle-tested `ZAngbandTk-2.4.0` engine (`ZANGBANDTK` + `DISCBANDTK`, with `IDX_VERSION` returning `"0.0.5"` and `IDX_VARIANT` returning `"DISCBANDTK"` in `src/common/interp2.c`, plus `tk/init-startup.tcl` inheritance).
  - Overlaid all Discworld data files (`a_info.txt`, `e_info.txt`, `k_info.txt`, `r_info.txt`, 10 quests, 3 towns, and 9 `lib/file/*.txt` flavor files) with 1-to-1 `ZAngbandTk-2.4.0` tileset, audio, and TNB hook parity, cleaned `tk/doc/contents`, and verified headless `.raw` generation and startup smoke tests across all 9 variants.

### D11AngbandTk 1.1.0r1
- **New Variant Port:** Ported **D11Angband `1.1.0`** (Stefan "Dunkelelf" Jurisch's Underdark-themed Angband `2.9.3` derivative, archived via `AngbandPlus`) into `variant/D11AngbandTk/`:
  - Added D11Angband's 5 races (`Drow`, `Drider`, `Dwarf`, `Svirfneblin`, `Gnome`) and 4 classes (`Warrior`, `Mage`, `Warrior-Mage`, `Shamane`) with `p_class.txt` starting items (`src/common/birth-tnb.c`), race/class tileset mappings (`tk/config/adamNN-common`, `tk/config/dg32-common`), and birth descriptions (`tk/msgs/birth/en.msg`).
  - Integrated all D11Angband gameplay additions (`d11adds1.c`, `d11adds2.c`, `d11adds3.c`): attribute training (`Ctrl-T`), Drow/Drider special powers (`U`), customizable Word of Recall depth, Quick Spells (`Ctrl-Q` / `Shift-1`–`Shift-9`, fixing upstream unsigned `byte` `-1` comparison bugs and TNB `get_spell()` `k_idx` argument), User Commands menu (`'`), and the `ACT_BACKPACK` storage artifact with save/load support (`save.c`, `load1.c`, `load2.c`, and `src/common/savefile.c`).
  - Wired TNB prompt hooks (`prompt_print` / `prompt_erase`), Tk keymap preferences (`pref-tk-win.prf` / `pref-tk-x11.prf`), and verified `58/58` TNB hooks and headless startup smoke test (`12 .raw` files).

## [v0.3.3-beta] — 2026-12-17

### Shared UI / All Variants
- Fixed truncation of long town/wilderness names in the bottom-right status bar depth label (`tk/main-window.tcl`: `NSMainWindow::DisplayDepth` now expands `-width` dynamically to fit text wider than 12 characters while keeping `-width 12` for shorter depth strings).
- Added a **Reset** button to the Point Buy birth screen (`tk/birth.tcl`: `NSBirth::PointReset`) to reset all stat purchases back to 0 points spent in one click.

### CthAngbandTk 4.1.0r3
- **Playtest Fixes:**
  - Wired Mindcrafting / Psionic powers (`P`, `variant/CthAngbandTk/src/cmd5.c:get_mindcraft_power`) into `Bind_Choose(KEYWORD_CHOOSE_MINDCRAFT)` and `INKEY_MINDCRAFT` so available powers are automatically listed in the Choice Window (and Recall Window in list mode) just like spellbooks/spells (`m`), with `*` toggling `NSMindcraftWindow` and displaying CthAngband's **Skill %** and **Chi** (`src/common/interp2.c`, `tk/mindcraft-window.tcl`, `tk/recall.tcl`).
  - Unified **Hedge Magic Cantrips (`h`)**, **Shaman Spirits & Spirit Favours (`p`)**, and **Racial & Mutation Powers (`U`)** to list inline in the **Choice Window** (and Recall in list mode) just like spellbooks/spells (`m`), instead of spawning a separate popup window (`cth_choice_show()`/`cth_choice_hide()` in `tnb-cth.c`, `cmd2.c`, `cmd5.c`, `tk/angband.tcl`, `tk/choice-window.tcl`, `tk/recall.tcl`, `tk/info-window.tcl`), with hover-to-Recall details/lore and `*` still toggling the full multi-column popup (Temple `z` initiation inside a store still uses the modal popup over the store).
  - Exposed CthAngband's **Chi** (`cchi`/`mchi`) pool via `angband player chi` and `<Py-chi>` (`src/common/tnb.h`, `src/common/bind.c`, `src/common/interp1.c`, `variant/CthAngbandTk/src/xtra1.c`), initialized `p_ptr->cchi = p_ptr->mchi` (with `PU_MANA`) at character birth (`src/common/birth-tnb.c`), and added a **CH** bar to the Progress/Misc HUD (`tk/progress-canvas.tcl`, `tk/progress-window.tcl`, `tk/misc-window.tcl`, `tk/main-window.tcl`, `tk/value-manager.tcl`, `tk/msgs/misc-win/en.msg`) and a **CH** readout to the Character Sheet (`tk/charinfo-canvas.tcl`, also hiding the unused blank **Title** row for `CTHANGBANDTK`).
  - Fixed Micro Map / Big Map panning across full dungeon levels (`variant/CthAngbandTk/src/generate.c`): `generate_cave()` now updates `g_cave_hgt = cur_hgt` and `g_cave_wid = cur_wid` and calls `angtk_cave_generated()` on every level transition so `[angband cave height/width]` is no longer stuck at the starting town's smaller dimensions (`44×66`), restoring left-click-drag panning on the Micro Map and full scrollbar range on the Big Map (`M`).

### AnimebandTk 0.6.1r3
- **Playtest Fixes:**
  - Updated `generate_cave()` (`variant/AnimebandTk/src/generate.c`) to set `g_cave_hgt = DUNGEON_HGT` and `g_cave_wid = DUNGEON_WID` before `angtk_cave_generated()`, ensuring Micro Map drag-panning and Big Map (`M`) scrollbars cover the full dungeon level after leaving town.

### OAngbandTk 1.1.0r3
- **Playtest Fixes:**
  - Wired `g_cave_hgt = DUNGEON_HGT`, `g_cave_wid = DUNGEON_WID`, and `angtk_cave_generated()` at the end of `generate_cave()` (`variant/OAngbandTk/src/generate.c`), fixing Micro Map drag-panning, Big Map (`M`) scrollbars, and per-level door/wall grid metadata across level transitions.

### ZAngbandTk 2.6.2r3
- **Playtest Fixes:**
  - Updated `generate_cave()` (`variant/ZAngbandTk/src/generate.c`) to set `g_cave_hgt = max_hgt - min_hgt` and `g_cave_wid = max_wid - min_wid` before `angtk_cave_generated()`, keeping Micro Map drag-panning and Big Map (`M`) scrollbars synchronized with the active level's dimensions.

## [v0.3.2-beta] — 2026-12-16

### Shared UI / All Variants
- Updated Hall of Fame date formatting in `tk/highscore.tcl` (both the list display and exported score dumps) from `DD/MM/YYYY` to `MM/DD/YYYY`.
- Updated the Tombstone window (`tk/tomb.tcl`) to fall back to the character's race when `angband player title` is empty (such as in CthAngbandTk, which has no class-level titles and shows `Name / the / Race / Template` in vanilla `print_tomb()`).
- Wired Tim Baker's core `SND_*` event hooks consistently across `CthAngbandTk`, `AnimebandTk`, `OAngbandTk`, and `ZAngbandTk` (`cmd1.c`, `cmd2.c`, `cmd3.c`, `cmd6.c`, `store.c`, `xtra2.c`/`effects.c`): discovery (`SND_DISCOVER`), gold/item pickup (`SND_MONEY*`, `SND_PACK_PICKUP`), stairs (`SND_DEPTH_UP`/`DOWN`), disarm/lockpick/bash/spike/rest (`SND_DISARM`, `SND_PICK_LOCK`, `SND_BASH`, `SND_USE_SPIKE`, `SND_REST`), wear/remove/destroy (`SND_PACK_WEAR`/`REMOVE`/`DESTROY`), staff/wand/activate (`SND_USE_STAFF`/`WAND`, `SND_ACTIVATE`), store/home enter/leave (`SND_STORE_*`, `SND_HOME_*`), and status effects/recovery (`SND_STATE_*`).

### CthAngbandTk 4.1.0r2
- **Playtest Fixes:**
  - Populated **Realm 1**, **Realm 2**, and **Patron** on the Character Sheet, birth summary, and character dumps (`tnb-cth.c`, `interp1.c`, `file_character.c`, `birth-tnb.c`) using `cth_get_realm_name()` (birth selection with `skill_set` fallback for loaded savefiles) and `cth_get_patron_name()` (`chaos_patron_shorts[p_ptr->chaos_patron]`), instead of hardcoded `"None"`.
  - Added missing `pref-tk-win.prf` and `pref-tk-x11.prf` macro files (and `tk-win`/`tk-x11` includes in `PREF.PRF`) so Shift+Numpad, Ctrl+Numpad, Arrow keys, and Num-Lock-off numpad movement work in CthAngbandTk.
  - Implemented full CthAngband 4.x savefile parsing in `angtk_savefile_info()` (`src/common/savefile-z.c`) so the Load Game dialog displays real character name, race, template, level, current/max depth, turn count, and death status instead of placeholder values.
  - Fixed Hall of Fame record matching (`src/common/interp1.c`, `tk/record.tcl`): `angband player max_level` now returns `cth_player_level()` (instead of hardcoded `50`) and `angband player max_depth` returns the deepest dungeon across `p_ptr->max_dlv[]`, matching `scores.raw` so double-clicking or pressing `r`/`Enter` on a fallen character opens their Character Record (including legacy `max_lev=50` dumps).
  - Fixed in-game help (`?`): set `syshelpfile` to `help-win.txt` under `#ifdef TNB` in `variant/CthAngbandTk/src/init2.c` (avoiding the missing `help-tk-win.txt` URL error) and replaced the leftover ZAngband help Table of Contents in `variant/CthAngbandTk/tk/doc/contents` with CthAngband 4.1.0's actual help files.
  - Fixed `cth_sound_bridge()` (`variant/CthAngbandTk/src/tnb-cth.c`): mapped `SOUND_HITWALL` to `SND_ACTION_FAILED` (instead of `SND_TUNNEL_GRANITE`), aligned `SOUND_STORE2` with `SND_STORE_SELL_BAD`, and aligned `SOUND_DIG` with `SND_TUNNEL_GRANITE`.
  - Fixed `angband player spell_book` (`src/common/interp1.c:IDX_SPELL_BOOK`) for `CTHANGBANDTK` to return all four book TVALs (`TV_SORCERY_BOOK`, `TV_THAUMATURGY_BOOK`, `TV_CONJURATION_BOOK`, `TV_NECROMANCY_BOOK`) instead of an empty list, fixing the `no such module "NSBookWindow"` error when browsing books (`b`) and enabling the Book Menu, Autobar spellbook buttons, and Recall spell lists.
  - Exposed CthAngband's real `spell_info()` from `variant/CthAngbandTk/src/object2.c` (removing the empty stub in `tnb-cth.c`) so the Book Window, Book Menu, and Recall show spell damage, range, and duration once a spell has been cast (`worked`).
  - Replaced remaining `tnb-cth.c` stubs: enabled real `objcmd_floor()` in `src/common/interp2.c` for `CTHANGBANDTK` (populating the Floor tab in the Choice/Inventory windows), implemented `racial_chance()` matching `cmd2.c:racial_aux()`, and implemented `sense_chance()` using `SKILL_DEVICE`.
  - Upgraded `NSInfoWindow` (`tk/info-window.tcl`, `tk/angband.tcl`) to a polished multi-column `NSList` popup with column headers, color-coded statuses, double-click / right-click selection, status bar, Recall Window integration (clicking a spirit or spirit favour parses `lib/help/shaman.txt` and displays formatted sphere lore, status/offering cost, and favour descriptions in Recall), and automatic temporary hiding/restoring of the Store window (without exiting the store) when invoked from inside a shop. Wired structured columns (`cth_info_begin_cols()` / `cth_info_add_row()` in `tnb-cth.c`, `cmd2.c`, `cmd5.c`) for Spirits (auto-shown on Temple `z` initiation & Shaman `p`), Spirit Favours (`p`), Hedge Cantrips (`h`), Mindcrafting Powers (`P`), and Racial & Mutation Powers (`U`), and added an `Initiation/Magic (z)` button to the CthAngbandTk Store toolbar (`tk/store2.tcl`).
  - Replaced shopkeeper haggling (`service_haggle()` / `"You quickly agree upon the price."` / `say_comment_1()`) in Temple spirit pact initiation (`variant/CthAngbandTk/src/store.c`) with a direct ritual offering prompt (`"Offer <N> gold to undergo the pact ritual with <Spirit>?"`), ritual confirmation messages, and `SOUND_STUDY` feedback.
  - Wired `prt_spirit()` (`variant/CthAngbandTk/src/xtra1.c`) to new main-map spirit annoyance status banners (`NSStatus::SetSpirit` / `NSStatus::HoverMotion` in `tk/status.tcl`): displays each non-placated spirit's name in a color-coded banner (yellow = irritated, orange = annoyed, red = angry, bright red = furious) alongside `Study`/`Speed`/etc., explains the spirit's annoyance state and cooldown in the Recall Window on mouse hover, and hides the banner automatically once placated.

### AnimebandTk 0.6.1r2
- **Playtest Fixes:**
  - Added missing `pref-tk-win.prf` and `pref-tk-x11.prf` macro files (and `tk-win`/`tk-x11` includes in `lib/pref/pref.prf`) so Shift+Numpad, Ctrl+Numpad, Arrow keys, and Num-Lock-off numpad movement work in AnimebandTk.
  - Updated `variant/AnimebandTk/tk/doc/contents` to label the help book `"Animeband Documentation"` and remove leftover AngbandTk changelog links.
  - Fixed `anime_sound_bridge()` (`variant/AnimebandTk/src/tnb-anime.c`) to map `MSG_*` sound constants to their matching `SND_*` event constants (skipping `MSG_GENERIC`) instead of passing raw `MSG_*` indices to `sound(SNDGRP_EVENT, ...)`.

### OAngbandTk 1.1.0r2
- **Playtest Fixes:**
  - Updated `angtk_savefile_info()` in `src/common/savefile.c` (`rd_lore()` skipping OAngband 1.1.0's `flags7` 4-byte field and guarding the legacy `o_vers_minor == 0` hack to `o_vers_major == 0`) so Load Game savefile descriptions parse OAngband 1.1.0 savefiles cleanly.
  - Fixed `o110_sound_bridge()` (`variant/OAngbandTk/src/tnb-o110.c`) to map `SOUND_*` constants to their matching `SND_*` event constants instead of passing raw `SOUND_*` indices to `sound(SNDGRP_EVENT, ...)`.

### ZAngbandTk 2.6.2r2
- **Playtest Fixes:**
  - Removed the broken `@z,tang.txt` ("The Zangband Newbie Guide") entry from `variant/ZAngbandTk/tk/doc/contents` (removed in ZAngband 2.6.2).
  - Exposed ZAngband 2.6.2's real `macro_dump()` from `variant/ZAngbandTk/src/cmd4.c` (replacing the no-op stub in `tnb-z262.c`) so saving macros from the Controls window works, and implemented `sense_chance()` across `ZAngbandTk`, `OAngbandTk`, and `AnimebandTk`.

## [v0.3.1-beta] — 2026-12-15

### CthAngbandTk 4.1.0r1 (New Variant)
- **New Variant Port (CthAngband 4.1.0 by Dean Anderson, archived via Nick McConnell's `AngbandPlus`):**
  - Added `variant/CthAngbandTk/` (`cthangbandtk_library`, `version.txt` = `4.1.0r1`), bringing CthAngband's Lovecraftian skill-based engine (27 skills, 13 starting templates, 30 races including `Broo`, `Great-One`, and `Mind-Flayer`, 4 arcane spellbook schools, 8 multi-store towns, and 6 belt pouch slots) into OmnibandTk Redux.
  - Wired all 48+ TNB UI, modal dialog, store, inventory/equipment, targeting, status badge (`Study`, `Hunger`, `Blind`, `Confused`, `Afraid`, `Poisoned`, `State`, `Speed`, `Cut`, `Stun`), live player health bar (`angtk_update_health_bar`), spell/projectile animation, sound (`cth_sound_bridge`), savefile header (`angtk_savefile_info`), and clean-exit hooks across `cave.c`, `cmd2.c`, `cmd3.c`, `cmd4.c`, `dungeon.c`, `files.c`, `init2.c`, `object1.c`, `spells1.c`, `store.c`, `util.c`, `xtra1.c`, `xtra2.c`, `z-term.c`, and `tnb-cth.c`.
  - Ported all 13 template starting skill sets, starting equipment, and interactive birth-wizard magic school selection (`Sorcery`, `Thaumaturgy`, `Conjuration`, `Necromancy` — 1 choice for Warlock, 2 for Mage and Powerweaver) with matching starting spellbooks.
  - Added a dedicated **Skills** tab with 0–100% color-coded progress bars in the Character Window (`C`, `tk/character-window.tcl`), exposed via `angband player skills`, and hid the unused `ADV` / `Adv Exp` indicator for `CTHANGBANDTK`.
  - Remapped all CthAngband terrain features (`tree`, `bush`, `water`, `sea`, `path`, `border`, `town gate`, and all 12 shops), all 576 monsters, and all 471 objects across all 8 tilesets (`*-assign`), `tk/config/config-map` (mini-map buildings/terrain), `tk/config/dg32.cfg`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg`.
  - Added `--audit-hooks` (50+ hook checks including `sound_flush()`, `#ifdef TNB` macro guard, and `*-assign`/`feature` bounds validation) and variant-scoped birth message checks to `scripts/import_variant.py`, documented in `docs/VARIANT_PORTING.md`.
- **Playtest Fixes:**
  - Fixed Magic Missile / bolt animations rendering as random tiles (`spells1.c` now passes `1..4` bolt direction index instead of ASCII `bolt_char()` to `angtk_effect_spell()`).
  - Initialized `p_ptr->ritual = MAX_TOWNS + 1` at birth in `src/common/birth-tnb.c` so new characters do not start with a free Ritual of Recall.
  - Fixed `MAX_REALM = 4` in `src/common/tnb.h` (preventing a buffer overflow when creating a Warlock, Mage, or Powerweaver) and populated `Detail(Thaumaturgy/Conjuration/Necromancy)` in `tk/birth.tcl`.
  - Wired live `<Py-level>` (`KEYWORD_PY_LEVEL`) updates in `xtra1.c` and `src/common/bind.c` so the in-game HUD level stays in sync with `cth_player_level()` on the Tomb/Character Sheet.
  - Fixed the post-death Character Record modal hanging on OK/Cancel by guarding ASCII `display_scores_aux()` calls in `files.c` (`top_twenty()` / `predict_score()`) and skipping `predict_score()` in `src/common/interp2.c` (`OPT_PREDICT`) for `CTHANGBANDTK`.
  - Fixed sound playback by redirecting `sound(val)` to `cth_sound_bridge(val)` in `externs.h` and adding `sound_flush()` hooks in `dungeon.c` and `util.c`.
  - Fixed torchlight illumination around the player by calling `angtk_view_floor()` / `angtk_view_wall()` from `CAVE_LITE` in `src/common/icon1.c`.

### AnimebandTk 0.6.1r1 (New Variant)
- **New Variant Port (Animeband 0.6.1 by Ernest Huang, archived via Nick McConnell's `AngbandPlus`):**
  - Added `variant/AnimebandTk/` (`animeband_library`, `version.txt` = `0.6.1r1`), based on Animeband 0.6.1's Angband 2.9.3-derived engine with 11 races, 10 classes, 11 stores (including Vending Machine, Ramen Stand, and Grocery Store), mecha/costume/shuriken/doujinshi/student-book item types, and anime-themed quests and town features.
  - Wired core OmnibandTk hooks (`cave.c`, `dungeon.c`, `files.c`, `generate.c`, `init1.c`, `object1.c`, `spells1.c`, `store.c`, `util.c`, `variable.c`, `xtra1.c`, `xtra2.c`, `z-term.c`, and `tnb-anime.c`) and added `ANIMEBANDTK` support across `src/common/` (`describe.c`, `interp1.c`, `interp2.c`, `mon_memory.c`, `r_info.c`, `setting.c`, `sound.h`).
  - Added all 9 Animeband item TVALs to `tk/value-manager.tcl`, mapped all Animeband races and classes to character icons in `tk/config/adamNN-common` and `tk/config/dg32-common` (with ASCII fallback for unmapped monsters/objects/features), and added birth-screen descriptions for all Animeband races and classes in `tk/msgs/birth/en.msg`.
  - Added missing `sound_flush()` hooks in `variant/AnimebandTk/src/dungeon.c` and `util.c` so queued sounds play cleanly in-game.

### OAngbandTk 1.1.0r1
- **Engine Upgrade (Oangband 0.5.1 → 1.1.0):**
  - Upgraded `variant/OAngbandTk/` to the final upstream release, **Oangband 1.1.0** (Leon Marrick & Bahman Rabii), replacing `melee1.c`/`melee2.c` with `monattk.c`/`monmove.c` and adding `tnb-o110.c`.
  - Synced all Oangband 1.1.0 `lib/edit/`, `lib/help/`, `lib/file/`, and `lib/info/` assets (including externalized `p_class.txt`, `p_race.txt`, `p_magic.txt`, `p_chest.txt`, `p_hist.txt`, `set_item.txt`, `shop_own.txt`, `cost_adj.txt`, and `themed.txt`) and updated `version.txt` to `1.1.0r1`.
  - Adapted the shared frontend (`src/common/`) for Oangband 1.1.0's `rp_info`/`cp_info`/`mp_info`, `p_resist[]`, `freq_ranged`, `set_type *s_info`, and `object_info(buf[2048])` while keeping all 4 variants + `borg.dll` compiling cleanly.
  - Re-wired and audited all OmnibandTk UI, modal window, store, haggling, spellbook, targeting, spell/projectile animation (`spells1.c`, `attack.c`), live food bar (`set_food` → `KEYWORD_PY_FOOD`), torchlight/map-update, sound (`o110_sound_bridge`), and clean-exit hooks across the Oangband 1.1.0 source files.
  - Updated `tk/options.tcl` (`fast_flow` removed, `carry_query_flag`/`floor_query_flag` → `query_floor`), `variant/OAngbandTk/tk/config/feature` (monster trap features `80..95`), and character icons/birth description for the new `Beorning` race (`tk/msgs/birth/en.msg`, `tk/config/adamNN-common`, `tk/config/dg32-common`), and updated in-game changelog (`variant/OAngbandTk/tk/doc/changes.html`).

### ZAngbandTk-2.4.0 (2.4.0r6 — Side-by-Side Classic Version)
- Restored the classic **ZAngbandTk 2.4.0r6** as a side-by-side selectable variant (`variant/ZAngbandTk-2.4.0/`, CMake target `zangband240_library`) alongside **ZAngbandTk 2.6.2r1**.
- Guarded Zangband 2.6.2-only code paths across `src/common/` with `#if defined(ZANGBAND_262)` so both ZAngband versions share the same common frontend layer cleanly with zero duplicated files.
- Updated the Choose Variant launcher (`tk/boot.tcl`) to read each variant's `version.txt` and display version numbers in the picker (e.g., `ZAngbandTk (2.6.2r1)` and `ZAngbandTk-2.4.0 (2.4.0r6)`).

### ZAngbandTk 2.6.2r1
- **Engine Upgrade (Zangband 2.4.0 → 2.6.2):**
  - Ported Zangband 2.6.2 (`fields.c`, `wild.h`, `wild1.c`, `wild2.c`), introducing the fields engine, fractal scrolling wilderness generator, and the new `Ghoul` race.
  - Synced all Zangband 2.6.2 `lib/edit/`, `lib/help/`, `lib/file/`, and `lib/info/` assets and updated `version.txt` to `2.6.2r1`.
  - Adapted the shared frontend (`src/common/`) for Zangband 2.6.2's `player_type`, `p_ptr->options[]`, and field-based terrain/store architecture while keeping all 4 variants + `borg.dll` building cleanly.
- **Wilderness, Graphics & Runtime Fixes:**
  - Added `tnb_area(y, x)` coordinate adapter (`variant/ZAngbandTk/src/tnb-z262.c`, `src/common/tnb.h`) mapping OmnibandTk's 0-based `144×144` grid onto Zangband 2.6.2's scrolling world coordinates `[min_hgt..max_hgt] × [min_wid..max_wid]`.
  - Added `angtk_wild_moved()` grid-sync and viewport-recentering hooks in `move_wild()` (`variant/ZAngbandTk/src/wild2.c`, `src/common/icon1.c`) and wired `Bind_Position()` into `cmd1.c` and `xtra2.c` so the viewport tracks the player smoothly on every step and across wilderness chunk boundaries.
  - Mapped Zangband 2.6.2's field-based stores, buildings, locked doors, glyphs, and visible traps (`tnb_field_feat()` / `tnb_field_name()`) to OmnibandTk icons and tooltips, and wired the Tk Store Window hooks into `variant/ZAngbandTk/src/store.c`.
  - Wired `close_game()` (`variant/ZAngbandTk/src/files.c`) to honor `exit_skip_save`, skip the blocking terminal score prompt, and invoke `angband_close_game` for clean exit with or without saving.
  - Fixed a 1-arg vs. 3-arg `sound()` ABI collision between Zangband 2.6.2 engine calls and `src/common/sound.c` (`variant/ZAngbandTk/src/externs.h`, `tnb-z262.c`, `src/common/sound.h`) that crashed when bumping into walls or triggering sound events.
  - Fixed `angtk_examine()` (`src/common/interp1.c`) to pass world coordinates `(y + min_hgt, x + min_wid)` to `scan_floor()` and `player_can_see_bold()`.
  - Wired `angtk_flavor_init()` / `angtk_flavor_swap()` into `variant/ZAngbandTk/src/flavor.c` and fixed direct `gf_color[]` string handling in `src/common/icon2.c`.
  - Mapped Zangband 2.6.2's new `Ghoul` race to the `Zombie` character icon in `tk/config/adamNN-common` and `tk/config/dg32-common`, and added the Ghoul race description to `tk/msgs/birth/en.msg` (`D_Ghoul`) and `variant/ZAngbandTk/lib/help/charattr.txt`.
  - Remapped all 34 new/renumbered Zangband 2.6.2 wilderness terrain features (`sand`, `salt`, `mud`, `pebbles`, `snow`, `swamp`, `acid`, `pine tree`, `bush`, `pillar`, `well`, `fountain`, etc.) across all `variant/ZAngbandTk/tk/config/*-assign` icon sets, `variant/ZAngbandTk/tk/config/feature`, and `tk/config/config-map` (with snow brightened on both main map and minimap).
  - Added compatibility entries and live C option bindings across all ZAngbandTk tabs in `src/common/setting.c` (`SettingProc_opt` writing `option_info[].o_val` + `init_options()`), fixed point-buy and birth options surviving `player_wipe()` in `src/common/birth-tnb.c`, and fixed starting torch fuel (`timeout` instead of `pval`).
  - Wired all Tk modal windows and input hooks: `z-term.c:Term_inkey()` (`<Term-inkey>`), `cmd3.c` (Inventory/Equipment), `cmd4.c` (Options, Messages, Knowledge, Quests), `files.c` (Character Sheet, Help, Tomb & Highscore on death), `cave.c` (Big Map, `cave_set_feat` / `delete_field_ptr` live door updates), `cmd5.c` / `mind.c` / `racial.c` / `scores.c` (Spellbook, Pets, Mindcraft, Powers, Victory), `object1.c` (`get_item` / `show_inven/equip/floor`), `xtra1.c` (`PU_MAP_INFO` and `EVENT_TRACK`), `xtra2.c` (Look & Target cursor/keys), `dungeon.c` (`INKEY_DISTURB`, level-transition widget wipe & recenter, day/night `g_daytime`), `util.c` (message bar mirroring, `-more-`, `get_string`/`askfor_aux` prompts, `get_check_aux` & `Bind_Ask` for Yes/No and Quantity), and `store.c` (`INKEY_ITEM_STORE`, full stock range, `angband_store` haggle bar, `Bind_Ask` haggle, and `auto_haggle` prompts).
  - Wired Zangband 2.6.2 torchlight shading (`angtk_view_floor` / `angtk_view_wall` and viewport-relative `g_torchlite` radius) in `src/common/icon1.c`, updated `src/common/savefile-z.c` for 2.6.2 savefile headers (`sf_version >= 24`), fixed `TV_CORPSE` colliding with `TV_NONE` on empty equipment slots (`src/common/interp1.c`, `tk/value-manager.tcl`, `tk/debug-alloc.tcl`), fixed undefined `$color`/`$char` in `NSChoiceWindow::hook_mindcraft` (`tk/choice-window.tcl`), wired `angtk_feat_changed()` / `cave_set_feat()` into `place_field()`, `make_lockjam_door()`, `GF_KILL_DOOR`, and `field_action_door_gf` (`fields.c`, `spells1.c`) plus `PU_MAP_INFO` in `destroy_area()`/`earthquake()` (`spells2.c`) so destroyed doors and altered terrain update the main map immediately, wired `angtk_effect_spell()` / `angtk_effect_ammo()` / `angtk_effect_object()` projectile animations (`spells1.c`, `cmd2.c`), and wired `KEYWORD_PY_FOOD` into `set_food()` (`effects.c`) so the Progress/Misc FD bar updates live.

### AngbandTk 2.9.3r1
- Merged Vanilla Angband 2.9.3 into `variant/AngbandTk/` (`p_class.txt` / `c_info`, `cost_adj.txt`, updated `lib/edit/` and `lib/help/` assets) and updated APWBorg (`borg.dll`) and `angband.def` for 2.9.3 compatibility.

### KAngbandTk 2.9.3r1
- Upgraded `variant/KAngbandTk/` to final upstream Kangband 2.9.3r1 (Angband 2.9.3 rebase with `p_class.txt` / `c_info`, `lib/quest/` plot quests, and upstream 2.9.3r1 bugfixes), and populated the missing birth-screen descriptions (`Kobold`, `Maia`, `Ent`, `Wraith`, `Illusionist`, `Druid`) in `tk/msgs/birth/en.msg`.

### Runtime, Audio, Build System & Documentation Modernization
- Upgraded the embedded runtime from Tcl/Tk 8.5.7 to **Tcl/Tk 8.6.18** and **zlib 1.4**, including Tcl 8.6 `CONST86`/Stubs compatibility, `msgcat` 1.6 support, and a pure-Tcl 8.6 `TclZip` implementation (removing `tclzip.dll`).
- Replaced proprietary BASS audio with cross-platform **SDL3 3.4.22** and **SDL3_mixer 3.2.6** (`sound-sdl3.dll` and `music-sdl3.dll`) supporting WAV, MP3, OGG/Vorbis, FLAC, and MIDI.
- Migrated Windows builds from Cygwin/Jam to **CMake** (`CMakeLists.txt`, `CMakePresets.json`) and **MSYS2 MINGW32**, removing all legacy Jam/Cygwin files and references.
- Updated in-game About, Help, startup screens, and error dialogs to reflect the modernized stack and current maintainer copyright (`Copyright (c) 2026 Dan Luera`), removing dead contact addresses.
- Added global hover-to-scroll `<MouseWheel>` support (`NSUtils::HoverMouseWheel` in `tk/library/utils.tcl`) so scrolling works over any scrollable pane (birth lists/descriptions, Help, lists, canvases, and scrollbars) without clicking to focus first.
- Added variant porting documentation in [`docs/VARIANT_PORTING.md`](docs/VARIANT_PORTING.md).
