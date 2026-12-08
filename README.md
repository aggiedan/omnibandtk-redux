# OmnibandTk Redux

A preservation and modernization project reviving **Tim Baker's OmnibandTk** multi-variant Tcl/Tk graphical frontend—built upon the archived **angbandplus-omnibandtk** distribution—for modern Windows (and eventually Linux/macOS) systems.

## Current Status (Beta — Phase 1: Tcl/Tk 8.5.7 Multi-Variant Baseline)

* **Unified Base:** Built on the unified **Tcl/Tk 8.5.7** codebase from `angbandplus-omnibandtk`, eliminating the split Tcl 8.3.3/8.5.7 shims from earlier experiments.
* **Build System:** Uses **CMake** (`CMakeLists.txt`) with out-of-source builds (`build-out/`) and staging (`install-out/`).
* **All 4 Variants Launch & Play:**
  * **AngbandTk** (`angband.dll` + optional `borg.dll` APWBorg)
  * **ZAngbandTk** (`angband.dll`)
  * **KAngbandTk** (`angband.dll` + quests and arena)
  * **OAngbandTk** (`angband.dll` + OAngband combat and specialties)
* **Verified Features:**
  * Boots natively on Windows 11 with 16x16/32x32 tiles, isometric/canvas widgets, and persistent window layouts.
  * Full character lifecycle: creation, dungeon exploration, tombstone screen, zipped character record dumps (`TclZip`), and Hall of Fame.

See [`PROJECT_PLAN.md`](PROJECT_PLAN.md) for the full roadmap—next up is migrating the runtime to **Tcl/Tk 8.6.18** and unifying audio with **SDL2 / SDL2_mixer**, followed by 64-bit native builds and incremental Angband engine updates.

---

## Building on Windows

### Prerequisites
1. **CMake** (3.15 or newer) and a C/C++ compiler toolchain (e.g., MSYS2 MinGW-w64 or MSVC).
2. Local **Tcl/Tk 8.5.7** headers and libraries configured in `deps/` (or passed via CMake prefix variables).

### Build & Run
From PowerShell in the repository root:

```powershell
# Configure and build into ./build-out
cmake -S . -B build-out
cmake --build build-out --config Release

# Stage the runnable distribution into ./install-out
cmake --install build-out --prefix install-out

# Launch OmnibandTk
cd .\install-out
.\angband.exe
```

---

## Credits & License

* **Original OmnibandTk / AngbandTk / ZAngbandTk / KAngbandTk / OAngbandTk Tk Architecture:** Tim Baker (1997–2002)
* **Upstream Archive & Tcl 8.5.7 Port:** `angbandplus-omnibandtk` contributors
* **Upstream Game Engines:** Robert A. Koeneke, James E. Wilson, Ben Harrison (Angband); Topi Ylinen, Robert Ruehlmann, and the ZAngband team (ZAngband); Ken Wigle (KAngband); Leon Marrick and Bahman Rabii (OAngband)
* **License:** See [`LICENSE.md`](LICENSE.md) for complete licensing and third-party asset attributions.

---

## Development & AI Assistance

This repository is maintained by a human developer with AI assistance (Google Gemini / local LLMs via Antigravity IDE) used for build-system modernization, legacy C/Tcl compatibility debugging, and documentation. All builds, gameplay behavior, and architectural decisions are verified and tested by the maintainer.
