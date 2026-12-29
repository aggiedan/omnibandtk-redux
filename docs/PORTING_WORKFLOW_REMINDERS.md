# Variant Porting Workflow Reminders (Keep Token Usage Low)

Follow these habits whenever starting a new variant port in OmnibandTk Redux so each port uses **60–75% fewer tokens** and stays fast and predictable.

---

## 1. Start a Fresh Chat for Every New Variant
- **Always start a new conversation** before importing the next variant (or run `/compact` if you must stay in the same thread).
- Long threads re-send all prior history on every tool call; starting fresh with `docs/VARIANT_PORTING.md` gives the agent everything it needs at a fraction of the cost.

## 2. Copy-Paste Starter Prompt for a New Variant
Use this template when opening a new chat:

> Port **\<VariantName\> \<Version\>** from `reference/<folder>/` into `variant/<VariantTk>/` following `docs/VARIANT_PORTING.md`.
> 1. Run `python scripts/import_variant.py --name <VariantTk> --ref reference/<folder> --base <AngbandTk-2.9.3|ZAngbandTk-2.6.2> --version <ver>r1` first.
> 2. Add `variant/<VariantTk>/src/ldl-config.h` capability macros, wire the TNB hooks, any remaining `src/common/` guards, and Tcl UI entries (`init-startup.tcl`, `value-manager.tcl`, `adamNN-common`, `dg32-common`, `tk/msgs/birth/en.msg`).
> 3. Defer modular **LDLBorg** (`borg_ldl_core.h` thin adapter) until after the core port passes playtesting, or wire it following `docs/VARIANT_PORTING.md` Section 7.
> 4. Iterate using `--target <target>_library borg_ldl<ver>` only, then verify with `python scripts/import_variant.py --name <VariantTk> --audit-hooks` and `.\scripts\smoke_test.ps1 -Variant <VariantTk> -Deep`.
> 5. Once passing, do one full `cmake --build --preset mingw32` + `cmake --install build-out`, update `CHANGELOG.md`, `tk/doc/change-log.txt`, `LICENSE.md`, `README.md`, and `PROJECT_PLAN.md`, and commit.

## 3. Token-Saving Rules During a Port
- **Use `scripts/import_variant.py` first:** It scaffolds `variant/<Name>/` and prints `VERSION_*`, macro diffs (`TV_*`, `RF*`, `TR1_*`, `RBM_*`, `FEAT_*`), races/classes, and TNB hook line numbers in **one** command.
- **Iterate on one target only:** Build `cmake --build --preset mingw32 --target <variant>_library` and copy just `build-out/variant/<Name>/angband.dll` to `install-out/variant/<Name>/angband.dll` until the smoke test passes. Save the full all-variants build + install for the final verification step.
- **Use `scripts/smoke_test.ps1 -Variant <VariantTk> -Deep`:** Don't write inline PowerShell test loops — the script handles `tk/config/variant`, birth, movement, dump, save/reload, `savefile_info`, timeout, cleanup, and `install-out/errors.txt` automatically.
- **Leverage local LLMs (`local-coder` MCP):** Route bulk file analysis (`analyze_local_file` in ~200–350 line chunks), code summarization, and boilerplate generation to the local RTX 4070 LLM whenever practical.
- **Pre-playtest top-8 recurring hook check:** Before handing a new port to manual playtesting, explicitly verify:
  1. `KEYWORD_DUNGEON_ENTER` in `dungeon.c:dungeon()` (prevents black main/micromap after birth).
  2. `angtk_view_floor` / `angtk_view_wall` / `angtk_wipe_spot` / `GRID_LITE_DARK` in `cave.c:update_view()` and `forget_view()` (or `icon1.c` for `CAVE_LITE` engines), `angtk_feat_known(y, x)` in `cave.c:note_spot()`, and `angtk_wipe_spot` radius refresh in `xtra1.c:calc_torch()` (never put `GRID_LITE_DARK` wipes in `process_world()`).
  3. `Bind_Cursor(KEYWORD_CURSOR_SHOW + 1, ...)` + `Bind_Track(KEYWORD_TRACK_GRID + 1, ...)` in `cave.c:move_cursor_relative()` (when `inkey_flags == INKEY_TARGET`) so Look (`l`) highlights tiles.
  4. `(void) inkey();` between every `angband_display ... show` and `hide` (so `C`, `^P`, `=`, `~`, `?`, `M` don't close immediately), and pair every `show_floor()` caller (`cmd1.c`, `xtra2.c`) with `prompt_print()` / `prompt_erase()` / `angband_display floor hide`.
  5. `display_inventory()` calls `angband_display store show`, `store_prt_gold()` fires `KEYWORD_PY_GOLD`, `object1.c` packs `(allow << 8) | show` in `Bind_Choose(KEYWORD_CHOOSE_ITEM + 1, ...)`, and `cmd5.c:get_spell()` wires `Bind_Choose(KEYWORD_CHOOSE_SPELL + 1, k_idx, ...)` + `INKEY_SPELL` (plus `objcmd_spell` in `interp1.c` if custom).
  6. `compact_monsters_aux()` (`monster2.c`) and `compact_objects_aux()` (`object2.c`) update `g_grid[y][x].m_idx` / `o_idx` from `i1` to `i2` (prevents monsters/items vanishing mid-combat until `Ctrl-R`).
  7. `PR_HEALTH`/`PR_BASIC` fires `Bind_Track(KEYWORD_TRACK_HEALTH + 1, p_ptr->health_who, 0, 0)`, `PR_MAP` calls `angtk_cave_changed()`, `delay_factor` defaults to `4` automatically via `src/common/setting.c` (ensure `init2.c`/`birth.c` does not reset it to `0`/`1`), `do_cmd_colors()` (`&`) calls `angtk_eval("angband_display", "color", "show", NULL)`, and `spells1.c:project()` pairs `angtk_effect_clear(y, x)` in **both** the bolt loop and the `if (drawn)` explosion erase loop.
  8. Skip generic `town.vlt` in `tk/config.tcl` & `dg32*.cfg` if `FEAT_SHOP_HEAD != 0x08`, port `(0, 0)` `22×66` town bounds (`qy = qx = 0` + `town_illuminate` `FEAT_PERM_SOLID` guard) on Vanilla 2.8.x/2.9.x forks, and use `ldl_message_width()` in `util.c`.
- **Inherit the base macro (`ANGBANDTK` or `ZANGBANDTK`):** Define both the base macro and the new variant macro (e.g. `ANGBANDTK` + `EYANGBANDTK`) so shared `src/common/` and `tk/` code works automatically without duplicating hundreds of `#ifdef`s.
- **Attribution naming (`ldl-`/`LDL_` for new resources):** Keep existing Tim Baker `tnb`/`TNB` names when modifying original files, but name all newly created files, macros, and helpers with `ldl-` / `ldl_` / `LDL_` (`ldl-config.h`, `ldl-<short>.c`, `LDL_*`).
- **Batch playtest bugs together:** When playtesting a newly ported variant, jot down 3–5 issues and send them in one message rather than one message per minor visual tweak.

## 4. Next Up in the Roadmap (See `PROJECT_PLAN.md` for Full Waves 1–6)
| Variant | Reference Folder | Recommended `--base` |
| :--- | :--- | :--- |
| **Angband `3.0.9b`** *(Wave 2 `#1` anchor)* | `reference/angband-3.0.9b` | `AngbandTk-2.9.3` |
| **Multiband `1.1.4`** *(Wave 1)* | `reference/multiband-1.1.4` | `AngbandTk-2.9.3` |
| **CthAngband `5.0.0`** *(Wave 1)* | `reference/cthangband-5.0.0` | `CthAngbandTk` / `ZAngbandTk-2.4.0` |
| **PernAngband `5.1.1`** *(Wave 4 Lua anchor)* | `reference/pernangband-5.1.1` | `ZAngbandTk-2.4.0` |
