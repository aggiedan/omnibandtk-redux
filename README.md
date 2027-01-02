# OmnibandTk Redux

A preservation and modernization project reviving **Tim Baker's OmnibandTk** multi-variant Tcl/Tk graphical frontend—built upon the archived **angbandplus-omnibandtk** distribution—for modern Windows (and eventually Linux/macOS) systems.

## Current Release: `v0.4.2-beta` (Phase 3 — 18 Playable Variants, 11 Playtested & Cross-Variant Hardening)

* **Modernized Tcl/Tk 8.6.18 Runtime:** Migrated from Tcl/Tk 8.5.7 to **Tcl/Tk 8.6.18** and **zlib 1.4**, including `CONST86`/Stubs C compatibility, `msgcat` 1.6 support, and a pure-Tcl 8.6 `TclZip` implementation using built-in `zlib` (removing the legacy `tclzip.dll` binary dependency).
* **Cross-Platform SDL3 Audio:** Integrated **SDL3 3.4.22** and **SDL3_mixer 3.2.6** (`sound-sdl3.dll` and `music-sdl3.dll`) with built-in WAV, MP3, OGG/Vorbis, FLAC, and MIDI decoding, replacing proprietary BASS completely.
* **Automated Build System:** Uses **CMake** (`CMakeLists.txt` + `CMakePresets.json`) with out-of-source builds (`build-out/`) and automatic runtime staging (`install-out/`).
* **All 18 Variants Launch & Play:**
  * **AngbandTk-2.8.3 2.8.3r3** (`angband.dll` + `ldl283` LDLBorg — classic side-by-side Vanilla Angband `2.8.3` checkpoint and 2.8.x drop-in baseline)
  * **AngbandTk-2.9.3 2.9.3r2** (`angband.dll` + optional `borg.dll`: classic `apw292` APWBorg and `ldl293` LDLBorg, forked from APWBorg by Dan Luera — side-by-side Vanilla Angband `2.9.3`)
  * **AnimebandTk 0.6.1r5** (`angband.dll` — Ernest Huang's anime-themed Angband `2.9.3` variant, archived via `AngbandPlus`)
  * **CthAngbandTk 4.1.0r5** (`angband.dll` — Dean Anderson's Lovecraftian skill-based variant with 27 skills, 13 templates, 4 arcane schools, shaman spirit UI/banners, and Skills progress-bar tab, archived via `AngbandPlus`)
  * **D11AngbandTk 1.1.0r3** (`angband.dll` — Stefan "Dunkelelf" Jurisch's Underdark-themed Angband `2.9.3` variant with Drow/Drider powers, attribute training, customizable Word of Recall depth, Quick Spells, and backpack storage artifact, archived via `AngbandPlus`)
  * **DiscbandTk 0.0.5r3** (`angband.dll` — Joel Kleitman's Discworld-themed Zangband `2.4.0` variant, archived via `lspace.org/games/discband/`)
  * **DrangbandTk 2.9.9r3** (`angband.dll` — Aaron Mandelbaum, Tom Morton, and Dr. Andrew White's dragon-themed Angband variant featuring 10 playable dragon races with breath weapons and 6 ring slots, Pixie/Yeek races, weapon skills, and monster mana, archived via `ArchiveRL` and `AngbandPlus`)
  * **EasybandTk 2.3.0r3** (`angband.dll` — Andres Zanzani's beginner-friendly Angband `2.9.2`-based variant featuring the `PowPlayer` and `Snip` races, auto-squelch, Blood of Life, and quick Identify/Cure commands)
  * **EyAngbandTk 0.5.2r3** (`angband.dll` — Eytan Zweig's revamped magic, traps, alchemy, and races Angband variant, archived via `AngbandPlus`)
  * **FrazbandTk 0.4.1r3** (`angband.dll` — Benjamin Mann's Zangband `2.6.2`-based variant featuring a native Tk New Magic system, Wizardry & Morphism realms, difficulty levels, improved monster AI/groups, and Sauron/Morgoth main quests, archived via `ArchiveRL`)
  * **GumbandTk 2.3.2r3** (`angband.dll` — Joseph W. Dixon & R. Dan Henry's classic Zangband-based variant featuring 23 races, 14 classes including Weaponmaster, Archer, and Beastmaster, 7 magic realms, 4 mutation sets, and psyche, archived via `AngbandPlus`)
  * **KAngbandTk 2.9.3r2** (`angband.dll` — updated to final Kangband `2.9.3r1` / Angband `2.9.3` codebase with all quests and arena)
  * **OAngbandTk 1.1.0r5** (`angband.dll` — updated to final Oangband `1.1.0` with refactored combat engine, item sets, specialties, and monster traps)
  * **PsiAngbandTk 1.3.0r3** (`angband.dll` — Aram Harrow, Matthias Kurzke, Jonathan Ellis, and Mawende's psionics-focused Angband `2.9.2` variant featuring the `Psionicist` class, Psionic Foci, monster trap kits, Bookstore, force walls, and metapsionics, archived via `ArchiveRL`)
  * **SangbandTk 1.0.2r3** (`angband.dll` — Leon Marrick's Skills Angband variant featuring classless 36-skill / 65-talent progression, 14 races including Giant, Ent, Drúedain, and Beorning, 4 magic realms, forging/alchemy/essence infusion, oaths, and quests, archived via `AngbandPlus`)
  * **SteambandTk 0.4.1r4** (`angband.dll` — Courtney Campbell's Victorian steampunk variant featuring 25 races including Automaton and Steam-Mecha, 9 classes, 225 skills, firearms, tonics, mechanisms, steamware, and wound points, archived via `AngbandPlus`)
  * **ZAngbandTk-2.4.0 2.4.0r8** (`angband.dll` — classic side-by-side Zangband `2.4.0` checkpoint)
  * **ZAngbandTk-2.6.2 2.6.2r5** (`angband.dll` — side-by-side Zangband `2.6.2` with fields engine, fractal scrolling wilderness, and native Squelch)
* **Verified Features:**
  * Boots natively on Windows 11 with 16x16/32x32 tiles, isometric/canvas widgets, HTML help (`Tkhtml 3.0`), tree lists (`TkTreeCtrl 2.2.9`), and persistent window layouts.
  * Full character lifecycle: creation, dungeon exploration, tombstone screen, zipped character record dumps (`TclZip`), and Hall of Fame.
  * **Dark-Themed Choose Variant Launcher:** Side-by-side variant picker with gameplay summaries, upstream release dates, lineage notes, and a playtested/untested filter (**11/18 variants 9/9 playtest verified**: `AngbandTk-2.8.3`, `AngbandTk-2.9.3`, `D11AngbandTk`, `DiscbandTk`, `EasybandTk`, `FrazbandTk`, `KAngbandTk`, `OAngbandTk`, `SteambandTk`, `ZAngbandTk-2.4.0`, and `ZAngbandTk-2.6.2`).
  * Modular **LDLBorg** (`borg.dll`) automation shipped on `AngbandTk-2.8.3` (`ldl283`) and `AngbandTk-2.9.3` (`apw292` APWBorg + `ldl293`), with development builds available across all 18 variants (`scripts/borg-evolve.ps1`, `scripts/borg-meta.ps1`).

See [`PROJECT_PLAN.md`](PROJECT_PLAN.md) for the full roadmap—currently in **Phase 3 (Variant Collection Expansion & Long-Term Playtesting)**, followed by Phase 4 (**Era-Selectable Angband Versions** vs. **64-bit native builds / Tcl 9 readiness**). See [`CHANGELOG.md`](CHANGELOG.md) for a full history of changes, [`docs/VARIANT_PORTING.md`](docs/VARIANT_PORTING.md) for upgrading existing variants or porting new ones, and [`docs/PORTING_WORKFLOW_REMINDERS.md`](docs/PORTING_WORKFLOW_REMINDERS.md) for the quick-start porting workflow.

---

## Building on Windows

Current builds target **32-bit Windows** using **CMake**, **Ninja**, and the **MSYS2 MINGW32** (`i686`) GCC toolchain. All dependency paths, compiler flags, and runtime staging rules are automated in `CMakeLists.txt` and `CMakePresets.json`.

### Prerequisites

1. Install [MSYS2](https://www.msys2.org/) (default path `C:\msys64`) and install the 32-bit toolchain packages from an MSYS2 terminal:
   ```bash
   pacman -S --needed --noconfirm mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja
   ```
2. **CMake** 3.21+ on your `PATH` (either MSYS2's `C:\msys64\mingw32\bin\cmake.exe` or standard Windows CMake).

### Build & Run

From **PowerShell** (or an MSYS2 MINGW32 terminal) in the repository root:

```powershell
# Configure, build, and stage the standalone distribution into ./install-out
cmake --preset mingw32
cmake --build --preset mingw32
cmake --install build-out

# Launch OmnibandTk
cd .\install-out
.\angband.exe
```

You can also launch a specific variant directly: `.\angband.exe -variant CthAngbandTk` (or `AngbandTk-2.8.3`, `AngbandTk-2.9.3`, `AnimebandTk`, `D11AngbandTk`, `DiscbandTk`, `DrangbandTk`, `EasybandTk`, `EyAngbandTk`, `FrazbandTk`, `GumbandTk`, `KAngbandTk`, `OAngbandTk`, `PsiAngbandTk`, `SangbandTk`, `SteambandTk`, `ZAngbandTk-2.4.0`, `ZAngbandTk-2.6.2`).

> **Rebuilding third-party dependencies (`deps/`):** Pre-built 32-bit dependencies (`Tcl/Tk 8.6.18`, `zlib 1.4`, `SDL3 3.4.22`, `SDL3_mixer 3.2.6`, `TkTreeCtrl 2.2.9`, and `Tkhtml 3.0`) are already included under `deps/`. If you ever need to rebuild the Tcl/Tk stack from scratch, run `./scripts/build-deps-86-mingw32.sh` from the **MSYS2 MINGW32** shell (requires `make`, `curl`, `unzip`, and `patch`).

---

## Runtime & Dependency Versions

| Component | Version | License |
| :--- | :--- | :--- |
| **Tcl / Tk** | 8.6.18 | Tcl/Tk License (BSD-style) |
| **zlib** | 1.4 | zlib License |
| **SDL3** | 3.4.22 | zlib License |
| **SDL3_mixer** | 3.2.6 | zlib License |
| **TkTreeCtrl** | 2.2.9 | Tcl/Tk License (BSD-style) |
| **Tkhtml** | 3.0 (`olebole/tkhtml3`) | BSD 3-Clause License |
| **TclZip** | 1.0 (pure-Tcl 8.6 `zlib`) | GPL-2.0 / MIT |

---

## Credits & License

* **OmnibandTk Redux Maintainer & Modernization:** Dan Luera (2026–2027)
* **Original OmnibandTk / AngbandTk / ZAngbandTk / KAngbandTk / OAngbandTk Tk Architecture:** Tim Baker (1997–2009)
* **Upstream Archive & Tcl 8.5.7 Port:** `angbandplus-omnibandtk` contributors
* **Upstream Game Engines:** Robert Alan Koeneke (Moria), James E. Wilson (Umoria), Alex Cutler, Andy Astrand, Sean Marsh, Geoff Hill, Charles Teague, Charles Swiger, Ben Harrison, and Robert Ruehlmann (Angband `2.9.3`); Ernest Huang and contributors including Tybwyn, Luc French, Sloppy, AdamH, and Kusunose Toru (Animeband `0.6.1`, via Nick McConnell's `AngbandPlus` archive); Dean Anderson, David Thornley, and contributors (Cthangband `4.1.0`, via Nick McConnell's `AngbandPlus` archive); Stefan "Dunkelelf" Jurisch (D11Angband `1.1.0`, via Nick McConnell's `AngbandPlus` archive); Joel Kleitman (Discband `0.0.5`, via `lspace.org/games/discband/`); Aaron Mandelbaum, Tom Morton, and Dr. Andrew White (DrAngband `2.9.9`, via `ArchiveRL` and Nick McConnell's `AngbandPlus` archive); Andres Zanzani and contributors (Easyband `2.3.0`); Aram Harrow, Matthias Kurzke, Jonathan Ellis, and Mawende (PsiAngband `1.3.0`, via `ArchiveRL`); Eytan Zweig (EyAngband `0.5.2`, via Nick McConnell's `AngbandPlus` archive); Benjamin Mann (Frazband `0.4.1`, via `ArchiveRL`); Joseph W. Dixon and R. Dan Henry (Gumband `2.3.2`, via Nick McConnell's `AngbandPlus` archive); Courtney Campbell (Steamband `0.4.1`, via Nick McConnell's `AngbandPlus` archive); Leon Marrick, Chris Petit, Michael Gorse, Julian Lighton, and Joshua Middendorf (Sangband `1.0.2`, via Nick McConnell's `AngbandPlus` archive); Topi Ylinen, Robert Ruehlmann, Steven Fuerst, and the ZAngband Development Team (Zangband `2.4.0` & `2.6.2`); Ken Wigle, Mark Howson, and John I'anson-Holton (Kangband `2.9.3r1`, via Nick McConnell's `AngbandPlus` archive); Leon Marrick, Bahman Rabii, and contributors including Christer J. Nyfalt (Oangband `1.1.0`, via `github.com/oangband/Oangband`); Andrew White (APWBorg); Dan Luera (LDLBorg, forked from APWBorg)
* **Third-Party Libraries:** Tcl/Tk Core Team; Jean-loup Gailly & Mark Adler (`zlib`); Sam Lantinga & the SDL Contributors (`SDL3`, `SDL3_mixer`); Tim Baker (`TkTreeCtrl`); Dan Kennedy & `olebole/tkhtml3` (`Tkhtml 3.0`)
* **License:** See [`LICENSE.md`](LICENSE.md) for complete licensing and third-party asset attributions.

---

## Development & AI Assistance

This repository is maintained by a human developer with AI assistance (Google Gemini / local LLMs via Antigravity IDE) used for build-system modernization, legacy C/Tcl compatibility debugging, and documentation. All builds, gameplay behavior, and architectural decisions are verified and tested by the maintainer.
