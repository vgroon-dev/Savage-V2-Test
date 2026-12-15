#!/usr/bin/env bash
# Compila el .so del cliente sin ndk-build.
#
# El NDK que hay en android-ndk-aide es un repack de AIDE con binarios ARM:
# no corre en un host x86_64. Por eso usamos el clang del sistema apuntando
# al sysroot del NDK.
#
# Uso:
#   tools/build_native.sh            # arm64-v8a
#   tools/build_native.sh armeabi-v7a
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
NDK="${NDK:-$ROOT/android-ndk-aide}"
# autodetecta el host del prebuilt: el repack de AIDE trae linux-arm64, el
# NDK oficial de Linux trae linux-x86_64 (se puede forzar con HOST_TAG)
PB="$NDK/toolchains/llvm/prebuilt"
HOST_TAG="${HOST_TAG:-$(ls "$PB" 2>/dev/null | grep -m1 '^linux-')}"
[ -n "$HOST_TAG" ] || { echo "sin toolchain llvm en $NDK" >&2; exit 1; }
SYS="$PB/$HOST_TAG/sysroot"
[ -d "$SYS" ] || { echo "sysroot inexistente: $SYS" >&2; exit 1; }
ABI="${1:-arm64-v8a}"
OUT="$ROOT/build/$ABI"

ABI="${1:-arm64-v8a}"
case "$ABI" in
    arm64-v8a)   TARGET=aarch64-linux-android28; RT_ARCH=aarch64 ;;
    armeabi-v7a) TARGET=armv7a-linux-androideabi28; RT_ARCH=arm ;;
    x86_64)      TARGET=x86_64-linux-android28; RT_ARCH=x86_64 ;;
    *) echo "ABI no soportada: $ABI" >&2; exit 1 ;;
esac
# la version de clang cambia entre NDKs (21 en el repack AIDE): autodetecta
CLANG_RT="$(find "$PB/$HOST_TAG/lib/clang" -mindepth 1 -maxdepth 1 -type d -name '[0-9]*' | sort | tail -1)"
[ -n "$CLANG_RT" ] || { echo "no encontre compiler-rt en $NDK" >&2; exit 1; }

CXX=clang++
CC=clang
COMMON=(
    "--target=$TARGET" "--sysroot=$SYS"
    -O2 -fPIC -fexceptions -fvisibility=hidden -w -DNDEBUG
    -I"$JNI" -I"$JNI/Includes" -I"$JNI/ImGui" -I"$JNI/ImGui/backends"
)
# compiler-rt por arquitectura (repack de AIDE) o plano (NDK oficial)
if [ -d "$CLANG_RT/lib/linux/$RT_ARCH" ]; then RTLIB="$CLANG_RT/lib/linux/$RT_ARCH"; else RTLIB="$CLANG_RT/lib/linux"; fi
FLAGS=("${COMMON[@]}" -std=c++17
    -resource-dir "$CLANG_RT"
    -L"$RTLIB"
)

CXX_SRC=(
    main.cpp
    ImGui/imgui.cpp
    ImGui/imgui_draw.cpp
    ImGui/imgui_widgets.cpp
    ImGui/imgui_tables.cpp
    ImGui/backends/imgui_impl_opengl3.cpp
    ImGui/backends/imgui_impl_android.cpp
    KittyMemory/KittyMemory.cpp
    KittyMemory/MemoryPatch.cpp
    KittyMemory/MemoryBackup.cpp
    KittyMemory/KittyUtils.cpp
    KittyScanner/KittyMemory_new.cpp
    KittyScanner/KittyScanner.cpp
    KittyScanner/KittyUtils.cpp
    Substrate/SubstrateDebug.cpp
    Substrate/SubstrateHook.cpp
    Substrate/SubstratePosixMemory.cpp
    Arm64/And64InlineHook.cpp
    ENCRYPT/oxorany.cpp
)
C_SRC=(
    Substrate/hde64.c
)

# Contador de builds: cada compilacion lo incrementa y lo deja en build_info.h,
# que el HUD y la pestaña Info muestran.
GATYO_VERSION="1.0.0"
COUNT_FILE="$ROOT/tools/buildcount.txt"
BUILD_NUM=$(( $(cat "$COUNT_FILE" 2>/dev/null || echo 0) + 1 ))
echo "$BUILD_NUM" > "$COUNT_FILE"
cat > "$JNI/build_info.h" <<EOF
// Generado por tools/build_native.sh. No editar a mano.
#pragma once
#define GATYO_VERSION "$GATYO_VERSION"
#define GATYO_BUILD $BUILD_NUM
#define GATYO_BUILD_DATE "$(date +%Y-%m-%d)"
EOF
echo "gatyo $GATYO_VERSION build $BUILD_NUM"

OBJ="$OUT/obj"
mkdir -p "$OBJ"
cd "$JNI"

pids=()
for src in "${CXX_SRC[@]}"; do
    obj="$OBJ/${src//\//_}.o"
    $CXX "${FLAGS[@]}" -c "$src" -o "$obj" &
    pids+=($!)
done
for src in "${C_SRC[@]}"; do
    obj="$OBJ/${src//\//_}.o"
    $CC "${COMMON[@]}" -c "$src" -o "$obj" &
    pids+=($!)
done

fail=0
for pid in "${pids[@]}"; do
    wait "$pid" || fail=1
done
[ "$fail" -eq 0 ] || { echo "compilacion fallida" >&2; exit 1; }

$CXX "${FLAGS[@]}" -shared \
    -Wl,--gc-sections,--strip-all,-llog \
    -o "$OUT/libReverseSigma.so" \
    "$OBJ"/*.o \
    "$JNI/libraries/$ABI/libdobby.a" \
    -static-libstdc++ -lz -landroid -lEGL -lGLESv2 -llog

echo "ok: $OUT/libReverseSigma.so"
file "$OUT/libReverseSigma.so"
