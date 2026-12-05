// Callbacks.cpp - small game functions the game only reaches through a function
// pointer (a callback slot, a vtable): Ghidra's index missed them, so they ran
// from RT3.exe until 2026-11-29. Each is registered at its exe address, so the
// pointers the game hands out still lead here.

#include <stdint.h>
#include <windows.h>
#include "hook/hook.h"
#include "core/globals.h"
#include "core/stream.h"
#include "core/crt.h"

namespace rt3 {

RT3_NOINLINE void __fastcall Options_AutoDetail(uint8_t* o);
void __fastcall Menu_Attach(HMENU* m);
void __fastcall GdiPair_Release(void** p);
RT3_NOINLINE int32_t __fastcall App_HandleEvent(uint8_t* a, int, uint32_t* ev);
RT3_NOINLINE int32_t __fastcall App_Frame(uint8_t* a);
void __fastcall Sound_FlagVoice(uint8_t* s, int, uint32_t key);
void __fastcall Sound2D_FlagVoice(uint8_t* s, int, uint32_t key);
RT3_NOINLINE void __fastcall SceneObj_SetTint(uint8_t* o, int, uint32_t r, uint32_t g, uint32_t b, int32_t deep);
RT3_NOINLINE void __fastcall SceneObj_GetPos(uint8_t* o, int, uint32_t* x, uint32_t* y, uint32_t* z);
RT3_NOINLINE void __fastcall SceneObj_GetAngles(uint8_t* o, int, uint32_t* a, uint32_t* b, uint32_t* c);
RT3_NOINLINE void __fastcall SceneObj_SetAngles(uint8_t* o, int, uint32_t a, uint32_t b, uint32_t c);
RT3_NOINLINE void __fastcall Obj_MoveTo(uint8_t* o, int, float x, float y, float z);
RT3_NOINLINE void __fastcall StreamWrite(Stream s, const void* data, uint32_t size, int32_t);
RT3_NOINLINE int32_t __fastcall StreamRead(Stream s, void* dst, uint32_t size, int32_t, int32_t);
RT3_NOINLINE const char* __stdcall Save_ProgressText(int32_t total, float done);
RT3_NOINLINE int32_t __fastcall Ui_ShowTooltip(uint8_t* ui, int, const char* text, int32_t prio, int32_t sticky, int32_t data);
RT3_NOINLINE void __fastcall App_Redraw(uint8_t* a);
RT3_NOINLINE int32_t ClockMs();
RT3_NOINLINE void __fastcall PumpMessages();
RT3_NOINLINE uint8_t* __fastcall Widget_FindChild(uint8_t* w, int, int32_t id);
RT3_NOINLINE void __fastcall WindowManager_Draw(uint8_t* m);
RT3_NOINLINE void __fastcall Engine_DrawFrame(uint8_t* e);
RT3_NOINLINE int32_t __fastcall Session_Update(uint8_t* s);
RT3_NOINLINE void __fastcall Session_Shutdown(uint8_t* s);
RT3_NOINLINE int32_t IsMultiplayer();

// 0x481fc0 (0xd97968). The options' automatic detail level, when there is an app.
void AutoDetailCb() {
    if (uint8_t* a = g_app) Options_AutoDetail(a);
}
RT3_REPLACE(0x481fc0, AutoDetailCb);

// 0x482130 / 0x482140 (0x6d400c / 0x6d4010). The developer menu (0x6ada8c): attach
// it to the window / release its GDI pair, when there is one.
void MenuAttachCb() {
    if (uint8_t* m = g_6ada8c) Menu_Attach((HMENU*)m);
}
RT3_REPLACE(0x482130, MenuAttachCb);

void MenuReleaseCb() {
    if (uint8_t* m = g_6ada8c) GdiPair_Release((void**)m);
}
RT3_REPLACE(0x482140, MenuReleaseCb);

// 0x4840d0 (0x6d4004). A frame of the app, for loops that wait (a button's press).
int32_t AppFrameCb() { return App_Frame(g_app); }
RT3_REPLACE(0x4840d0, AppFrameCb);

// 0x483dc0 (0x6d4008). Hands event ev to the app.
int32_t __fastcall AppEventCb(uint32_t* ev) { return App_HandleEvent(g_app, 0, ev); }
RT3_REPLACE(0x483dc0, AppEventCb);

// 0x563260 (event 0x7b of a text link's hotspot, Controls.cpp TextLink_Draw). The
// hovered link id (0x625a94): link id enters it while `on`, and leaves it (-1) when
// it is the hovered one and not `on`.
void __fastcall TextLink_HoverCb(int32_t id, int, int32_t on, int32_t, int32_t, int32_t, int32_t) {
    if (id == g_625a94) {
        if (!on) {
            g_625a94 = -1;
            return;
        }
    } else if (!on) {
        return;
    }
    g_625a94 = id;
}
RT3_REPLACE(0x563260, TextLink_HoverCb);

// 0x531800 / 0x531840 (Miles end-of-sample callbacks, 2D / 3D; Sound.cpp 0x531f90).
// Unless the sound system is shutting down (0xccb9f4), flags the sample's voice of
// the 2D (0xccb9f8) / 3D (0xccb9fc) player, counting the callback as running
// (0xccb9f0).
void __stdcall Sound2D_EndCb(uint32_t sample) {
    if (g_ccb9f4) return;
    ++g_ccb9f0;
    Sound2D_FlagVoice(g_ccb9f8, 0, sample);
    --g_ccb9f0;
}
RT3_REPLACE(0x531800, Sound2D_EndCb);

void __stdcall Sound3D_EndCb(uint32_t sample) {
    if (g_ccb9f4) return;
    ++g_ccb9f0;
    Sound_FlagVoice(g_ccb9fc, 0, sample);
    --g_ccb9f0;
}
RT3_REPLACE(0x531840, Sound3D_EndCb);

// 0x455820 / 0x455840 (vtable). Scene object o's tint, deep (its parts too): from
// r, g, b / from a packed colour (r = c >> 16, g = c >> 8, b = c, unmasked as in
// the original).
void __fastcall SceneObj_TintRgb(uint8_t* o, int, uint32_t r, uint32_t g, uint32_t b) { SceneObj_SetTint(o, 0, r, g, b, 1); }
RT3_REPLACE(0x455820, SceneObj_TintRgb);

void __fastcall SceneObj_TintPacked(uint8_t* o, int, uint32_t c) { SceneObj_SetTint(o, 0, c >> 16, c >> 8, c, 1); }
RT3_REPLACE(0x455840, SceneObj_TintPacked);

// 0x455870 / 0x455930 (vtable). A scene object's pose in a saved game: position
// x, y, z then angles a, b, c, 4 bytes each. The load passes the bits on as read
// (no float load: Obj_MoveTo is called with dwords, as the original pushes them)
// and returns the sum of the reads' results.
int32_t __fastcall SceneObj_LoadPose(uint8_t* o, int, Stream s) {
    // (A failed read leaves its value as it was: in the original the third one is
    // read into the stream argument's own slot, the others into stack leftovers,
    // taken as 0 here.)
    uint32_t v[6] = { 0, 0, (uint32_t)s, 0, 0, 0 };
    int32_t n = 0;
    for (int32_t i = 0; i < 6; ++i) n += StreamRead(s, &v[i], 4, 0, 1);
    ((void(__fastcall*)(uint8_t*, int, uint32_t, uint32_t, uint32_t))(void*)&Obj_MoveTo)(o, 0, v[0], v[1], v[2]);
    SceneObj_SetAngles(o, 0, v[3], v[4], v[5]);
    return n;
}
RT3_REPLACE(0x455870, SceneObj_LoadPose);

void __fastcall SceneObj_SavePose(uint8_t* o, int, Stream s) {
    uint32_t v[6];
    SceneObj_GetPos(o, 0, &v[0], &v[1], &v[2]);
    SceneObj_GetAngles(o, 0, &v[3], &v[4], &v[5]);
    for (int32_t i = 0; i < 6; ++i) StreamWrite(s, &v[i], 4, 0);
}
RT3_REPLACE(0x455930, SceneObj_SavePose);

// 0x441e20 (the LZSS packer's progress callback while a save is packed,
// 0xd93988; Commands.cpp 0x442900). pct = the packer's percent. While a save
// shows progress (total 0x62bec8): 100 closes this pack's 20 points (0x62becc +=
// 20, step count 0x62c118 back to 0); a new step shows "Saving Game... N%" for
// 0x62becc + pct / 100 x 20 points done and redraws.
void __fastcall Save_PackProgressCb(int32_t pct) {
    if (!g_62bec8) return;
    int32_t& steps = ::hook::Global<int32_t>(0x62c118);
    if (pct == 100) {
        steps = 0;
        g_62becc += 20;
        return;
    }
    if (steps >= pct) return;
    ++steps;
    float done = (float)((double)pct / 100.0 * 20.0 + (double)g_62becc);
    Ui_ShowTooltip(g_windowManager, 0, Save_ProgressText(g_62bec8, done), 3, 0, -1);
    App_Redraw(g_app);
}
RT3_REPLACE(0x441e20, Save_PackProgressCb);

// 0x483c30 (the app's idle tick, 0x6d4014: modal loops and waits). Unless the app
// is busy (+0x60), at most every 16 ms (0x6cfc88 the last tick): pumps the
// messages; with the screen's frame-rate gauge (child 0x84d1 of +0xc) it shows
// frames (0xccb9e8) / the target rate (+0x78 of the screen, + 90 in multiplayer,
// at least 1), at most 1, x 0.31375 in the gauge (+0x13) and draws. In a running
// multiplayer game (no world +0x66ae) every 8th tick (0x6cec80) updates the
// session, and a lost one is shut down and freed.
void AppIdleCb() {
    uint8_t* app = g_app;
    if (*(int32_t*)(app + 0x60)) return;
    int32_t& last = g_6cfc88;
    if (!last) last = ClockMs();
    if (ClockMs() - last <= 15) return;
    PumpMessages();
    uint8_t* screen = *(uint8_t**)(app + 0xc);
    if (screen && Widget_FindChild(screen, 0, 0x84d1)) {
        float rate = *(float*)((uint8_t*)rt3::Vtbl((app) + 0xc) + 0x78);
        if (g_world && IsMultiplayer()) rate = (float)((double)rate + 90.0f);
        if (rate < 1.0f) rate = 1.0f;
        float frames = (float)::hook::Global<int32_t>(0xccb9e8);
        rate = (float)((double)frames / rate);
        if (rate > 1.0) rate = 1.0f;
        float gauge = (float)((double)rate * 0.31375);
        *(float*)(Widget_FindChild(*(uint8_t**)(app + 0xc), 0, 0x84d1) + 0x13) = gauge;
        WindowManager_Draw(g_windowManager);
        Engine_DrawFrame(g_engine);
    }
    if (g_world && IsMultiplayer() && !*(int32_t*)(g_world + 0x66ae) && g_session) {
        if ((++g_6cec80 & 7) == 0 && !Session_Update(g_session)) {
            if (uint8_t* s = g_session) {
                Session_Shutdown(s);
                crt::operator_delete(s);
                g_session = nullptr;
            }
        }
    }
    last = ClockMs();
}
RT3_REPLACE(0x483c30, AppIdleCb);

}  // namespace rt3
