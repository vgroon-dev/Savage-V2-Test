#!/usr/bin/env bash
# Empaqueta el APK del cliente sin Gradle.
# Usa aapt2/d8/apksigner del SDK y el .so compilado por build_native.sh.
#
# Uso:
#   tools/build_apk.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="$ROOT/Apollon_Client_ImGui/app/src/main"
# SDK: prefiere el sdk/ incluido en el repo; si no esta, el del sistema
SDK="$ROOT/sdk"
[ -d "$SDK/build-tools/35.0.0" ] || SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"
BT="$SDK/build-tools/35.0.0"
AJAR="$SDK/platforms/android-35/android.jar"
OUT="$ROOT/build/apk"
SO="$ROOT/build/arm64-v8a/libReverseSigma.so"

[ -f "$SO" ] || { echo "falta $SO, corre tools/build_native.sh primero" >&2; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT/res" "$OUT/gen" "$OUT/classes" "$OUT/stage/assets/assets/icu"

echo "[1/6] aapt2 compile"
"$BT/aapt2" compile --dir "$APP/res" -o "$OUT/res/resources.zip"

echo "[2/6] aapt2 link"
"$BT/aapt2" link \
    -o "$OUT/base.apk" \
    -I "$AJAR" \
    --manifest "$APP/AndroidManifest.xml" \
    -R "$OUT/res/resources.zip" \
    --java "$OUT/gen" \
    --min-sdk-version 19 \
    --target-sdk-version 29 \
    --auto-add-overlay

echo "[3/6] javac"
javac -source 8 -target 8 -nowarn \
    -classpath "$AJAR" \
    -d "$OUT/classes" \
    $(find "$APP/java" "$OUT/gen" -name "*.java")

echo "[4/6] d8"
"$BT/d8" --min-api 19 --lib "$AJAR" --output "$OUT" $(find "$OUT/classes" -name "*.class")

echo "[5/6] empaquetado"
cp "$OUT/classes.dex" "$OUT/stage/"
cp "$SO" "$OUT/stage/assets/assets/icu/demo.dat"
cp -r "$APP/res" "$OUT/stage/res_source" 2>/dev/null || true
rm -rf "$OUT/stage/res_source"
cp "$OUT/base.apk" "$OUT/unsigned.apk"
cd "$OUT/stage"
zip -q -r "$OUT/unsigned.apk" classes.dex assets

echo "[6/6] alinear y firmar"
cd "$OUT"
"$BT/zipalign" -f 4 unsigned.apk aligned.apk
KEYSTORE="$ROOT/build/debug.keystore"
if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android \
        -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Android Debug,O=Android,C=US" >/dev/null 2>&1
fi
"$BT/apksigner" sign --ks "$KEYSTORE" --ks-pass pass:android --key-pass pass:android \
    --out "$ROOT/build/Apollon-1.21.111.apk" aligned.apk

ls -la "$ROOT/build/Apollon-1.21.111.apk"
"$BT/apksigner" verify --print-certs "$ROOT/build/Apollon-1.21.111.apk" | head -3
