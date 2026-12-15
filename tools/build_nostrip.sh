#!/usr/bin/env bash
# Compila una copia NO stripada de libReverseGamma — er, libReverseSigma
# para simbolizar offsets del mod al debuggear crashes (ver
# docs/FIX_CRASH_SHULKER_useItemOn.md §2.5).
#
# build_native.sh enlaza con -Wl,--strip-all, o sea el .so de producción no
# tiene symtab y `nm` no puede decirte qué función es `ReverseSigma+0x1a2b3c`.
# Este script compila el MISMO source con los mismos flags pero sin strip,
# a /tmp/gatyo_nostrip/libReverseSigma_nostrip.so, dejando la firma del build
# productivo intacta (no toca buildcount.txt ni build_info.h).
#
# Uso:
#   tools/build_nostrip.sh [abi]        # default: arm64-v8a
#   nm -C --defined-only -S /tmp/gatyo_nostrip/libReverseSigma_nostrip.so | sort | less
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
NDK="${NDK:-$ROOT/android-ndk-aide}"
ABI="${1:-arm64-v8a}"

# (abi,target) — mismo par de build_native.sh
case "$ABI" in
  arm64-v8a)   TARGET=aarch64-linux-android28; RT_ARCH=aarch64 ;;
  armeabi-v7a) TARGET=armv7a-linux-androideabi28; RT_ARCH=arm ;;
  *) echo "ABI no soportada (las librerías de dobby aquí solo hay de arm64): $ABI" >&2; exit 1 ;;
esac

# autodetecta el host del prebuilt igual que build_native.sh (repack de AIDE:
# linux-arm64; NDK oficial: linux-x86_64). Se puede forzar con HOST_TAG.
PB="$NDK/toolchains/llvm/prebuilt"
HOST_TAG="${HOST_TAG:-$(ls "$PB" 2>/dev/null | grep -m1 '^linux-')}"
[ -n "$HOST_TAG" ] || { echo "sin toolchain llvm en $NDK" >&2; exit 1; }
CLANG_RT="$(find "$PB/$HOST_TAG/lib/clang" -mindepth 1 -maxdepth 1 -type d -name '[0-9]*' | sort | tail -1)"
[ -n "$CLANG_RT" ] || { echo "no encontre compiler-rt en $NDK" >&2; exit 1; }
SYS="$PB/$HOST_TAG/sysroot"
OUT=/tmp/gatyo_nostrip
OBJ="$OUT/obj"

CXX=clang++
COMMON=( "--target=$TARGET" "--sysroot=$SYS" -O2 -fPIC -fexceptions -fvisibility=hidden -w -DNDEBUG
    -I"$JNI" -I"$JNI/Includes" -I"$JNI/ImGui" -I"$JNI/ImGui/backends" )
# compiler-rt por arquitectura (repack de AIDE) o plano (NDK oficial)
if [ -d "$CLANG_RT/lib/linux/$RT_ARCH" ]; then RTLIB="$CLANG_RT/lib/linux/$RT_ARCH"; else RTLIB="$CLANG_RT/lib/linux"; fi
FLAGS=( "${COMMON[@]}" -std=c++17 -resource-dir "$CLANG_RT" -L"$RTLIB" )

CXX_SRC=(
  main.cpp
  ImGui/imgui.cpp ImGui/imgui_draw.cpp ImGui/imgui_widgets.cpp ImGui/imgui_tables.cpp
  ImGui/backends/imgui_impl_opengl3.cpp ImGui/backends/imgui_impl_android.cpp
  KittyMemory/KittyMemory.cpp KittyMemory/MemoryPatch.cpp KittyMemory/MemoryBackup.cpp KittyMemory/KittyUtils.cpp
  KittyScanner/KittyMemory_new.cpp KittyScanner/KittyScanner.cpp KittyScanner/KittyUtils.cpp
  Substrate/SubstrateDebug.cpp Substrate/SubstrateHook.cpp Substrate/SubstratePosixMemory.cpp
  Arm64/And64InlineHook.cpp
  ENCRYPT/oxorany.cpp
)
C_SRC=( Substrate/hde64.c )

mkdir -p "$OBJ"
pids=()
for src in "${CXX_SRC[@]}"; do
  obj="$OBJ/${src//\//_}.o"
  $CXX "${FLAGS[@]}" -c "$JNI/$src" -o "$obj" &
  pids+=($!)
done
for src in "${C_SRC[@]}"; do
  obj="$OBJ/${src//\//_}.o"
  $CXX "${COMMON[@]}" -c "$JNI/$src" -o "$obj" &
  pids+=($!)
done
fail=0
for pid in "${pids[@]}"; do wait "$pid" || fail=1; done
[ "$fail" -eq 0 ] || { echo "compilación fallida" >&2; exit 1; }

# Lo ÚNICO que diferencia de build_native.sh: SIN --strip-all en el linker.
$CXX "${FLAGS[@]}" -shared \
    -Wl,--gc-sections,-llog \
    -o "$OUT/libReverseSigma_nostrip.so" \
    "$OBJ"/*.o \
    "$JNI/libraries/$ABI/libdobby.a" \
    -static-libstdc++ -lz -landroid -lEGL -lGLESv2 -llog

echo "ok: $OUT/libReverseSigma_nostrip.so"
echo "para simbolizar:"
echo "  nm -C --defined-only -S $OUT/libReverseSigma_nostrip.so | sort"
