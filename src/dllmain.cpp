#include <windows.h>
#include <stdio.h>
#include "hook/hook.h"
#include "core/log.h"
#include "developer_menu.h"

// Logs the first few hardware exceptions (first chance) with module + offset,
// so a crash in a rewritten function can be traced to it.
static LONG CALLBACK LogException(EXCEPTION_POINTERS* ep) {
    static int logged;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION &&
        code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != EXCEPTION_STACK_OVERFLOW)
        return EXCEPTION_CONTINUE_SEARCH;
    if (logged++ >= 8) return EXCEPTION_CONTINUE_SEARCH;
    void* at = ep->ExceptionRecord->ExceptionAddress;
    HMODULE mod = nullptr;
    char name[MAX_PATH] = "?";
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (const char*)at, &mod);
    if (mod) GetModuleFileNameA(mod, name, MAX_PATH);
    const char* base = strrchr(name, '\\') ? strrchr(name, '\\') + 1 : name;
    DWORD* esp = (DWORD*)ep->ContextRecord->Esp;
    rt3::Log("exception %08lx at %p (%s+%#x) addr %p esp[0..3] %08lx %08lx %08lx %08lx", code, at, base,
             (unsigned)((char*)at - (char*)mod), (void*)ep->ExceptionRecord->ExceptionInformation[1],
             esp[0], esp[1], esp[2], esp[3]);
    // The game's code addresses on the stack that follow a call (stale ones can
    // be among them): who called the code that faulted.
    if (code != EXCEPTION_STACK_OVERFLOW) {
        char line[512] = "";
        const DWORD* end = (const DWORD*)((const NT_TIB*)NtCurrentTeb())->StackBase;
        int n = 0;
        for (const DWORD* s = esp; s < end && n < 24; ++s) {
            if (*s < 0x401010 || *s >= 0x5c7000) continue;
            const BYTE* c = (const BYTE*)(UINT_PTR)*s;
            if (c[-5] == 0xe8 || (c[-2] == 0xff && (c[-1] & 0x38) == 0x10) || (c[-3] == 0xff && (c[-2] & 0x38) == 0x10) ||
                (c[-6] == 0xff && (c[-5] & 0x38) == 0x10)) {
                wsprintfA(line + lstrlenA(line), " %lx", *s);
                ++n;
            }
        }
        rt3::Log("exception stack (thread %lu):%s", GetCurrentThreadId(), line);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

namespace harness { void Install(); void Shutdown(); }

static void Startup(HMODULE self) {
    AddVectoredExceptionHandler(1, LogException);
    char ini[MAX_PATH];
    GetModuleFileNameA(self, ini, MAX_PATH);
    char* slash = strrchr(ini, '\\');
    strcpy(slash ? slash + 1 : ini, "rt3re.ini");
    // Several instances in one folder (the multiplayer check): their own
    // replacement list and log.
    GetEnvironmentVariableA("RT3RE_INI", ini, MAX_PATH);
    char log[MAX_PATH] = "rt3re.log";
    GetEnvironmentVariableA("RT3RE_LOG", log, MAX_PATH);
    rt3::LogOpen(log);
    char title[128] = "";  // (which build this is: src/launcher/openrt3.cpp)
    if (GetEnvironmentVariableA("OPENRT3_TITLE", title, sizeof title)) rt3::Log("%s", title);
    int n = hook::InstallAll(ini);
    rt3::Log("rt3re: %d functions replaced", n);
    // The game's data in memory of our own (goal 5), whenever every function is our own:
    // original code (a run with rewrites switched off) works on the exe's addresses.
    // RT3RE_OWNDATA=0 keeps the exe's data; =2 also traps every access to the pages the game's
    // data shares with library data (slow, a diagnosis). Not in the difftests' DLL, which
    // patches the image for its stubs.
    char own[4] = "";
    GetEnvironmentVariableA("RT3RE_OWNDATA", own, sizeof own);
#ifndef RT3_DIFFTESTS
    if (own[0] != '0' && hook::AllOurOwn())
        rt3::Log("rt3re: game data in our own memory: %s", hook::OwnData(own[0] == '2', &rt3::Log) ? "yes" : "FAILED");
    else
        rt3::Log("rt3re: game data in our own memory: no (%s)", own[0] == '0' ? "RT3RE_OWNDATA=0" : "some functions are the original's");
#endif
    hook::TraceFromEnv(&rt3::Log);
    developer_menu::Install(ini);
    harness::Install();
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        Startup(inst);
    } else if (reason == DLL_PROCESS_DETACH) {
        harness::Shutdown();
    }
    return TRUE;
}
