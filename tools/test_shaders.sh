#!/usr/bin/env bash
# Prueba de shaders_gatyo.h en el host (EGL surfaceless + GLES 3 de Mesa).
# Deja las imagenes (shaders_1.ppm, shaders_2.ppm) en el directorio temporal
# si se pasa --keep.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
TASK_TMP="$(mktemp -d /tmp/gatyo-shaders-XXXXXX)"
if [ "${1:-}" = "--keep" ]; then echo "salida en $TASK_TMP"; else trap 'rm -rf "$TASK_TMP"' EXIT; fi
clang++ -std=c++17 -O1 -g -w -fsanitize=address,undefined -I"$JNI" \
    "$ROOT/tools/test_shaders.cpp" -lEGL -lGLESv2 -o "$TASK_TMP/test"
cd "$TASK_TMP"
ASAN_OPTIONS=detect_leaks=0 LIBGL_ALWAYS_SOFTWARE=1 EGL_PLATFORM=surfaceless "$TASK_TMP/test"
