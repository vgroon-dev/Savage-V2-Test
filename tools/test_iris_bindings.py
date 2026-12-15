#!/usr/bin/env python3
"""Check Iris's pinned Android ABI against an ELF, without executing game code."""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
manifest = json.loads((ROOT / 'docs/iris_native_bindings.json').read_text())
binary = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'mc/lib/arm64-v8a/libminecraftpe.so'
data = binary.read_bytes()
assert hashlib.sha256(data).hexdigest() == manifest['sha256'], 'Different Minecraft binary'
header = (ROOT / 'Apollon_Client_ImGui/app/src/main/jni/iris_bindings.h').read_text()
for name, entry in manifest['functions'].items():
    address = int(entry['rva'], 16)
    expected = bytes.fromhex(entry['bytes'])
    assert data[address:address + len(expected)] == expected, name
    assert re.search(rf'constexpr uintptr_t {name} = 0x{address:X};', header), name
    assert '{' + name + ', "' + ''.join('\\x%02x' % b for b in expected) + '"}' in header, name

# The ARM64 code section uses VA == file offset. Vtables reside in a later
# PT_LOAD and need ELF relative relocations; file pointer bytes alone are zero.
shoff, = struct.unpack_from('<Q', data, 0x28)
entsize, count, = struct.unpack_from('<HH', data, 0x3A)
relocations = {}
for index in range(count):
    section = struct.unpack_from('<IIQQQQIIQQ', data, shoff + index * entsize)
    if section[1] != 4:  # SHT_RELA
        continue
    offset, size = section[4:6]
    for at in range(offset, offset + size, 24):
        address, info, value = struct.unpack_from('<QQq', data, at)
        if info & 0xFFFFFFFF == 1027:  # R_AARCH64_RELATIVE
            relocations[address] = value
for address, expected in manifest['vtable_links'].items():
    assert relocations.get(int(address, 16)) == int(expected, 16), address
print(f"Iris ABI: SHA-256, {len(manifest['functions'])} function signatures and {len(manifest['vtable_links'])} vtable links OK")
