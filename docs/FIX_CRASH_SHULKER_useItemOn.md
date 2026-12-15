# Fix: crash al abrir shulker (SIGSEGV en GameMode::useItemOn)

**Fecha:** 2026-10-24
**APK:** Minecraft 1.21.111 + Apollon/Gatyo (build 44 ya corregido, los builds 41–43 tienen el bug)
**Dispositivo de debug:** POCO "rodin" (Android 16 / HyperOS, RKVGEE9DGEHI5XA6), arm64-v8a

---

## 1. Síntoma

- Abrir un shulker → **el juego se cierra de golpe**, sin dialog de crash de Android.
- **No aparece ningún tombstone** en `/data/tombstones/` ni `data_app_native_crash` en el dropbox.
- Solo una ANR de system_server en el historial (falsa pista, no era del mod).

## 2. Cómo se encontró la verdadera causa (paso a paso)

### 2.1 Logcat normal no decía nada
`adb logcat -b main,crash` no mostraba NADA fatal. Los buffers de MIUI se llenan de
spam de RenderEngine/BarFollow (blur), así que conviene subir el buffer antes:

```bash
adb logcat -G 16M
adb logcat -c
adb logcat -v time -b main,system,crash,events -T 1 > captura.log   # -T 1 = desde ahora
```

**Lección 1: `-b system` es OBLIGATORIO.** La señal de muerte va al buffer `system`
(Zygote / ActivityManager), no al `main`. Con solo `main,crash` se ve que la ventana
muere pero no por qué.

### 2.2 Cómo se murió el proceso (buffer system)

```
20:51:02.993 W/Bedrock (32021): Breakpad _filterCallback called
20:51:03.836 W/Bedrock (32021): Breakpad _dumpCallback called, dump path: /data/user/0/com.mojang.minecraftpe/crash/<uuid>.dmp
20:51:04.023 I/Zygote  ( 1120): Process 32021 exited due to signal 11 (Segmentation fault)
20:51:04.027 I/libc    ( 1873): kill: send 9 to pid -32021      # system_server limpia el grupo
```

**Lección 2: Bedrock instala Breakpad como handler de señales. El SIGSEGV lo
"come" Breakpad, escribe su propio minidump en el directorio PRIVADO de la app
(`/data/user/0/<pkg>/crash/`) y sale prolijo. Por eso no hay tombstone nativo.**
El tag que emite es `Bedrock` (`W/Bedrock`), via `__android_log_print/vprint`.

### 2.3 Cómo sacamos el minidump (el .dmp está en /data/user/0 → inaccesible por adb)

- `run-as` no funciona (APK no debuggable). `/data/user/0` solo lo ve el uid del juego.
- `adb backup` **no sirvió** (HyperOS: timeout de 60 s del diálogo + inputs
  inyectados sobre diálogos seguros se ignoran). Se reintentó 4 veces con
  `adb backup -noapk -noshared com.mojang.minecraftpe` sin éxito útil.

**La solución final: exportarlo desde adentro.** Como `libReverseSigma.so` corre
EN el proceso del juego (mismo uid), puede leer `/data/user/0/com.mojang.minecraftpe/crash/`.
Nuevo módulo **`jni/crashdump_gatyo.h`** (quedó integrado, ver §4):

1. Hookea `__android_log_vprint` y `__android_log_write` con Dobby.
2. Cuando el mensaje formateado contiene `dump path:` y termina en `.dmp`,
   hace `fork()` + `execlp("sh","sh","-c","cp -f '<dmp>' /sdcard/... && chmod 0664 ...")`.
   - `fork` en contexto de señal es async-signal-safe; el hijo sobrevive al
     `exit()` del juego y completa la copia.
3. Al arranque del mod (`CrashDumpInit()`), además **copia los .dmp viejos** que
   existan — útil para dumps de crashes previos sin reproducir de nuevo.

**Lección 3 (bug que tuvimos que corregir):** el primer filtro buscaba `".dmp"`
dentro del `fmt` — pero Bedrock loguea `"…dump path: %s"`: el texto `.dmp` está
en el **argumento sustituido**, NO en el formato. Filtrar el `fmt` por
`"dump path"` y parsear el buffer **ya formateado** (`vsnprintf` sobre `va_list`
copiado con `va_copy`).

**Lección 4:** `cp` copia los permisos del origen (el dump es `0600`) y adb no
puede leer un `0600` del uid del juego → pegar `chmod 0664` después del copy.

**Lección 5:** Bedrock LIMPIA el directorio de dumps al arrancar — no confiar en
dump "ya existente": el exportador tiene que estar listo ANTES de reproducir el
crash (o reproducir con un build que ya lo traiga).

### 2.4 Parseo y simbolización del minidump

El .dmp es un **breakpad minidump** binario (formato de Microsoft). Se parseó con
script propio (viene en el repo: `tools/parse_minidump.py`; estructura clave):

| Stream | Qué es |
|---|---|
| 3 | Thread list (`MINIDUMP_THREAD` de 48 bytes → stack_start/size) |
| 4 | Module list (108 bytes c/u → base, size, nombre UTF-16) |
| 5 | Memory list (para leer la stack) |
| 6 | Exception stream: tid + `MINIDUMP_EXCEPTION_RECORD` (152 B fijo) + `ThreadContext` por LOCATOR (¡no inline!) |

Para **desenrollar el backtrace en arm64 sin symtab** se usa la cadena FP:
`x29 (fp)` apunta a `[fp_anterior, return_address]` — 8 y 8 bytes. Caminar
`fp` hasta 0 y resolver cada PC contra `mod_of(pc)`.

Resultado del dump (`shulker_crash.dmp`, thread 20029, code 11 = SIGSEGV):

```
addr   = 0x39f4f3            ← NO mapeada (module lookup = None)
x0     = 0x39f4d0            ← this truncado (mis 32 bits bajos de x1)
x1     = 0x750039f4d0        ← el valor REAL del que x0 era el truncado (0x...39f4d0!)
pc     = mcp+0xD3E3D8C       ← dentro de la original useItemOn
#01 fp = ReverseSigma+0x1987d8 ← NUESTRO hook
#02+   = cadena de Bedrock (useItemOn → …)
```

### 2.5 Qué es `ReverseSigma+0x1987d8` (simbolización del mod)

`build_native.sh` link con `-Wl,…,--strip-all` → el `.so` final no tiene symtab.
**Para simbolizar offsets del mod hay que re-compilar SIN strip** con la MISMA
fuente del crash. Se hizo una variante (`-Wl,--gc-sections` sin `--strip-all`)
y `nm --defined-only -S` sobre ese especial:

```
0x1987d8 → GameMode_FastBridge(...)  (hook de useItemOn)
```

Los offsets de `libminecraftpe.so` (0xCCC3650 = `GameMode::useItemOn (client)`
según `offsets.h`) corresponden al juego: las funciones internas de Bedrock
NO tienen símbolos, pero el frame #01 con el return-address de la llamada
del hook + los registros (x0 truncado) cuentan la historia completa.

### 2.6 Diagnóstico cerrado

El hook estaba declarado con firma de enteros:

```cpp
// ANTES (main.cpp ~línea 1232)
int GameMode_FastBridge(int a1, int a2, int *a3, int a4, int a5, int a6, int a7)
```

En ARM64 los primeros args son **punteros de 64 bits** (x0 = `this` de
`GameMode`, x1 = `ItemStack*` del toque). Al reenviar `old_GameMode_FastBridge(a1…a7)`
con tipos `int`, el compilador carga W0 (32 bits) → se pierde la mitad alta de x0
→ la original `useItemOn` recibe `this` truncado → deref → **SIGSEGV**.

Abrir shulker/cofre **pasa por `useItemOn`** (interacción con bloque), por eso
crasheaba apuntando ahí. Poner bloques era el mismo camino pero sin caer en
el path del deref del stack buffer.

## 3. El fix

```cpp
// main.cpp (build 44)
int (*old_GameMode_FastBridge)(void *a1, void *a2, int *a3, void *a4, void *a5, void *a6, void *a7);
int GameMode_FastBridge(void *a1, void *a2, int *a3, void *a4, void *a5, void *a6, void *a7) {
    if (panic) return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
    AcNoteItemUse(a2);
    AcPlacerOnUseItemOn(a1, a2, (Block *)a6, (const vec3_ti *)a3);
    AcHelperOnUseItemOn(a1, a2);
    if (fastBridge) {
        old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
        return 0;
    }
    return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
}
```

**Verificado:** el shulker abre sin crash (build 44 instalado a las 21:09, test del usuario).

Auditoría de los ~39 hooks del mod: todos declaran `void*`/punteros. Este era el único con `int`.
*(La rama `#else` de 32 bits sigue con 6 args `int…` — mismo patrón de bug si
alguna vez se porta a armeabi-v7a.)*

## 4. Cambios de archivos

| Archivo | Cambio |
|---|---|
| `Apollon_Client_ImGui/app/src/main/jni/main.cpp` | Firma de `GameMode_FastBridge` (arm64) `int → void*`; `#include "crashdump_gatyo.h"` + `CrashDumpInit()` en `hack_thread` |
| `Apollon_Client_ImGui/app/src/main/jni/crashdump_gatyo.h` | **NUEVO** — exportador de minidumps de Breakpad a `/sdcard` |
| `tools/parse_minidump.py` | **NUEVO** — parser de minidumps de Breakpad + backtrace por cadena FP |
| `tools/build_nostrip.sh` | **NUEVO** — compile sin `--strip-all` para simbolizar el `.so` del mod |
| `build/` | rebuilds de la herramienta durante la depuración (el contador de builds del `buildcount.txt` aumentó) |

## 5. Receta para el PRÓXIMO crash (checklist)

1. Conectar el device. `adb logcat -G 16M` y lanzar captura:
   `adb logcat -v time -b main,system,crash,events > /tmp/rep.log`
2. Reproducir el crash.
3. En la captura buscar:
   - `grep -E "Bedrock|Zygote.*signal|Breakpad"` → si aparece `dump path:` el
     build ya trae el exportador (§4) y el .dmp está en
     `/sdcard/Android/data/com.mojang.minecraftpe/files/games/com.mojang/crashdumps/`
     con chmod 0664 → `adb pull`.
   - `grep -E "died|killProcess|exited due"` → evidencia en el buffer system.
4. Parsear + desenrollar con `tools/parse_minidump.py` (FP-chain) y simbolizar
   contra build **unstripped** del mismo source (`tools/build_nostrip.sh`, ver
   §2.5). El módulo del crash indica si el bug es del mod (offsets de
   libReverseSigma) o de Bedrock (offsets de libminecraftpe).
5. Si el crash está en un hook tuyo con firma mal escrita (int en vez de void*),
   revisar SIEMPRE que el passthrough conserve los 64 bits superiores.

## 6. Notas del entorno

- Backup ADB: no es viable en HyperOS por defecto (timeout de 60 s + el input
  inyectado se ignora en diálogos seguros). Si un día hace falta, habilitar en
  Ajustes → Options de desarrollador → "USB debugging (Security settings)"
  (permite la inyección de input sobre diálogos seguros).
- El IDA DB `Minecraft-EDU_1.21.131.i64` es de OTRA versión (EDU 1.21.131); los
  offsets de `offsets.h` sí son para 1.21.111.
- El `.so` productivo sale stripado (`-Wl,…,--strip-all` en build_native.sh);
  para debugging de futuros crashes usar `tools/build_nostrip.sh` (mismo source,
  sin `--strip-all`) y `nm -C --defined-only -S` sobre el resultado.
- Dirección de las libs al momento del dump (por si se necesita cotejar):
  libminecraftpe 0x74606a5000+0xFEC2000; libReverseSigma 0x72fd41a000+0x25a000.
