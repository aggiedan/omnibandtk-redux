@echo off
rem Build AngbandTk with MSYS2's 32-bit MinGW toolchain.
rem Usage:  build.cmd            (same as "make")
rem         build.cmd dist       (build + assemble dist\OmnibandTk)
rem         build.cmd clean
setlocal
if "%MSYS2_ROOT%"=="" set MSYS2_ROOT=C:\msys64
if not exist "%MSYS2_ROOT%\mingw32\bin\gcc.exe" (
  echo 32-bit MinGW not found. In an MSYS2 shell run:
  echo   pacman -S --needed make mingw-w64-i686-gcc mingw-w64-i686-zlib
  exit /b 1
)
set PATH=%MSYS2_ROOT%\mingw32\bin;%MSYS2_ROOT%\usr\bin;%PATH%
set MSYSTEM=MINGW32
cd /d "%~dp0"
make -j%NUMBER_OF_PROCESSORS% %*
