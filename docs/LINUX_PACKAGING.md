# Linux Porting & Packaging Research Notes

This document captures the technical requirements, codebase audit findings, and packaging strategy for bringing **OmnibandTk Redux** to Linux. It is intended as a ready-to-execute reference for Phase 4/5 so we don't need to re-audit the codebase later.

---

## 1. Do We Need to Target a Specific Distro?

**No** — not if we distribute via universal Linux formats (**Flatpak** and/or **AppImage**), which run across Ubuntu, Debian, Fedora, Arch, Mint, openSUSE, and SteamOS from a single build.

**Yes** — only if we build native distro packages (`.deb`, `.rpm`, Arch `PKGBUILD`, Gentoo `.ebuild`), each of which has its own recipe format, dependency naming, and unbundling policies.

### Recommended Distribution Strategy

OmnibandTk Redux has an unusual native dependency stack:
* **Tcl/Tk 8.6.18** (with internal/private source headers currently referenced by CMake)
* **TkTreeCtrl 2.2.9** (rarely packaged in modern distros)
* **Tkhtml 3.0 (`olebole/tkhtml3`)** (almost never packaged in modern distros)
* **SDL3 3.4.22 + SDL3_mixer 3.2.6** (still too new for many stable distro repositories)

Because bundling those dependencies avoids distro-by-distro breakage:

| Format | Distro-Specific? | Recommendation | Notes |
| :--- | :--- | :--- | :--- |
| **Flatpak** | No | **Primary target** | Reproducible build against Freedesktop SDK; bundles Tcl/Tk 8.6.18, TkTreeCtrl, Tkhtml 3.0, SDL3, and SDL3_mixer; publishable to **Flathub** for 1-click installs (including Steam Deck). |
| **AppImage** | No | **Secondary target** | Single downloadable file for GitHub Releases alongside the Windows `.zip`; no store review required. |
| **Native packages** (`.deb`, `.rpm`, AUR `PKGBUILD`, Gentoo `.ebuild`) | Yes | **Community / Optional** | Make CMake respect standard `CMAKE_INSTALL_PREFIX` and XDG paths so distro maintainers (or a simple AUR `PKGBUILD` / CPack config) can package it cleanly. Native repos usually forbid bundling `zlib`/`Tcl`/`SDL3`. |

---

## 2. What Already Exists for Linux in the Codebase

A surprising amount of Linux/X11 groundwork from Tim Baker's original OmnibandTk is already in the tree:

* **Dynamic library loader:** `src/misc/shlib.c` already has a `#ifdef PLATFORM_X11` implementation using `dlopen(f, RTLD_NOW | RTLD_GLOBAL)`.
* **Platform abstraction layers:** `src/common-dll/plat-dll.c`, `src/common/plat.c`, `src/common/main-tnb.c`, and `src/boot/main-boot.c` all contain `#ifdef PLATFORM_X11` code paths.
* **Cross-platform audio:** `src/sound/SDL3/sdl3-sound.c` and `src/music/SDL3/sdl3-music.c` use SDL3/SDL3_mixer (proprietary BASS is already gone).
* **Cross-platform ZIP archives:** `lib/TclZip/tclzip.tcl` is pure Tcl 8.6 using built-in `zlib` (no native `tclzip.dll`).
* **CMake Unix scaffolding:** Root `CMakeLists.txt` already detects `CMAKE_HOST_UNIX AND NOT CYGWIN`, finds `dlopen`, reads `tclConfig.sh`, sets `PLATFORM_X11`, and enables `CMAKE_BUILD_WITH_INSTALL_RPATH`.

---

## 3. Codebase & Build Prerequisites (Audit Findings)

Before creating any Linux package, the following codebase and build-system items must be resolved.

### 3.1. 64-Bit (`x86_64`) Support
* Current Windows builds target 32-bit `i686` (`mingw32`).
* Modern Linux distros and Flathub strongly expect **64-bit (`x86_64` / `aarch64`)** binaries (32-bit multilib toolchains and X11/SDL3 32-bit dev libraries are increasingly unsupported).
* Complete the 64-bit pointer-safety audit from `PROJECT_PLAN.md` (Phase 4 Track B: `ClientData` casts → `intptr_t`/`uintptr_t`/`void *`, `long` vs `int` assumptions in Tcl/Tk C extensions and Angband variant engines) before or alongside the Linux port.

### 3.2. CMake Fixes Required for Linux

Specific Windows-only assumptions found in current `CMakeLists.txt` files:

1. **Root `CMakeLists.txt`:**
   * Currently relies on `NO_DEFAULT_PATH` pointing into `deps/` for Tcl/Tk, zlib, TkTreeCtrl, and SDL3. Add a Linux CMake preset (e.g., `linux-x64`) and allow either bundled `deps/` (for Flatpak/AppImage) or system `find_package` / `pkg-config` (for native builds).
   * Runtime staging (`INSTALL` rules for Tcl/Tk, `TkTreeCtrl`, `Tkhtml`, `SDL3`, `SDL3_mixer`) is currently wrapped in `IF (WIN32)` (lines 314–342). Add an equivalent Unix/Linux install block when bundling, and support standard `GNUInstallDirs` (`bin/`, `lib/omnibandtk/`, `share/omnibandtk/`).
2. **`src/boot/CMakeLists.txt`:**
   * Lines 29–31: `ELSE (MINGW)` sets `RCOBJ angband.rc` unconditionally — must be gated with `IF (WIN32)` so Linux does not try to compile a Windows resource file.
   * Line 51: `SET (SUBSYSTEM WIN32)` is unconditional unless `PLATFORM_SDL` — must be gated with `IF (WIN32)`.
3. **`src/common-dll/CMakeLists.txt`:**
   * Line 5: `MESSAGE (ERROR_EXIT "Couldn't find Xext")` uses an invalid CMake keyword (change to `FATAL_ERROR`).
   * Line 7: `SET (ZLIB_LIB_SH_NAME libz.so)` — on Linux, unversioned `libz.so` is typically only in `-dev` packages; use `libz.so.1` at runtime (or link `-lz` directly).
   * Line 55: `gdi32` is linked unconditionally in `TARGET_LINK_LIBRARIES` — must be gated with `IF (WIN32)`.
   * Lines 63–66: `INSTALL (TARGETS common RUNTIME DESTINATION lib)` — on Linux, `.so` shared libraries are `LIBRARY`, not `RUNTIME`! Add `LIBRARY DESTINATION lib`.
4. **`src/sound/SDL3/CMakeLists.txt`, `src/music/SDL3/CMakeLists.txt`, `src/dbwin/CMakeLists.txt`:**
   * All `INSTALL (TARGETS ... RUNTIME DESTINATION ...)` rules need `LIBRARY DESTINATION ...` added so `.so` files are actually installed on Linux.
5. **All `variant/*/CMakeLists.txt` (all 7+ variants):**
   * `comdlg32` is linked unconditionally in `TARGET_LINK_LIBRARIES` — must be gated with `IF (WIN32)`.
   * `INSTALL (TARGETS angband_library RUNTIME DESTINATION variant/<Variant>)` — must also specify `LIBRARY DESTINATION variant/<Variant>`.
   * Verify `angband.def` export list behavior on Linux (Linux exports non-static symbols by default, which matches what `Stub_Load` / `dlsym` expects).

### 3.3. Launcher (`src/boot/main-boot.c`) & Library Resolution
* **Executable path detection:** Lines 428–447 (`#ifdef PLATFORM_X11`) reconstruct the executable path from `argv[0]` + `getcwd()`, which breaks when launched via `$PATH` (e.g., `angband` from `/usr/bin`) or through a symlink. Replace with `readlink("/proc/self/exe", ...)` on Linux, and add `#include <unistd.h>` (required by modern GCC/Clang).
* **Decoupling binary dir from data dir:** Currently `main-boot.c` assumes `lib/`, `tk/`, and `variant/` live directly next to the `angband` binary. On Linux packages, the binary lives in `/usr/bin/omnibandtk` (or `/app/bin/omnibandtk`) while data lives in `/usr/share/omnibandtk` (or `/app/share/omnibandtk`). Support an install-prefix compile define (e.g. `-DOMNIBANDTK_DATA_DIR="..."`) with a fallback to the executable's directory for portable builds.
* **Shared library `RPATH`:** Configure `$ORIGIN` / `$ORIGIN/../lib/omnibandtk` `RPATH` on `angband`, `common.so`, `sound-sdl3.so`, `music-sdl3.so`, and variant `angband.so` binaries so bundled `libtcl8.6.so`, `libtk8.6.so`, `libSDL3.so`, and `libSDL3_mixer.so` load without needing `LD_LIBRARY_PATH` wrapper hacks.

### 3.4. Read-Only Install Tree vs. Writable User Data (XDG Base Directory Spec)
This is the **most important architectural change** for Linux packaging. On Linux, `/usr/share/...`, `/app/share/...`, and mounted AppImages are **read-only**.

Audit of current writable paths that currently write into the install directory:
1. **C Engine directories (`src/common/main-tnb.c`):**
   * `ANGBAND_DIR_SAVE`, `ANGBAND_DIR_USER`, `ANGBAND_DIR_APEX` (high scores), `ANGBAND_DIR_DATA` (cached `.raw` binary files generated from `lib/edit/*.txt`), and `ANGBAND_DIR_BONE` currently resolve under `variant/<Variant>/lib/`.
   * `main-tnb.c` already has `#ifdef PRIVATE_USER_PATH` scaffolding (lines 606–633, 677–682) — extend/enable this on Linux to route per-variant writable dirs under:
     * `$XDG_DATA_HOME/omnibandtk/<Variant>/{save,user,apex,data,bone}` (default `~/.local/share/omnibandtk/...`)
     * Keep read-only `edit/`, `file/`, `help/`, `info/`, `pref/`, `script/`, `xtra/` in the install prefix.
2. **Tcl/Tk frontend config & cache files (`tk/*.tcl`):**
   * Currently several scripts write directly into `[PathTk ...]` (inside the install tree):
     * `tk/birth.tcl` → writes `[PathTk config birth]`
     * `tk/choose-game.tcl` → writes `[PathTk config savefile]`
     * `tk/config.tcl` → writes config files and temp files into `[PathTk config]`
     * `tk/birth-options.tcl` → writes `[PathTk doc options-index]`
   * **Fix:** Introduce a writable config/cache helper (e.g., `PathConfig` / `PathCache` rooted in `$XDG_CONFIG_HOME/omnibandtk/<Variant>` and `$XDG_CACHE_HOME/omnibandtk/<Variant>`, falling back to read-only `[PathTk config]` defaults on read, and always writing to the user directory).

### 3.5. Case-Sensitivity Audit
Linux filesystems (`ext4`, `btrfs`, `xfs`) are case-sensitive:
* Known mismatch already spotted: `CMakeLists.txt` lines 335–336 copy from `Tkhtml3.0` to `TkHtml3.0` — verify the exact package directory name expected by `pkgIndex.tcl` and `tk/boot.tcl`.
* Audit all `source`, `image create`, `open`, and `lib/edit/*.txt` / `tk/image/*` filename references across `tk/` and `variant/*/tk/` for exact case matches.

### 3.6. Third-Party Linux Dependency Build Script
Mirror `scripts/build-deps-86-mingw32.sh` into a `scripts/build-deps-86-linux.sh` (used for local Linux builds, AppImage, and Flatpak modules):
* **Tcl 8.6.18:** `cd deps/src/tcl8.6.18/unix && ./configure --prefix=$PREFIX --enable-threads --enable-64bit`
* **Tk 8.6.18:** `cd deps/src/tk8.6.18/unix && ./configure --prefix=$PREFIX --with-tcl=$PREFIX/lib --enable-threads --enable-64bit` (requires `libx11-dev`, `libxft-dev`, `libxext-dev`, `libxss-dev`, `libfontconfig-dev`)
* **TkTreeCtrl 2.2.9:** `cd deps/src/tktreectrl-2.2.9 && ./configure --prefix=$PREFIX --with-tcl=$PREFIX/lib --with-tk=$PREFIX/lib` (no `windres` step on Linux)
* **Tkhtml 3.0:** `cd deps/src/tkhtml3-main && ./configure --prefix=$PREFIX --with-tcl=$PREFIX/lib --with-tk=$PREFIX/lib`
* **SDL3 3.4.22 & SDL3_mixer 3.2.6:** standard CMake builds with PipeWire/PulseAudio/ALSA backends enabled.

### 3.7. X11 & Wayland Compatibility
* Tk 8.6 is an **X11** toolkit (there is no native Wayland backend in Tk 8.6).
* On modern Wayland desktops (GNOME, KDE Plasma, SteamOS), X11 apps run transparently through **XWayland**.
* Ensure `SDL3` audio works over PulseAudio/PipeWire without forcing SDL video initialization (since Tk owns the windowing/X11 surface).

---

## 4. Linux Desktop Integration Files

Every Linux packaging format (Flatpak, AppImage, `.deb`, `.rpm`) uses the same freedesktop.org metadata files. Add these under a new `packaging/linux/` directory when ready:

1. **Desktop Entry** (`io.github.<user>.OmnibandTk.desktop`):
   * Installed to `share/applications/`
   * Defines `Name=OmnibandTk Redux`, `Exec=omnibandtk`, `Icon=io.github.<user>.OmnibandTk`, `Categories=Game;RolePlaying;`, `Terminal=false`.
2. **Application Icons**:
   * Installed to `share/icons/hicolor/{64x64,128x128,256x256}/apps/io.github.<user>.OmnibandTk.png` (and/or `scalable/apps/...svg`).
3. **AppStream Metadata** (`io.github.<user>.OmnibandTk.metainfo.xml`):
   * Installed to `share/metainfo/`
   * Required by Flathub, GNOME Software, and KDE Discover (contains app description, license, screenshots, release notes, and content rating).

---

## 5. Packaging Format Blueprints

### 5.1. Flatpak (Primary Recommendation)
* **Manifest:** `packaging/flatpak/io.github.<user>.OmnibandTk.yml`
* **Runtime / SDK:** `org.freedesktop.Platform` / `org.freedesktop.Sdk` (e.g., `24.08` or latest stable)
* **Sandbox `finish-args`:**
  ```yaml
  finish-args:
    - --socket=x11          # Tk 8.6 uses X11 (works on Wayland via XWayland)
    - --share=ipc           # Required for X11 MIT-SHM performance
    - --socket=pulseaudio   # SDL3 audio (works on PipeWire via pipewire-pulse)
    - --persist=.omnibandtk # Only needed if not using XDG dirs; unnecessary once XDG is wired
  ```
* **Modules:** Build `tcl8.6.18`, `tk8.6.18`, `tktreectrl-2.2.9`, `tkhtml3`, `SDL3`, `SDL3_mixer`, and `omnibandtk-redux` sequentially into `/app`.
* **Testing locally:** `flatpak-builder --user --install --force-clean build-flatpak packaging/flatpak/io.github.<user>.OmnibandTk.yml`

### 5.2. AppImage (GitHub Releases Companion)
* Install into an `AppDir/` tree using `cmake --install build-linux --prefix AppDir/usr`.
* Include `AppRun`, `.desktop`, and icon at `AppDir/` root.
* Package with `appimagetool AppDir OmnibandTk-Redux-x86_64.AppImage`.
* Build on an older baseline distro (e.g., Ubuntu LTS / Debian stable container) so the required `glibc` version stays broadly compatible across distros.

### 5.3. Native Distro Packages (Optional / Future)
* **Debian/Ubuntu (`.deb`) & Fedora/openSUSE (`.rpm`):** Can be generated via CMake's `CPack` once `GNUInstallDirs` is wired, or maintained via standard `debian/` and `.spec` files.
* **Arch Linux (AUR):** A single `PKGBUILD` script referencing the tagged GitHub release tarball.
* **Gentoo:** A single `.ebuild` in a user overlay or Gentoo repository.
* **Caveat:** Official distro repositories reject bundled copies of `zlib`, `Tcl/Tk`, and `SDL3`. If targeting official distro repos, CMake must support linking against system `tcl8.6`, `tk8.6`, `zlib`, and `SDL3`, while still building `TkTreeCtrl` and `Tkhtml 3.0` as static/private extensions if absent from the distro.

---

## 6. Suggested Execution Order (When Ready)

1. [ ] Complete 64-bit (`x64`) pointer-safety audit (Phase 4 Track B).
2. [ ] Fix cross-platform CMake guards (`gdi32`, `comdlg32`, `angband.rc`, `WIN32` subsystem, `LIBRARY DESTINATION` on all `.so` targets).
3. [ ] Update `src/boot/main-boot.c` (`readlink("/proc/self/exe")`, `<unistd.h>`, decoupled data dir) and `RPATH`.
4. [ ] Separate read-only install assets from writable XDG user data (`main-tnb.c` + `tk/*.tcl` config/cache paths).
5. [ ] Create `scripts/build-deps-86-linux.sh` and `linux-x64` preset in `CMakePresets.json`.
6. [ ] Build and smoke-test all variants natively on Linux (e.g., WSL2/WSLg or a Linux VM), fixing any case-sensitivity or X11 font/icon quirks.
7. [ ] Add freedesktop desktop entry, icon, and `metainfo.xml` under `packaging/linux/`.
8. [ ] Create Flatpak manifest (and optionally AppImage CI job on GitHub Actions) for Linux releases.
