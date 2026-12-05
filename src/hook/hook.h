// Function-replacement registry.
//
// The rebuild runs inside the original RT3.exe (imagebase 0x400000, fixed).
// Every reimplemented function registers itself with the address of the
// original it replaces; at startup the DLL patches a JMP at that address.
// This keeps the game playable while functions are rewritten one by one, and
// lets every replacement be switched off again from rt3re.ini to compare
// against the original.
#pragma once
#include <stdint.h>

// The game's own data (the exe's .data and .bss without the libraries' blocks, tools/libdata.py)
// moved into memory of our own: g_rt3Data is a copy of the exe's data section made at startup
// (src/hook/hook.cpp OwnData), or null while the game's data stays in the exe (the default; a
// check that switches rewrites off runs original code, which needs the exe's addresses).
// rt3::Data(a) is where the value at exe address a is. The mapping keeps the layout, so an
// address computed from a mapped one stays right.
extern "C" unsigned char* g_rt3Data;
namespace rt3 {
constexpr uint32_t kDataStart = 0x5ed000u, kDataEnd = 0xdbc8e0u;
inline bool InGameData(uint32_t a) { return a - 0x5ed080u < 0x625c88u - 0x5ed080u || a - 0x62b240u < 0xdb7df0u - 0x62b240u; }
inline void* Data(uint32_t a) { return g_rt3Data && InGameData(a) ? (void*)(g_rt3Data + (a - kDataStart)) : (void*)(uintptr_t)a; }
}  // namespace rt3

namespace hook {

struct Entry {
    uint32_t    addr;   // original function VA in RT3.exe
    void*       impl;   // our replacement (same calling convention)
    const char* name;   // section/key in rt3re.ini
    Entry*      next;
};

// Registers at static-init time; see RT3_REPLACE.
struct Registrar {
    Registrar(uint32_t addr, void* impl, const char* name);
};

// The rewrite registered for an exe address (null if none). Tests use it to
// redirect a function for both callers: original code calls the exe address,
// rewritten code calls the rewrite directly.
void* Find(uint32_t addr);

// Writes all enabled JMPs. Called once from DllMain. A switched-off entry's
// rewrite gets a JMP to the original (direct calls from rewritten code).
int InstallAll(const char* iniPath);
// Whether InstallAll put every registered rewrite in place (no function left the original's).
bool AllOurOwn();

// Moves the game's data into memory of our own (rt3::Data); hook.cpp. Only when every
// function is our own.
bool OwnData(bool edgePages, void (*logFn)(const char*, ...) = nullptr);

// Undoes that JMP for a rewrite that something else calls on purpose (the
// harness's traced save writers).
void Unredirect(void* impl);

// Writes "addr name calls" per replacement (only counted with RT3RE_COVERAGE set).
// A replacement switched off is probed once instead: 1 if its original ran.
void DumpCoverage(const char* path);

// RT3RE_TRACE=<hex addr>,...: logs every call of those exe functions through
// `log` ("T <addr> ret <return address> ecx <ecx>"), for debugging a difference.
void TraceFromEnv(void (*log)(const char*, ...));

// Probes every registered exe function (difftests with RT3RE_COVERAGE set:
// which originals actually ran during the tests).
void ProbeAll();

// Pointer to an original function, for calling code not yet rewritten.
template <typename T> inline T Orig(uint32_t addr) { return reinterpret_cast<T>(addr); }

// The current target of the CALL rel32 at `site` in the exe. The determinism
// harness (src/harness.cpp) redirects two such call sites; rewrites of their
// callers go through this so the redirect still applies.
template <typename T> inline T CallTarget(uint32_t site) {
    return reinterpret_cast<T>(site + 5 + *reinterpret_cast<const int32_t*>(site + 1));
}

// A game global by its exe address (where it is now: rt3::Data).
template <typename T> inline T& Global(uint32_t addr) { return *reinterpret_cast<T*>(::rt3::Data(addr)); }

// A global used as another type than its listed one (core/globals.h): the
// same memory, read and written as T.
template <typename T, typename U> inline T& As(U& g) {
    return *reinterpret_cast<T*>(const_cast<void*>(reinterpret_cast<const volatile void*>(&g)));
}

} // namespace hook

// The original's float-to-integer conversion (_ftol at 0x5a10d0), value in ST0
// (popped), result in EDX:EAX; ECX is used. For inline asm ("call Rt3_Ftol");
// src/core/ftol.cpp.
extern "C" void Rt3_Ftol();

// The game's read-only data (.rdata: constants, tables, strings) as the
// rewrite's own copy (src/core/rdata.cpp, generated from RT3.exe at build
// time): Rdata(a) is where the value at exe address a is, in the copy when a
// lies in .rdata, else a itself. Constants, tables and strings come from the
// copy (no code compares those pointers or keeps them in a saved game; the
// game checks match); vtables still are exe addresses.
extern "C" const unsigned char g_rt3Rdata[];
namespace rt3 {
constexpr uint32_t kRdataStart = 0x5c8000u, kRdataSize = 0x24adcu;
// The exe address a pointer into the copy stands for (other pointers unchanged).
// (a pointer into the copy of the game's data, rt3::Data, too)
inline uint32_t ExeOf(const void* p) {
    uint32_t d = (uint32_t)(uintptr_t)p - (uint32_t)(uintptr_t)g_rt3Rdata;
    if (d < kRdataSize) return kRdataStart + d;
    d = (uint32_t)(uintptr_t)p - (uint32_t)(uintptr_t)g_rt3Data;
    if (g_rt3Data && d < kDataEnd - kDataStart && InGameData(kDataStart + d)) return kDataStart + d;
    return (uint32_t)(uintptr_t)p;
}
inline const void* Rdata(uint32_t a) {
#ifdef RT3_DIFFTESTS
    // The difftests (build.bat, test DLL only) compare the rewrite's logic with the original's
    // and patch vtables and import slots in the image for their stubs: there the rewrite reads
    // the image, as the original does. The game checks run on the copy.
    return (const void*)(uintptr_t)a;
#else
    // (outside .rdata: the game's writable data where it is now, rt3::Data)
    return a - kRdataStart < kRdataSize ? (const void*)(g_rt3Rdata + (a - kRdataStart)) : Data(a);
#endif
}
// The vtable of object o, read from the copy: objects keep the exe address of
// their vtable (it is their type, and saved games hold it), and a virtual call
// takes the entry from the copy. A COM object's table lies outside the image and
// is used as it is.
inline void** Vtbl(const void* o) { return (void**)Rdata(*(const uint32_t*)o); }
// A pointer read from the game's data: an exe address of a constant or a string (.rdata) or of
// the game's data is where that lives now; any other pointer is returned as it is.
template <typename T> inline T* Mapped(T* p) { return (T*)Rdata((uint32_t)(uintptr_t)p); }
// A typed object's vtable (its member `vtbl`, an exe address), read from the copy.
template <typename T> inline auto VtOf(T* o) -> decltype(o->vtbl) { return (decltype(o->vtbl))Rdata((uint32_t)(uintptr_t)o->vtbl); }
}  // namespace rt3

// thiscall methods are reimplemented as __fastcall(this, edx_unused, args...).
// Keeps a function out of line so the UI difftests can redirect every call to
// it (tests/test_ui.cpp patches the entry point).
#define RT3_NOINLINE __declspec(noinline)

// The registrar's name carries the line: one function may be registered at
// two addresses (an exe duplicate) in the same file.
#define RT3_CAT2(a, b) a##b
#define RT3_CAT(a, b) RT3_CAT2(a, b)
#define RT3_REPLACE(addr, fn) \
    static hook::Registrar RT3_CAT(rt3_reg_##fn##_, __LINE__)(addr, (void*)&fn, #fn)
