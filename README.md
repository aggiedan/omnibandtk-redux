# OmnibandTk Redux

A preservation and modernization project reviving **Tim Baker's OmnibandTk** multi-variant Tcl/Tk graphical frontend for classic Angband roguelikes on modern 64-bit Windows and Linux systems.

## Current Status (Phase 1: 32-Bit Baseline)

* **Build System:** Replaced the legacy 2001 `Jam`/`JamTk` build with a reproducible GNU `Makefile` and `build.cmd` wrapper targeting 32-bit MSYS2 MinGW-w64 (`i686`).
* **Working Variants:**
  * **AngbandTk 2.9.2r2** (`angband.dll` + optional `borg.dll` APWBorg)
  * **ZAngbandTk 2.4.0r5** (`angband.dll` + Tim Baker's Oct 2001 `commontk` patches)
* **Verified Features:** Boots natively on Windows 11 with 16x16 tiles, isometric/canvas widgets, persistent window layouts, and DirectSound audio (`sound-directsound.dll`).

See [`PROJECT_PLAN.md`](PROJECT_PLAN.md) for the full roadmap (adding `KAngbandTk` and `OAngbandTk`, migrating to CMake, porting to 64-bit, upgrading Tcl/Tk 8.3.3 to modern Tcl/Tk, and replacing legacy DirectSound/GDI backends).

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

# Build and stage ZAngbandTk into ./dist/OmnibandTk/variant/ZAngbandTk
.\build.cmd zang

# Launch OmnibandTk
cd .\dist\OmnibandTk
.\angband.exe
```

---

## Credits & License

* **Original OmnibandTk / AngbandTk / ZAngbandTk Architecture:** Tim Baker (1997–2001)
* **Upstream Game Engines:** Robert A. Koeneke, James E. Wilson, Ben Harrison (Angband); Topi Ylinen, Robert Ruehlmann, and the ZAngband team (ZAngband)
* **License:** See [`LICENSE.md`](LICENSE.md) for complete licensing and third-party asset attributions.
