#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$(mktemp -d /tmp/gatyo-iris-tests.XXXXXX)"
trap 'rm -rf "$OUT"' EXIT
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
clang++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -I "$JNI" -I "$JNI/Includes" "$ROOT/tools/test_iris.cpp" -o "$OUT/iris"
ASAN_OPTIONS=detect_leaks=0 "$OUT/iris"
clang++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -I "$JNI" "$ROOT/tools/test_vtable_patch.cpp" -o "$OUT/vtable"
ASAN_OPTIONS=detect_leaks=0 "$OUT/vtable"
