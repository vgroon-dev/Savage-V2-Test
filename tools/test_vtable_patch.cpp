#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

static int executableRequests = 0;
static bool rejectWrite = false, rejectRestoreOnce = false;
static int filteredMprotect(void* address, size_t length, int protection) {
    if (protection & PROT_EXEC) { ++executableRequests; errno = EACCES; return -1; }
    if (rejectWrite && (protection & PROT_WRITE)) { errno = EACCES; return -1; }
    if (rejectRestoreOnce && protection == PROT_READ) { rejectRestoreOnce = false; errno = EACCES; return -1; }
    return mprotect(address, length, protection);
}
#define mprotect filteredMprotect
#include "vtable_patch_gatyo.h"
#undef mprotect

static int first() { return 1; }
static int second() { return 2; }
static int third() { return 3; }
static std::string mapping(uintptr_t address) {
    FILE* file = fopen("/proc/self/maps", "r"); assert(file);
    char line[1024], perms[5]{}; unsigned long long start, end;
    while (fgets(line, sizeof(line), file)) if (sscanf(line, "%llx-%llx %4s", &start, &end, perms) == 3 && address >= start && address < end) break;
    fclose(file); return perms;
}
int main() {
    long size = sysconf(_SC_PAGESIZE);
    void* page = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(page != MAP_FAILED);
    auto* slot = static_cast<uintptr_t*>(page);
    uintptr_t address = reinterpret_cast<uintptr_t>(slot);
    *slot = reinterpret_cast<uintptr_t>(first);
    assert(mprotect(page, size, PROT_READ) == 0);
    void* original = nullptr; std::string error;
    assert(GatyoVtable::replace(address, reinterpret_cast<void*>(second), &original, &error));
    assert(original == reinterpret_cast<void*>(first));
    assert(reinterpret_cast<int (*)()>(*slot)() == 2 && reinterpret_cast<int (*)()>(original)() == 1);
    assert(mapping(address) == "r--p" && executableRequests == 0 && error.empty());
    assert(GatyoVtable::replace(address, reinterpret_cast<void*>(third), &original, &error));
    assert(original == reinterpret_cast<void*>(second) && mapping(address) == "r--p"); // chained hook
    rejectWrite = true;
    assert(!GatyoVtable::replace(address, reinterpret_cast<void*>(first), &original, &error));
    assert(*slot == reinterpret_cast<uintptr_t>(third) && mapping(address) == "r--p" && !error.empty());
    rejectWrite = false; rejectRestoreOnce = true;
    assert(!GatyoVtable::replace(address, reinterpret_cast<void*>(first), &original, &error));
    assert(*slot == reinterpret_cast<uintptr_t>(third) && mapping(address) == "r--p"); // rollback on restore failure
    assert(!GatyoVtable::replace(address + 1, reinterpret_cast<void*>(first), &original));
    assert(!GatyoVtable::replace(address, nullptr, &original));
    assert(!GatyoVtable::replace(reinterpret_cast<uintptr_t>(first), reinterpret_cast<void*>(second), &original));
    assert(executableRequests == 0);
    assert(mprotect(page, size, PROT_READ | PROT_WRITE) == 0);
    assert(GatyoVtable::replace(address, reinterpret_cast<void*>(first), &original));
    assert(mapping(address) == "rw-p" && reinterpret_cast<int (*)()>(*slot)() == 1);
    munmap(page, size);
    puts("vtable: RW-only patching, permission restoration, chaining and failure rollback OK");
}
