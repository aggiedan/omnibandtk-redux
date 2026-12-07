# OmnibandTk Redux

A preservation and modernization project reviving **Tim Baker's OmnibandTk** multi-variant Tcl/Tk graphical frontend for classic Angband roguelikes on modern Windows (and eventually Linux/macOS) systems.

## Current Status (Beta — Phase 1: 32-Bit Multi-Variant Baseline)

* **Build System:** Replaced the legacy 2001 `Jam`/`JamTk` build with a reproducible GNU `Makefile` and `build.cmd` wrapper targeting 32-bit MSYS2 MinGW-w64 (`i686`).
* **All 4 Variants Launch & Play:**
  * **AngbandTk 2.9.2r2** (`angband.dll` + optional `borg.dll` APWBorg)
  * **ZAngbandTk 2.4.0r5** (`angband.dll` + Tim Baker's Oct 2001 `commontk` patches)
  * **KAngbandTk** (`angband.dll` + quests and arena)
  * **OAngbandTk** (`angband.dll` + OAngband combat and specialties)
* **Verified Features:**
  * Boots natively on Windows 11 with 16x16 tiles, isometric/canvas widgets, and persistent window layouts.
  * Full character lifecycle: creation, dungeon exploration, tombstone screen, zipped character record dumps (`TclZip`), and Hall of Fame.
  * DirectSound audio (`sound-directsound.dll`) works consistently in **AngbandTk** and **ZAngbandTk** (full cross-variant audio unification is slated for Phase 2 via `SDL2_mixer`).

See [`PROJECT_PLAN.md`](PROJECT_PLAN.md) for the full roadmap—next up is unifying the Tcl/Tk frontend onto **Tcl/Tk 8.6** and migrating audio to **SDL2 / SDL2_mixer**, followed by 64-bit native builds and incremental Angband engine updates.

---

## Building on Windows (MSYS2 MinGW32)

### Prerequisites
1. **MSYS2** installed at `C:\msys64` with the **32-bit MinGW-w64 (`mingw32`)** toolchain (`mingw-w64-i686-gcc`, `make`).
2. Local source/runtime trees for `tcl8.3.3`, `tk8.3.3`, and `TclTk-8.3.3` in the repository root.

### Build & Run
From PowerShell in the repository root:

```powershell
# Build core launcher, shared DLLs, and AngbandTk into ./dist/OmnibandTk
.\build.cmd dist

# Build and stage additional variants into ./dist/OmnibandTk/variant/
.\build.cmd zang
.\build.cmd kang
.\build.cmd oang

# Launch OmnibandTk
cd .\dist\OmnibandTk
.\angband.exe
```

---

## Credits & License

* **Original OmnibandTk / AngbandTk / ZAngbandTk / KAngbandTk / OAngbandTk Tk Architecture:** Tim Baker (1997–2002)
* **Upstream Game Engines:** Robert A. Koeneke, James E. Wilson, Ben Harrison (Angband); Topi Ylinen, Robert Ruehlmann, and the ZAngband team (ZAngband); Ken Wigle (KAngband); Leon Marrick and Bahman Rabii (OAngband)
* **License:** See [`LICENSE.md`](LICENSE.md) for complete licensing and third-party asset attributions.

---

## Development & AI Assistance

This repository is maintained by a human developer with AI assistance (Google Gemini / local LLMs) used for build-system modernization (`Jam` to GNU `Makefile`), legacy C/Tcl compatibility debugging, and documentation. All builds, gameplay behavior, and architectural decisions are verified and tested by the maintainer.
