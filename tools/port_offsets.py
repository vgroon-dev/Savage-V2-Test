#!/usr/bin/env python3
"""
port_offsets.py - reancla offsets.h de un libminecraftpe.so a otro.

Entre hotfixes las funciones se recompilan y se desplazan, pero el cuerpo
sigue siendo identico byte a byte en la mayoria de los casos. El script
empareja funciones por contenido (exigiendo coincidencia unica) y recalcula
cada offset conservando el delta dentro de la funcion.

Uso:
    python3 tools/port_offsets.py viejo.so nuevo.so
    python3 tools/port_offsets.py viejo.so nuevo.so --write
"""
import argparse
import bisect
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OFFSETS_H = os.path.join(ROOT, "Apollon_Client_ImGui/app/src/main/jni/offsets.h")


def read_sections(data):
    if data[4] == 2:
        e_shoff, = struct.unpack_from("<Q", data, 0x28)
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x3A)
        HDR = struct.Struct("<IIQQQQIIQQ")
    else:
        e_shoff, = struct.unpack_from("<I", data, 0x20)
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x2E)
        HDR = struct.Struct("<IIIIIIIIII")
    sh = HDR.unpack_from(data, e_shoff + e_shstrndx * e_shentsize)
    shstr = data[sh[4]:sh[4] + sh[5]]
    out = {}
    for i in range(e_shnum):
        f = HDR.unpack_from(data, e_shoff + i * e_shentsize)
        end = shstr.find(b"\0", f[0])
        out[shstr[f[0]:end].decode("latin1")] = (f[3], f[4], f[5])
    return out


def fde_starts(data, sections):
    off = sections[".eh_frame_hdr"][1]
    count, = struct.unpack_from("<I", data, off + 8)
    return sorted(off + struct.unpack_from("<i", data, off + 12 + i * 8)[0] for i in range(count))



def normalize_aarch64(body):
    """Neutraliza operandos PC-relativos para comparar funciones que solo
    cambiaron de direccion (bl, b, adrp, ldr literal, cbz...)."""
    out = bytearray()
    for i in range(0, len(body) - 3, 4):
        insn = struct.unpack_from("<I", body, i)[0]
        if insn & 0xFC000000 == 0x94000000 or insn & 0xFC000000 == 0x14000000:
            insn &= 0xFC000000            # bl / b
        elif insn & 0xFF000010 == 0x54000000:
            insn &= 0xFF000010            # b.cond
        elif insn & 0x7F000000 in (0x34000000, 0x35000000, 0x36000000, 0x37000000):
            insn &= 0x7F000000            # cbz / cbnz / tbz / tbnz
        elif insn & 0x9F000000 in (0x10000000, 0x90000000):
            insn &= 0x9F00001F            # adr / adrp
        elif insn & 0x3B000000 == 0x18000000:
            insn &= 0xFF00001F            # ldr literal
        out += struct.pack("<I", insn)
    return bytes(out)

def all_occurrences(haystack, needle, limit=8):
    out = []
    pos = haystack.find(needle)
    while pos != -1 and len(out) < limit:
        out.append(pos)
        pos = haystack.find(needle, pos + 1)
    return out


def parse_enum(header, namespace):
    src = open(header, encoding="utf-8", errors="ignore").read()
    m = re.search(r"namespace\s+%s\s*\{(.*?)\n\s*\};" % namespace, src, re.S)
    return re.findall(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*,?\s*//\s*(.*)", m.group(1)) if m else None


def locate(old, old_starts, new, new_starts, addr):
    """Devuelve (nueva_direccion, motivo) o (None, motivo)."""
    new_set = set(new_starts)
    i = bisect.bisect_right(old_starts, addr) - 1
    if i < 0:
        return None, "fuera de .text"
    start = old_starts[i]
    delta = addr - start
    end = old_starts[i + 1] if i + 1 < len(old_starts) else len(old)
    body = old[start:end]

    # 1) por prefijo de funcion, exigiendo coincidencia unica en un inicio de funcion
    for width in (160, 128, 96, 80, 64, 48, 32):
        if len(body) < width:
            continue
        hits = [h for h in all_occurrences(new, body[:width]) if h in new_set]
        if len(hits) == 1:
            return hits[0] + delta, "funcion"

    # 1b) comparacion normalizada (ignora operandos pc-relativos)
    norm = normalize_aarch64(body)
    if norm:
        for width in (256, 192, 128, 96, 64, 48):
            if len(norm) < width:
                continue
            needle = norm[:width]
            hits = []
            for start_new in new_starts:
                end_new = min(start_new + len(body), len(new))
                if normalize_aarch64(new[start_new:end_new])[:width] == needle:
                    hits.append(start_new)
                    if len(hits) > 4:
                        break
            if len(hits) == 1:
                return hits[0] + delta, "normalizada"

    # 2) por ventana alrededor del offset
    for width in (64, 48, 32, 24, 16):
        back = min(12, delta)
        begin = addr - back
        if begin < start or begin + width > end:
            continue
        hits = all_occurrences(new, old[begin:begin + width])
        if len(hits) == 1:
            return hits[0] + back, "ventana"
        hits = [h for h in hits if h in new_set]
        if len(hits) == 1:
            return hits[0] + back, "ventana"

    return None, "ambiguo o modificado"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("old")
    ap.add_argument("new")
    ap.add_argument("--namespace", default="Offsets64")
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()

    old = open(args.old, "rb").read()
    new = open(args.new, "rb").read()
    so = read_sections(old)
    sn = read_sections(new)
    old_starts = fde_starts(old, so)
    new_starts = fde_starts(new, sn)

    entries = parse_enum(OFFSETS_H, args.namespace)
    if not entries:
        print("no encontre el namespace", file=sys.stderr)
        return 2

    text_lo, text_hi = sn[".text"][0], sn[".text"][0] + sn[".text"][2]
    resolved, unresolved = [], []

    for name, val, comment in entries:
        addr = int(val, 16)
        if not (text_lo <= addr < text_hi):
            # dato (.rodata): si el byte a byte coincide, se queda igual
            if addr < len(old) and addr < len(new) and old[addr:addr + 16] == new[addr:addr + 16]:
                resolved.append((name, addr, addr, comment, "dato"))
            else:
                unresolved.append((name, addr, comment, "dato movido"))
            continue
        new_addr, how = locate(old, old_starts, new, new_starts, addr)
        if new_addr is None or not (text_lo <= new_addr < text_hi):
            unresolved.append((name, addr, comment, how))
        else:
            resolved.append((name, new_addr, addr, comment, how))

    total = len(entries)
    print(f"{args.namespace}: {len(resolved)}/{total} reanclados ({100.0*len(resolved)/total:.1f}%)")
    for name, new_addr, old_addr, comment, how in resolved:
        print(f"  {name:22s} {old_addr:#012x} -> {new_addr:#012x}  [{how}]  {comment[:36]}")
    if unresolved:
        print("\nsin resolver:")
        for name, addr, comment, why in unresolved:
            print(f"  {name:22s} {addr:#012x}  {why:22s} {comment[:36]}")

    if args.write and not unresolved:
        src = open(OFFSETS_H, encoding="utf-8").read()
        mapping = {name: addr for name, addr, _, _, _ in resolved}
        start = src.index("namespace " + args.namespace)
        end = src.index("};", start)
        block = src[start:end]

        def repl(m):
            name = m.group(1)
            return f"{name} = {mapping[name]:#x},{m.group(2)}" if name in mapping else m.group(0)

        block = re.sub(r"(\w+)\s*=\s*0x[0-9A-Fa-f]+\s*,(//.*)", repl, block)
        open(OFFSETS_H, "w", encoding="utf-8").write(src[:start] + block + src[end:])
        print("\noffsets.h actualizado")
    return 0


if __name__ == "__main__":
    sys.exit(main())
