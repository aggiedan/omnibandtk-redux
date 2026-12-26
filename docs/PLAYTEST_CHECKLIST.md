# OmnibandTk Redux — v0.5.0-beta Playtest Checklist

*Structured manual playtest guide for Pre-Port #19 Gate (Item 4 in [`PROJECT_PLAN.md`](../PROJECT_PLAN.md)). Complete all Tier 1–3 checks and resolve any blocking/crash bugs before tagging **`v0.5.0-beta`**.*

---

## 1. Automated Pre-Flight (Run First)

Before manual playtesting (and after any bugfix batch), confirm both automated sweeps pass cleanly from the repo root:

```powershell
# Fast startup/exit check (all 18 variants)
.\scripts\smoke_test.ps1 -All

# Deep lifecycle check: birth -> move/search -> dump -> save -> savefile_info -> reload
.\scripts\smoke_test.ps1 -All -Deep
```

- [x] `.\scripts\smoke_test.ps1 -All` — **18/18 PASS**
- [x] `.\scripts\smoke_test.ps1 -All -Deep` — **18/18 PASS**
- [x] `install-out/` is freshly installed from the current `mingw32` build

---

## 2. Standard 10-Point Playtest Protocol (Per Variant)

Run each variant through the following 10 checks (~5–10 minutes per variant). Mark `[x]` in the matrix below as each category passes, or log defects in [Section 4](#4-playtest-issue-log).

1. **Launch & Picker (`L`)**: Variant appears in launcher with correct icon/name/version; launches cleanly with no Tcl `bgerror` popup.
2. **Birth & Autoroll / Point-Buy (`B`)**: Walk through gender, race, class/template, magic realm(s) (if applicable), and point-buy/autoroll. Verify all race/class descriptions display cleanly and character enters town with valid starting equipment.
3. **Town, Stores & Buildings (`T`)**: Walk around town, enter at least 2 shops + Home (and any variant-specific building such as Bookstore, Arena, Guild, or Inn). Buy an item, sell an item, drop/pick up at Home.
4. **Tilesets & Visual Parity (`G`)**: Inspect monsters, items, and terrain in `dg32` (and optionally switch to `dg32+iso`, `adam16`, or `ascii`). Verify no missing tiles, garbled glyphs, or obvious monster/object icon mismatches from the Item 2 remap.
5. **Dungeon & Viewport Transitions (`D`)**: Descend (`>`) into the dungeon, explore/open doors/search, verify scrolling (`g_cave_hgt`/`g_cave_wid`) and lighting/FOV look right, then ascend (`<`) back to town (and test wilderness travel/town switching where applicable).
6. **Combat, Spells, Skills & Powers (`C`)**: Kill at least one monster in melee/ranged, test casting/studying a spell or using a racial/class/special power (`m`, `G`, `U`, `p`, or variant-specific Skills/Talents/Psionics/Alchemy menu).
7. **UI Panels, Options & Audio (`U`)**: Open Character Sheet (`C`), Inventory/Equipment (`i`/`e`), Knowledge/Lore (`~`), and Options (`=`). Test hover-to-scroll mouse wheel, verify SDL3 sound effects and music play without crashing.
8. **Dump, Save & Reload (`S`)**: Create a character dump, save (`Ctrl-S`) and quit. Relaunch, verify the savefile appears in the character picker with accurate summary metadata (`savefile_info`), reload it, and verify position/stats/inventory match.
9. **Death, Tombstone & Hall of Fame (`X`)**: Trigger death (combat or `Ctrl-Q` suicide). Verify tombstone screen, zipped character record (`TclZip`), and Hall of Fame / high-score entry.
10. **Borg Sanity *(optional)* (`Z`)**: On variants with `borg.dll`, briefly toggle the Borg (`Ctrl-Z`) and stop it cleanly.

---

## 3. 18-Variant Playtest Matrix

*Columns match the 10-point protocol codes: **L**aunch, **B**irth, **T**own, **G**raphics/Tiles, **D**ungeon, **C**ombat/Powers, **U**I/Audio, **S**ave/Reload, **X**=Death/Tombstone.*

### Tier 1 — Priority Phase-3 Ports *(Lightly Tested `r1`/`r2` — Test First)*

| Variant | Version | L | B | T | G | D | C | U | S | X | Variant-Specific Watchpoints |
| :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :--- |
| **SteambandTk** | `0.4.1` | [x] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | 25 races, 225 skills UI, 18 custom `TV_*` item types, steampunk tileset mapping |
| **SangbandTk** | `1.0.2` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Classless birth, 36 skills & 65 talents (`O` menu), skill gain & investment |
| **EyAngbandTk** | `0.5.2` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Town outer walls/layout (no generic town vault), `INVEN_MUSIC` slot, traps/alchemy, sound triggers |
| **CthAngbandTk** | `4.1.0` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | 13 templates, 27 skills & Skills tab, wilderness/multi-town travel, sanity/corruption |
| **FrazbandTk** | `0.4.1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Wizardry realm & new magic system, difficulty selector, Home dump & `validate_bg` |
| **GumbandTk** | `2.3.2` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | 7 magic realms, psyche stat, reload save without pre-2.1.1 upgrade modal hang |
| **DrangbandTk** | `2.9.9` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | 10 dragon races, breath weapons (`U`), 6 ring equipment slots in Equipment window |
| **PsiAngbandTk** | `1.3.0` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Psionicist class, Psionic Foci, trap kits, Bookstore building, force walls |
| **D11AngbandTk** | `1.1.0` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Drow/Drider racial powers, Quick Spells, backpack artifact, `MAX_CLASS` birth list |
| **EasybandTk** | `2.3.0` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | `PowPlayer` / `Snip` races, auto-squelch options, beginner-friendly town/dungeon |
| **DiscbandTk** | `0.0.5` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Discworld races/classes, Ankh-Morpork town & wilderness atop `ZAngbandTk-2.4.0` |

### Tier 2 — Side-by-Side Classic Checkpoints

| Variant | Version | L | B | T | G | D | C | U | S | X | Variant-Specific Watchpoints |
| :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :--- |
| **AngbandTk-2.8.3** | `2.8.3r1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Classic 2.8.3 birth/options, savefile `.new` write/rename, `ldl283` borg |
| **ZAngbandTk-2.4.0** | `2.4.0r7` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Classic 2.4.0 wilderness/quests, dual-realm casting, save/reload parity |

### Tier 3 — Core 4 Regression Pass + AnimebandTk

| Variant | Version | L | B | T | G | D | C | U | S | X | Variant-Specific Watchpoints |
| :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :--- |
| **AnimebandTk** | `0.6.1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Custom anime races/classes/items, remapped tileset, special powers |
| **AngbandTk** | `2.9.3r1` | [x] | [x] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Regression after `ldl-config.h` refactor & `fd_make()` fix, `apw292`/`ldl293` borg |
| **KAngbandTk** | `2.9.3r1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Plot quests, Arena building, single save checksum verification on reload |
| **OAngbandTk** | `1.1.0r1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Point-based autoroll, combat/specialties, item sets, monster traps |
| **ZAngbandTk** | `2.6.2r1` | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] | Fields engine, scrolling wilderness, torchlight, Home dump & `validate_bg` |

---

## 4. Playtest Issue Log

Record any bugs found during playtesting below (include exact variant name, error text or `bgerror` stack trace, and repro steps).

| # | Variant | Category (`L/B/T/G/D/C/U/S/X`) | Severity (`Blocker` / `Major` / `Minor`) | Description & Repro Steps | Status |
| :-: | :--- | :-: | :--- | :--- | :--- |
| 1 | SteambandTk (All) | `B` | `Minor` | Multi-word race/class names (e.g. `Old One`, `Daoine Sidhe`, `Crystal Dragon`) displayed with `*` (`Old*One`) in the birth picker when no explicit `msgcat` key existed for the `*`-escaped name. Fixed in `tk/birth.tcl` to fall back to the original spaced name when `[mc $d_race]` / `[mc $d_class]` returns the raw `*` key. | Fixed |
| 2 | SteambandTk (All) | `B` | `Minor` | Birth screen Attributes showed raw flag names (e.g. `AUTOMATA`, `SUST_MUS`, `REGEN_75`, `WRAITH`), blank list when no attributes existed, and unsorted Recommended Classes. Fixed in `tk/msgs/charflags/en.msg` (added friendly descriptions for all variant flags + un-gated shared flags) and `tk/birth.tcl` (show `None` when empty, title-case fallback for unknown flags, alphabetize Recommended Classes). | Fixed |
| 3 | SteambandTk (+ EyAngbandTk, GumbandTk) | `U` / `T` | `Major` | Hovering/opening Autobar (or Knowledge/Recall/Value Manager) threw `unknown tval "TV_POTION"` because Steamband renamed `TV_POTION`→`TV_TONIC` (and `TV_SCROLL`/`TV_ROD`/`TV_WAND`/`TV_STAFF`/`TV_BOW`/`TV_ARROW`/`TV_BOLT`/`TV_SHIELD`), while EyAngband/Gumband omitted or renamed other standard `TV_*` constants. Fixed in `src/common/interp1.c` via string-only `g_tval_alias[]` compatibility mappings into `g_tval_str`. | Fixed |
| 4 | SangbandTk | `B` | `Minor` | Races `Dunadan` and `Druedain` displayed raw 7-bit accent escapes (`D['u]nadan`, `Dr['u]edain`) from `tables.c` because `interp1.c` reads `race_info[].title` directly without Sangband's `xstr_trans()`. Fixed in `variant/SangbandTk/src/tables.c` and `tk/msgs/birth/en.msg`. | Fixed |
| 5 | SangbandTk | `B` | `Minor` | Classless variant showed a pointless 1-choice Class screen (`Adventurer`) during birth. Fixed in `tk/birth.tcl` to skip the Class screen in both Next and Back navigation whenever `angband info class_name` has `<= 1` entry. | Fixed |
| 6 | SangbandTk (+ SteambandTk, OAngbandTk, AngbandTk-2.8.3, EasybandTk, GumbandTk, PsiAngbandTk) | `T` / `D` / `G` | `Blocker` | Main map and micromap remained solid black after birth because `dungeon()` never fired `Bind_Generic(EVENT_DUNGEON, KEYWORD_DUNGEON_ENTER + 1)` to clear `init-other.tcl`'s `-noupdate on -paintcolor black`, center widgets, and start music. Fixed across all 7 variants' `dungeon.c` + removed stale `SangbandTk/tk/config/geometry`. | Fixed |
| 7 | SteambandTk (+ AnimebandTk, DrangbandTk, EasybandTk, EyAngbandTk, PsiAngbandTk, SangbandTk) | `G` | `Major` | Several `adam32` object/monster icons (e.g. Throwing Hatchet, Harpoon, Javelin, Club, Fur Cloak, Coal Suit, Heavy Trenchcoat) rendered as the default colored-bar placeholder because Item 2's remap wrote ZAngband `adam` indices (`> 1057`) into Angband-family `adam-assign` files; additionally, flavored items like Ruby (`L_RED`) and Jade (`L_GREEN`) Amulets fell back to placeholder because `tk/config/config-flavor` omitted/gated those colors. Remapped all 408 out-of-range `adam-assign` entries across 7 variants to valid `<= 1057` icons and completed full 16-color fallback maps in `tk/config/config-flavor`. | Fixed |
| 8 | SteambandTk (All) | `U` / `G` | `Minor` | (1) Alloc-Debug Monster tab threw `expected integer but got ""` when a `groups,r_info` category had 0 matches in a variant; fixed in `tk/debug-alloc.tcl` (`hook_monster`) to fall back to `"icon none 0"` like `hook_object`. (2) Adjusted Steamband `adam-assign` icons for Harpoon/Javelin (Spear `265`), Throwing Hatchet (Axe `270`), Throwing Knife (Dagger `240`), Billy Club/Club (Mace/Club `257`), and Cane/Walking Sticks (Quarterstaff `258`). | Fixed |
| 9 | SteambandTk (+ 7 variants) | `S` / `U` | `Blocker` | (1) Quit Without Saving sent `^Ey` (`KTRL('E')`), which was still `toggle_inven_equip()` in 8 variants; fixed `tk/main-window.tcl` (`QuitNoSave`) to call `angband game abort -noask` directly across all 18 variants. (2) Steamband saved games (e.g. `Bree`) showed as Dead in the character picker because `variant/SteambandTk/src/savefile-steam.c` stripped 84 bytes instead of 82 (`41*s16b`) before `is_dead`, misaligning `is_dead` onto `old_turn`. Fixed byte count in `savefile-steam.c`. | Fixed |
| 10 | SteambandTk | `B` / `S` | `Minor` | Stray `angtk_eval("angband_load", "init", NULL)` right after `angtk_character_generated()` in `variant/SteambandTk/src/dungeon.c` re-opened the loading window with a busy cursor after birth/load. Removed stray call. | Fixed |
| 11 | SteambandTk | `G` | `Minor` | 18 of 19 Steamband spellbooks (`k=850..870`) had no tile assignment at all, and `k=856`/`k=999` pointed to monster tiles in `adam-assign`. Assigned proper book tiles to all 20 books across `adam-assign`, `adam+orig-assign`, `dg32-assign`, and `dg32+iso-assign`. | Fixed |
| 12 | SteambandTk | `G` | `Minor` | Object tileset polish across `adam-assign`, `adam+orig-assign`, `dg32-assign`, `dg32+iso-assign`, and `tk/config/config-flavor`: assigned bullet tiles to rifle bullets/steel slugs (`k=30,31,41`), glove tiles to all gloves (`k=170,172,173`), boot tiles to all boots (`k=160..167`), armor/cloak tiles to Coal Suit/Heavy Trenchcoat/Fur Cloak (`k=212,224,237`), chest tiles to all 13 chests (`k=2..16`), Floating Eye tile to Eye (`k=191`), plate/glove/boot tiles to Iron Torso/Mecha Arms/Mecha Legs (`k=374,400..411,415..426`), and switched non-fantasy Steamband items without matching sprites to ASCII (16 `TV_GUN`, 6 `TV_LEG`, 5 helms/masks/glasses, 12 Mecha Heads, Mechanisms, Ray Guns + skipped `wand` flavor in `config-flavor`, and Silverware). | Fixed |
| 13 | SteambandTk (+ 6 variants) | `G` | `Minor` | Monster tileset polish across `adam-assign`, `adam+orig-assign`, `dg32-assign`, and `dg32+iso-assign`: re-remapped 366 monsters across 7 variants (`SteambandTk` 67) that had fallen back to tile `416` (fireball) against `AngbandTk/lib/edit/monster.txt`; fixed case-insensitive symbol collisions in SteambandTk (`z` zombies/mummies, `V`/`v` vampires/vortices, `q` quadrupeds, `I` multiplying insects, `S` spiders, `R` Spitting Lizard/Pterodactyl, `b`/`B` Dog-men & Snakemen); and switched Steamband-unique monster categories without fantasy sprites to ASCII (bears, plants/weeds, chickens/`K` clockwork hens/`i` birds, `M` apes, `c` playing cards, Rat-Man/Troglodytes, other `B` beastmen, `a` automatons, `e` terminals, `C`, and `A` aliens/Selenites/Martians). | Fixed |
| 14 | SteambandTk (+ DrangbandTk, EasybandTk, EyAngbandTk, PsiAngbandTk, SangbandTk) | `U` / `C` | `Major` | Wear/wield (and other `get_item()` prompts) showed an empty or wrong-tab Choice/Inventory window because `SteambandTk` passed raw `p_ptr->command_wrk` (`USE_INVEN=2` → `floor`!), `DrangbandTk` lacked `(allow << 8)`, and `EasybandTk`/`EyAngbandTk`/`PsiAngbandTk`/`SangbandTk` hardcoded `0` (inven-only, plus missing `inkey_flags = 0` in Easyband/PsiAngband). Fixed across all 6 variants' `object1.c`. | Fixed |
| 15 | SteambandTk (+ EasybandTk, EyAngbandTk, PsiAngbandTk) | `U` | `Major` | Character Sheet (`C`), Messages (`^P`), Options (`=`), Knowledge (`~`), Help (`?`), and Map (`M`) closed immediately on open across 4 variants (23 sites) because `angband_display ... show` was immediately followed by `hide` with no `(void) inkey();` wait (plus immediate `hide` on `tomb`/`highscore` in `EyAngbandTk`). Inserted `(void) inkey();` across all 23 sites and fixed `EyAngbandTk` tomb/highscore. | Fixed |
| 16 | SteambandTk (+ PsiAngbandTk, SangbandTk) | `T` | `Blocker` | Store entrances in town appeared as black squares and could not be entered because `tk/config.tcl` (`ReadTownVault`), `dg32.cfg`, and `dg32+iso.cfg` loaded the generic Angband `town.vlt` (`FEAT_SHOP_HEAD=0x08`), overwriting native towns whose store indices differ (`SteambandTk` `0x40..0x49`, `PsiAngbandTk` `0x51+`, `SangbandTk` `84+`). Skipped generic `town.vlt` for those variants (matching `EyAngbandTk`) and added missing feature `73` (`Steamware Lab`) icon in SteambandTk assign files. | Fixed |
| 17 | SteambandTk (+ 8 variants) | `T` | `Major` | Adding/removing items in Home (or buying/selling in stores) did not refresh the Store/Home window immediately because `display_inventory()` (and `store_prt_gold()`) lacked `angtk_eval("angband_display", "store", "show", NULL)` and `Bind_Generic(EVENT_PY, KEYWORD_PY_GOLD + 1)`. Added both hooks across `SteambandTk`, `AngbandTk-2.8.3`, `AnimebandTk`, `DrangbandTk`, `EasybandTk`, `EyAngbandTk`, `GumbandTk`, `PsiAngbandTk`, and `SangbandTk`. | Fixed |
| 18 | All 18 Variants | `U` | `Minor` | Message line wrapped individual messages at 72 chars regardless of Main Window width (and SteambandTk's split loop dropped the first chunk from `prompt_print`). Added `NSMessageWindow::UpdateWidth` (`tk/message-window.tcl`), `ldl_message_width()` (`src/common/util-tnb.c`), and ported dynamic message wrapping across all 18 variants' `util.c`. | Fixed |
| 19 | SteambandTk (+ EyAngbandTk, SangbandTk) | `U` | `Major` | Opening the Character Sheet (`C`) while wielding a weapon crashed with `can't read "dump(to_h)": no such element in array` because `DumpObjectInfo()` in `describe-{steam,ey,sang}.c` omitted `to_h`, `to_d`, `to_a`, `ac`, `dd`, `ds`, and `pval` (only setting them in the empty-slot branch). Added all 7 fields to `DumpObjectInfo()` in all 3 files. | Fixed |
| 20 | SteambandTk | `U` | `Major` | Character Sheet Item/Flags tab (`NSCharFlagsCanvas`) threw `bad slot "INVEN_BOW"` and `bad slot "INVEN_ARM"` on open and mouse-over because `objcmd_equipment` in `src/common/interp2.c` didn't alias `INVEN_BOW`→`INVEN_GUN` / `INVEN_ARM`→`INVEN_LEG` for `STEAMBANDTK`. Added `ldl_get_slot_index()` helper in `src/common/interp2.c`. | Fixed |
| 21 | SteambandTk | `U` | `Major` | Character Sheet Skills tab was completely blank in SteambandTk because `src/common/interp1.c` checked `p_ptr->skills[i].name` (NULL) instead of the global `skills[i].name` table. Switched to `skills[i].name`. | Fixed |
| 22 | SteambandTk | `C` / `U` | `Major` | Pressing `G` (Spend Skill Points) did nothing because `do_cmd_gain_level()` in `variant/SteambandTk/src/level.c` drew to the hidden C terminal. Built native Tk Skill & Stat Advancement dialog (`tk/ldl-steam-skills.tcl`, `NSSteamSkills::Open`) backed by `angband player ldl_steam_skills` (`status|list|raise|stat_gain`) in `src/common/interp1.c`, wired to `G`, store skill-max training, and an `Advance Skills (G)...` button on the Skills tab. | Fixed |
| 23 | SteambandTk | `U` | `Minor` | Character Info ratings (`Fighting`, `Shooting`, `Perception`, `Searching`, `Disarming`, `Magic Device`) showed placeholder `lev*3`/`lev*2` stubs ("Bad" at level 1). Implemented `ldl_steam_abilities()` in `variant/SteambandTk/src/ldl-steam.c` matching Steamband's real `files.c` formulas and wired it into `src/common/interp1.c`. | Fixed |
| 24 | SteambandTk | `B` / `C` / `S` | `Blocker` | Steamband birth (`src/common/birth-tnb.c`) called `skill_raceinit()`/`skill_classinit()` without first copying the master `skills[]` template into `p_ptr->skills[]`, leaving `skill_type = 0`, `name = NULL`, and inactive skills at `0` instead of `-2` (causing all 3 skill advancement tabs to appear empty). Fixed birth initialization in `birth-tnb.c` and added savefile self-repair in `variant/SteambandTk/src/load2.c` so existing pre-fix savefiles repair automatically on load. | Fixed |
| 25 | SteambandTk (+ SangbandTk) | `U` | `Major` | Polished `tk/ldl-steam-skills.tcl` & `tk/character-window.tcl`: switched tab buttons to `tk::button`, fixed `<MouseWheel>` quoting and global `::NSSteamSkills` namespace sourcing (`uplevel #0`) so `Advance Skills (G)...` opens directly from the Character Sheet without closing it, updated progress bars in both dialogs to show rank out of `20` with gold trainable cap tick (`Cap: N` / `At Cap` / `MAX`), listed locked-out competing skills as dimmed `Unavailable` (`ldl_steam_skill_locked()`), and added a Yes/No confirmation warning (`ldl_steam_skill_conflicts()`) only when raising a skill from rank `1` to `2` will permanently lock out still-active competing specializations. Updated SangbandTk's Skills tab button to send `\x1bS`. | Fixed |
| 26 | All Variants | `B` | `Minor` | Recommended vs non-recommended class highlighting in the birth wizard (`tk/birth.tcl`) used `White` vs `gray70` on a dark `listBG` background, making it hard to distinguish. Updated to bright green (`TERM_L_GREEN`) for recommended classes and `gray45` for non-recommended classes whenever a race restricts/recommends a subset of classes. | Fixed |

---

## 5. Sign-Off Criteria for `v0.5.0-beta`

- [ ] All 11 Tier 1 variants completed with zero `Blocker` bugs (crashes, hangs, save corruption, broken birth/town/dungeon)
- [ ] All Tier 2 & Tier 3 regression checks passed
- [ ] Any fixes re-verified with `.\scripts\smoke_test.ps1 -All -Deep` (**18/18 PASS**)
- [ ] [`CHANGELOG.md`](../CHANGELOG.md), [`tk/doc/change-log.txt`](../tk/doc/change-log.txt), and [`PROJECT_PLAN.md`](../PROJECT_PLAN.md) updated
- [ ] Annotated tag `v0.5.0-beta` created and pushed to `origin`
