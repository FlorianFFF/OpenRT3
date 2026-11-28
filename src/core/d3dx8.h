// D3DX 8, the library the exe has linked in (0x56c850..). The DirectX 8.1 SDK's
// d3dx8.lib (October 2001) has these entry points byte for byte
// (tools/matchdiff.py scores the non-math ones 1.0; the math ones are the same
// 6-byte jumps through D3DX's CPU dispatch table), but not the exe's SSE
// bodies (sse_D3DXVec3TransformCoord differs), so linking it changes the
// vertices the game draws: the exe has a later D3DX 8 (probably 8.1b).
//
// With RT3_D3DX8_LINKED (build.bat with RT3_LINK_D3DX=1) rt3re.dll links an
// SDK's d3dx8.lib and calls its own copy; otherwise, and always in the test
// DLL (whose difftests replace these entry points of the exe with fakes,
// having no device), the calls go to the copy in the exe image.
// RT3_D3DX(name, addr) gives the function to call.
#pragma once
#include <cstdint>

extern "C" {
void* __stdcall D3DXVec3TransformCoord(void* out, const void* v, const void* m);
void* __stdcall D3DXMatrixMultiply(void* out, const void* a, const void* b);
void* __stdcall D3DXMatrixTranspose(void* out, const void* m);
void* __stdcall D3DXMatrixInverse(void* out, float* det, const void* m);
void* __stdcall D3DXMatrixTranslation(void* out, float x, float y, float z);
void* __stdcall D3DXMatrixRotationX(void* out, float angle);
void* __stdcall D3DXMatrixRotationY(void* out, float angle);
void* __stdcall D3DXMatrixRotationAxis(void* out, const void* axis, float angle);
void* __stdcall D3DXMatrixRotationQuaternion(void* out, const void* q);
void* __stdcall D3DXMatrixRotationYawPitchRoll(void* out, float yaw, float pitch, float roll);
void* __stdcall D3DXMatrixLookAtLH(void* out, const void* eye, const void* at, const void* up);
void* __stdcall D3DXMatrixPerspectiveOffCenterLH(void* out, float l, float r, float b, float t, float zn, float zf);
void* __stdcall D3DXMatrixOrthoLH(void* out, float w, float h, float zn, float zf);
void* __stdcall D3DXQuaternionToAxisAngle(const void* q, void* axis, float* angle);
void* __stdcall D3DXQuaternionMultiply(void* out, const void* a, const void* b);
void* __stdcall D3DXQuaternionNormalize(void* out, const void* q);
int32_t __stdcall D3DXLoadSurfaceFromMemory(void* dst, const void* dstPal, const void* dstRect, const void* src, uint32_t format,
                                            uint32_t pitch, const void* srcPal, const void* srcRect, uint32_t filter, uint32_t key);
int32_t __stdcall D3DXLoadSurfaceFromSurface(void* dst, const void* dstPal, const void* dstRect, void* src, const void* srcPal,
                                             const void* srcRect, uint32_t filter, uint32_t key);
int32_t __stdcall D3DXCreateTexture(void* device, uint32_t w, uint32_t h, uint32_t levels, uint32_t usage, uint32_t format,
                                    uint32_t pool, void** out);
int32_t __stdcall D3DXCreateMatrixStack(uint32_t flags, void** out);
int32_t __stdcall D3DXAssembleShaderFromFileA(const char* file, uint32_t flags, void* constants, void** code, void** errors);
int32_t __stdcall D3DXCreateFont(void* device, void* font, void** out);
}

#ifdef RT3_D3DX8_LINKED
#define RT3_D3DX(name, addr) (&::name)
#else
#define RT3_D3DX(name, addr) ((decltype(&::name))(uintptr_t)(addr))
#endif
