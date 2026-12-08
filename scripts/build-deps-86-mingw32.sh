#!/usr/bin/env bash
# Compiles Phase 2 third-party dependencies (Tcl/Tk 8.6.18, zlib 1.4,
# TkTreeCtrl 2.2.9, Tkhtml 3.0) from deps/src/ into deps/TclTk-8.6.18.
#
# Run from the repository root inside the MSYS2 MINGW32 (32-bit) environment.
set -euo pipefail

if [[ "${MSYSTEM:-}" != "MINGW32" ]]; then
  echo "Error: Please run this script with MSYSTEM=MINGW32 (32-bit)." >&2
  exit 1
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PREFIX="$ROOT/deps/TclTk-8.6.18"
SRC="$ROOT/deps/src"
EXT_CFLAGS="-O2 -std=gnu89 -fcommon -DUSE_INTERP_RESULT -D_TIMEZONE_DEFINED -DWINVER=0x0501 -D_WIN32_WINNT=0x0501"

mkdir -p "$PREFIX/bin" "$PREFIX/lib" "$PREFIX/include"

# --- 1. Tcl 8.6.18 ---
echo "=== Building Tcl 8.6.18 ==="
cd "$SRC/tcl8.6.18/win"
./configure --prefix="$PREFIX" --enable-threads
make -j"$(nproc)"
make install

# --- 2. Tk 8.6.18 ---
echo "=== Building Tk 8.6.18 ==="
cd "$SRC/tk8.6.18/win"
./configure --prefix="$PREFIX" --with-tcl="$PREFIX/lib" --enable-threads
make -j"$(nproc)"
make install

# --- 3. zlib 1.4 ---
echo "=== Building zlib 1.4 ==="
cd "$SRC/zlib-1.4"
make -f win32/Makefile.gcc clean || true
make -f win32/Makefile.gcc
cp -v zlib1.dll "$PREFIX/bin/"
cp -v libz.a "$PREFIX/lib/"
cp -v libz.dll.a "$PREFIX/lib/" 2>/dev/null || true
cp -v zlib.h zconf.h "$PREFIX/include/"

# --- 4. TkTreeCtrl 2.2.9 (rebuilt against Tcl/Tk 8.6.18) ---
echo "=== Building TkTreeCtrl 2.2.9 ==="
cd "$SRC/tktreectrl-2.2.9"
make distclean 2>/dev/null || make clean 2>/dev/null || true
CFLAGS="$EXT_CFLAGS" \
  ./configure --prefix="$PREFIX" --with-tcl="$PREFIX/lib" --with-tk="$PREFIX/lib"
windres -o treectrl.res.o --include . treectrl.rc
make -j"$(nproc)"
make install

# --- 5. Tkhtml 3.0 (rebuilt against Tcl/Tk 8.6.18) ---
echo "=== Building Tkhtml 3.0 ==="
cd "$SRC/tkhtml3-main"
make distclean 2>/dev/null || make clean 2>/dev/null || true
CFLAGS="-O2 -std=gnu89 -DUSE_INTERP_RESULT -D_TIMEZONE_DEFINED -DWINVER=0x0501 -D_WIN32_WINNT=0x0501" \
  ./configure --prefix="$PREFIX" --with-tcl="$PREFIX/lib" --with-tk="$PREFIX/lib"
make -j1
make install

echo "=== All 8.6.18 dependencies built into $PREFIX ==="
