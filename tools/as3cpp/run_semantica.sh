#!/usr/bin/env bash
# S1: compila y ejecuta runtime/tests/test_semantica.cpp (solo el runtime, sin codigo traducido).
export PATH=/c/msys64/ucrt64/bin:$PATH
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/work/test_semantica.exe"
g++ -std=c++17 -O1 -w -I"$ROOT/runtime" "$ROOT/runtime/tests/test_semantica.cpp" -o "$OUT" && "$OUT"
