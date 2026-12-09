# OmnibandTk Variant Porting Guide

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

## 4. Shared Bridge (`src/common/`) Variant Touchpoints

When upgrading a variant's internal structs or adding a **brand-new variant**, almost all variant-specific `#ifdef` logic in `src/common/` is concentrated in these 8 files:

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

1. Copy `variant/AngbandTk/` (for Vanilla-like engines) or `variant/ZAngbandTk/` (for wilderness/realm/quest engines) to `variant/<NewVariantTk>/`.
2. Drop the new variant's C engine into `variant/<NewVariantTk>/src/` (removing `main.c` and all `main-*.c`).
3. Add a new compile definition (e.g. `NEWVARIANTTK`) in `variant/<NewVariantTk>/CMakeLists.txt`, register it in `variant/CMakeLists.txt` and root `CMakeLists.txt`'s `FOREACH (_variant ...)` install loop.
4. Wire the 9 `Bind_*` and 28 `angtk_*` hooks into the engine's `cave.c`, `xtra1.c`, `xtra2.c`, `dungeon.c`, `store.c`, `util.c`, `object1.c`, `spells*.c`, `generate.c`, `load.c`, `save.c`.
5. Add variant-specific struct/flag adapters in `src/common/` (or dedicated `*-<short>.c` files) and tile/icon config mappings under `variant/<NewVariantTk>/tk/config/`.
