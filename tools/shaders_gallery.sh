#!/usr/bin/env bash
# Galeria de Shaders en el host: renderiza cada relleno y cada contorno de
# shaders_gatyo.h (Mesa, EGL surfaceless) y arma hojas PNG con ImageMagick.
# Uso: bash tools/shaders_gallery.sh [carpeta de salida]
# GALLERY_T=3500 renderiza con el tiempo grande, como en el telefono.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
OUT="${1:-$(mktemp -d /tmp/gatyo-shaders-gallery-XXXXXX)}"
mkdir -p "$OUT/celdas"
clang++ -std=c++17 -O2 -w -I"$JNI" "$ROOT/tools/shaders_gallery.cpp" -lEGL -lGLESv2 -o "$OUT/gallery"
cd "$OUT/celdas"
LIBGL_ALWAYS_SOFTWARE=1 EGL_PLATFORM=surfaceless "$OUT/gallery"
cd "$OUT"
for sheet in relleno contorno combo anim cerca; do
	magick montage -label '%t' -pointsize 15 -background '#1b1b22' -fill '#e8e8f0' \
		celdas/${sheet}_*.ppm -tile 5x -geometry +4+4 "$OUT/$sheet.png"
done
echo "hojas en $OUT"
