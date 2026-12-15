#!/usr/bin/env python3
"""
check_so.py - valida offsets.h contra un libminecraftpe.so (arm64 / arm32 / x86_64).

Uso:
    python3 tools/check_so.py mc/lib/arm64-v8a/libminecraftpe.so
    python3 tools/check_so.py mc/lib/arm64-v8a/libminecraftpe.so --verbose

Que hace:
  - lee los offsets desde Apollon_Client_ImGui/app/src/main/jni/offsets.h
  - extrae la tabla FDE de .eh_frame_hdr: cada entrada es el inicio de una funcion
  - compara cada offset contra la tabla
  - distingue hooks (deben ser inicio de funcion) de byte-patches (no)
  - verifica que las direcciones caigan dentro de .text (codigo) y no en .rodata
  - imprime un porcentaje de compatibilidad y los offsets sospechosos

Salida: exit code 0 si compatibilidad >= 90%, 1 si no.
"""
import argparse
import bisect
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OFFSETS_H = os.path.join(ROOT, "Apollon_Client_ImGui/app/src/main/jni/offsets.h")

# entradas usadas con A64HookFunction / MSHook: tienen que ser inicios de funcion
HOOK_TARGETS = {
    "NoNametags", "Block_getRenderLayer", "ClientInstanceOnTick", "Subtitle",
    "ShowPaperdoll", "SetupFog", "GetMaxPlayers", "UnlockMarket", "InMainMenu",
    "InLanGame1", "InLanGame2", "Fov", "FogState", "FastDrop", "SpeedHack",
    "NormalTick", "Intersects", "PlayerAuthInput", "WaterTrigger1",
    "WaterTrigger2", "WaterTrigger3", "JumpHack", "WaterSpeed", "LavaSpeed",
    "Gravity", "FastBridge", "BlockReach",
}

GREEN, RED, YELLOW, DIM, RESET = "\033[32m", "\033[31m", "\033[33m", "\033[2m", "\033[0m"


def colorize(txt, color, enabled=True):
    return f"{color}{txt}{RESET}" if enabled else txt


def read_elf_sections(data):
    """Devuelve {nombre: (vaddr, offset, size)}."""
    is64 = data[4] == 2
    if is64:
        e_shoff, = struct.unpack_from("<Q", data, 0x28)
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x3A)
        HDR = struct.Struct("<IIQQQQIIQQ")
    else:
        e_shoff, = struct.unpack_from("<I", data, 0x20)
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x2E)
        HDR = struct.Struct("<IIIIIIIIII")

    sh = HDR.unpack_from(data, e_shoff + e_shstrndx * e_shentsize)
    shstr_off, shstr_size = sh[4], sh[5]
    shstr = data[shstr_off:shstr_off + shstr_size]

    sections = {}
    for i in range(e_shnum):
        f = HDR.unpack_from(data, e_shoff + i * e_shentsize)
        name_off, sh_type = f[0], f[1]
        addr, off, size = f[3], f[4], f[5]
        end = shstr.find(b"\0", name_off)
        name = shstr[name_off:end].decode("latin1")
        sections[name] = (addr, off, size, sh_type)
    return sections


def parse_fde_starts(data, eh_hdr_off):
    """Lee .eh_frame_hdr y devuelve la lista ordenada de inicios de funcion."""
    ptr_enc, count_enc, table_enc = data[eh_hdr_off + 1], data[eh_hdr_off + 2], data[eh_hdr_off + 3]
    if (ptr_enc >> 4) != 0x01 or count_enc != 0x03 or (table_enc >> 4) != 0x03:
        raise ValueError(f"encodings no soportados (ptr={ptr_enc:#x} cnt={count_enc:#x} tbl={table_enc:#x})")

    count, = struct.unpack_from("<I", data, eh_hdr_off + 8)
    table = eh_hdr_off + 12
    starts = []
    for i in range(count):
        rel, = struct.unpack_from("<i", data, table + i * 8)
        starts.append(eh_hdr_off + rel)
    starts.sort()
    return starts


def parse_offsets(header_path):
    """{namespace: [(nombre, valor, comentario)]}"""
    src = open(header_path, encoding="utf-8", errors="ignore").read()
    result = {}
    for m in re.finditer(r"namespace\s+(\w+)\s*\{(.*?)\n\s*\};", src, re.S):
        ns, body = m.group(1), m.group(2)
        if not body.lstrip().startswith("enum"):
            body = re.sub(r"^.*?enum\s*\w*\s*\{", "", body, flags=re.S)
        entries = re.findall(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*,?\s*//\s*(.*)", body)
        if entries:
            result[ns] = [(n, int(v, 16), c.strip()) for n, v, c in entries]
    return result


def analyze(path, ns, entries, verbose, use_color):
    data = open(path, "rb").read()
    sections = read_elf_sections(data)
    if ".eh_frame_hdr" not in sections:
        print("error: el binario no tiene .eh_frame_hdr", file=sys.stderr)
        return 1

    eh_addr, eh_off, eh_size, _ = sections[".eh_frame_hdr"]
    starts = parse_fde_starts(data, eh_off)
    start_set = set(starts)
    text_addr, text_off, text_size, _ = sections.get(".text", (0, 0, 0, 0))
    rodata_addr, rodata_off, rodata_size, _ = sections.get(".rodata", (0, 0, 0, 0))

    print(f"binario    : {os.path.basename(path)}  ({len(data):,} bytes)")
    print(f"namespace  : {ns}  ({len(entries)} offsets)")
    print(f".text      : {text_addr:#x} .. {text_addr + text_size:#x}")
    print(f".rodata    : {rodata_addr:#x} .. {rodata_addr + rodata_size:#x}")
    print(f"FDE/funcs  : {len(starts):,}")
    print()

    ok = suspicious = 0
    rows = []
    for name, addr, comment in entries:
        is_hook = name in HOOK_TARGETS
        in_text = text_addr <= addr < text_addr + text_size
        in_rodata = rodata_addr <= addr < rodata_addr + rodata_size
        at_start = addr in start_set

        if in_rodata:
            status = "rodata"
            note = "cae en .rodata, no es codigo"
        elif not in_text:
            status = "fuera"
            note = "fuera de .text"
        elif is_hook and not at_start:
            status = "hook-no-func"
            i = bisect.bisect_left(starts, addr)
            prev = addr - starts[i - 1] if i else -1
            note = f"hook a mitad de funcion (+{prev:#x}) -> cuelga"
        elif not is_hook and not at_start:
            i = bisect.bisect_left(starts, addr)
            prev = starts[i] - addr if i < len(starts) else -1
            # un byte-patch puede apuntar a cualquier instruccion; solo se marca
            # como sospechoso si cae en un hueco enorme (probablemente datos)
            status = "patch-ok" if 0 <= prev <= 0x2000 else "patch-raro"
            note = "instruccion interior (ok)" if status == "patch-ok" else "posible dato"
        else:
            status = "ok"
            note = "inicio de funcion"

        if status in ("ok", "patch-ok"):
            ok += 1
            mark = colorize("OK ", GREEN, use_color)
        elif status == "patch-raro":
            suspicious += 1
            mark = colorize("~~ ", YELLOW, use_color)
        else:
            suspicious += 1
            mark = colorize("BAD", RED, use_color)

        rows.append((mark, name, addr, status, note, comment))

    for mark, name, addr, status, note, comment in rows:
        if verbose or status not in ("ok", "patch-ok"):
            print(f"[{mark}] {name:22s} {addr:#012x}  {note:38s} {DIM if use_color else ''}{comment[:34]}")

    total = len(entries)
    pct = 100.0 * ok / total if total else 0.0
    print()
    print(f"compatibles: {ok}/{total}  ({pct:.1f}%)   sospechosos: {suspicious}")

    if pct >= 90:
        print(colorize("\nVEREDICTO: build compatible. se puede hookear.", GREEN, use_color))
        return 0
    if pct >= 50:
        print(colorize("\nVEREDICTO: build parcial. algunos hooks van a crashear.", YELLOW, use_color))
        return 1
    print(colorize("\nVEREDICTO: build incorrecto. no usar con estos offsets.", RED, use_color))
    return 1


def detect_namespace(data):
    if data[4] != 2:
        return "Offsets", "Offsets86_64"
    machine, = struct.unpack_from("<H", data, 0x12)
    return ("Offsets64", "Offsets") if machine == 0xB7 else ("Offsets86_64", "Offsets")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("so", help="ruta a libminecraftpe.so")
    ap.add_argument("--verbose", "-v", action="store_true", help="mostrar todos los offsets")
    ap.add_argument("--no-color", action="store_true")
    args = ap.parse_args()

    use_color = sys.stdout.isatty() and not args.no_color
    data = open(args.so, "rb").read()
    primary, fallback = detect_namespace(data)

    all_ns = parse_offsets(OFFSETS_H)
    entries = all_ns.get(primary) or all_ns.get(fallback)
    if not entries:
        print(f"error: no encontre el namespace {primary} en offsets.h", file=sys.stderr)
        return 2

    return analyze(args.so, primary, entries, args.verbose, use_color)


if __name__ == "__main__":
    sys.exit(main())
