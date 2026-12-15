#pragma once
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

// A vtable contains pointers, not executable instructions. Android can deny
// adding EXEC to a RELRO/data page even when a private READ|WRITE mapping is
// allowed. Preserve the mapping's permissions instead of using a code patch.
namespace GatyoVtable {
inline bool replace(uintptr_t address, void* replacement, void** original, std::string* error = nullptr) {
    auto fail = [&](const std::string& reason) { if (error) *error = reason; return false; };
    if (!address || !replacement || !original || address % alignof(uintptr_t)) return fail("slot de vtable invalido");
    FILE* maps = fopen("/proc/self/maps", "r");
    if (!maps) return fail(std::string("leer permisos: ") + strerror(errno));
    char line[1024], permissions[5]{};
    unsigned long long begin = 0, end = 0;
    bool found = false;
    while (fgets(line, sizeof(line), maps)) {
        if (sscanf(line, "%llx-%llx %4s", &begin, &end, permissions) == 3 &&
            address >= begin && address < end && end - address >= sizeof(uintptr_t)) { found = true; break; }
    }
    fclose(maps);
    if (!found || permissions[0] != 'r' || permissions[2] == 'x') return fail("la vtable no esta en una pagina de datos legible");
    int protection = PROT_READ | (permissions[1] == 'w' ? PROT_WRITE : 0);
    long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) return fail("tamano de pagina invalido");
    uintptr_t page = address - address % uintptr_t(pageSize);
    if (!(protection & PROT_WRITE) && mprotect(reinterpret_cast<void*>(page), pageSize, PROT_READ | PROT_WRITE))
        return fail(std::string("escribir vtable: ") + strerror(errno));
    auto* slot = reinterpret_cast<uintptr_t*>(address);
    uintptr_t previous = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    // Publish the original target before the replacement becomes callable.
    *original = reinterpret_cast<void*>(previous);
    __atomic_store_n(slot, reinterpret_cast<uintptr_t>(replacement), __ATOMIC_RELEASE);
    if (!(protection & PROT_WRITE) && mprotect(reinterpret_cast<void*>(page), pageSize, protection)) {
        int saved = errno;
        __atomic_store_n(slot, previous, __ATOMIC_RELEASE);
        mprotect(reinterpret_cast<void*>(page), pageSize, protection);
        return fail(std::string("restaurar permisos de vtable: ") + strerror(saved));
    }
    if (error) error->clear();
    return true;
}
}
