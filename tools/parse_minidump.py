#!/usr/bin/env python3
# Parser concreto del minidump de Breakpad — ARM64.
# Uso: python3 tools/parse_minidump.py <ruta-al-dmp>
import struct
import sys

DMP = sys.argv[1] if len(sys.argv) > 1 else "shulker_crash.dmp"
data = open(DMP, "rb").read()

def rd(fmt, off):
    return struct.unpack_from(fmt, data, off)

def hx(x):
    return f"0x{x:x}"

magic, ver, nstreams, rvaDir, chksum, ts, flags = rd("<4sIIIIIQ", 0)
streams = {}
for i in range(nstreams):
    typ, dbsize, rva = rd("<III", rvaDir + 12 * i)
    streams.setdefault(typ, (dbsize, rva))

# --- módulos ---
dbs, rva = streams[4]
(cnt,) = rd("<I", rva)
mods = []
for i in range(cnt):
    o = rva + 4 + 108 * i
    base, size, cksum, tstamp, namerva = rd("<QIIII", o)
    nlen, nrva = rd("<II", namerva)
    name = data[nrva + 8: nrva + 8 + nlen].decode("utf-16-le", "ignore").rstrip("\x00")
    mods.append((base, size, name))
mods.sort()

def mod_of(addr):
    for base, size, name in mods:
        if base <= addr < base + size:
            tail = name.split("/")[-1]
            return base, (tail if tail else name)
    return None

# --- memoria capturada ---
mem = []
if 5 in streams:
    dbs, rva = streams[5]
    (cnt,) = rd("<I", rva)
    for i in range(cnt):
        o = rva + 4 + 16 * i
        start = rd("<Q", o)[0]
        dsz, drva = rd("<II", o + 8)
        mem.append((start, dsz, drva))

def read_mem(addr, n):
    for start, sz, rva in mem:
        if start <= addr < start + sz:
            p = rva + (addr - start)
            return data[p: p + min(n, start + sz - addr)]
    return None

def u64(a):
    b = read_mem(a, 8)
    return struct.unpack("<Q", b)[0] if b else None

# --- threads ---
threads = {}
if 3 in streams:
    dbs, rva = streams[3]
    (cnt,) = rd("<I", rva)
    for i in range(cnt):
        o = rva + 4 + 48 * i
        tid = rd("<I", o)[0]
        teb = rd("<Q", o + 16)[0]
        ststart = rd("<Q", o + 24)[0]
        dsz, drva = rd("<II", o + 32)
        threads[tid] = dict(teb=teb, stack_start=ststart, stack_size=dsz, stack_rva=drva)

# --- excepción / contexto ---
dbs, rva = streams[6]
tid = rd("<I", rva)[0]
o = rva + 8   # MINIDUMP_EXCEPTION_RECORD (152 bytes fijos)
code, eflags = rd("<II", o)
exaddr = rd("<Q", o + 16)[0]
nparams = rd("<I", o + 24)[0]
info = rd("<16Q", o + 32)[:nparams] if nparams else []
print(f"[EXC] tid={tid} code={code}(SIGSEGV=11) addr={hx(exaddr)} nparams={nparams}")
for i, p in enumerate(info):
    print(f"  info[{i}] = {hx(p)}")
print(f"  fault module: {hx(exaddr)} -> {mod_of(exaddr)}")

# ThreadContext LOCATION después del record: rva+8+152
(clen, crva) = rd("<II", rva + 8 + 152)
ctx = crva
ctxflags, cpsr = rd("<II", ctx)
regs = rd("<31Q", ctx + 8)      # x0..x30 (x30 = LR)
sp = rd("<Q", ctx + 8 + 31 * 8)[0]
pc = rd("<Q", ctx + 8 + 32 * 8)[0]
v = {f"x{i}": regs[i] for i in range(31)}
v["sp"] = sp
v["pc"] = pc
v["lr"] = regs[30]
v["fp"] = regs[29]
def label(addr):
    m = mod_of(addr)
    if not m:
        return ""
    b, n = m
    off = addr - b
    tag = n if n else f"mod@{hx(b)}"
    return f"{tag}+{hx(off)}"
for k in ("pc", "lr", "fp", "sp", "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8"):
    print(f"  {k}={hx(v[k])} {label(v[k])}")
print(f"  cpsr={hx(cpsr)} ctxflags={hx(ctxflags)}")

t = threads.get(tid)
if t:
    print(f"  crash-thread stack: {hx(t['stack_start'])}..{hx(t['stack_start']+t['stack_size'])}")

# --- unwind por cadena FP ---
print("\n=== BACKTRACE (fp-chain) ===")
fpc, ffp = pc, v['fp']
for i in range(60):
    mm = mod_of(fpc)
    frames_entry = (fpc, mm)
    if mm:
        print(f"  #{i:02d} {hx(fpc)}  {mm[1]}+{hx(fpc - mm[0])}")
    else:
        print(f"  #{i:02d} {hx(fpc)}  ???")
    nf = u64(ffp)
    ra = u64(ffp + 8)
    if nf is None or ra is None or nf == 0 or ra == 0:
        break
    ffp, fpc = nf, ra

# posibles return-addresses en la stack
if t:
    print("\n=== STACK raw: celdas que apuntan a minecraftpe/ReverseSigma ===")
    for off in range(0, min(t["stack_size"], 8000), 8):
        val = u64(t["stack_start"] + off)
        while val:
            m2 = mod_of(val)
            if m2 and m2[1] in ("libminecraftpe.so", "libReverseSigma.so"):
                print(f"  +{hx(off)}: {hx(val)} {m2[1]}+{hx(val-m2[0])}")
            break
