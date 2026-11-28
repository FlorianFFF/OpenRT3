// Types for the byte-matching sources (phase 2), in Visual C++ .NET 2002's
// C++: the game's objects as classes with their known fields at their
// offsets (packed, as the original's records are) and __thiscall members.
// Grows with each matched function; the layouts follow src/ (F<T>(p, off)).
#ifndef RT3_MATCH_TYPES_H
#define RT3_MATCH_TYPES_H

#pragma pack(push, 1)

// The game's id-indexed record collections (src/engine/CollectionCore.cpp).
class Collection {
public:
    void* Get(unsigned id);                    // 0x518140 Collection_Get
    unsigned IdAt(unsigned pos, int list);     // 0x518380 Collection_IdAt
    int Count();                               // 0x517cf0 Collection_Count
    int IsValid(unsigned id);                  // 0x517d40 Collection_IsValid
    void* GetAt(unsigned pos, int list);
    void* RecordAt(unsigned pos);
    // The record at position pos of list 0, inline (as the original's callers have it).
    void* At(unsigned pos) { return Get(IdAt(pos, 0)); }
};

class Map {
public:
    unsigned RegionTypeAt(float x, float y);   // 0x44e270 Map_RegionTypeAt
};

class Game {
public:
    int EffectiveVersion();                    // 0x482e00 Game_EffectiveVersion
};

class Company {
public:
    int EntryFlag(unsigned region);            // 0x424010 Company_EntryFlag
    int OwnerFlag1e1();                        // 0x425b90 Company_OwnerFlag1e1
};

class Building {
public:
    char Flag3d4();                            // 0x40c990 Obj_Flag3d4
};

class Station {
public:
    Building* GetBuilding();                   // 0x47de00 Obj_Building
    unsigned BuildingValue();                  // 0x47efe0 Obj_BuildingValue
    int ConnectedToHome(unsigned company);     // 0x4801a0 Station_ConnectedToHome
};

class World {
public:
    char pad0[0x4b07];
    int territoryLocks4b07;
};

class Territory {
public:
    char pad0[0x2d];
    int closed2d;
};

int __fastcall AI_PlanFirstRoute(int test, int rival, int company);   // 0x404ce0
int AI_TestFirstRoute();

extern World* g_world;                         // 0x6cec78
extern Collection* g_territories;              // 0x6cfc9c
extern Collection* g_players;                  // 0x62be10
extern Map* g_map;                             // 0x62c120
extern Collection* g_stations;                 // 0x6cec20
extern Game* g_game;                           // 0x6cec74

// An object placed on the map (no fields of its own here: the derived classes
// give the layout from offset 0).
class MapObject {
public:
    float CellX();                             // 0x455800 Obj_CellX
    float CellY();                             // 0x455810 Obj_CellY
    void PlatformOffset(int alongX, float* outX, float* outY, int* dir);
};

class City : public MapObject {
public:
    char pad0[0x23e];
    int ghost23e;
    char pad242[0x306 - 0x242];
    float demand306;
    float demand30a;
    float demand30e;
    void SizeClass(int* a, int* b);
    float ServiceValue(unsigned company);
    int RegionHasKey(unsigned short key);      // 0x41f6e0 Obj_RegionHasKey
};

// A record rated by its +0x296 (Obj_Rating296).
class Record296 {
public:
    char pad0[0x296];
    int value296;
    float Rating();
};

#pragma pack(pop)

#endif
