#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JNI="$ROOT/Apollon_Client_ImGui/app/src/main/jni"
TASK_TMP="$(mktemp -d /tmp/gatyo-liquidglass-XXXXXX)"
trap 'rm -rf "$TASK_TMP"' EXIT
python3 - "$JNI" "$TASK_TMP" <<'PYGEN'
from pathlib import Path
import re,sys
root=Path(sys.argv[1]); out=Path(sys.argv[2])
ui=(root/'gatyo_ui.h').read_text();start=ui.index('bool GatyoSwitch(');end=ui.index('\nbool ModToggle',start)
(out/'production_switch.h').write_text(ui[start:end])
language=(root/'lang_gatyo.h').read_text()
(out/'production_language.h').write_text(language[:language.index('// Formatea una cadena traducida')])
unit=ui[ui.index('static inline float UiUnit()'):ui.index('#if defined(__aarch64__)')]
helpersUI=ui[ui.index('bool ComboT('):ui.index('// Estrella de 5 puntas')]
appearance=ui[ui.index('static void DrawLiquidPresets('):ui.index('void DrawAppearancePage()')]
(out/'production_appearance.h').write_text(unit+helpersUI+appearance)
variables=(root/'variables.h').read_text()
pages=variables[variables.index('enum GatyoPage {'):variables.index('struct PlayerStruct')]
pages=pages.replace('int pageId = PAGE_INFO;','int pageId = PAGE_APPEARANCE;')
names=language[language.index('static const StrId kPageNames['):language.index('// Opciones de cada keybind')]
search=ui[ui.index('void DrawSearchField('):ui.index('void DrawSearchResults(')]
sidebar=ui[ui.index('void DrawSidebar('):ui.index('// Encabezado de pagina')]
stubs='static std::string g_searchQuery;\nstatic void RequestTextInput(const char*,std::string*){}\nstatic void Tip(StrId){}\n'
(out/'production_sidebar.h').write_text(pages+names+stubs+search+sidebar)
(out/'production_glass_settings.h').write_text(variables[variables.index('bool uiLiquidGlass ='):variables.index('float uiGlassOpacity =')])
stores=re.findall(r'^\s*cfg\["uiLiquid[^\n]+;',variables,re.M)
loads=re.findall(r'^\s*uiLiquid\w+ = cfg\.value[^\n]+;|^\s*uiLiquid\w+ = ImClamp[^\n]+;',variables,re.M)
loads+=re.findall(r'^\s*colorFromJson\("uiLiquid[^\n]+;',variables,re.M)
helpers=variables[variables.index('static json colorToJson('):variables.index('// Ajustes de las tablas de modsettings_gatyo.h')]
keys=ui[ui.index('static const char* const kKeysAppearance[]'):ui.index('static const char* const kKeysKeybinds[]')]
(out/'production_config.h').write_text('#include "Includes/nlohmann/json.hpp"\n#include "config_validation_gatyo.h"\nusing json=nlohmann::json;\nstatic json cfg;\n'+helpers+'\nstatic void StoreGlass(){'+''.join(stores)+'}\nstatic void LoadGlass(){'+''.join(loads)+'}\n'+keys)
PYGEN
clang++ -std=c++17 -O1 -g -w -DIMGUI_IMPL_OPENGL_ES3 -I"$JNI" -I"$JNI/Includes" -I"$JNI/ImGui" -I"$TASK_TMP" \
    "$ROOT/tools/test_liquidglass.cpp" "$JNI/ImGui/imgui.cpp" "$JNI/ImGui/imgui_draw.cpp" \
    "$JNI/ImGui/imgui_widgets.cpp" "$JNI/ImGui/imgui_tables.cpp" \
    "$JNI/ImGui/backends/imgui_impl_opengl3.cpp" -lEGL -lGLESv2 -o "$TASK_TMP/test"
LIBGL_ALWAYS_SOFTWARE=1 EGL_PLATFORM=surfaceless "$TASK_TMP/test" "$@"
