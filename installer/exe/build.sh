#!/bin/sh
# Needs mingw-w64. ./build.sh [output] [more compiler options]
set -e
[ -f eole.ico ] || cp ../../themes/eole/img/eole.ico .
x86_64-w64-mingw32-windres setup.rc -O coff -o setup.res
x86_64-w64-mingw32-gcc -O2 -s -municode -mwindows -Wall $2 setup.c setup.res -o "${1:-../Eole-Setup.exe}" -lwininet -lshell32 -lole32 -luuid -lgdiplus -lgdi32 -luser32 -ladvapi32 -static-libgcc
rm -f setup.res
