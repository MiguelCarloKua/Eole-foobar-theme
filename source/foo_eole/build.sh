#!/bin/sh
# Needs clang, lld and mingw-w64 (only its Windows import libraries are used).
set -e
L=/usr/x86_64-w64-mingw32/lib
clang++ --target=x86_64-pc-windows-msvc -std=c++20 -O2 -msse2 -fno-exceptions -fno-rtti -fno-math-errno -fno-threadsafe-statics -mno-stack-arg-probe -fms-extensions -Wall -Wno-unused-function -c foo_eole.cpp -o foo_eole.obj
llvm-dlltool -m i386:x86-64 -d msvcrt.def -l msvcrt.lib
lld-link /dll /machine:x64 /nodefaultlib /entry:_DllMainCRTStartup /out:foo_eole.dll foo_eole.obj $L/libkernel32.a $L/libuser32.a $L/libgdi32.a msvcrt.lib
rm -f foo_eole.obj foo_eole.lib msvcrt.lib
