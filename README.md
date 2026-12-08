# OmnibandTk Redux

A preservation and modernization project reviving **Tim Baker's OmnibandTk** multi-variant Tcl/Tk graphical frontend—built upon the archived **angbandplus-omnibandtk** distribution—for modern Windows (and eventually Linux/macOS) systems.

## Current Status (Beta — Phase 2a: Tcl/Tk 8.6.18 + zlib 1.4)

* **Modernized Tcl/Tk 8.6.18 Runtime:** Migrated from Tcl/Tk 8.5.7 to **Tcl/Tk 8.6.18** and **zlib 1.4**, including `CONST86`/Stubs C compatibility, `msgcat` 1.6 support, and a pure-Tcl 8.6 `TclZip` implementation using built-in `zlib` (removing the legacy `tclzip.dll` binary dependency).
* **Automated Build System:** Uses **CMake** (`CMakeLists.txt` + `CMakePresets.json`) with out-of-source builds (`build-out/`) and automatic runtime staging (`install-out/`).
* **All 4 Variants Launch & Play:**
  * **AngbandTk** (`angband.dll` + optional `borg.dll` APWBorg)
  * **ZAngbandTk** (`angband.dll`)
  * **KAngbandTk** (`angband.dll` + quests and arena)
  * **OAngbandTk** (`angband.dll` + OAngband combat and specialties)
* **Verified Features:**
  * Boots natively on Windows 11 with 16x16/32x32 tiles, isometric/canvas widgets, HTML help (`Tkhtml 3.0`), tree lists (`TkTreeCtrl 2.2.9`), and persistent window layouts.
  * Full character lifecycle: creation, dungeon exploration, tombstone screen, zipped character record dumps (`TclZip`), and Hall of Fame.

See [`PROJECT_PLAN.md`](PROJECT_PLAN.md) for the full roadmap—next up is unifying audio with **SDL2 / SDL2_mixer** (`v0.2.0-beta`), followed by 64-bit native builds and incremental Angband engine updates.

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

You can also launch a specific variant directly: `.\angband.exe -variant AngbandTk` (or `KAngbandTk`, `OAngbandTk`, `ZAngbandTk`).

> **Rebuilding third-party dependencies (`deps/`):** Pre-built 32-bit dependencies (`Tcl/Tk 8.6.18`, `zlib 1.4`, `TkTreeCtrl 2.2.9`, `Tkhtml 3.0`, and `BASS 2.4`) are already included under `deps/`. If you ever need to rebuild them from scratch, run `./scripts/build-deps-86-mingw32.sh` from the **MSYS2 MINGW32** shell (requires `make`, `curl`, `unzip`, and `patch`).

---

## Credits & License

* **Original OmnibandTk / AngbandTk / ZAngbandTk / KAngbandTk / OAngbandTk Tk Architecture:** Tim Baker (1997–2002)
* **Upstream Archive & Tcl 8.5.7 Port:** `angbandplus-omnibandtk` contributors
* **Upstream Game Engines:** Robert A. Koeneke, James E. Wilson, Ben Harrison (Angband); Topi Ylinen, Robert Ruehlmann, and the ZAngband team (ZAngband); Ken Wigle (KAngband); Leon Marrick and Bahman Rabii (OAngband)
* **License:** See [`LICENSE.md`](LICENSE.md) for complete licensing and third-party asset attributions.

---

## Development & AI Assistance

This repository is maintained by a human developer with AI assistance (Google Gemini / local LLMs via Antigravity IDE) used for build-system modernization, legacy C/Tcl compatibility debugging, and documentation. All builds, gameplay behavior, and architectural decisions are verified and tested by the maintainer.
