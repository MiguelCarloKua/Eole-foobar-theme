#!/bin/sh
# Needs clang and lld (wasm-ld).
clang --target=wasm32 -msimd128 -mbulk-memory -O3 -ffast-math -nostdlib -Wall -Wl,--no-entry -Wl,--initial-memory=2097152 -Wl,--export=__heap_base -Wl,-z,stack-size=65536 visuals.c -o ../../themes/eole/js/JSvisuals.wasm
