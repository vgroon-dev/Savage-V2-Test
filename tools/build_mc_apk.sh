#!/usr/bin/env bash
# Inyecta el cliente dentro del APK de Minecraft (1.21.111) y lo firma.
#
# Resultado: build/Minecraft-1.21.111-Apollon.apk
#
# Requiere haber corrido tools/build_native.sh antes.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_APK="$ROOT/Minecraft 1.21.111.apk"
WORK="$ROOT/build/mcapk"
DEC="$WORK/decoded"
# SDK: prefiere el sdk/ incluido en el repo; si no esta, el del sistema
SDK="$ROOT/sdk"
[ -d "$SDK/build-tools/35.0.0" ] || SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"
# apktool: prefiere el jar incluido en el repo; si no esta, el de /opt
APKTOOL="$ROOT/apktool/apktool.jar"
[ -f "$APKTOOL" ] || APKTOOL=/opt/apktool/apktool.jar
BT="$SDK/build-tools/35.0.0"
AJAR="$SDK/platforms/android-35/android.jar"
SO="$ROOT/build/arm64-v8a/libReverseSigma.so"
APP="$ROOT/Apollon_Client_ImGui/app/src/main"
OUT="$ROOT/build/Minecraft-1.21.111-Apollon.apk"

[ -f "$SO" ] || { echo "falta $SO" >&2; exit 1; }
[ -f "$SRC_APK" ] || { echo "falta $SRC_APK" >&2; exit 1; }

if [ ! -d "$DEC" ]; then
    echo "[1/7] decodificando APK de Minecraft"
    mkdir -p "$WORK"
    java -jar "$APKTOOL" d -f -s "$SRC_APK" -o "$DEC"
else
    echo "[1/7] APK ya decodificado"
fi

# el APK trae un archivo basura de Windows que rompe el empaquetado
find "$DEC/lib" -name "*:Zone.Identifier" -delete 2>/dev/null || true

echo "[2/7] parcheando AndroidManifest"
python3 - "$DEC/AndroidManifest.xml" <<'PY'
import sys
path = sys.argv[1]
s = open(path, encoding="utf-8").read()

# el menu va en paneles de la ventana del juego: ya no se pide el permiso de
# superposicion (builds viejos lo agregaban al manifest decodificado)
import re
s = re.sub(r'\n?[ \t]*<uses-permission android:name="android.permission.SYSTEM_ALERT_WINDOW"/>', '', s)

prov = ('<provider android:name="com.mojang.minecraftpe.platforms.Bootstrap" '
        'android:authorities="com.mojang.minecraftpe.platforms.bootstrap" '
        'android:exported="false" android:initOrder="100"/>')
if "platforms.Bootstrap" not in s:
    start = s.find("<application")
    end = s.find(">", start) + 1
    s = s[:end] + "\n        " + prov + s[end:]

# nombre visible del launcher: Gatyo (el package sigue siendo com.mojang.minecraftpe)
import re
app_start = s.find("<application")
app_end = s.find(">", app_start)
app_tag = re.sub(r'android:label="[^"]*"', 'android:label="Gatyo"', s[app_start:app_end])
s = s[:app_start] + app_tag + s[app_end:]
act = s.find('android:name="com.mojang.minecraftpe.MainActivity"')
if act != -1:
    act_start = s.rfind("<activity", 0, act)
    act_end = s.find(">", act)
    act_tag = re.sub(r'android:label="[^"]*"', 'android:label="Gatyo"', s[act_start:act_end])
    s = s[:act_start] + act_tag + s[act_end:]

open(path, "w", encoding="utf-8").write(s)
print("manifest ok")
PY

echo "[3/7] compilando clases java"
rm -rf "$WORK/classes" "$WORK/dex"
mkdir -p "$WORK/classes" "$WORK/dex"
javac -source 8 -target 8 -nowarn -classpath "$AJAR" -d "$WORK/classes" \
    $(find "$APP/java" -name "*.java")

echo "[4/7] generando dex"
"$BT/d8" --min-api 21 --lib "$AJAR" --output "$WORK/dex" $(find "$WORK/classes" -name "*.class")

echo "[5/7] empaquetando con apktool"
java -jar "$APKTOOL" b "$DEC" -o "$WORK/unsigned.apk" >/dev/null

echo "[6/7] inyectando dex + lib + assets"
cd "$WORK"
N=$(unzip -l unsigned.apk 2>/dev/null |
    awk '$NF ~ /^classes[0-9]*\.dex$/ {
        n = $NF; sub(/^classes/, "", n); sub(/\.dex$/, "", n);
        if (n == "") n = 1;
        if (n + 0 > m) m = n + 0;
    } END { print (m ? m + 1 : 1) }')
[ "$N" -ge 2 ] || { echo "no encontre los dex originales" >&2; exit 1; }
rm -rf "$WORK/stage"
mkdir -p "$WORK/stage/lib/arm64-v8a" "$WORK/stage/assets/assets/icu"
cp "$WORK/dex/classes.dex" "$WORK/stage/classes$N.dex"
cp "$SO" "$WORK/stage/lib/arm64-v8a/libReverseSigma.so"
cp "$SO" "$WORK/stage/assets/assets/icu/demo.dat"
cd "$WORK/stage"
zip -q -r -X "$WORK/unsigned.apk" "classes$N.dex" lib assets
echo "dex inyectado: classes$N.dex"

echo "[7/7] alineando y firmando"
"$BT/zipalign" -f -p 4 "$WORK/unsigned.apk" "$WORK/aligned.apk"
KEYSTORE="$ROOT/build/debug.keystore"
[ -f "$KEYSTORE" ] || keytool -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android \
    -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=Android Debug,O=Android,C=US" >/dev/null 2>&1
"$BT/apksigner" sign --ks "$KEYSTORE" --ks-pass pass:android --key-pass pass:android \
    --v1-signing-enabled true --v2-signing-enabled true --out "$OUT" "$WORK/aligned.apk"

ls -la "$OUT"
