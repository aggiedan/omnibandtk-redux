#!/usr/bin/env python3
"""
OmnibandTk Variant Importer & Analyzer

Scaffolds a new variant directory under variant/<Name>/ from a reference source
tree and prints a compact, token-efficient porting report comparing the new
variant against its base template (AngbandTk-2.9.3 or ZAngbandTk-2.6.2).

Examples:
    # Analyze only (no files written):
    python scripts/import_variant.py --name EyAngbandTk --ref reference/eyangband-0.5.2 --base AngbandTk-2.9.3 --version 0.5.2r1 --analyze-only

    # Scaffold variant/EyAngbandTk/ and print porting report:
    python scripts/import_variant.py --name EyAngbandTk --ref reference/eyangband-0.5.2 --base AngbandTk-2.9.3 --version 0.5.2r1
"""

import argparse
import os
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

SKIP_SRC_PREFIXES = ("main-",)
SKIP_SRC_EXACT = {
    "main.c", "readdib.c", "readdib.h", "maid-x11.c", "chuukei.c",
    "birth.c",  # replaced by src/common/birth-tnb.c
}

HOOK_TARGETS = {
    "cave.c": [
        r"void note_spot\b", r"void lite_spot\b", r"void do_cmd_view_map\b",
        r"void forget_view\b", r"void update_view\b", r"void map_area\b",
        r"void wiz_lite\b", r"void wiz_dark\b", r"void town_illuminate\b",
        r"void cave_set_feat\b",
    ],
    "util.c": [
        r"message__next\b", r"void msg_flush\b", r"void msg_print\b",
        r"void c_prt\b", r"bool askfor_aux\b", r"bool get_string\b",
        r"s16b get_quantity\b", r"bool get_check\b", r"void request_command\b",
        r"void sound\b",
    ],
    "dungeon.c": [
        r"void dungeon\b", r"void play_game\b",
    ],
    "files.c": [
        r"errr file_character\b", r"void do_cmd_help\b",
        r"void close_game\b", r"errr predict_score\b",
    ],
    "generate.c": [
        r"void generate_cave\b",
    ],
    "init2.c": [
        r"void display_parse_error\b", r"void init_angband\b",
    ],
    "object1.c": [
        r"void flavor_init\b", r"bool get_item\b",
    ],
    "store.c": [
        r"void do_cmd_store\b", r"store_will_buy\b",
    ],
    "xtra1.c": [
        r"void update_stuff\b", r"void redraw_stuff\b", r"void window_stuff\b",
    ],
    "xtra2.c": [
        r"bool set_food\b", r"void verify_panel\b", r"look_mon_desc\b",
    ],
    "z-term.c": [
        r"errr Term_fresh\b", r"errr Term_set_cursor\b", r"errr Term_clear\b",
        r"errr Term_inkey\b",
    ],
}


def read_text(path: Path) -> str:
    return path.read_text(encoding="latin-1", errors="replace")


def extract_defines(defines_path: Path, prefix: str) -> dict:
    out = {}
    if not defines_path.exists():
        return out
    pat = re.compile(rf"^\s*#\s*define\s+({prefix}[A-Za-z0-9_]*)\s+(.+?)(?:/\*.*)?$")
    for line in read_text(defines_path).splitlines():
        m = pat.match(line)
        if m:
            out[m.group(1)] = m.group(2).strip()
    return out


def extract_edit_names(edit_file: Path) -> list:
    if not edit_file.exists():
        return []
    names = []
    for line in read_text(edit_file).splitlines():
        if line.startswith("N:"):
            parts = line.split(":")
            if len(parts) >= 3 and parts[2].strip():
                names.append(parts[2].strip())
    return names


def scaffold_variant(name: str, ref_dir: Path, base_name: str, version: str, macro: str):
    dst = ROOT / "variant" / name
    base_dir = ROOT / "variant" / base_name
    if dst.exists():
        print(f"ERROR: {dst} already exists. Remove it first or pass --analyze-only.", file=sys.stderr)
        sys.exit(1)

    (dst / "src").mkdir(parents=True, exist_ok=True)
    shutil.copytree(base_dir / "tk", dst / "tk")
    shutil.copytree(ref_dir / "lib", dst / "lib")

    # Remove upstream Makefiles inside lib/
    for mk in (dst / "lib").rglob("Makefile*"):
        mk.unlink()

    # Ensure standard runtime directories exist so .raw generation and saves never fail
    for sub in ("data", "save", "user"):
        sub_dir = dst / "lib" / sub
        if not sub_dir.exists():
            sub_dir.mkdir(parents=True, exist_ok=True)
            (sub_dir / "delete.me").write_text("", encoding="ascii")

    # Copy Tk keymap prefs (pref-tk-win.prf / pref-tk-x11.prf) and wire into pref.prf
    pref_dst = dst / "lib" / "pref"
    if pref_dst.exists():
        pref_src = base_dir / "lib" / "pref"
        if not (pref_src / "pref-tk-win.prf").exists():
            pref_src = ROOT / "variant" / "AngbandTk-2.9.3" / "lib" / "pref"
        for pf in ("pref-tk-win.prf", "pref-tk-x11.prf"):
            if (pref_src / pf).exists() and not (pref_dst / pf).exists():
                shutil.copy2(pref_src / pf, pref_dst / pf)
        pref_main = pref_dst / "pref.prf"
        if pref_main.exists():
            ptxt = read_text(pref_main)
            if "pref-tk-win.prf" not in ptxt:
                pref_main.write_text(
                    ptxt.rstrip()
                    + "\n\n?:[EQU $SYS tk-win]\n%:pref-tk-win.prf\n?:[EQU $SYS tk-x11]\n%:pref-tk-x11.prf\n?:1\n",
                    encoding="utf-8",
                )

    c_files = []
    ref_src = ref_dir / "src"
    for f in sorted(ref_src.iterdir()):
        if not f.is_file() or f.suffix not in (".c", ".h"):
            continue
        if f.name in SKIP_SRC_EXACT or any(f.name.startswith(p) for p in SKIP_SRC_PREFIXES):
            continue
        shutil.copy2(f, dst / "src" / f.name)
        if f.suffix == ".c":
            c_files.append(f.name)

    (dst / "version.txt").write_text(version, encoding="ascii")

    # Generate clean CMakeLists.txt
    base_macro = "ZANGBANDTK" if "ZAngband" in base_name else "ANGBANDTK"
    target_name = re.sub(r"[^a-z0-9_]", "", name.lower()) + "_library"
    src_lines = []
    row = []
    for cf in c_files:
        row.append(f"${{d}}{cf}")
        if len(row) == 6:
            src_lines.append("    " + " ".join(row))
            row = []
    if row:
        src_lines.append("    " + " ".join(row))

    common_extra = "savefile-z.c" if base_macro == "ZANGBANDTK" else "savefile.c"
    wor_extra = "wor-z.c" if base_macro == "ZANGBANDTK" else "wor.c"

    cmake_txt = f"""SET (d ${{OmnibandTk_SOURCE_DIR}}/src/common/)
SET (common_SRCS
    ${{d}}bind.c ${{d}}birth-tnb.c ${{d}}canv-widget.c ${{d}}const.c ${{d}}debug.c
    ${{d}}describe.c ${{d}}file_character.c ${{d}}icon1.c ${{d}}icon2.c ${{d}}interp1.c
    ${{d}}interp2.c ${{d}}map.c ${{d}}mon_memory.c ${{d}}plat.c ${{d}}r_info.c ${{d}}{common_extra} ${{d}}setting.c ${{d}}sound.c ${{d}}struct.c
    ${{d}}town.c ${{d}}util-tnb.c ${{d}}widget.c ${{d}}widget-iso.c ${{d}}{wor_extra} ${{d}}treectrl.c
)

SET (d src/)
SET (variant_SRCS
{chr(10).join(src_lines)}
)

SET_PROPERTY (
    DIRECTORY
    PROPERTY COMPILE_DEFINITIONS
     ${{PLATFORM}}
     {base_macro}
     {macro}
     ${{SDL_CFLAGS}}
     ${{TREECTRL_CFLAGS}}
)

IF (CMAKE_HOST_UNIX)
\tADD_DEFINITIONS (${{TCL_DEFS}})
ENDIF (CMAKE_HOST_UNIX)

INCLUDE_DIRECTORIES (
    src
    ${{COMMONTK}}/src/common
    ${{COMMONTK}}/src/common-dll
    ${{COMMONTK}}/src/misc
    ${{TREECTRL_HDRS}}
    ${{DBWIN_HDRS}}
)

ADD_LIBRARY ({target_name}
    SHARED
    ${{OmnibandTk_SOURCE_DIR}}/src/common/main-tnb.c
    ${{common_SRCS}}
    ${{variant_SRCS}}
)
SET_TARGET_PROPERTIES ({target_name}
\tPROPERTIES
\tOUTPUT_NAME angband
\tPREFIX ""
)

TARGET_LINK_LIBRARIES ({target_name}
    common
    misc
    ${{TCL_LIBRARY}}
    ${{TK_LIBRARY}}
    ${{DBWIN_LIB}}
    comdlg32
)

INSTALL (
\tTARGETS {target_name}
\tRUNTIME DESTINATION variant/{name}
)
"""
    (dst / "CMakeLists.txt").write_text(cmake_txt, encoding="utf-8")
    print(f"Scaffolded {dst} ({len(c_files)} .c files, target={target_name}, macros={base_macro}+{macro})")


def extract_table_names(tables_c: Path, array_name: str) -> list:
    if not tables_c.exists():
        return []
    lines = read_text(tables_c).splitlines()
    start = None
    for i, ln in enumerate(lines):
        if re.search(rf"\b{array_name}\s*\[", ln):
            start = i + 1
            break
    if start is None:
        return []
    names = []
    for ln in lines[start:]:
        if re.match(r"^\s*\};", ln):
            break
        m = re.match(r'^\s*\{?\s*"([^"]+)"', ln)
        if m:
            names.append(m.group(1).strip())
    return names


def check_birth_msgs(races: list, classes: list, base_macro: str, macro: str) -> list:
    msg_path = ROOT / "tk" / "msgs" / "birth" / "en.msg"
    if not msg_path.exists():
        return []
    active = set()
    stack = [True]
    for ln in read_text(msg_path).splitlines():
        s = ln.strip()
        m = re.match(r"^if\s*\{\[variant\s+([^\]]+)\]\}\s*\{", s)
        if m:
            variants = m.group(1).split()
            cond = (base_macro in variants) or (macro in variants)
            stack.append(stack[-1] and cond)
            continue
        if re.match(r"^\}\s*else\s*\{", s):
            prev = stack.pop()
            stack.append((stack[-1] if stack else True) and (not prev))
            continue
        if s == "}":
            if len(stack) > 1:
                stack.pop()
            continue
        if stack[-1]:
            km = re.match(r"^::msgcat::mcset\s+\$loc\s+(?:\{([^}]+)\}|([^\s\\]+))", s)
            if km:
                key = km.group(1) or km.group(2)
                active.add(key)
    issues = []
    miss_r = [r for r in races if ("D_" + r.replace(" ", "*")) not in active]
    miss_c = [c for c in classes if ("D_" + c.replace(" ", "*")) not in active]
    miss_lbl = [c for c in classes if " " in c and c.replace(" ", "*") not in active]
    if miss_r:
        msg = f"MISSING tk/msgs/birth/en.msg (races, {len(miss_r)}): {', '.join(miss_r)}"
        print(f"  {msg}")
        issues.append(msg)
    if miss_c:
        msg = f"MISSING tk/msgs/birth/en.msg (classes, {len(miss_c)}): {', '.join(miss_c)}"
        print(f"  {msg}")
        issues.append(msg)
    if miss_lbl:
        msg = f"MISSING tk/msgs/birth/en.msg display labels (classes with spaces): {', '.join(miss_lbl)}"
        print(f"  {msg}")
        issues.append(msg)
    return issues


def print_report(name: str, ref_dir: Path, base_name: str, version: str, macro: str):
    ref_src = ref_dir / "src"
    base_src = ROOT / "variant" / base_name / "src"
    ref_def = ref_src / "defines.h"
    base_def = base_src / "defines.h"

    print(f"\n=== PORTING REPORT: {name} ({version}) vs {base_name} ===")

    # 1. Version check (defines.h + lib/edit/*.txt V: headers vs version.txt)
    ver = extract_defines(ref_def, "VERSION_")
    maj = ver.get("VERSION_MAJOR", "?")
    mn = ver.get("VERSION_MINOR", "?")
    pat = ver.get("VERSION_PATCH", "?")
    vstr = f"{maj}.{mn}.{pat}"
    want = version.split("r")[0]
    warn = "  <-- MISMATCH! Update defines.h!" if vstr != want else "  (matches version.txt)"
    print(f"Version in defines.h : {vstr} (VERSION_STRING={ver.get('VERSION_STRING', '?')}){warn}")

    edit_dir_v = ref_dir / "lib" / "edit"
    if edit_dir_v.exists():
        v_stamps = {}
        for ef in sorted(edit_dir_v.glob("*.txt")):
            for ln in read_text(ef).splitlines():
                if ln.startswith("V:"):
                    v_stamps.setdefault(ln[2:].strip(), []).append(ef.name)
                    break
        if v_stamps:
            summary = ", ".join(f"V:{k} ({len(v)} files)" for k, v in sorted(v_stamps.items()))
            ewarn = ""
            if any(k != want for k in v_stamps):
                ewarn = f"  <-- MISMATCH! Update V: headers in variant/{name}/lib/edit/*.txt to V:{want}!"
            print(f"Version in lib/edit  : {summary}{ewarn}")

    # 2. Key dimensions
    for key in ("DUNGEON_HGT", "DUNGEON_WID", "MAX_STORES", "MAX_CLASS", "MAX_RACES"):
        d = extract_defines(ref_def, key)
        if key in d:
            print(f"  {key} = {d[key]}")

    # 3. Diff key macro families
    for prefix in ("TV_", "RF3_", "RF4_", "RF6_", "TR1_SLAY_", "RBM_"):
        r_map = extract_defines(ref_def, prefix)
        b_map = extract_defines(base_def, prefix)
        added = sorted(set(r_map) - set(b_map))
        removed = sorted(set(b_map) - set(r_map))
        if added or removed:
            print(f"\n[{prefix}*] +{len(added)} / -{len(removed)}")
            if added:
                print("  ADDED  :", ", ".join(added[:25]) + (" ..." if len(added) > 25 else ""))
            if removed:
                print("  REMOVED:", ", ".join(removed[:25]) + (" ..." if len(removed) > 25 else ""))

    # 4. Features > 0x3F
    r_feat = extract_defines(ref_def, "FEAT_")
    b_feat = extract_defines(base_def, "FEAT_")
    added_feat = sorted(set(r_feat) - set(b_feat))
    if added_feat:
        print(f"\n[FEAT_*] +{len(added_feat)} new features:", ", ".join(added_feat[:20]) + (" ..." if len(added_feat) > 20 else ""))

    # 5. Edit files, Races & Classes
    edit_dir = ref_dir / "lib" / "edit"
    if edit_dir.exists():
        edits = sorted(f.name for f in edit_dir.iterdir() if f.suffix == ".txt")
        print(f"\n[lib/edit] ({len(edits)}): {', '.join(edits)}")
        races = (
            extract_edit_names(edit_dir / "p_race.txt")
            or extract_edit_names(edit_dir / "p_info.txt")
            or extract_table_names(ref_src / "tables.c", "race_info")
        )
        classes = (
            extract_edit_names(edit_dir / "p_class.txt")
            or extract_table_names(ref_src / "tables.c", "class_info")
            or extract_table_names(ref_src / "tables.c", "template_info")
        )
        if races:
            print(f"  Races ({len(races)}): {', '.join(races)}")
        if classes:
            print(f"  Classes ({len(classes)}): {', '.join(classes)}")
        base_macro = "ZANGBANDTK" if "ZAngband" in base_name else "ANGBANDTK"
        if races or classes:
            check_birth_msgs(races, classes, base_macro, macro)

    # 6. Hook locations in ref_src
    print("\n[TNB Hook Line Numbers in src/]")
    for fname, pats in HOOK_TARGETS.items():
        fpath = ref_src / fname
        if not fpath.exists():
            print(f"  {fname}: MISSING")
            continue
        lines = read_text(fpath).splitlines()
        hits = []
        for p in pats:
            rx = re.compile(p)
            for idx, ln in enumerate(lines, 1):
                if rx.search(ln):
                    label = p.replace(r"\b", "").split()[-1]
                    hits.append(f"{label}:{idx}")
                    break
        print(f"  {fname:12s} -> {', '.join(hits)}")


HOOK_CHECKS = [
    # (category, file_glob, pattern, description)
    ("Core Term", "z-term.c", r"KEYWORD_TERM_INKEY", "Term_inkey Tcl event dispatch"),
    ("Startup", "init2.c", r'"angband_startup"', "Startup progress notifications"),
    ("Game Loop", "dungeon.c", r"angtk_character_generated", "Character-generated hook"),
    ("Game Loop", "dungeon.c", r"angtk_widget_lock", "Widget lock during dungeon gen"),
    ("Game Loop", "dungeon.c", r'"angband_load"', "Load-game Tcl hook"),
    ("Game Loop", "dungeon.c", r"g_daytime", "Town day/night lighting update"),
    ("Game Loop", "dungeon.c", r"INKEY_DISTURB", "Non-blocking run/rest cancel flag"),
    ("Game Loop", "dungeon.c", r"KTRL\('E'\)", "Quit without save (Ctrl-E) command"),
    ("Map/Camera", "generate.c", r"g_cave_hgt\s*=", "Update g_cave_hgt/g_cave_wid on every level generation"),
    ("Map/Camera", "generate.c", r"angtk_cave_generated\s*\(", "Cave-generated hook in generate_cave()"),
    ("Map/Camera", "xtra1.c", r"Bind_Position", "Main map camera tracks player"),
    ("Map/Camera", "xtra1.c", r"angtk_cave_changed", "PU_MAP_INFO cave refresh"),
    ("Map/Camera", "xtra1.c", r"EVENT_PY", "Live HUD stat/status events"),
    ("Map/Camera", "xtra1.c", r"EVENT_STAT", "Live HUD ability stat events"),
    ("Map/Camera", "xtra1.c", r"KEYWORD_STATUS_STUDY", "Live status bar badges (Study/Blind/Speed/etc.)"),
    ("Map/Camera", "xtra1.c", r"angtk_update_health_bar", "Live player health bar above icon"),
    ("Map/Camera", "xtra1.c", r"Bind_Track", "Monster health/race/object tracking"),
    ("Map/Camera", "cave.c", r'"map",\s*"show"', "Overhead map viewer (M)"),
    ("Map/Camera", "cave.c", r"PU_MAP_INFO", "Map redraw on map_area/wiz_lite"),
    ("Input/Prompts", "util.c", r"INKEY_CMD", "Command key flag in request_command"),
    ("Input/Prompts", "util.c", r"EVENT_INKEY", "Fire EVENT_INKEY in inkey()"),
    ("Input/Prompts", "util.c", r"skip_keymap", "Bypass keymaps for \\^ commands"),
    ("Input/Prompts", "util.c", r"INKEY_MORE", "More-prompt flag in msg_print"),
    ("Input/Prompts", "util.c", r"prompt_print", "Prompt bar text display"),
    ("Input/Prompts", "util.c", r"prompt_update", "Live text input in askfor_aux"),
    ("Input/Prompts", "util.c", r"KEYWORD_ASK_YES_NO", "Yes/No dialog binding"),
    ("Input/Prompts", "util.c", r"KEYWORD_ASK_QUANTITY", "Quantity dialog binding"),
    ("Items/Flavors", "object1.c", r"angtk_flavor_init", "Object flavor icon table init"),
    ("Items/Flavors", "object1.c", r'"inven",\s*"show"', "Inventory display in show_inven"),
    ("Items/Flavors", "object1.c", r'"equip",\s*"show"', "Equipment display in show_equip"),
    ("Items/Flavors", "object1.c", r"INKEY_ITEM\b", "Item picker inkey flag"),
    ("Items/Flavors", "object1.c", r"KEYWORD_CHOOSE_ITEM", "Item picker Bind_Choose"),
    ("Inven/Equip Cmds", "cmd3.c", r'"inven",\s*"show"', "Inventory command (i)"),
    ("Inven/Equip Cmds", "cmd3.c", r'"equip",\s*"show"', "Equipment command (e)"),
    ("UI Dialogs", "cmd4.c", r'"player",\s*"show"', "Character sheet (C)"),
    ("UI Dialogs", "cmd4.c", r'"message",\s*"show"', "Message history (Ctrl-P)"),
    ("UI Dialogs", "cmd4.c", r'"options",\s*"show"', "Options dialog (=)"),
    ("UI Dialogs", "cmd4.c", r'"knowledge",\s*"show"', "Knowledge dialog (~)"),
    ("UI Dialogs", "files.c", r'"help",\s*"show"', "Help viewer (?)"),
    ("Close/Death", "files.c", r"exit_skip_save", "Quit without saving support"),
    ("Close/Death", "files.c", r'"tomb",\s*"show"', "Death tombstone dialog"),
    ("Close/Death", "files.c", r'"highscore",\s*"show"', "High scores dialog"),
    ("Close/Death", "files.c", r'"angband_close_game"', "Clean shutdown Tcl callback"),
    ("Stores", "store.c", r"storedata\.shopping", "Store state struct population"),
    ("Stores", "store.c", r'"store",\s*"show"', "Store window display"),
    ("Stores", "store.c", r'"store",\s*"hide"', "Store window hide"),
    ("Stores", "store.c", r"INKEY_ITEM_STORE", "Store item picker inkey flag"),
    ("Stores", "store.c", r"stock_num\s*-\s*1", "Allow selecting items beyond 12 (a-x) in TNB store UI"),
    ("Stores", "store.c", r"KEYWORD_PY_GOLD", "Live gold display in stores"),
    ("Targeting/Food", "xtra2.c", r"KEYWORD_PY_FOOD", "Live hunger bar updates"),
    ("Targeting/Food", "xtra2.c", r"INKEY_TARGET", "Look/target cursor inkey flag"),
    ("Targeting/Food", "xtra2.c", r"KEYWORD_CURSOR_SHOW", "Map cursor highlight"),
    ("Targeting/Food", "xtra2.c", r"INKEY_DIR", "Direction picker inkey flag"),
    ("Animations", "spells1.c", r"angtk_effect_spell", "Spell bolt/ball animations"),
    ("Animations", "cmd2.c", r"angtk_effect_ammo", "Fired ammo animation"),
    ("Animations", "cmd2.c", r"angtk_effect_object", "Thrown object animation"),
    ("Sound", "dungeon.c", r"sound_flush\s*\(", "Flush queued sounds each turn"),
    ("Sound", "util.c", r"sound_flush\s*\(", "Flush queued sounds on messages/-more-"),
]


def audit_hooks(name: str) -> int:
    src_dir = ROOT / "variant" / name / "src"
    if not src_dir.exists():
        print(f"ERROR: {src_dir} not found", file=sys.stderr)
        return 1

    print("=" * 72)
    print(f"TNB HOOK AUDIT: {name}")
    print("=" * 72)

    cache: dict[str, str] = {}
    missing = []
    passed = 0

    file_fallbacks = {
        "cmd2.c": ("cmd2.c", "cmd-attk.c", "attack.c"),
        "cmd3.c": ("cmd3.c", "cmd-know.c", "cmd-item.c"),
        "cmd4.c": ("cmd4.c", "cmd-util.c", "cmd-misc.c"),
    }

    for cat, fname, pattern, desc in HOOK_CHECKS:
        candidates = file_fallbacks.get(fname, (fname,))
        if fname not in cache:
            parts = []
            for cand in candidates:
                fp = src_dir / cand
                if fp.exists():
                    parts.append(fp.read_text(encoding="utf-8", errors="replace"))
            cache[fname] = "\n".join(parts)
        text = cache[fname]
        if re.search(pattern, text):
            passed += 1
        else:
            missing.append((cat, fname, desc, pattern))

    # Also check tk/config/*-assign and feature bounds against defines.h if present
    assign_warnings = []
    defines_path = src_dir / "defines.h"
    if defines_path.exists():
        def_txt = defines_path.read_text(encoding="utf-8", errors="replace")
        limits = {}
        for key, macro in [("feature", "MAX_F_IDX"), ("object", "MAX_K_IDX"), ("monster", "MAX_R_IDX")]:
            m = re.search(rf"#define\s+{macro}\s+(\d+)", def_txt)
            if m:
                limits[key] = int(m.group(1))
        cfg_dir = ROOT / "variant" / name / "tk" / "config"
        if cfg_dir.exists() and limits:
            for p in sorted(cfg_dir.iterdir()):
                if not p.is_file():
                    continue
                txt = p.read_text(encoding="utf-8", errors="replace")
                for kind, lim in limits.items():
                    bad = [
                        int(m.group(1))
                        for m in re.finditer(rf"^(?:One|Feat|Config)\s+{kind}\s+(\d+)\b", txt, re.M)
                        if int(m.group(1)) >= lim
                    ]
                    if bad:
                        assign_warnings.append(f"{p.name}: {len(bad)} '{kind}' entries >= {lim} (max {max(bad)})")

    # Guard against #ifdef TNB being used when TNB is not defined in CMakeLists.txt
    cmake_path = ROOT / "variant" / name / "CMakeLists.txt"
    cmake_txt = cmake_path.read_text(encoding="utf-8", errors="replace") if cmake_path.exists() else ""
    uses_ifdef_tnb = any(re.search(r"#\s*ifdef\s+TNB\b", txt) for txt in cache.values())
    if uses_ifdef_tnb and not re.search(r"\bTNB\b", re.sub(r"[\w/-]+tnb[\w.-]*", "", cmake_txt, flags=re.I)):
        missing.append(("Build", "CMakeLists.txt", "TNB macro must be defined when #ifdef TNB is used", "TNB"))

    # Mandatory LDLBorg wiring checks (Section 7 of docs/VARIANT_PORTING.md)
    if not re.search(r"\bALLOW_BORG\b", cmake_txt):
        missing.append(("LDLBorg", "CMakeLists.txt", "Enable ALLOW_BORG in COMPILE_DEFINITIONS", "ALLOW_BORG"))
    if not re.search(r"\bBORG_TK\b", cmake_txt):
        missing.append(("LDLBorg", "CMakeLists.txt", "Enable BORG_TK in COMPILE_DEFINITIONS", "BORG_TK"))
    if not re.search(r"ADD_SUBDIRECTORY\s*\(\s*borg\s*\)", cmake_txt, flags=re.I):
        missing.append(("LDLBorg", "CMakeLists.txt", "Add ADD_SUBDIRECTORY (borg)", "ADD_SUBDIRECTORY (borg)"))
    borg_dir = ROOT / "variant" / name / "borg"
    if not (borg_dir.exists() and list(borg_dir.glob("ldl*/borg.info")) and list(borg_dir.glob("ldl*/evo-anchors.json"))):
        missing.append(("LDLBorg", "borg/ldl*/", "Scaffold modular LDLBorg (borg.info, evo-anchors.json, src/borg_*.c)", "borg/ldl*/borg.info"))
    borg_loop_path = ROOT / "scripts" / "borg-loop.ps1"
    if borg_loop_path.exists():
        borg_loop_txt = borg_loop_path.read_text(encoding="utf-8", errors="replace")
        if f'"{name}"' not in borg_loop_txt:
            missing.append(("LDLBorg", "borg-loop.ps1", f"Register {name} in scripts/borg-loop.ps1 $variantTargetMap", f'"{name}"'))

    # Birth description audit against tk/msgs/birth/en.msg
    birth_warnings = []
    v_edit = ROOT / "variant" / name / "lib" / "edit"
    v_races = (
        extract_edit_names(v_edit / "p_race.txt")
        or extract_edit_names(v_edit / "p_info.txt")
        or extract_table_names(src_dir / "tables.c", "race_info")
    )
    if name == "SangbandTk":
        v_classes = ["Adventurer"]
    else:
        v_classes = (
            extract_edit_names(v_edit / "p_class.txt")
            or extract_table_names(src_dir / "tables.c", "class_info")
            or extract_table_names(src_dir / "tables.c", "template_info")
        )
    v_macro = re.sub(r"[^A-Z0-9]", "", name.upper())
    if v_macro.startswith("ANGBANDTK"):
        v_macro = "ANGBANDTK"
    elif v_macro.startswith("ZANGBANDTK"):
        v_macro = "ZANGBANDTK"
    v_base = "ZANGBANDTK" if re.search(r"\bZANGBANDTK\b", cmake_txt) else (
        "KANGBANDTK" if re.search(r"\bKANGBANDTK\b", cmake_txt) else (
            "OANGBANDTK" if re.search(r"\bOANGBANDTK\b", cmake_txt) else "ANGBANDTK"
        )
    )
    if v_races or v_classes:
        birth_warnings = check_birth_msgs(v_races, v_classes, v_base, v_macro)

    print(f"Hooks wired: {passed}/{len(HOOK_CHECKS)}")
    if missing:
        print("\nMISSING HOOKS:")
        for cat, fname, desc, pat in missing:
            print(f"  [MISS] {cat:16s} {fname:12s} - {desc} (pattern: {pat})")
    else:
        print("All required TNB hooks are present!")

    if assign_warnings:
        print("\nOUT-OF-RANGE CONFIG INDICES:")
        for w in assign_warnings:
            print(f"  [WARN] {w}")
    elif (ROOT / "variant" / name / "tk" / "config").exists():
        print("All tk/config/*-assign and feature indices are within defines.h bounds.")

    if not birth_warnings and (v_races or v_classes):
        print(f"All birth descriptions present in tk/msgs/birth/en.msg ({len(v_races)} races, {len(v_classes)} classes).")

    # Tileset index-drift audit (dg32-assign)
    tile_stats = audit_tiles(name, quiet=True)
    tile_issues = 0
    if tile_stats:
        for grp in ("feature", "monster", "object"):
            st = tile_stats[grp]
            tile_issues += st["drifted"] + st["stale_base"] + st["out_of_range"]
        if tile_issues:
            print("\nTILESET DRIFT WARNINGS (dg32-assign):")
            for grp in ("feature", "monster", "object"):
                st = tile_stats[grp]
                if st["drifted"] or st["stale_base"] or st["out_of_range"]:
                    print(
                        f"  [WARN] {grp:8s}: drifted={st['drifted']}, "
                        f"stale_base={st['stale_base']}, out_of_range={st['out_of_range']}, "
                        f"unassigned={st['unassigned']}"
                    )
        else:
            print("Tileset dg32-assign has 0 index-drift / out-of-range issues.")

    return 1 if (missing or assign_warnings or birth_warnings) else 0


CANONICAL_DONORS = [
    "AngbandTk-2.9.3",
    "ZAngbandTk-2.6.2",
    "ZAngbandTk-2.4.0",
    "KAngbandTk",
    "OAngbandTk",
    "CthAngbandTk",
]

EDIT_FILE_CANDIDATES = {
    "feature": ("terrain.txt", "f_info.txt"),
    "object": ("object.txt", "k_info.txt"),
    "monster": ("monster.txt", "r_info.txt"),
}

# Standard Angband/ZAngband flavored tvals that use runtime flavor assignment
# unless the object is an insta-artifact (or has an explicit donor icon).
FLAVORED_OBJ_CHARS = {"!", "?", "=", '"', "-", "_", ",", "~"}


def _norm_name(name: str, group: str) -> str:
    s = name.strip().lower()
    if group == "object":
        s = re.sub(r"^&\s+", "", s)
        s = s.replace("~", "")
    s = s.replace("^", "")
    s = re.sub(r"['\"`]", "", s)
    s = re.sub(r"[-_/]+", " ", s)
    s = re.sub(r"\s+", " ", s).strip()
    return s


def _find_edit_file(vdir: Path, group: str):
    ed = vdir / "lib" / "edit"
    if not ed.exists():
        return None
    low = {p.name.lower(): p for p in ed.iterdir() if p.is_file()}
    for cand in EDIT_FILE_CANDIDATES[group]:
        if cand in low:
            return low[cand]
    return None


def parse_edit_records(vdir: Path, group: str) -> dict:
    """Return {idx: {'name', 'norm', 'g': (char, color), 'tval': int|None, 'insta_art': bool}}."""
    path = _find_edit_file(vdir, group)
    items = {}
    if not path:
        return items
    cur = None
    auto_idx = -1
    for line in read_text(path).splitlines():
        if line.startswith("N:"):
            parts = line.split(":", 2)
            if len(parts) >= 3 and parts[1].strip().isdigit():
                cur = int(parts[1].strip())
                raw_name = parts[2].strip()
                auto_idx = cur
            else:
                auto_idx += 1
                cur = auto_idx
                raw_name = line.split(":", 1)[1].strip()
            items[cur] = {
                "name": raw_name,
                "norm": _norm_name(raw_name, group),
                "g": None,
                "tval": None,
                "insta_art": False,
            }
        elif cur is not None and line.startswith("G:"):
            if len(line) >= 5 and line[3] == ":":
                items[cur]["g"] = (line[2], line[4:].strip())
            else:
                parts = line.split(":")
                if len(parts) >= 3:
                    items[cur]["g"] = (parts[1], parts[2].strip())
        elif cur is not None and line.startswith("I:"):
            parts = line.split(":")
            if len(parts) >= 2 and parts[1].strip().isdigit():
                items[cur]["tval"] = int(parts[1].strip())
        elif cur is not None and line.startswith("F:"):
            if "INSTA_ART" in line:
                items[cur]["insta_art"] = True
    return items


def parse_assign_file(path: Path) -> dict:
    """Parse an OmnibandTk *-assign file into structured sections."""
    assign_types = []
    types = []
    groups = {}
    group_order = []
    cur_group = None
    last_member = None
    header_comments = []

    for line in read_text(path).splitlines():
        s = line.strip()
        if not s:
            continue
        if s.startswith("#") and not assign_types and not types and cur_group is None:
            header_comments.append(line)
            continue
        toks = s.split()
        kw = toks[0]
        if kw == "Assign" and len(toks) >= 2:
            assign_types.append(toks[1])
        elif kw == "Type" and len(toks) >= 2:
            types.append(toks[1])
        elif kw == "Group" and len(toks) >= 2:
            cur_group = toks[1]
            if cur_group not in groups:
                groups[cur_group] = {"ones": {}, "feats": {}, "effects": []}
                group_order.append(cur_group)
            last_member = None
        elif kw == "One" and cur_group is not None and len(toks) >= 4:
            member = int(toks[1])
            at_idx = int(toks[2])
            at_name = assign_types[at_idx] if at_idx < len(assign_types) else "icon"
            if at_name == "icon" and len(toks) >= 5:
                t_idx = int(toks[3])
                t_name = types[t_idx] if t_idx < len(types) else "default"
                i_idx = int(toks[4])
                groups[cur_group]["ones"][member] = ("icon", t_name, i_idx)
            else:
                groups[cur_group]["ones"][member] = (at_name, int(toks[3]), None)
            last_member = member
        elif kw == "Feat" and cur_group == "feature" and last_member is not None and len(toks) >= 3:
            groups[cur_group]["feats"][last_member] = (toks[1], int(toks[2]))
        elif kw == "Effect" and cur_group is not None:
            groups[cur_group]["effects"].append(s)

    return {
        "comments": header_comments or ["# Automatically generated. Do not edit."],
        "assign_types": assign_types,
        "types": types,
        "group_order": group_order,
        "groups": groups,
    }


def detect_base_donor(name: str) -> str:
    """Detect which canonical donor a variant's config/engine is closest to."""
    if name in CANONICAL_DONORS:
        return name
    cmake = ROOT / "variant" / name / "CMakeLists.txt"
    txt = read_text(cmake) if cmake.exists() else ""
    if re.search(r"\bZANGBAND_262\b", txt):
        return "ZAngbandTk-2.6.2"
    if re.search(r"\bZANGBANDTK\b", txt):
        return "ZAngbandTk-2.4.0"
    if re.search(r"\bKANGBANDTK\b", txt):
        return "KAngbandTk"
    if re.search(r"\bOANGBANDTK\b", txt):
        return "OAngbandTk"
    return "AngbandTk-2.9.3"


def _build_donor_atlas(assign_fname: str, base_donor: str) -> dict:
    """Build multi-donor lookup tables for a given *-assign filename."""
    from collections import Counter

    order = [base_donor] + [d for d in CANONICAL_DONORS if d != base_donor]
    atlas = {
        "base": base_donor,
        "by_name": {"feature": {}, "monster": {}, "object": {}},
        "by_gc": {"feature": {}, "monster": {}, "object": {}},
        "by_char": {"feature": {}, "monster": {}, "object": {}},
        "by_tval": {},
        "valid_for_name": {"feature": {}, "monster": {}, "object": {}},
        "base_ones": {"feature": {}, "monster": {}, "object": {}},
        "base_edits": {"feature": {}, "monster": {}, "object": {}},
    }

    gc_votes = {"feature": {}, "monster": {}, "object": {}}
    ch_votes = {"feature": {}, "monster": {}, "object": {}}
    tv_votes = {}

    for donor in order:
        vdir = ROOT / "variant" / donor
        apath = vdir / "tk" / "config" / assign_fname
        if not apath.exists():
            continue
        parsed = parse_assign_file(apath)
        for grp in ("feature", "monster", "object"):
            if grp not in parsed["groups"]:
                continue
            edits = parse_edit_records(vdir, grp)
            ones = parsed["groups"][grp]["ones"]
            feats = parsed["groups"][grp]["feats"]
            if donor == base_donor:
                atlas["base_ones"][grp] = ones
                atlas["base_edits"][grp] = edits
            for idx, entry in ones.items():
                rec = edits.get(idx)
                if not rec or not rec["norm"]:
                    continue
                at_name, t_or_id, i_idx = entry
                feat_meta = feats.get(idx)
                # Record valid assignments per canonical name (for drift auditing)
                atlas["valid_for_name"][grp].setdefault(rec["norm"], set()).add(entry)
                # For remapping: only allow alternate/sprite from the SAME base donor
                if at_name != "icon" and donor != base_donor:
                    continue
                # Store list in donor priority order
                atlas["by_name"][grp].setdefault(rec["norm"], []).append(
                    (donor, entry, feat_meta, idx)
                )
                # For fallback symbol/tval tables, only vote with icon entries
                if at_name == "icon":
                    # Normalize feat_meta background: True if bg == idx (self), else False (floor)
                    f_norm = None
                    if feat_meta is not None:
                        f_norm = (feat_meta[0], feat_meta[1] == idx)
                    vote_key = (entry, f_norm)
                    weight = 3 if donor == base_donor else 1
                    if rec["g"]:
                        gc_votes[grp].setdefault(rec["g"], Counter())[vote_key] += weight
                        ch_votes[grp].setdefault(rec["g"][0], Counter())[vote_key] += weight
                    if grp == "object" and rec["tval"] is not None:
                        tv_votes.setdefault(rec["tval"], Counter())[vote_key] += weight

    for grp in ("feature", "monster", "object"):
        for k, cnt in gc_votes[grp].items():
            atlas["by_gc"][grp][k] = [item for item, _ in cnt.most_common()]
        for k, cnt in ch_votes[grp].items():
            atlas["by_char"][grp][k] = [item for item, _ in cnt.most_common()]
    for tv, cnt in tv_votes.items():
        atlas["by_tval"][tv] = [item for item, _ in cnt.most_common()]

    return atlas


def audit_tiles(name: str, quiet: bool = False) -> dict:
    """Audit dg32-assign against edit files and canonical donor atlas."""
    vdir = ROOT / "variant" / name
    apath = vdir / "tk" / "config" / "dg32-assign"
    if not apath.exists():
        if not quiet:
            print(f"ERROR: {apath} not found", file=sys.stderr)
        return {}

    base = detect_base_donor(name)
    atlas = _build_donor_atlas("dg32-assign", base)
    parsed = parse_assign_file(apath)
    is_canonical = name in CANONICAL_DONORS

    stats = {}
    for grp in ("feature", "monster", "object"):
        edits = parse_edit_records(vdir, grp)
        ones = parsed["groups"].get(grp, {}).get("ones", {})
        base_ones = atlas["base_ones"][grp]
        base_edits = atlas["base_edits"][grp]
        valid_map = atlas["valid_for_name"][grp]

        st = {
            "total_edit": len([i for i in edits if i > 0]),
            "assigned": len(ones),
            "exact": 0,
            "drifted": 0,
            "stale_base": 0,
            "custom_ok": 0,
            "unassigned": 0,
            "out_of_range": 0,
            "drifted_examples": [],
        }

        for idx, entry in ones.items():
            if idx not in edits:
                st["out_of_range"] += 1
                continue
            rec = edits[idx]
            norm = rec["norm"]
            if norm in valid_map:
                if entry in valid_map[norm]:
                    st["exact"] += 1
                else:
                    st["drifted"] += 1
                    if len(st["drifted_examples"]) < 5:
                        bname = base_edits.get(idx, {}).get("name", "?")
                        st["drifted_examples"].append(f"#{idx} '{rec['name']}' (base was '{bname}')")
            else:
                # Variant-original entity name not in any canonical donor
                if (not is_canonical) and idx in base_ones and base_ones[idx] == entry:
                    bname = base_edits.get(idx, {}).get("name", "?")
                    # If symbol+color actually match base entity, it's not really wrong; otherwise stale collision!
                    bg = base_edits.get(idx, {}).get("g")
                    if rec["g"] and bg and rec["g"] == bg:
                        st["custom_ok"] += 1
                    else:
                        st["stale_base"] += 1
                        if len(st["drifted_examples"]) < 5:
                            st["drifted_examples"].append(f"#{idx} '{rec['name']}' (stale base '{bname}')")
                else:
                    st["custom_ok"] += 1

        for idx, rec in edits.items():
            if idx <= 0 or not rec["name"]:
                continue
            if idx in ones:
                continue
            if grp == "object" and rec["g"] and rec["g"][0] in FLAVORED_OBJ_CHARS and not rec["insta_art"]:
                continue
            st["unassigned"] += 1

        stats[grp] = st

    if not quiet:
        print(f"=== TILESET AUDIT: {name} (base={base}) ===")
        for grp in ("feature", "monster", "object"):
            st = stats[grp]
            print(
                f"  {grp:8s}: edit={st['total_edit']:4d}  assigned={st['assigned']:4d}  "
                f"exact={st['exact']:4d}  custom={st['custom_ok']:4d}  "
                f"DRIFTED={st['drifted']:4d}  STALE={st['stale_base']:4d}  "
                f"unassigned={st['unassigned']:4d}  oor={st['out_of_range']:3d}"
            )
            if st["drifted_examples"]:
                print(f"            e.g.: {'; '.join(st['drifted_examples'][:3])}")
    return stats


def _pick_valid_entry(candidates, target_types_set):
    for item in candidates:
        entry = item[0] if isinstance(item, tuple) and len(item) == 2 else item[1]
        at_name, t_or_id, i_idx = entry
        if at_name != "icon" or t_or_id in target_types_set:
            return item
    return None


def _stem_match(norm: str, rec_g, by_name_map: dict, target_types_set: set):
    """Try conservative name-stem / suffix match when exact name isn't in atlas."""
    words = [w for w in norm.split() if w not in ("the", "a", "an", "of", "in", "on", "to", "and")]
    if not words:
        return None
    # Try dropping leading articles/adjectives (last 2 words, then last word)
    for k in (2, 1):
        if len(words) >= k:
            suffix = " ".join(words[-k:])
            if suffix in by_name_map:
                hit = _pick_valid_entry(by_name_map[suffix], target_types_set)
                if hit:
                    return hit
    return None


def remap_tiles(name: str, dry_run: bool = False) -> int:
    """Remap all *-assign files in variant/<name>/tk/config/ by entity name + symbol."""
    if name in CANONICAL_DONORS:
        print(f"Skipping canonical donor {name}.")
        return 0
    vdir = ROOT / "variant" / name
    cfg_dir = vdir / "tk" / "config"
    if not cfg_dir.exists():
        print(f"ERROR: {cfg_dir} not found", file=sys.stderr)
        return 1

    base = detect_base_donor(name)
    edits_by_grp = {g: parse_edit_records(vdir, g) for g in ("feature", "monster", "object")}
    # Find target open-floor feature index (usually 1)
    floor_idx = 1
    for idx, rec in sorted(edits_by_grp["feature"].items()):
        if "open floor" in rec["norm"]:
            floor_idx = idx
            break

    assign_files = sorted(cfg_dir.glob("*-assign"))
    print(f"=== REMAP TILESETS: {name} (base={base}, {len(assign_files)} files, floor_idx={floor_idx}) ===")

    for apath in assign_files:
        parsed = parse_assign_file(apath)
        atlas = _build_donor_atlas(apath.name, base)
        target_types = parsed["types"]
        target_types_set = set(target_types)
        type_to_idx = {t: i for i, t in enumerate(target_types)}
        assign_to_idx = {a: i for i, a in enumerate(parsed["assign_types"])}

        is_ascii_hybrid = len(parsed["groups"].get("monster", {}).get("ones", {})) <= 20
        summary_parts = []
        new_lines = []
        new_lines.extend(parsed["comments"])
        new_lines.append("")
        for a in parsed["assign_types"]:
            new_lines.append(f"Assign {a}")
        new_lines.append("")
        for t in target_types:
            new_lines.append(f"Type {t}")

        for grp in parsed["group_order"]:
            new_lines.append("")
            new_lines.append(f"Group {grp}")
            gdata = parsed["groups"][grp]
            if grp not in ("feature", "monster", "object"):
                for eff in gdata["effects"]:
                    new_lines.append(eff)
                continue

            edits = edits_by_grp[grp]
            if is_ascii_hybrid and grp == "object":
                continue
            if is_ascii_hybrid and grp == "monster":
                # Only keep exact-name matches for the small special-monster set
                kept = 0
                for idx in sorted(edits):
                    if idx <= 0:
                        continue
                    rec = edits[idx]
                    cands = atlas["by_name"][grp].get(rec["norm"])
                    if cands:
                        hit = _pick_valid_entry(cands, target_types_set)
                        if hit:
                            _, entry, _, _ = hit
                            at_name, t_or_id, i_idx = entry
                            at_i = assign_to_idx.get(at_name, 2)
                            if at_name == "icon":
                                new_lines.append(f"One {idx} {at_i} {type_to_idx[t_or_id]} {i_idx}")
                            else:
                                new_lines.append(f"One {idx} {at_i} {t_or_id}")
                            kept += 1
                summary_parts.append(f"monster={kept}(ascii)")
                continue

            c_exact = c_stem = c_gc = c_ch = c_tv = 0
            for idx in sorted(edits):
                if idx <= 0:
                    continue
                rec = edits[idx]
                if not rec["name"]:
                    continue
                # Skip flavored non-insta-art objects unless they have an exact canonical icon
                is_flavored_obj = (
                    grp == "object"
                    and rec["g"] is not None
                    and rec["g"][0] in FLAVORED_OBJ_CHARS
                    and not rec["insta_art"]
                )

                chosen_entry = None
                chosen_feat = None  # (light, bg_is_self)

                # Tier 1: exact normalized name
                cands = atlas["by_name"][grp].get(rec["norm"])
                if cands:
                    hit = _pick_valid_entry(cands, target_types_set)
                    if hit:
                        _, chosen_entry, fmeta, orig_idx = hit
                        if fmeta is not None:
                            chosen_feat = (fmeta[0], fmeta[1] == orig_idx)
                        c_exact += 1

                if is_flavored_obj and chosen_entry is None:
                    continue

                # Tier 2: stem/suffix name match (for features & objects, or monsters with matching char)
                if chosen_entry is None and grp in ("feature", "object"):
                    hit = _stem_match(rec["norm"], rec["g"], atlas["by_name"][grp], target_types_set)
                    if hit:
                        _, chosen_entry, fmeta, orig_idx = hit
                        if fmeta is not None:
                            chosen_feat = (fmeta[0], fmeta[1] == orig_idx)
                        c_stem += 1

                # Tier 3: exact G:<char>:<color>
                if chosen_entry is None and rec["g"] is not None:
                    cands = atlas["by_gc"][grp].get(rec["g"])
                    if cands:
                        hit = _pick_valid_entry(cands, target_types_set)
                        if hit:
                            chosen_entry, chosen_feat = hit
                            c_gc += 1

                # Tier 4: G:<char> or object I:<tval>
                if chosen_entry is None and grp == "object" and rec["tval"] is not None:
                    cands = atlas["by_tval"].get(rec["tval"])
                    if cands:
                        hit = _pick_valid_entry(cands, target_types_set)
                        if hit:
                            chosen_entry, chosen_feat = hit
                            c_tv += 1

                if chosen_entry is None and rec["g"] is not None:
                    cands = atlas["by_char"][grp].get(rec["g"][0])
                    if cands:
                        hit = _pick_valid_entry(cands, target_types_set)
                        if hit:
                            chosen_entry, chosen_feat = hit
                            c_ch += 1

                if chosen_entry is None:
                    continue

                at_name, t_or_id, i_idx = chosen_entry
                at_i = assign_to_idx.get(at_name, 2)
                if at_name == "icon":
                    new_lines.append(f"One {idx} {at_i} {type_to_idx[t_or_id]} {i_idx}")
                else:
                    new_lines.append(f"One {idx} {at_i} {t_or_id}")

                if grp == "feature":
                    if chosen_feat is not None:
                        light, bg_is_self = chosen_feat
                        bg = idx if bg_is_self else floor_idx
                    else:
                        light, bg = "none", floor_idx
                    new_lines.append(f"Feat {light} {bg}")

            summary_parts.append(
                f"{grp}={c_exact + c_stem + c_gc + c_ch + c_tv}"
                f"(ex:{c_exact},st:{c_stem},gc:{c_gc},ch:{c_ch},tv:{c_tv})"
            )

        print(f"  {apath.name:20s}: {' | '.join(summary_parts)}")
        if not dry_run:
            apath.write_text("\n".join(new_lines) + "\n", encoding="latin-1")

    return 0


def _all_variants() -> list:
    return sorted(
        p.name for p in (ROOT / "variant").iterdir()
        if p.is_dir() and (p / "CMakeLists.txt").exists()
    )


def main():
    ap = argparse.ArgumentParser(description="Scaffold and analyze a new OmnibandTk variant.")
    ap.add_argument("--name", help="Target variant folder name, e.g. EyAngbandTk")
    ap.add_argument("--all", action="store_true", help="Run audit/remap across all variants")
    ap.add_argument("--ref", help="Reference source directory, e.g. reference/eyangband-0.5.2")
    ap.add_argument("--base", default="AngbandTk-2.9.3", help="Base variant template (AngbandTk-2.9.3 or ZAngbandTk-2.6.2)")
    ap.add_argument("--version", help="Version string for version.txt, e.g. 0.5.2r1")
    ap.add_argument("--macro", help="Compile macro (default: uppercase of --name, e.g. EYANGBANDTK)")
    ap.add_argument("--analyze-only", action="store_true", help="Print porting report without creating files")
    ap.add_argument("--audit-hooks", action="store_true", help="Audit an existing variant for missing TNB hooks and out-of-range config indices")
    ap.add_argument("--audit-tiles", action="store_true", help="Audit *-assign tilesets for index drift against edit files")
    ap.add_argument("--remap-tiles", action="store_true", help="Remap *-assign tilesets using canonical donor name + symbol matching")
    ap.add_argument("--dry-run", action="store_true", help="Preview --remap-tiles without writing files")
    args = ap.parse_args()

    if args.audit_tiles:
        targets = _all_variants() if args.all else ([args.name] if args.name else [])
        if not targets:
            ap.error("--audit-tiles requires --name or --all")
        for t in targets:
            audit_tiles(t)
        sys.exit(0)

    if args.remap_tiles:
        targets = _all_variants() if args.all else ([args.name] if args.name else [])
        if not targets:
            ap.error("--remap-tiles requires --name or --all")
        rc = 0
        for t in targets:
            rc |= remap_tiles(t, dry_run=args.dry_run)
        sys.exit(rc)

    if args.audit_hooks:
        targets = _all_variants() if args.all else ([args.name] if args.name else [])
        if not targets:
            ap.error("--audit-hooks requires --name or --all")
        rc = 0
        for t in targets:
            rc |= audit_hooks(t)
        sys.exit(rc)

    if not args.name or not args.ref or not args.version:
        ap.error("--name, --ref, and --version are required unless --audit-hooks/--audit-tiles/--remap-tiles is set")

    ref_dir = (ROOT / args.ref).resolve()
    if not (ref_dir / "src").exists():
        print(f"ERROR: {ref_dir / 'src'} not found", file=sys.stderr)
        sys.exit(1)

    macro = args.macro or re.sub(r"[^A-Z0-9]", "", args.name.upper())
    if not args.analyze_only:
        scaffold_variant(args.name, ref_dir, args.base, args.version, macro)
    print_report(args.name, ref_dir, args.base, args.version, macro)


if __name__ == "__main__":
    main()
