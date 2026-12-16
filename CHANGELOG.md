# Changelog

All notable changes to **OmnibandTk Redux** are documented in this file.
In-game changelogs are also available under **Help → Changes** in each variant (`variant/*/tk/doc/changes.html`) and in `tk/doc/change-log.txt`.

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
