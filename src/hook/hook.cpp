#include "hook.h"
#include <windows.h>
#include <intrin.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// The game's data in memory of our own (hook.h rt3::Data); null: still in the exe.
extern "C" unsigned char* g_rt3Data = nullptr;

namespace hook {

static Entry* g_head;

Registrar::Registrar(uint32_t addr, void* impl, const char* name) {
    static Entry pool[8192];
    static int used;
    Entry* e = &pool[used++];
    e->addr = addr; e->impl = impl; e->name = name; e->next = g_head;
    g_head = e;
}

void* Find(uint32_t addr) {
    for (Entry* e = g_head; e; e = e->next)
        if (e->addr == addr) return e->impl;
    return nullptr;
}

static bool WriteJmp(uint32_t at, void* to) {
    DWORD old;
    uint8_t* p = reinterpret_cast<uint8_t*>(at);
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    p[0] = 0xE9;
    *reinterpret_cast<int32_t*>(p + 1) = int32_t(uintptr_t(to) - (at + 5));
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    return true;
}

// Coverage (RT3RE_COVERAGE set): each replacement is entered through a stub
// "lock inc [counter]; jmp impl", so we know which rewrites actually ran.
struct Counted { Entry* e; volatile LONG calls; };
static Counted g_counted[8192];
static int g_numCounted;

static void* MakeCountingStub(Entry* e) {
    static uint8_t* code;
    static size_t used, cap;
    if (!code || used + 16 > cap) {
        cap = 64 * 1024;
        code = (uint8_t*)VirtualAlloc(nullptr, cap, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        used = 0;
    }
    Counted* c = &g_counted[g_numCounted++];
    c->e = e;
    c->calls = 0;
    uint8_t* s = code + used;
    s[0] = 0xF0; s[1] = 0xFF; s[2] = 0x05;               // lock inc dword ptr [abs32]
    *(uint32_t*)(s + 3) = (uint32_t)(uintptr_t)&c->calls;
    s[7] = 0xE9;                                         // jmp impl
    *(int32_t*)(s + 8) = (int32_t)((uintptr_t)e->impl - (uintptr_t)(s + 12));
    used += 16;
    return s;
}

// Coverage of the original code (a replacement switched off): a one-shot INT3
// on the function's first byte. The first time it runs, the handler puts the
// byte back and resumes at the same address, so the original runs unchanged.
// Unlike the counting stubs, this also sees calls that rewritten code makes
// directly (they never pass the exe address), so the original run is where
// coverage is measured.
struct Probe { Entry* e; uint8_t byte; volatile LONG hit; };
static Probe g_probes[8192];
static int g_numProbes;

// One thread at a time: two threads unprobing on the same page (multiplayer's
// network threads run game code too) would otherwise race on its protection -
// one puts the page back to read-only while the other still writes.
static volatile LONG g_probeLock;

static void Unprobe(Probe* p) {
    while (InterlockedCompareExchange(&g_probeLock, 1, 0) != 0) YieldProcessor();
    uint8_t* at = reinterpret_cast<uint8_t*>(p->e->addr);
    DWORD old;
    VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old);
    if (*at == 0xCC) *at = p->byte;  // still ours (not overwritten since)
    VirtualProtect(at, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 1);
    InterlockedExchange(&g_probeLock, 0);
}

static LONG CALLBACK ProbeHit(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t at = (uint32_t)(uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    for (int i = 0; i < g_numProbes; ++i) {
        Probe* p = &g_probes[i];
        if (p->e->addr != at) continue;
        InterlockedIncrement(&p->hit);
        Unprobe(p);  // another thread may have done it already: then a no-op
        ep->ContextRecord->Eip = at;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void AddProbe(Entry* e) {
    for (int i = 0; i < g_numProbes; ++i)
        if (g_probes[i].e->addr == e->addr) return;  // aliases share one probe
    uint8_t* at = reinterpret_cast<uint8_t*>(e->addr);
    Probe* p = &g_probes[g_numProbes++];
    p->e = e;
    p->byte = *at;
    p->hit = 0;
    DWORD old;
    VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old);
    *at = 0xCC;
    VirtualProtect(at, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 1);
}

// Rewrites of switched-off entries that now start with a JMP to the original,
// with the bytes it replaced (Unredirect).
struct Redirect { void* impl; uint8_t bytes[5]; };
static Redirect g_redirects[8192];
static int g_numRedirects;

void Unredirect(void* impl) {
    for (int i = 0; i < g_numRedirects; ++i) {
        if (g_redirects[i].impl != impl) continue;
        DWORD old;
        VirtualProtect(impl, 5, PAGE_EXECUTE_READWRITE, &old);
        memcpy(impl, g_redirects[i].bytes, 5);
        VirtualProtect(impl, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), impl, 5);
        g_redirects[i].impl = nullptr;
    }
}

// Can the rewrite of a switched-off entry start with a JMP to the original?
// Not when another, switched-on entry shares the rewrite, nor when the rewrite
// might be shorter than the 5-byte JMP: a return or other jump (or padding)
// in its first five bytes leaves it alone (direct calls then still reach it).
// "default=0" under [replace] switches every entry off that is not named
// (the original runs of the checks: no rewrite stays on because a list missed it).
static int DefaultOn(const char* iniPath) { return GetPrivateProfileIntA("replace", "default", 1, iniPath); }

static bool SafeToRedirect(Entry* off, const char* iniPath) {
    for (Entry* e = g_head; e; e = e->next)
        if (e != off && e->impl == off->impl && GetPrivateProfileIntA("replace", e->name, DefaultOn(iniPath), iniPath)) return false;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(off->impl);
    // A JMP rel32 first: an incremental-link thunk (what &fn gives, and what
    // every call goes through) or a rewrite that is one tail jump. Either way
    // exactly these 5 bytes are replaced.
    if (p[0] == 0xE9) return true;
    for (int i = 0; i < 5; ++i)
        if (p[i] == 0xC3 || p[i] == 0xC2 || p[i] == 0xEB || p[i] == 0xE9 || p[i] == 0xFF || p[i] == 0xCC) return false;
    return true;
}

// Moves the game's data into memory of our own (hook.h rt3::Data): a copy of the exe's data
// section, made before the exe runs any code of its own (the launcher loads us into the
// suspended process), so it is the original data. Every page that lies wholly in the game's
// blocks is then made inaccessible in the exe: an access by an exe address that was not
// moved faults at once, with its address in the log. Only for runs in which every function
// is our own (original code works on the exe's addresses).
static const uint32_t kEdgePages[] = { 0x5ed000u, 0x625000u, 0x62b000u, 0xdb7000u };
static __declspec(thread) uint32_t t_openPage;  // edge page opened for one library instruction
static bool IsEdgePage(uint32_t a) {
    for (uint32_t page : kEdgePages)
        if (a - page < 0x1000) return true;
    return false;
}
// RT3RE_LOCKRDATA=2: a read of a locked .rdata page is logged once per code address ("RDATA
// <code> <address>") and then allowed, like the edge pages: one run lists every such place.
static const uint32_t kGameRdataPages[] = { 0x5cc000u, 0x5cd000u, 0x5cf000u, 0x5d1000u, 0x5d2000u, 0x5d3000u,
                                             0x5d4000u, 0x5d5000u, 0x5d6000u, 0x5d7000u, 0x5d8000u, 0x5d9000u,
                                             0x5da000u, 0x5db000u, 0x5eb000u, 0x5ec000u };
static bool g_rdataLog;
static void (*g_rdataLogFn)(const char*, ...);
static bool IsLockedRdataPage(uint32_t a) {
    if (!g_rdataLog) return false;
    for (uint32_t page : kGameRdataPages)
        if (a - page < 0x1000) return true;
    return false;
}
static LONG CALLBACK EdgePageHandler(EXCEPTION_POINTERS* x) {
    const DWORD code = x->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_SINGLE_STEP && t_openPage) {
        DWORD old;
        VirtualProtect((void*)(uintptr_t)t_openPage, 0x1000, PAGE_NOACCESS, &old);
        t_openPage = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != EXCEPTION_ACCESS_VIOLATION || x->ExceptionRecord->NumberParameters < 2) return EXCEPTION_CONTINUE_SEARCH;
    const uint32_t a = (uint32_t)x->ExceptionRecord->ExceptionInformation[1];
    if (IsLockedRdataPage(a)) {
        static uint32_t seen[512];
        static int nseen;
        const uint32_t eip = (uint32_t)x->ContextRecord->Eip;
        // (code of this DLL as its offset, "+": the DLL's address differs from run to run)
        MEMORY_BASIC_INFORMATION mi, self;
        VirtualQuery((void*)(uintptr_t)eip, &mi, sizeof mi);
        VirtualQuery((void*)&EdgePageHandler, &self, sizeof self);
        const bool ours = mi.AllocationBase == self.AllocationBase;
        const uint32_t where = ours ? eip - (uint32_t)(uintptr_t)self.AllocationBase : eip;
        bool known = false;
        for (int i = 0; i < nseen; ++i) known |= seen[i] == eip;
        if (!known && nseen < 512) {
            seen[nseen++] = eip;
            if (g_rdataLogFn) g_rdataLogFn(ours ? "RDATA +%x %08x" : "RDATA %08x %08x", where, a);
            char file[MAX_PATH];  // (RT3RE_RDATALOG: also appended to that file, for a whole suite)
            if (GetEnvironmentVariableA("RT3RE_RDATALOG", file, sizeof file)) {
                HANDLE h = CreateFileA(file, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
                if (h != INVALID_HANDLE_VALUE) {
                    char line[48];
                    const int n = wsprintfA(line, ours ? "RDATA +%x %08x\r\n" : "RDATA %08x %08x\r\n", where, a);
                    DWORD w;
                    WriteFile(h, line, (DWORD)n, &w, nullptr);
                    CloseHandle(h);
                }
            }
        }
    } else if (!IsEdgePage(a) || rt3::InGameData(a)) {
        return EXCEPTION_CONTINUE_SEARCH;  // (a miss: logged as a crash)
    }
    DWORD old;
    t_openPage = a & ~0xfffu;
    VirtualProtect((void*)(uintptr_t)t_openPage, 0x1000, PAGE_READWRITE, &old);
    x->ContextRecord->EFlags |= 0x100;  // trap after this one instruction
    return EXCEPTION_CONTINUE_EXECUTION;
}

bool OwnData(bool edgePages, void (*logFn)(const char*, ...)) {
    const uint32_t size = rt3::kDataEnd - rt3::kDataStart;
    uint8_t* copy = (uint8_t*)VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!copy) return false;
    memcpy(copy, (const void*)(uintptr_t)rt3::kDataStart, size);
    g_rt3Data = copy;
    static const uint32_t kBlocks[2][2] = { { 0x5ed080u, 0x625c88u }, { 0x62b240u, 0xdb7df0u } };
    for (const auto& b : kBlocks) {
        const uint32_t lo = (b[0] + 0xfff) & ~0xfffu, hi = b[1] & ~0xfffu;
        DWORD old;
        if (hi > lo) VirtualProtect((void*)(uintptr_t)lo, hi - lo, PAGE_NOACCESS, &old);
    }
    // The pages the game's blocks share with library data: inaccessible too. An access there
    // by a library (its own data) runs that one instruction with the page open (single step);
    // one to the game's data faults as a miss, like the other pages.
    // (a diagnosis, RT3RE_OWNDATA=2: slow, one exception per library access there)
    // RT3RE_LOCKRDATA=1 (a diagnosis): the pages of .rdata that only game code uses become
    // inaccessible too, so a read through an exe address of a constant or a string (a pointer
    // a table of the game's data holds) faults with its address. The pages library code uses
    // (tools/libdata.py --rdata: 761 addresses on 21 of the 37 pages, and the imports at
    // 0x5c8000) stay open.
    char lock[4] = "";
    if (GetEnvironmentVariableA("RT3RE_LOCKRDATA", lock, sizeof lock)) {
        // (=2: logged and allowed, see EdgePageHandler)
        if (lock[0] == '2') {
            g_rdataLog = true;
            g_rdataLogFn = logFn;
            AddVectoredExceptionHandler(1, EdgePageHandler);
        }
        for (uint32_t page : kGameRdataPages) {
            DWORD old;
            VirtualProtect((void*)(uintptr_t)page, 0x1000, PAGE_NOACCESS, &old);
        }
    }
    if (edgePages) {
        for (uint32_t page : kEdgePages) {
            DWORD old;
            VirtualProtect((void*)(uintptr_t)page, 0x1000, PAGE_NOACCESS, &old);
        }
        if (!g_rdataLog) AddVectoredExceptionHandler(1, EdgePageHandler);
    }
    return true;
}

static bool g_allOurOwn;
bool AllOurOwn() { return g_allOurOwn; }

int InstallAll(const char* iniPath) {
    bool coverage = GetEnvironmentVariableA("RT3RE_COVERAGE", nullptr, 0) != 0;
    int n = 0, total = 0;
    for (Entry* e = g_head; e; e = e->next) {
        ++total;
        // Default on (or "default" under [replace]); "name=0" keeps the original.
        if (!GetPrivateProfileIntA("replace", e->name, DefaultOn(iniPath), iniPath)) {
            if (coverage) AddProbe(e);
            // Rewritten code calls the rewrite directly: send those calls to the
            // original too, so "off" means off (bisecting with simcheck). The
            // rewrite has the original's calling convention, as the JMP needs.
            if (SafeToRedirect(e, iniPath) && g_numRedirects < 8192) {
                Redirect& r = g_redirects[g_numRedirects++];
                r.impl = e->impl;
                memcpy(r.bytes, e->impl, 5);
                WriteJmp((uint32_t)(uintptr_t)e->impl, reinterpret_cast<void*>(e->addr));
            }
            continue;
        }
        if (WriteJmp(e->addr, coverage ? MakeCountingStub(e) : e->impl)) ++n;
    }
    if (g_numProbes) AddVectoredExceptionHandler(1, ProbeHit);
    g_allOurOwn = total > 0 && n == total;
    return n;
}

// Tracing (RT3RE_TRACE=<hex addr>,...): logs "T <addr> <ret> <ecx>" on every call
// of those exe functions. A breakpoint on the first byte; when hit, the byte goes
// back, one instruction runs single-stepped and the breakpoint is set again.
struct Trace { uint32_t addr; uint8_t byte; };
static Trace g_traces[64];
static int g_numTraces;
static Trace* g_stepping;
void (*g_traceLog)(const char*, ...);

static void PutByte(uint32_t at, uint8_t b) {
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(at), 1, PAGE_EXECUTE_READWRITE, &old);
    *reinterpret_cast<uint8_t*>(at) = b;
    VirtualProtect(reinterpret_cast<void*>(at), 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(at), 1);
}

static LONG CALLBACK TraceHit(EXCEPTION_POINTERS* ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_SINGLE_STEP && g_stepping) {
        PutByte(g_stepping->addr, 0xCC);
        g_stepping = nullptr;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != EXCEPTION_BREAKPOINT) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t at = (uint32_t)(uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    for (int i = 0; i < g_numTraces; ++i) {
        if (g_traces[i].addr != at) continue;
        if (g_traceLog) {
            // The first stack arguments, then exe code addresses further up the stack (callers).
            const DWORD* sp = reinterpret_cast<const DWORD*>(ep->ContextRecord->Esp);
            char line[400];
            const CONTEXT* c = ep->ContextRecord;
            int n = wsprintfA(line, "T %06x ret %08lx ecx %08lx edx %08lx args %08lx %08lx %08lx %08lx regs %08lx %08lx %08lx %08lx up", at,
                              sp[0], c->Ecx, c->Edx, sp[1], sp[2], sp[3], sp[4], c->Eax, c->Ebx, c->Esi, c->Edi);
            // Within this thread's stack (its base is fs:[4]; thread stacks can be small).
            const DWORD* top = reinterpret_cast<const DWORD*>(__readfsdword(4));
            for (int k = 1, found = 0; k < 400 && found < 10 && sp + k < top; ++k)
                if (sp[k] >= 0x401000 && sp[k] < 0x5c8000) {
                    n += wsprintfA(line + n, " %06lx", sp[k]);
                    ++found;
                }
            // ECX as text, when it points at printable characters (a message, a name).
            const char* str = reinterpret_cast<const char*>(c->Ecx);
            if (c->Ecx > 0x10000 && !IsBadReadPtr(str, 4) && str[0] >= 0x20 && str[0] < 0x7f) {
                char txt[64];
                int k = 0;
                for (; k < 60 && !IsBadReadPtr(str + k, 1) && str[k] >= 0x20 && str[k] < 0x7f; ++k) txt[k] = str[k];
                txt[k] = 0;
                n += wsprintfA(line + n, " \"%s\"", txt);
            }
            g_traceLog("%s", line);
        }
        PutByte(at, g_traces[i].byte);
        g_stepping = &g_traces[i];
        ep->ContextRecord->Eip = at;
        ep->ContextRecord->EFlags |= 0x100;  // trap flag: one instruction
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void TraceFromEnv(void (*log)(const char*, ...)) {
    char spec[512];
    if (!GetEnvironmentVariableA("RT3RE_TRACE", spec, sizeof spec)) return;
    g_traceLog = log;
    for (char* p = spec; *p && g_numTraces < 64;) {
        uint32_t a = strtoul(p, &p, 16);
        if (a) {
            g_traces[g_numTraces].addr = a;
            g_traces[g_numTraces].byte = *reinterpret_cast<uint8_t*>(a);
            PutByte(a, 0xCC);
            ++g_numTraces;
        }
        if (*p == ',') ++p; else break;
    }
    if (g_numTraces) AddVectoredExceptionHandler(1, TraceHit);
}

void ProbeAll() {
    for (Entry* e = g_head; e; e = e->next) AddProbe(e);
    if (g_numProbes) AddVectoredExceptionHandler(1, ProbeHit);
}

void DumpCoverage(const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return;
    for (int i = 0; i < g_numCounted; ++i)
        fprintf(f, "%08x %s %ld\n", g_counted[i].e->addr, g_counted[i].e->name, g_counted[i].calls);
    // Original code: 1 if it ran (the probe fires once), for every alias.
    for (Entry* e = g_head; e; e = e->next)
        for (int i = 0; i < g_numProbes; ++i)
            if (g_probes[i].e->addr == e->addr)
                fprintf(f, "%08x %s %ld\n", e->addr, e->name, g_probes[i].hit ? 1L : 0L);
    fclose(f);
}

} // namespace hook
