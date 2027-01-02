# OmnibandTk Variant Porting Guide

> **Before starting a new variant port:** Read [`docs/PORTING_WORKFLOW_REMINDERS.md`](PORTING_WORKFLOW_REMINDERS.md) first!
> If you are starting a new variant import in an already-long conversation, **remind the user to start a fresh chat (or run `/compact`)** to save 60–75% of tokens, and always begin with `python scripts/import_variant.py` + single-target builds + `.\scripts\smoke_test.ps1`.

*Derived from comparing raw upstream ZAngband 2.4.0 (`reference/zangband-2.4.0/src/`) against `variant/ZAngbandTk/src/` (`2.4.0r6`) and auditing `src/common/`.*

---

## 1. High-Level Architecture

OmnibandTk does **not** build a separate executable per variant. Instead, every variant compiles into its own `variant/<Name>/angband.dll` by combining:

1. **Shared C bridge (`src/common/*.c`)** — ~25 files compiled *into* each variant DLL with a variant macro (e.g., `-DZANGBANDTK`).
2. **Variant engine (`variant/<Name>/src/*.c`)** — upstream Angband/variant C engine with platform frontends stripped and Tk hooks inserted.
3. **Variant assets (`variant/<Name>/lib/` + `variant/<Name>/tk/{config,doc,image}`) + `version.txt`** — almost all Tcl UI windows live in shared `tk/`, branching via `[variant NAME]`.

---

## 2. What Changed: Raw ZAngband 2.4.0 → ZAngbandTk 2.4.0r6

Measured with [`scripts/diff_variant.py`](../scripts/diff_variant.py):

- **19 platform files deleted:** `main.c`, `main-acn.c`, `main-ami.c`, `main-cap.c`, `main-dos.c`, `main-emx.c`, `main-gcu.c`, `main-ibm.c`, `main-lsl.c`, `main-mac.c`, `main-mac-carbon.c`, `main-sla.c`, `main-vme.c`, `main-win.c`, `main-x11.c`, `main-xaw.c`, `main-xxx.c`, `readdib.c`, `readdib.h` — all replaced by shared `src/common/main-tnb.c`.
- **0 brand-new `.c`/`.h` files added inside `variant/ZAngbandTk/src/`** — all Tk code stays in `src/common/`.
- **6 files completely untouched:** `avatar.c`, `h-system.h`, `maid-x11.c`, `notes.c`, `rooms.h`, `z-form.h`.
- **521 `#if 0/1 /* TNB */` markers** guarding terminal ASCII UI vs. Tk hooks.
- **3 optional QoL feature macros:** `TNB_SQUELCH` (13 blocks), `TNB_BACKUP` (13 blocks), `TNB_STORE_PROMPTS` (12 blocks).

---

## 3. Complete Engine-to-Tk Hook Surface

Every change inside a variant's `src/` boils down to **9 `Bind_*` event hooks** and **28 `angtk_*` callbacks**:

### A. Event & Prompt Bindings (`Bind_*` — 9 hooks)

Push engine state/prompt events to Tcl's `qebind` (Quasi-Event) system so Tk windows stay reactive without polling:

| Hook | Where Called in `ZAngbandTk/src/` | Purpose |
| :--- | :--- | :--- |
| `Bind_Ask` | `store.c`, `util.c` | Yes/No & text prompts |
| `Bind_Choose` | `cmd5.c`, `mind.c`, `object1.c`, `racial.c` | Item / spell / mindcraft / racial power pickers |
| `Bind_Cursor` | `spells2.c`, `xtra2.c` | Targeting / look cursor state |
| `Bind_Generic` | `bldg.c`, `dungeon.c`, `effects.c`, `store.c`, `util.c`, `xtra1.c`, `z-term.c` | General UI events (store enter/exit, inventory/equip/turn changes) |
| `Bind_Keymap` | `files.c` | Keymap changes |
| `Bind_Option` | `files.c` | Option toggle notifications |
| `Bind_Position` | `xtra1.c` | Player `(y, x)` movement updates |
| `Bind_Status` | `xtra1.c` | Status flags (blind, confused, cut, stunned, food, etc.) |
| `Bind_Track` | `cmd2.c`, `xtra1.c`, `xtra2.c` | Monster/object/grid tracking updates |

### B. Map & Tile Rendering (`angtk_*` — 12 hooks)

Replace ASCII `Term_putch` dungeon drawing with icon/tile rendering:
- `angtk_lite_spot`, `angtk_feat_changed`, `angtk_feat_known`, `angtk_view_floor`, `angtk_view_wall` (`cave.c`, `spells2.c`)
- `angtk_invert_spot` (`cmd1.c`, `cmd2.c`), `angtk_locate` (`cmd3.c`), `angtk_flicker` (`dungeon.c`, `melee1.c`)
- `angtk_cave_changed` (`xtra1.c`), `angtk_cave_generated` & `angtk_generate` (`generate.c`), `angtk_image_reset` (`dungeon.c`)

### C. Visual Effects & Animations (`angtk_*` — 7 hooks)

- `angtk_effect_ammo`, `angtk_effect_object`, `angtk_effect_spell`, `angtk_effect_clear` (`cmd2.c`, `spells1.c`, `spells3.c`)
- `angtk_destroy_area`, `angtk_detect_radius` (`spells2.c`), `angtk_project_hint` (`cmd5.c`, `xtra2.c`)

### D. UI Dialogs, Flavors & Lifecycle (`angtk_*` — 9 hooks)

- `angtk_eval` — invokes Tcl callbacks (`angband_startup`, `angband_birth`, store/building/score/death screens)
- `angtk_character_generated` (`dungeon.c`), `angtk_update_health_bar` (`xtra1.c`), `angtk_widget_lock` (`bldg.c`, `dungeon.c`, `spells2.c`, `store.c`)
- `angtk_display_info`, `angtk_display_info_init`, `angtk_display_info_append`, `angtk_display_info_done` (`object1.c`, `spells2.c`)
- `angtk_flavor_init`, `angtk_flavor_swap` (`flavor.c`)

---

## 4. Shared Bridge (`src/common/`) Capability Macros & Variant Touchpoints

Every variant declares its engine capabilities in `variant/<Name>/src/ldl-config.h`, included before `src/common/ldl-config-defaults.h` via `src/common/tnb.h`:
- **Naming & Attribution Convention:** Existing Tim Baker files and macros (`src/common/tnb.h`, `birth-tnb.c`, `main-tnb.c`, `util-tnb.c`, `TNB_BACKUP`, `TNB_SOUND`, `TNB_SQUELCH`, `TNB_STORE_PROMPTS`, `#ifdef TNB`) keep their `tnb`/`TNB` prefix. All **new** OmnibandTk Redux files, functions, and macros use the **`ldl-` / `ldl_` / `LDL_`** prefix (`ldl-config.h`, `ldl-config-defaults.h`, `ldl-<short>.c`, `LDL_*`).
- **Capability macros** (`LDL_SOUND_1ARG`, `LDL_OPT_STYLE`, `LDL_HAS_BUILDINGS`, `LDL_HAS_Z_SUBSYSTEMS`, `LDL_HAS_Z262_AREA`, `LDL_HAS_SKILLS`, `LDL_LORE_IN_R_INFO`, `LDL_LORE_NO_R_PREFIX`, `LDL_STATIC_RACE_INFO`, `LDL_STATIC_CLASS_INFO`, `LDL_CUSTOM_*`, `LDL_SPELL_BOOK_EXPR`) drive shared behavior across `src/common/` instead of compound `#if defined(VARIANT1) || defined(VARIANT2)` chains.
- **Shared defaults:** `src/common/sound.c` provides `ldl_sound_bridge()` for 1-arg `sound()` engines, `src/common/util-tnb.c` provides default `keyword_term_color`, `macro_delete`, `store_cost`, `item_tester_hook_cast`/`study`, and `sense_chance` (overridable via `LDL_CUSTOM_*`), and `src/common/setting.c` auto-registers missing compat options dynamically via `ldl_compat_defaults[]`.
- **Feature-flag guards:** Monster/object flags in `r_info.c` / `mon_memory.c` use `#ifdef RF*` rather than variant names wherever possible.

When upgrading a variant's internal structs or adding a **brand-new variant**, remaining variant-specific `#ifdef` logic in `src/common/` is concentrated in these 8 files:

| File | `#ifdef` Count | What It Adapts |
| :--- | :---: | :--- |
| `src/common/interp1.c` | 193 | `angband` Tcl subcommands (player stats, realms, quests, spells, inventory) |
| `src/common/birth-tnb.c` | 138 | Character creation flow (races, classes, realms, quests, autoroller) |
| `src/common/struct.c` | 135 | C struct-to-Tcl field reflection (`r_info`, `k_info`, `a_info`, `e_info`, `f_info`) |
| `src/common/r_info.c` | 109 | Monster race flags & descriptions |
| `src/common/mon_memory.c` | 103 | Monster recall text formatting |
| `src/common/describe.c` | 81 | Object/ego/artifact flag inspection |
| `src/common/interp2.c` | 78 | Game/savefile/store/building Tcl commands |
| `src/common/tnb.h` | 66 | Shared macros, struct accessors, and variant feature flags |

Variant-specific overrides (like `savefile-z.c` / `wor-z.c` for ZAngband, or `mon_memory-o.c` / `r_info-o.c` for OAngband) are swapped cleanly in each variant's `CMakeLists.txt`.

---

## 5. Playbook: Upgrading an Existing Variant vs. Adding a New Variant

### Upgrading an Existing Variant (e.g., Vanilla 2.9.2 → 2.9.3 → 3.0.9, or newer ZAngband)

1. Drop the raw upstream source into the gitignored `reference/<variant>-<ver>/` folder.
2. Run `python scripts/diff_variant.py reference/<old>/src variant/<Name>/src` to isolate the `/* TNB */` hooks in the current version.
3. Three-way merge upstream changes into `variant/<Name>/src/`, preserving the `Bind_*` / `angtk_*` / `/* TNB */` blocks.
4. Update only the struct/flag accessors that changed in `src/common/{struct.c,r_info.c,mon_memory.c,describe.c,interp1.c,birth-tnb.c}`.
5. Build with `cmake --build --preset mingw32` and verify in `install-out/`.

### Adding a Brand-New Variant

1. Run [`scripts/import_variant.py`](../scripts/import_variant.py) to scaffold `variant/<NewVariantTk>/` (`src/`, `lib/`, `tk/`, `CMakeLists.txt`, `version.txt`) and print a single compact report of version mismatches, macro diffs (`TV_*`, `RF*`, `TR1_*`, `RBM_*`, `FEAT_*`), races/classes, and TNB hook line numbers:
   ```powershell
   python scripts/import_variant.py --name <NewVariantTk> --ref reference/<folder> --base <AngbandTk-2.9.3|ZAngbandTk-2.6.2> --version <ver>r1
   ```
2. Register `variant/<NewVariantTk>` in `variant/CMakeLists.txt` and root `CMakeLists.txt`'s `FOREACH (_variant ...)` install loop.
3. Wire the 9 `Bind_*` and 28 `angtk_*` hooks into the engine's `cave.c`, `xtra1.c`, `xtra2.c`, `dungeon.c`, `files.c`, `generate.c`, `init2.c`, `store.c`, `util.c`, `object1.c`, `spells*.c`, `z-term.c`, and `ldl-<short>.c`.
4. Add `variant/<NewVariantTk>/src/ldl-config.h` (declaring capability macros such as `LDL_SOUND_1ARG`, `LDL_OPT_STYLE`, `LDL_HAS_SKILLS`, `LDL_CUSTOM_*`), add any remaining variant-specific struct/flag adapters in `src/common/` (inheriting `ANGBANDTK` or `ZANGBANDTK` plus `-D<NEWVARIANTTK>`), and update `tk/init-startup.tcl`, `tk/value-manager.tcl`, `tk/config/adamNN-common`, `tk/config/dg32-common`, and `tk/msgs/birth/en.msg`.
5. **Wire LDLBorg (after core playtesting — see Section 7):** Create a thin macro adapter `variant/<NewVariantTk>/borg/ldl<ver>/src/borg_<short>.c` that `#include`s `src/common/borg_ldl_core.h`, enable `ALLOW_BORG`, `BORG_TK`, `-Wl,--export-all-symbols` (or `angband.def`), and `ADD_SUBDIRECTORY (borg)` in `variant/<NewVariantTk>/CMakeLists.txt`, and register `<NewVariantTk>` in `scripts/borg-loop.ps1`'s `$variantTargetMap`.
6. Iterate with `--target <target>_library borg_ldl<ver>` and verify startup (including `.txt` → `.raw` parsing) via [`scripts/smoke_test.ps1`](../scripts/smoke_test.ps1) and `python scripts/import_variant.py --name <NewVariantTk> --audit-hooks`:
   ```powershell
   .\scripts\smoke_test.ps1 <NewVariantTk> -CleanRaw
   ```
7. Once passing, run one full `cmake --build --preset mingw32` + `cmake --install build-out` and `.\scripts\smoke_test.ps1 -All`.

---

## 6. Mandatory TNB Hook Verification Checklist (Lessons Learned)

When replacing variant C files with newer upstream source, compilation alone is **not** enough—missing `/* TNB */` hooks fail silently at runtime (frozen menus, blank prompts, un-updated tiles, disabled toolbar buttons). Always verify every item below before playtesting:

### A. Input, Prompts & Event Loop (`z-term.c`, `util.c`, `object1.c`, `xtra2.c`)
- **`z-term.c:Term_inkey()`**: Must fire `Bind_Generic(EVENT_TERM, KEYWORD_TERM_INKEY + 1)` when `wait` is true and `Term->key_head == Term->key_tail`. Without `<Term-inkey>`, Store toolbar buttons (**Buy/Sell/Leave**), Inventory sync, and deferred UI refreshes stay permanently disabled.
- **`util.c`**:
  - `request_command()` → wrap `inkey()` with `inkey_flags = (INKEY_CMD)`.
  - `msg_flush()` → `prompt_append(" -more-")`, `inkey_flags = (INKEY_MORE)`, `prompt_erase()`.
  - `msg_print_color()` / `msg_print()` / `msg_print_aux()` → mirror messages to `prompt_print()` / `prompt_append()` with `g_prompt_attr` and wrap chunks using **`ldl_message_width()`** (from `src/common/util-tnb.c`) instead of a hardcoded 72-column limit so messages adapt dynamically to the Main Window width.
  - `prt()` → mirror row 0 (`row == 0 && col == 0`) to `prompt_print()` / `prompt_erase()`.
  - `get_string()` / `askfor_aux()` → `prompt_open()`, `prompt_update()`, `prompt_erase()` so typed input (haggling, quantities, inscriptions) is visible.
  - `get_check_aux()` / `get_quantity()` / `store.c:get_haggle()` → `Bind_Ask(KEYWORD_ASK_YES_NO + 1, ...)`, `Bind_Ask(KEYWORD_ASK_QUANTITY + 1, 0, max, ...)`, and `Bind_Ask(KEYWORD_ASK_HAGGLE + 1, price, 0, ...)` so the Tk Yes/No, Quantity, and Haggle popups appear when using keyboard commands.
- **`object1.c`**: `get_item()` must set `INKEY_ITEM`, clear `inkey_flags = 0` on exit, pack **`Bind_Choose(KEYWORD_CHOOSE_ITEM + 1, (allow << 8) | show, TRUE)`** (where `show` is `0`=inven, `1`=equip, `2`=floor — *never* pass raw `USE_INVEN=2` or hardcode `0`), call `prompt_print`/`prompt_erase`, and `show_inven()` / `show_equip()` / `show_floor()` must call `angband_display <inven|equip|floor> show` (and `hide` when `command_see` clears).
- **`xtra2.c` & `cave.c` (Look / Target Cursor Highlight)**: `target_set()` / `target_set_interactive()`, `get_aim_dir()`, and `get_rep_dir()` must wire `INKEY_TARGET`, `INKEY_DIR`, and `Bind_Cursor(KEYWORD_CURSOR_SHOW/HIDE)`. **Crucial:** calling `Bind_Cursor(KEYWORD_CURSOR_SHOW + 1, ...)` only once at the start of `target_set_interactive()` leaves the look highlight square stuck or invisible! Either add `if (character_generated && (inkey_flags == INKEY_TARGET) && in_bounds(y, x)) { Bind_Cursor(KEYWORD_CURSOR_SHOW + 1, y, x); Bind_Track(KEYWORD_TRACK_GRID + 1, 0, y, x); }` inside `cave.c:move_cursor_relative()`, or call both at every `inkey()` prompt in `target_set_interactive_aux()` (plus update `target_vis` in `target_set_monster`/`target_set_location`).
- **`dungeon.c`**: Running/resting/repeating interrupt check must wrap `inkey()` with `inkey_flags = (INKEY_DISTURB)`.

### B. Modal Tk Windows (`cmd3.c`, `cmd4.c`, `cmd5.c`, `files.c`, `cave.c`, `store.c`, `mind.c`, `racial.c`, `scores.c`)
Every command that opens an ASCII screen in upstream Angband/Zangband will freeze the Tk menu bar unless redirected to `angband_display`. **Always place `(void) inkey();` between `angband_display <win> show` and `angband_display <win> hide`** (otherwise `C`, `^P`, `=`, `~`, `?`, and `M` flash open and immediately close), and never immediately `hide` `tomb` or `highscore`:
- `cmd3.c`: `do_cmd_inven()` → `inven show 1`, `do_cmd_equip()` → `equip show 1`.
- `cmd4.c`: `do_cmd_options()` → `options show/hide` (+ `init_options(flags)` if used), `do_cmd_colors()` (`&`) → `angtk_eval("angband_display", "color", "show", NULL)` (non-modal `NSColorPreferences`, no `inkey()` wait), `do_cmd_messages()` → `message show/hide`, `do_cmd_message_one()` → `prompt_format` + `sound_message_play(0)`, `do_cmd_knowledge()` → `knowledge show/hide`, `do_cmd_checkquest()` → `knowledge show quest / hide`, `do_cmd_redraw()` → `PU_MAP_INFO`.
- `files.c`: `do_cmd_character()` → `player show/hide`, `do_cmd_help()` / `show_file()` → `help show/hide`, `close_game()` → honor `exit_skip_save` (`^Ey`), skip blocking ASCII prompts, show `tomb` + `highscore`, and call `angband_close_game`.
- `cave.c`: `do_cmd_view_map()` → `map show/hide`.
- `store.c`: Populate `storedata` (`shopping`, `store_num`, `st_ptr`, `ot_ptr`), wire `angband_display store show/hide`, call `angtk_eval("angband_display", "store", "show", NULL)` in `display_inventory()` and `Bind_Generic(EVENT_PY, KEYWORD_PY_GOLD + 1)` in `store_prt_gold()` so Home/Store changes refresh immediately, set `INKEY_ITEM_STORE` in `get_stock()`, pass full stock range `0..stock_num-1`, and wire `angband_store` haggle callbacks (`haggle_open`, `price_owner`, `price_character`, `haggle_close`). For special non-shop buildings (e.g., Guilds, Libraries, Steamware Labs) that don't stock items and normally draw to `Term`, provide a native Tk dialog (`tk/ldl-<variant>-*.tcl`) rather than opening an empty Store window.
- `cmd5.c`, `mind.c`, `racial.c`, `scores.c`: `book`, `pets`, `mindcraft`, `power`, and `kingly` `angband_display` hooks. For class power pickers like Mindcrafting (`P`), also wire `Bind_Choose(KEYWORD_CHOOSE_MINDCRAFT + 1, 0, TRUE/FALSE)` and `inkey_flags = (INKEY_MINDCRAFT)` so available powers auto-populate the Choice Window (and Recall in list mode) just like spells (`m`), instead of forcing the player to press `*`.

### C. Map, Lighting, Fields & Level Transitions (`xtra1.c`, `dungeon.c`, `cave.c`, `cmd1.c`)
- **`xtra1.c:update_stuff()` & `redraw_stuff()`**: Must handle `PU_MAP_INFO` → `angtk_cave_changed()`, `PR_MAP` → `angtk_cave_changed()` (so `Ctrl-R` and mapping resync `g_grid[][]`), and `PR_BASIC`/`PR_HEALTH` → `Bind_Track(KEYWORD_TRACK_HEALTH + 1, p_ptr->health_who, 0, 0)` (so targeted monster health bars clear immediately on monster death).
- **`monster2.c:compact_monsters_aux()` & `object2.c:compact_objects_aux()`**: Whenever `m_list[]` or `o_list[]` compacts (`i1` → `i2`) and wipes `i1`, update **`if (g_grid[y][x].m_idx == i1) g_grid[y][x].m_idx = i2;`** and **`if (g_grid[y][x].o_idx == i1) g_grid[y][x].o_idx = i2;`** (using `[y - min_hgt][x - min_wid]` with bounds checks on `ZANGBAND_262` variants). Without this hook, monsters/objects abruptly vanish visually mid-combat until `Ctrl-R` or reload!
- **`init2.c` (`op_ptr->delay_factor`)**: Initialize `op_ptr->delay_factor = 4` (matching `AngbandTk`) if the engine leaves it at `0`, otherwise `TERM_XTRA_DELAY` sleeps `0ms` and spell/projectile animations are cleared before the eye can see them.
- **`xtra1.c:window_stuff()`**: Must fire `EVENT_TRACK` (`PW_INVEN`, `PW_EQUIP`, `PW_MONSTER`, `PW_OBJECT`, `PW_MESSAGE`).
- **`set_food()` (`xtra2.c` or `effects.c`)**: Must call `Bind_Generic(EVENT_PY, KEYWORD_PY_FOOD + 1)` right after `p_ptr->food = v;` so the Progress/Misc `FD` bar updates live on every food change (not just hunger threshold crossings).
- **`generate.c:generate_cave()` & `town_gen()`**: Always update `g_cave_hgt` and `g_cave_wid` (`p_ptr->depth ? DUNGEON_HGT : SCREEN_HGT`, `cur_hgt`/`cur_wid`, or `max_hgt - min_hgt`/`max_wid - min_wid`) **and** call `angtk_cave_generated()` at the end of `generate_cave()` (not just once at startup in `dungeon.c:play_game()`). For Vanilla 2.8.x/2.9.x forks whose `town_gen()`/`build_store()`/`town_gen_hack()` place the `22×66` town at `(SCREEN_HGT, SCREEN_WID)` inside a `66×198` grid of `FEAT_PERM_SOLID`, port Tim Baker's `(0, 0)` `22×66` town bounds (`qy = qx = 0`, `FEAT_PERM_EXTRA` border, and `FEAT_PERM_SOLID` darkening in `cave.c:town_illuminate()`) so the town isn't surrounded by a sea of permanent walls. Otherwise `[angband cave height/width]` either locks Micro Map / Big Map scrollbars or renders solid walls around town.
- **`dungeon.c:dungeon()`**: On every level entry, fire **`Bind_Generic(EVENT_DUNGEON, KEYWORD_DUNGEON_ENTER + 1)`** (otherwise the main map and minimap stay solid black after birth because `init-other.tcl`'s `-noupdate on -paintcolor black` is never cleared), reset `g_grid[y][x].dark = GRID_LITE_DARK`, update `g_daytime`, set `PU_MAP_INFO`, and wipe/recenter widgets (`angtk_wild_moved()` + `Bind_Position(...)`). Never leave a stray `angtk_eval("angband_load", "init", NULL)` after `angtk_character_generated()`. Also update `g_daytime` and `PU_MAP_INFO` at dawn/dusk.
- **`cave.c` / `fields.c`**: `cave_set_feat()` (and any field-placement or field-removal routine like `place_field()`, `make_lockjam_door()`, `delete_field_ptr()`) must call `angtk_feat_changed()` + `lite_spot()` so doors/traps/stairs/runes update icons immediately on both the main map and minimap. `map_area()`, `wiz_lite()`, `wiz_dark()` must set `PU_MAP_INFO`.
- **Spell & projectile animations (`spells1.c`, `cmd2.c` / `attack.c`)**: Replace ASCII `print_rel()` / `bolt_pict()` calls in `project()` across **all three** loops — bolt, beam/blast draw (`angtk_effect_spell(y, x, typ, bt/0)`), **and** the separate `if (drawn)` explosion erase loop (`angtk_effect_clear(y, x)`) — plus `Term_fresh()` + `Term_xtra(TERM_XTRA_DELAY, msec)` (passing `y - min_hgt, x - min_wid` in scrolling-wilderness variants), and replace `print_rel()` in fired/thrown projectile loops with `angtk_effect_ammo()` / `angtk_effect_object()` + `angtk_effect_clear()` (dropping `panel_contains(y, x)` so animations render across the full Tk viewport). **Important:** `angtk_effect_spell()` expects a `1..4` bolt direction index (`|`, `-`, `/`, `\`) or `0` for blasts/beams — *not* the ASCII char returned by `bolt_char()` — and omitting `angtk_effect_clear(y, x)` in the `if (drawn)` explosion erase loop leaves impact sprites permanently stuck on the map!
- **Lighting, FOV & torchlight (`icon1.c`, `cave.c`)**: Without explicit Tk lighting hooks, `g_grid[y][x].dark` stays `0` (`GRID_LITE_TORCH`) and the entire dungeon renders permanently fullbright.
  - For `CAVE_SEEN` (`vinfo` octant) variants: in `cave.c:update_view()`, clear old view grids with `if (g_grid[y][x].dark == GRID_LITE_TORCH) angtk_wipe_spot(y, x); g_grid[y][x].dark = GRID_LITE_DARK;`, call `angtk_view_floor()` / `angtk_view_wall()` with `p->d < radius` (and `angtk_wipe_spot()` on torch-lit grids), reset `GRID_LITE_DARK` when `p_ptr->blind` and in `forget_view()`, and call `angtk_feat_known()` in `note_spot()`.
  - For `CAVE_LITE`/`CAVE_VIEW`/`CAVE_GLOW` variants (`ZANGBAND_262`, `CTHANGBANDTK`, `GUMBANDTK`): wire the variant into `src/common/icon1.c:get_grid_info()` so `angtk_view_floor()` / `angtk_view_wall()` update automatically.
- **Scrolling wilderness / offset coordinates**: If the engine uses `min_hgt`/`min_wid`, convert to viewport-relative `(y - min_hgt, x - min_wid)` for `Bind_Position()` and `g_torchlite` distance in `icon1.c:get_display_info()`, and to world `(y + min_hgt, x + min_wid)` in `angtk_examine()`.

### D. Sound ABI, Options, Savefiles & Tile Configs
- **1-arg vs 3-arg `sound()` & `sound_flush()`**: `src/common/sound.h` (via `tnb.h`) `#undef`s `sound` and declares 3-arg `sound(group, index, mode)`. For variants whose engine `.c` files call 1-arg `sound(SOUND_*)` without `#include "tnb.h"`, redirect `sound(val)` to a 1-arg bridge macro in **`externs.h`** (under `#ifdef ALLOW_SOUND` / `#ifndef LDL_SOUND_C`, matching `AnimebandTk` and `CthAngbandTk`) — putting the macro only in `tnb.h` leaves un-bridged `.c` files silently calling 3-arg `sound()` with garbage args. Always wire **`sound_flush()`** in `dungeon.c` (before `request_command(FALSE)`) and `util.c` (`msg_flush()` / `msg_print()`), or queued sounds will never play.
- **Death, High Scores & Character Record modal (`files.c`, `interp1.c`, `interp2.c`, `tk/record.tcl`)**: `NSTomb::CharacterRecord` intentionally leaves `.record` open until `angband_display highscore show` destroys it. Guard *all* `display_scores_aux()` calls inside both `top_twenty()` and `predict_score()` with `#ifndef TNB`, and ensure `src/common/interp2.c:OPT_PREDICT` does not call a variant's blocking `errr predict_score(void)` — otherwise clicking OK/Cancel in Character Record hangs forever on an invisible `inkey()` inside `display_scores_aux()`. Also verify that `angband player max_level`, `max_depth`, `level`, `depth`, `race`, and `class` in `src/common/interp1.c` return the **exact same values** that `enter_score()` writes to `scores.raw` (for example, a hardcoded `p_ptr_max_lev = 50` or single-dungeon `max_dlv[cur_dungeon]` causes `NSRecord::MatchRecordsToScores` to reject `dumpNNNN.zip` matches and disables Hall of Fame record viewing).
- **Character Sheet, `DumpObjectInfo()` & slot aliases (`interp1.c`, `interp2.c`, `describe-*.c`, `file_character.c`)**: Never leave `IDX_REALM1`, `IDX_REALM2`, or `IDX_PATRON` stubbed to `"None"` when the variant has magic schools or chaos patrons (even if stored in skills or under a different table name like CthAngband's `chaos_patron_shorts[]`). In custom `describe-*.c` files, ensure `DumpObjectInfo()` populates `to_h`, `to_d`, `to_a`, `ac`, `dd`, `ds`, and `pval` in the non-empty object branch as well as the empty-slot branch (or `C` crashes when wielding a weapon). If a variant renames standard equipment slots (e.g., `INVEN_BOW`→`INVEN_GUN`, `INVEN_ARM`→`INVEN_LEG`), add aliases in `ldl_get_slot_index()` (`src/common/interp2.c`).
- **Tk Keymap Prefs (`pref-tk-win.prf` / `pref-tk-x11.prf`)**: Every variant's `lib/pref/` (or `lib/user/`) **must** ship `pref-tk-win.prf` and `pref-tk-x11.prf` and include them in `pref.prf` under `?:[EQU $SYS tk-win]` / `?:[EQU $SYS tk-x11]` (matching `ANGBAND_SYS = "tk-win"` / `"tk-x11"`). Without them, Arrow keys, Shift+Numpad, Ctrl+Numpad, and Num-Lock-off numpad movement silently fail.
- **In-Game Help (`?`) & `tk/doc/contents`**: Check `do_cmd_help()` / `init2.c` so pressing `?` never constructs a non-existent `help-tk-win.txt` / `help-tk-x11.txt` from `ANGBAND_SYS` (pin to `help-win.txt` or `NULL` under `#ifdef TNB`). Replace any copied base-variant TOC entries in `variant/<Name>/tk/doc/contents` with the variant's own `lib/help/*.txt` files, and verify every referenced file exists (no dead links like ZAngband 2.6.2's removed `tang.txt`).
- **Birth realms, dynamic level & zero-initialized fields (`tnb.h`, `birth-tnb.c`, `tk/birth.tcl`, `xtra1.c`)**:
  - Keep `MAX_REALM` in `src/common/tnb.h` >= the variant's actual magic school count (`birth_ptr->realm_name[]` and `realms[]` are sized from `MAX_REALM`), and populate `Detail(<Realm>)` in `tk/birth.tcl` alongside `tk/msgs/birth/en.msg`.
  - When replacing upstream `birth.c` with `birth-tnb.c` (which zero-initializes `p_ptr`), check upstream `birth.c` for any non-zero sentinel initializers (e.g., CthAngband's `p_ptr->ritual = MAX_TOWNS + 1`).
  - For skill-based or non-standard level systems, ensure `xtra1.c` fires `Bind_Generic(EVENT_PY, KEYWORD_PY_LEVEL + 1)` whenever the computed level changes so the HUD matches Tomb/Character Sheet.
  - For variants with additional resource pools beyond HP/SP (such as CthAngband's **Chi**, `cchi`/`mchi`), expose a dedicated `KEYWORD_PY_*` event (`tnb.h`, `bind.c`), `angband player <pool>` getter (`interp1.c`), live change tracking in `xtra1.c`, and corresponding HUD bar / Character Sheet rows (`tk/progress-canvas.tcl`, `tk/charinfo-canvas.tcl`).
- **Options & Birth Options audit (`tk/options.tcl`, `tk/birth-options.tcl`, `tk/birth.tcl`):** Cross-check every setting listed in `tk/options.tcl` and `tk/birth-options.tcl` (`NSBirthOptions::GetPage`) for the variant against its own `tables.c` `option_text[]` / `option_info[]` and `src/common/setting.c`. Register live C option variables and compatibility bools for removed options (avoiding duplicates with `tk/value-manager.tcl` such as `show_flavors`), and **hide any birth options that the variant's original developers explicitly disabled** (e.g., `NULL` entries in `tables.c` such as Steamband's disabled `birth_point_based`/`birth_auto_roller`/`birth_maximize`/`birth_rand_artifacts`, Sangband's disabled `birth_point_based`, EyAngband's disabled `birth_maximize`/`birth_rand_artifacts`, or Frazband's removed `munchkin_death`) so the Birth Options dialog faithfully reflects the variant's design. Also verify `cnv_stat` / `cnv_stat_disp` (`tk/misc.tcl`) and depth formatters (`tk/main-window.tcl`, `tk/choose-game.tcl`, `tk/highscore.tcl`, `tk/tomb.tcl`) if the variant uses a non-standard stat scale or depth numbering.
- **Removed/renamed `TV_*` object tvals (`interp1.c`, `tk/value-manager.tcl`)**: Never map a removed `TV_*` compatibility entry to `0` in `g_tval[]` (it overwrites `0 → "TV_NONE"` in `g_tval_const` and breaks empty equipment slots); use an unused sentinel (e.g. `255`), add string-only compatibility entries to `g_tval_alias[]` in `src/common/interp1.c` when a variant renames standard tvals (e.g., `TV_POTION`→`TV_TONIC`), and remove dead tval entries from `groups,k_info` in `tk/value-manager.tcl`.
- **Savefile browser (`src/common/savefile-*.c`)**: Never leave `angtk_savefile_info()` as a stub (the Load Game dialog will show blank race/class and level 1 / 0' depth). Whenever a variant is added or bumps its savefile version, diff **all** sections before `rd_dungeon()` — including `rd_lore()` (e.g., OAngband 1.1.0's 4-byte `flags7` addition per monster) as well as `rd_extra()` — byte-for-byte against the engine's `load.c`/`load2.c`, and delete the cached `variant/<Name>/tk/config/savefile` file so `NSChooseGame` re-scans existing saves.
- **Tile, town vault & map configs**: Audit every new/renumbered `FEAT_*` across `variant/<Name>/tk/config/*-assign`, `feature`, and `config-map`, plus new player races in `tk/config/adamNN-common` and `dg32-common`.
  - **Custom `FEAT_SHOP_HEAD` vs. `town.vlt`:** If a variant's store feature indices differ from vanilla Angband's `0x08`, skip loading generic `town.vlt` in `tk/config.tcl` (`ReadTownVault`), `tk/config/dg32.cfg`, and `tk/config/dg32+iso.cfg` — otherwise town store entrances render as black, unenterable squares.
  - **`adam-assign` index bounds:** Keep all `adam-assign` icon indices within the variant's `adam` sprite sheet bounds (`<= 1057` for Angband-family `adam32`; never copy ZAngband indices `> 1057` into Angband-family files), avoid case-insensitive symbol collisions (`z`/`Z`, `v`/`V`), and use ASCII assignments for variant-unique items/monsters that have no matching fantasy tile.
- **Custom Tcl dialogs (`tk/ldl-*.tcl`)**: Global `button` is `ttk::button` (use `tk::button` for classic styled buttons/tabs); always qualify namespaces (`::NSFoo`) and load lazily via `uplevel #0 [list source ...]`; escape both `\$(color)` and `\$(/)` in double-quoted `NSRecall::SetText` strings; and remember that buttons inside modal windows blocked in `inkey()` (like Character Sheet `C`) must either send `\x1b<key>` or invoke the Tk dialog directly instead of `angband keypress <key>`.

### E. New Variant & Multi-Version Porting Checklist
When adding a **brand-new variant** (especially one derived from Vanilla 2.9.3 like `AnimebandTk`) or running **multiple versions of the same variant side-by-side** (like `AngbandTk-2.8.3` + `AngbandTk-2.9.3` or `ZAngbandTk-2.4.0` + `ZAngbandTk-2.6.2`):
- **`version.txt` vs. `defines.h` vs. `lib/edit/*.txt` (`V:` headers):** `tk/init-startup.tcl` strictly verifies `[angband game version]` against `variant/<Name>/version.txt`, and `init1.c:init_info_txt()` strictly verifies every `variant/<Name>/lib/edit/*.txt` file's `V:X.Y.Z` stamp against `VERSION_MAJOR`/`MINOR`/`PATCH`. Archival `reference/` trees frequently have internal version quirks (e.g., Animeband 0.6.1 shipping with `0.6.0a2` and `V:0.6.0`). Whenever you update `defines.h` to match `version.txt`, **also update the `V:` header in every `variant/<Name>/lib/edit/*.txt` file** (never modify `reference/`). `scripts/import_variant.py` checks both and flags mismatches.
- **Avoid blocking on `display_parse_error()` (`init2.c`):** In plain terminal Angband, `display_parse_error()` calls `msg_format()` + `message_flush()` before `quit_fmt()`. Under OmnibandTk, the main terminal window is not mapped yet during the startup splash screen, so `message_flush()` blocks silently on `-more-` (`inkey()`), leaving the splash stuck on `"Initializing arrays..."` (and because `inkey()` still pumps the Tcl event loop, a timer-only smoke test would exit 0). Replace the `msg_format`/`message_flush` lines in `display_parse_error()` with a direct `quit_fmt("Error in '%s.txt' file at line %d (record %d, '%s'): %s", filename, error_line, error_idx, oops, buf);`, and verify `.raw` generation with `.\scripts\smoke_test.ps1 <VariantTk> -CleanRaw`.
- **Variant name & `[variant ...]` inheritance (`tk/init-startup.tcl`, `src/common/interp2.c`):** Return the new variant's macro string in `interp2.c:IDX_VARIANT`, add it to `variantList` in `tk/init-startup.tcl:variant`, and if it inherits `ANGBANDTK` behavior, add an explicit `if {[variant NEWVARIANTTK]}` block *after* `ANGBANDTK` in `NSInitStartup::InitStartup` to set `Angband(name)` and `Angband(copy)` (otherwise startup/birth screens show `AngbandTk`).
- **Startup progress & map unlock (`init2.c`, `dungeon.c`):** Wire `angtk_eval("angband_startup", "init_*", NULL)` in `init2.c`, `angtk_eval("angband_load", ...)` in `dungeon.c:play_game()`, and `angtk_widget_lock(FALSE)` / `angtk_widget_lock(TRUE)` around `dungeon()`. Missing these leaves the startup window stuck on `"Initializing arrays..."` and the game widgets locked.
- **Birth Logic Parity (`src/common/birth-tnb.c` vs. upstream `birth.c`):** Because `birth-tnb.c` replaces each variant's `birth.c` with shared `#ifdef` paths, silent fallthroughs into vanilla Angband/ZAngband `#else` branches are the #1 source of subtle gameplay bugs (0-fuel torches, missing starting gear, clamped gold, uninitialized quests/meters, empty histories). For every new port, either delegate directly to the variant's own pure birth functions (keeping upstream `birth.c` compiled with only its terminal UI loop `#if 0`'d) or audit all **7 birth functions** line-by-line against `reference/<variant>/src/birth.c`:
  1. **`player_outfit()`**: Food/light quantities and undead/race exceptions (e.g., Ghouls/Vampires/Automata/Old Ones), torch fuel field (`pval` vs. `timeout` vs. `flags_pval2`), `cp_ptr->start_items[]` vs. hardcoded `player_init[]`, starting weapons/ammo/egos/auto-wield, and `adult_start_kit`/`ironman` bonuses.
  2. **`get_stats()`**: Dice sum bounds, base offset (`5 +` vs. `2 +` vs. `Rand_normal`), `r_adj`/`c_adj` application, `stat_birth[]`, and point-based stat range/cost table.
  3. **`get_extra()`**: HP table length (`PY_MAX_LEVEL` vs. 100 vs. `PY_MAX_POWER`) and rolling algorithm, plus variant-specific meters/globals (`m_meter`, `l_break`, `avg_rating`, etc.).
  4. **`get_ahw()`**: Age/height/weight formulas (direct vs. `h_percent` vs. height-squared), `ht_birth`/`wt_birth`, and `birthday`/`startdate`.
  5. **`get_history()`**: Initial `social_class` (`randint(4)` vs. `randint(24)`), every race's chart ID exists in `h_info[]`, and the `while (chart)` loop is actually compiled and reached for the variant.
  6. **`get_money()`**: Stat-penalty loop compatibility with the variant's stat scale (e.g., 1–700 Steamband or 1–20 EyAngband), caps (e.g., 600 gp point-buy cap), gender/mode modifiers, and `au_birth`.
  7. **`player_wipe()` & `init_quests()`**: Quest/guardian resets (`q_info[]`/`q_list[]`), `spell_order[]` (`99` vs. `255`), `specialty_order[]` (`SP_NO_SPECIALTY`), `r_ptr->cur_unique = max_unique`, `a_ptr->status` bitmask vs. full zero, alchemy/squelch/cheat/score resets, and non-zero `p_ptr` defaults (`energy`, `barehand`, `exp`, `ritual`, `maximize`/`preserve`).
  - Also verify in `tk/choose-game.tcl` whether the variant's binary savefile header keeps an older base-engine version (like D11Angband `2.9.3` → `1.1.0` or Discband `2.4.0` → `0.0.5`) and add display-version masking if needed.
- **New `TV_*` item tvals (`src/common/interp1.c`, `tk/value-manager.tcl`):** Every new `TV_*` added to `g_tval[]` **must** also be registered with `Manage TV_*` and `groups,k_info` in `tk/value-manager.tcl`, or `NSValueManager::InitModule` aborts startup with `forgot to Manage TV_*`.
- **Races, classes, and ASCII tile fallback (`tk/config/adamNN-common`, `dg32-common`, `tk/msgs/birth/en.msg`):** Map every new race and class in both `adamNN-common` and `dg32-common`, include the variant in `adamNN-common`'s `ascii-common` fallback check so unmapped monsters/objects/features render cleanly, and add `D_<Race>` / `D_<Class>` descriptions to `tk/msgs/birth/en.msg`.
  - **Lesson learned (variant-scoped birth messages & `*` space encoding):** Never rely on a whole-file grep of `tk/msgs/birth/en.msg` — a key like `D_Assassin`, `D_Yeek`, `D_Kobold`, or `D_Adventurer` may exist inside *another* variant's `if {[variant ...]}` block and still be missing at runtime, and exact punctuation/hyphenation matters (`Mind-Flayer` vs `Mind Flayer`). Furthermore, `tk/birth.tcl` runs `regsub -all " " $name *` before calling `[mc D_$name]`, so **all spaces in race/class keys MUST be written as `*`** (e.g., `D_Crystal*Dragon`, `D_Oager*Uv`, `D_Dashing*Hussar`) — wrapping spaces in Tcl braces like `{D_Crystal Dragon}` silently fails at runtime (reserve `{...}` only for Tcl-special characters like `{D_D['u]nadan}`). Multi-word class names also need a display mapping (e.g., `::msgcat::mcset $loc Dashing*Hussar "Dashing Hussar"`) so "Recommended Classes" doesn't print literal `*`. `scripts/import_variant.py --audit-hooks` automatically parses `p_race.txt`/`p_info.txt`/`p_class.txt`/`tables.c` and flags any missing or space-broken keys in the active `[variant ...]` blocks.
  - **Lesson learned (`setting.c` compat options & `birth-tnb.c`):** When adding compatibility option aliases in `src/common/setting.c` for variants forked from older engines, check for later unconditional/base registrations (e.g., `autosave_l`/`autosave_t` under `ZANGBANDTK`) and `tables.c` entries so `Setting_Add` doesn't panic with `"duplicate setting"`, and always verify with `.\scripts\smoke_test.ps1 <VariantTk>`. Also ensure `validate_bg()` in `birth-tnb.c` doesn't read uninitialized `race_chart[]` slots when custom races replace base races.
- **Variant-specific Main Window Action menu commands (`tk/main-window.tcl`, `tk/msgs/main/en.msg`):** Audit the variant's `dungeon.c` / `cmd0.c` `process_command()` for any variant-unique actions (racial/class powers `U`/`p`, skill/talent menus `$`/`G`/`[`, attribute training `^T`, shapechange `]`, pets `P`/`$`, traps, alchemy, etc.) and wire them into `MENU_ACTION` (`InitMenus`, `MenuInvoke`, and `AssignAccelerators`) in `tk/main-window.tcl` + `tk/msgs/main/en.msg` so players can discover and trigger them from the Main Window menu bar without memorizing undocumented keybindings.
- **Side-by-side multi-version pattern:** Whenever multiple versions of the same variant are installed side-by-side, **every** version's directory must include its version suffix (e.g., `AngbandTk-2.8.3` + `AngbandTk-2.9.3`, `ZAngbandTk-2.4.0` + `ZAngbandTk-2.6.2`) — neither one should be left unversioned as a "definitive" version. Keep shared code in `src/common/` by defining a version macro (e.g., `ZANGBAND_262`) only in the relevant variant's `CMakeLists.txt`, giving each version its own `variant/<Name>-<Version>/` folder and unique CMake library target with `OUTPUT_NAME angband`. `tk/boot.tcl` automatically discovers all `variant/*/angband.dll` folders and displays each one's `version.txt` in the Choose Variant picker.
- **Per-release variant revision bumps (`version.txt`):** After a GitHub release of OmnibandTk Redux, the first time a variant's code or assets are modified during the next release cycle, bump its `variant/<Name>/version.txt` release suffix (e.g., `4.1.0r1` → `4.1.0r2`) and keep that revision until after the next OmnibandTk Redux release is published.

### F. Automated TNB Hook & Config Audit
Never wire TNB hooks reactively one bug at a time. Immediately after a new variant compiles and links (before first playtest), run the built-in hook and config bounds auditor:

```powershell
python scripts/import_variant.py --name <VariantTk> --audit-hooks
```

It checks all required TNB hooks across `z-term.c`, `init2.c`, `dungeon.c`, `generate.c`, `xtra1.c`, `cave.c`, `util.c`, `object1.c`, `cmd3.c`, `cmd4.c`, `files.c`, `store.c`, `xtra2.c`, `spells1.c`, and `cmd2.c` (camera `Bind_Position`, `g_cave_hgt`/`angtk_cave_generated` in `generate_cave()`, `EVENT_PY`/`EVENT_TRACK`, `PU_MAP_INFO`, `angband_display` dialogs, `storedata`, `INKEY_*` flags, `Bind_Choose`/`Bind_Ask`/`Bind_Cursor`, `prompt_*`, `angtk_flavor_*`, `angtk_effect_*`, `sound_flush()`, `angband_close_game`, etc.), verifies that every `One`/`Feat`/`Config` index in `variant/<VariantTk>/tk/config/` is within `defines.h` (`MAX_F_IDX`, `MAX_K_IDX`, `MAX_R_IDX`), **and** audits `tk/msgs/birth/en.msg` for missing race/class descriptions, broken `{D_... ...}` space keys, and missing multi-word class display labels. Aim for 100% wired and `0` warnings before asking for a playtest.

When upgrading an *existing* variant in place, you can also compare against `HEAD` to spot any `/* TNB */` hooks dropped by an upstream merge:

```powershell
$patterns = @('Bind_','angtk_','INKEY_','prompt_','EVENT_','sound_flush','angband_display','angband_store','angband_close','g_daytime')
$oldFiles = git ls-tree -r --name-only HEAD -- variant/<VariantTk>/src/ | Where-Object { $_ -like '*.c' }
foreach ($f in $oldFiles) {
    $base = Split-Path $f -Leaf
    $curPath = "variant\<VariantTk>\src\$base"
    if (-not (Test-Path $curPath)) { continue }
    $oldTxt = (git show "HEAD:$f") -join "`n"
    $curTxt = Get-Content $curPath -Raw
    $missing = foreach ($p in $patterns) {
        $oc = ([regex]::Matches($oldTxt, [regex]::Escape($p))).Count
        $cc = ([regex]::Matches($curTxt, [regex]::Escape($p))).Count
        if ($oc -gt 0 -and $cc -eq 0) { "$p(old=$oc)" }
    }
    if ($missing) { Write-Output "$base : $($missing -join ', ')" }
}
```

---

## 7. Porting & Evolving LDLBorg for a Variant

Every variant can host its own isolated `borg.dll` under `variant/<VariantTk>/borg/ldl<ver>/` and participate in the local-LLM directed evolution loop (`scripts/borg-ui.bat`, `scripts/borg-meta.ps1`, `scripts/borg-evolve.ps1`) with **zero runtime or compile dependency** on any other variant.

### A. Side-by-Side & Prior-Borg Inheritance Rule (Check First!)
Before scaffolding a fresh modular borg for a variant — especially when adding a **side-by-side version** (such as `ZAngbandTk-2.4.0` alongside `ZAngbandTk-2.6.2`) or porting a variant whose upstream `reference/` tree ships a borg (e.g., `drangband-2.9.9`, `zangband-2.7.5-pre1`):
1. **Check for an active sibling borg first:** If another version of the same variant already has an evolved or knowledgeable borg in `variant/<Sibling>/borg/`, copy its borg source, `borg.prf`, `borg-birth.txt`, and `evo-anchors.json` as your starting point and adapt only the struct/API deltas — do **not** discard variant-specific tactics, dungeon/wilderness logic, or learned `borg.prf` weights.
2. **Check `reference/<variant>/src/` for upstream borg logic:** Note variant-specific mechanics (dragon breath, racial/class powers, mindcraft, pet commands, realms, traps, shapeshifting) and carry those domain heuristics and action keys into the new borg.
3. **Keep variants decoupled at build/runtime:** Always copy (never cross-link) files into `variant/<VariantTk>/borg/ldl<ver>/src/` so changes in one variant can never break another.

### B. Required Variant Engine Wiring
1. **`variant/<VariantTk>/CMakeLists.txt`:**
   - Add `ALLOW_BORG` and `BORG_TK` to `COMPILE_DEFINITIONS`.
   - Export required engine symbols to `borg.dll` via `variant/<VariantTk>/angband.def` (`LINK_FLAGS ${CMAKE_CURRENT_SOURCE_DIR}/angband.def` on MinGW/Cygwin).
   - Add `ADD_SUBDIRECTORY (borg)` at the bottom of `CMakeLists.txt`.
2. **Engine hooks:** Verify `KTRL('Z')` calls `do_cmd_borg()` in `src/dungeon.c` and `inkey_hack` is checked in `src/util.c` (all existing OmnibandTk variants already have both).
3. **`scripts/borg-loop.ps1`:** Ensure `<VariantTk>` is mapped to its CMake library target in `$variantTargetMap`.

### C. Modular Borg Directory Layout (`variant/<VariantTk>/borg/`)
* `borg.tcl`, `msgs/`, `CMakeLists.txt` — standard Tk Borg Options window (copy from `variant/CthAngbandTk/borg/`). Tag every `INSTALL(...)` rule in `borg/CMakeLists.txt` and `borg/ldl<ver>/CMakeLists.txt` with `COMPONENT DevBorgs` so `scripts/package-release.ps1` keeps non-Angband LDLBorgs out of public release archives while normal `cmake --install build-out` still installs them for local dev testing.
* `ldl<ver>/CMakeLists.txt` — builds `borg_ldl<ver>` (`OUTPUT_NAME borg`, `PREFIX ""`), linked against `<variant>_library`, installing `borg.dll`, `borg.info`, `borg.prf`, `borg.tcl`, and `data/` (with `COMPONENT DevBorgs`).
* `ldl<ver>/borg.info` — Author & Description (auto-discovered by `NSBorg` and `scripts/borg-ui.ps1`).
* `ldl<ver>/borg.prf` — tunable thresholds and flags (`heal_hp_pct`, `escape_hp_pct`, `borg_plays_risky`, etc.).
* `ldl<ver>/evo-anchors.json` — maps shared directives `D01`–`D13` in `scripts/borg-evo/directives.md` to this borg's C function names and declares its `action_keys`.
* `ldl<ver>/src/borg_<short>.c` — thin 7–20 line macro adapter defining variant overrides (`BORG_VARIANT_LABEL`, `BORG_ACTION_KEYS`, `BORG_PY`/`PX`/`DEPTH`, `BORG_FEAT`/`MIDX`/`OIDX`, etc.) and `#include "borg_ldl_core.h"` from `src/common/` (which provides the shared modular AI, `borg_probe.h` integration, and automated runner hooks `LDLBORG_RESPAWN`, `LDLBORG_LEDGER`, `LDLBORG_POWERS_LOG`, `summary.json`).

### D. Empirical Probing for Variant-Specific Actions (`src/common/borg_probe.h`)
Rather than hardcoding every racial/class power across variants, `src/common/borg_ldl_core.h` automatically includes `src/common/borg_probe.h` (custom borgs like `CthAngbandTk`'s `borg_cth.c` can also `#include "borg_probe.h"` directly):
1. Set `BORG_ACTION_KEYS` in `borg_<short>.c` to the variant's special-action menu keys (e.g., `"U"` for Drangband/EyAngband/ZAngband, `"UPh"` for CthAngband, `"O]"` for OAngband, `"UPhxO"` for Animeband).
2. `borg_ldl_core.h` wires the 4 probe callbacks (`keypress`, `read_screen_line` via `Term_what`, `get_state`, `get_last_msg` via `message_str(0)`) and calls `borg_probe_tick()` at the start of `borg_think()`. On birth/level-up it scrapes the in-game power menus, safely probes unprobed abilities (with a hard `ESC` bailout on unexpected prompts), logs observations to `LDLBORG_POWERS_LOG` (`powers-observed.jsonl`), and exposes `borg_use_power(name, dir)` for `D13` evolution.

### E. Cross-Variant Evolution & UI Launcher
* Each non-default variant automatically uses an isolated state folder (`borg-runs/evo-state-<Variant>-<Borg>/`), while sharing read-only strategic principles via `scripts/borg-evo/shared-knowledge.md` (sanitized to exclude raw C symbols and item IDs) and cross-variant directive prioritization in `scripts/borg-meta.ps1`.
* Launch any variant's test or evolution loop via `scripts/borg-ui.bat` (or `.\scripts\borg-ui.ps1`).
