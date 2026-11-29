// Byte-matching sources (phase 2): the site and footprint helpers after the
// building code (src/game/Sites.cpp).
#include "types.h"

#pragma pack(push, 1)
// A singly linked list {head, tail, count}; each node's first word is the next one.
class SList {
public:
    void* head;
    void* tail;
    int count;
    void PushFront(void** node);
    void* PopFront();
};

// A node pool: a free list, the range of its own block, whether it pools, the node size.
class Pool {
public:
    SList* free;
    char* lo;
    char* hi;
    int pooled;
    unsigned size;
    void* Alloc();
    void Release(void** node);
};

// The object the footprint bound helpers belong to (they use none of its fields).
class SiteTool {
public:
    void PointsBounds(const unsigned* p, int* out);
    int ShapeBounds(unsigned char* shape, int* out);
    int GatherMasked(float* out, int);
};

class FineMap {
public:
    void SetFineBit(int x, int y, int on, int grid, int refresh);   // 0x4497a0 Map_SetFineBit
    void SetCellHeight(int x, int y, unsigned value, int);          // 0x44dca0 Map_SetCellHeight
    void CellsChanged(int x0, int y0, int x1, int y1);              // 0x44d410 Map_CellsChangedImpl
};
#pragma pack(pop)

extern FineMap* g_fineMap;                     // 0x62c120 (the map)
extern int g_5ee030;

#pragma pack(push, 1)
// The map as the site checks see it (0x62c120).
class SiteMap {
public:
    char pad0[0x15d5];
    int h15d5;
    int w15d9;
    char pad15dd[0x2135 - 0x15dd];
    unsigned char* mask2135;
    char pad2139[0x2155 - 0x2139];
    int stride2155;                            // (row length - 1)
    char pad2159[0x215d - 0x2159];
    int tilesX215d;
    int tilesY2161;
    int Contains(float x, float y);
    unsigned char GetFlag(int x, int y);       // 0x534040 Terrain_GetFlag
    unsigned char CellCount(int x, int y);     // 0x5340a0 Terrain_CellCount
    unsigned char CellByte(int x, int y);      // 0x533f80 Terrain_CellByte
    float GridFloat(int x, int y);             // 0x448aa0 Map_GridFloat
};
class Renderer2 {
public:
    void GetSize(int* w, int* h);              // 0x534c50 Render_GetSize4
};
class Engine2 {
public:
    Renderer2* Get1C();                        // 0x51f090 Engine_Get1C
};
#pragma pack(pop)
extern SiteMap* g_siteMap;                     // 0x62c120
extern Engine2* g_engine2;                     // 0x6d4024
extern int g_62b7a8, g_62b7ac, g_62b7b0, g_62b7b4;   // the placement rectangle x0, x1, y0, y1
extern int g_62ba36;
extern unsigned char g_62b96c[], g_62b9d1[];

// 0x414230 SList::PushFront
void SList::PushFront(void** node) {
    *node = head;
    count++;
    void* t = tail;
    head = node;
    if (!t) tail = node;
}

// 0x414250 SList::PopFront
void* SList::PopFront() {
    void** n = (void**)head;
    if (n) {
        void* next = *n;
        head = next;
        if (n == tail) tail = next;
        count--;
    }
    return n;
}

// 0x414270 Map_SetFineBitList
void __stdcall Map_SetFineBitList(const unsigned* cells, int on) {
    for (unsigned c; (c = *cells) != 0xffffffff;) {
        ++cells;
        g_fineMap->SetFineBit(c & 0x7fff, (c >> 16) & 0x7fff, on, 2, 1);
    }
}

// 0x4142c0 Map_ClearFineBits
void __stdcall Map_ClearFineBits(const unsigned* cells) { Map_SetFineBitList(cells, 0); }

// 0x4142d0 Map_SetFineBits
void __stdcall Map_SetFineBits(const unsigned* cells) { Map_SetFineBitList(cells, 1); }

// 0x4142e0 SiteTool::PointsBounds
void SiteTool::PointsBounds(const unsigned* p, int* out) {
    int minX = 99999, minY = 99999, maxX = -99999, maxY = -99999;
    for (unsigned c; (c = *p) != 0xffffffff;) {
        int x = c & 0x7fff, y = (c >> 16) & 0x7fff;
        ++p;
        if (minX > x) minX = x;
        if (minY > y) minY = y;
        if (maxX < x) maxX = x;
        if (maxY < y) maxY = y;
    }
    out[3] = maxY;
    out[2] = minY;
    out[1] = maxX;
    out[0] = minX;
}

// 0x414350 Map_SetHeightsInRect
void __stdcall Map_SetHeightsInRect(const unsigned* values, const int* r) {
    int k = 0;
    for (int y = r[2]; y <= r[3]; y++)
        for (int x = r[0]; x <= r[1]; x++) {
            unsigned v = values[k];
            if (v != 0x497423f0) g_fineMap->SetCellHeight(x, y, v, 0);
            k++;
        }
    g_fineMap->CellsChanged(r[0], r[2], r[1], r[3]);
}

// 0x4143e0 Pool::Alloc
void* Pool::Alloc() {
    if (pooled) {
        SList* l = free;
        void** n = (void**)l->head;
        if (n) {
            void* next = *n;
            l->head = next;
            if (n == l->tail) l->tail = next;
            l->count--;
        }
        return n;
    }
    return GameNew(size);
}

// 0x414410 Pool::Release
void Pool::Release(void** node) {
    if (!pooled || (char*)node < lo || (char*)node >= hi) {
        GameDelete(node);
        return;
    }
    SList* l = free;
    *node = l->head;
    l->count++;
    void* t = l->tail;
    l->head = node;
    if (!t) l->tail = node;
}

// 0x414450 SiteTool::ShapeBounds
int SiteTool::ShapeBounds(unsigned char* shape, int* out) {
    PointsBounds((const unsigned*)(shape + 0x10), out);
    return 1;
}

// 0x414bd0 SiteMap::Contains
int SiteMap::Contains(float x, float y) {
    if (x >= 0.0f && x < (float)(w15d9 - 1) && y >= 0.0f && y < (float)(h15d5 - 1)) return 1;
    return 0;
}

// 0x414e10 Terrain_SnapshotFlags
void Terrain_SnapshotFlags() {
    unsigned char* flags = g_62b96c;
    unsigned char* bytes = g_62b9d1;
    g_62ba36 = 0;
    for (int y = g_62b7b0; y <= g_62b7b4; ++y)
        for (int x = g_62b7a8; x <= g_62b7ac; ++x, ++flags, ++bytes) {
            if (x >= 0 && x < g_siteMap->w15d9 - 1 && y >= 0 && y < g_siteMap->h15d5 - 1) {
                *flags = g_siteMap->GetFlag(x, y);
                *flags |= (unsigned char)(g_siteMap->CellCount(x, y) << 4);
                *bytes = g_siteMap->CellByte(x, y);
                ++g_62ba36;
            } else {
                ++g_62ba36;
                *flags = 0;
                *bytes = 0;
            }
        }
}

// 0x414fa0 SiteTool::GatherMasked
int SiteTool::GatherMasked(float* out, int) {
    int n = 0;
    for (int y = g_62b7b0; y <= g_62b7b4; ++y)
        for (int x = g_62b7a8; x <= g_62b7ac; ++x) {
            if (!(g_siteMap->mask2135[(g_siteMap->stride2155 + 1) * y + x] & 1)) continue;
            out[n++] = g_siteMap->GridFloat(x, y);
        }
    return n;
}

// 0x415370 Map_PixelsPerTile
void __stdcall Map_PixelsPerTile(float* sx, float* sy) {
    int w, h;
    g_engine2->Get1C()->GetSize(&w, &h);
    float fw = (float)w, mw = (float)g_siteMap->tilesX215d;
    *sx = fw / mw;
    float fh = (float)h, mh = (float)g_siteMap->tilesY2161;
    *sy = fh / mh;
}

// 0x414470 SetGlobal5ee030
void __stdcall SetGlobal5ee030(int v) { g_5ee030 = v; }

// 0x414480 GetQueueCount62ba64
int GetQueueCount62ba64() { return g_62ba64; }
