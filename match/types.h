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
    double HeightAtTile(float x, float y);     // 0x448bd0 Terrain_HeightAtTile
    void AgeCorners();                         // 0x44c670 Terrain_AgeCorners
    void QuarterEconomy();                     // 0x450030 Map_MonthlyEconomy
    void Redraw(void*);                        // 0x450520 Overview_Redraw
    void RefreshCells();                       // 0x44ffd0 Map_RefreshCells
};

float __stdcall Distance2D(float x1, float y1, float x2, float y2);    // 0x51db80
extern "C" double __cdecl atan(double);                                 // 0x5a1270 (the CRT's)
extern "C" double __cdecl sin(double);                                  // 0x5a13e4
extern "C" double __cdecl cos(double);                                  // 0x5a1494
extern "C" double __cdecl fabs(double);                                // 0x5a152e
#pragma function(atan, sin, cos, fabs)
float __stdcall Map_SlopeAngle(float ax, float ay, float bx, float by);

// An object with a station type (+0x173 in 0x62b268).
class StationTyped {
public:
    char pad0[0x173];
    unsigned type173;
    void* Station173();
};
extern Collection* g_62b268;                   // 0x62b268

// The application / game options object (0x6cec74).
class Game {
public:
    char pad0[0x90];
    int editor90;
    char pad94[0xf4 - 0x94];
    int autosaveF4;                            // 1 quarterly .. 5 every 5th year
    int noYearReviewF8;
    char padfc[0x17c - 0xfc];
    int allAvailable17c;
    char pad180[0x1c3 - 0x180];
    int regionSites1c3;
    char pad1c7[0x24b - 0x1c7];
    int autoCompanies24b;
    char pad24f[0x29f - 0x24f];
    int noAi29f;
    char pad2a3[0x2a7 - 0x2a3];
    int noAiIndustry2a7;

    int EffectiveVersion();                    // 0x482e00 Game_EffectiveVersion
};

class Company {
public:
    int EntryFlag(unsigned region);            // 0x424010 Company_EntryFlag
    int OwnerFlag1e1();                        // 0x425b90 Company_OwnerFlag1e1
};

class Building;

class Station {
public:
    Building* GetBuilding();                   // 0x47de00 Obj_Building
    unsigned BuildingValue();                  // 0x47efe0 Obj_BuildingValue
    int ConnectedToHome(unsigned company);     // 0x4801a0 Station_ConnectedToHome
    int Active();                              // 0x47fd50 Obj_BuildingStateActive
    void Notify(int on);                       // 0x47dda0
    void AddKeyUnique(unsigned key, int value);   // 0x47f010 Obj_AddKeyUnique
    char pad0[0x5bc];
    unsigned char flag5bc;
    void UpdateRoutes();                       // 0x47df70 Station_UpdateRoutes
    void Move(float x, float z, int, int);     // 0x480710 Station_Move
};

// A game date (8 bytes, passed by value).
struct GameDate {
    unsigned short year;
    unsigned char month;
    unsigned char b3;
    unsigned char day;
    unsigned char b5;
    unsigned char b6;
    unsigned char quarter;
};
GameDate __fastcall DateAddMinutes(int minutes, GameDate d);               // 0x51d550
GameDate __fastcall MakeDate(int year, int month, int day, int hour, int minute);   // 0x51d3f0
int __stdcall DateDiffMinutes(GameDate a, GameDate b);                     // 0x51d5f0
extern int g_62b240;                           // an advance is running

class World {
public:
    char pad0[5];
    unsigned short startYear5;
    char pad7[0xd - 7];
    unsigned short year;                      // +0xd
    unsigned char month;                      // +0xf
    char pad10;
    unsigned char day11;                      // +0x11
    char pad12[0x15 - 0x12];
    int minutes15;                            // the date in minutes
    char pad19[0x4d - 0x19];
    int yearReview4d;
    char pad51[0xbde - 0x51];
    float growthBde;
    char padbe2[0xbe6 - 0xbe2];
    float eraRates[5];                        // +0xbe6, by decade
    char padbfa[0x4a73 - 0xbfa];
    int special4a73;
    char pad4a77[0x4aa3 - 0x4a77];
    int rule4aa3;
    int rule4aa7;
    char pad4aab[0x4ab3 - 0x4aab];
    int rule4ab3;
    char pad4ab7[0x4abf - 0x4ab7];
    int noIndustry4abf;
    int rule4ac3;
    char pad4ac7[0x4ae7 - 0x4ac7];
    int highlight4ae7;
    int noCityGrowth4aeb;
    char pad4aef[0x4afb - 0x4aef];
    int allCargo4afb;
    char pad4aff[0x4b07 - 0x4aff];
    int territoryLocks4b07;
    char pad4b0b[0x4c74 - 0x4b0b];
    int electric4c74;
    char pad4c78[0x4c88 - 0x4c78];
    int specialStart4c88;
    char pad4c8c[0x4c9a - 0x4c8c];
    int cars4c9a;                             // vehicles counted by kind
    int planes4c9e;
    char pad4ca2[0x66ae - 0x4ca2];
    int mpRunning66ae;                        // a running multiplayer game
    char pad66b2[0x66ba - 0x66b2];
    int v66ba;
    char pad66be[0x46c38 - 0x66be];
    int sandbox46c38;
    void SetTime(int minutes);                 // 0x409e80 World_SetTime
    void RefreshTime();
    void ApplyWeather();                       // 0x4354a0 Weather_ApplyIntensity
    void AdvanceMinutes(int minutes);
    void DebugValidate();                      // 0x433b80 RunDebugValidation
    void EndOfMonth();                         // 0x40a590 World_EndOfMonth
    void EndOfWeek();
    void EndOfDay();
    void Advance(int minutes, int nested);
    void EconomyTick(int);                     // 0x434aa0 World_EconomyTick
    void YearEvents();                         // 0x435b50 World_YearEvents
    void YearEnd();                            // 0x40a160 World_YearEnd
    void MarginCalls();                        // 0x433850 World_ProcessMarginCalls
    void Save(const char*, int flags, void*);  // 0x445de0 World_Save
    void AiTick();                             // 0x406c10 AI_Tick
    void YearNop();                            // 0x433e90 Nop433e90
    void RollStats();                          // 0x433ea0 World_RollStats
    void UpdateEraFactor();                    // 0x434130 World_UpdateEraFactor
    void UpdateSpeedScale();                   // 0x436af0 World_UpdateSpeedScale
    int LookupNamed1(const char* name);        // 0x434ea0 World_LookupNamed1
    int IsMultiplayer();                       // 0x434050
    void PauseTools();                         // 0x4423a0 Game_PauseTools
    void RestoreOptions();                     // 0x4423d0 Options_Restore
    void SetFollow(int on, void* o);           // 0x4349f0 World_SetFollow
    float EffectMul(int effect, unsigned company, unsigned player, unsigned region);   // 0x436590 Effects_Multiplier
};

class Company2;
class Player;
// Companies / players by index (0x62be10 / 0x6ceb9c).
class Companies : public Collection {
public:
    int CountActive();                         // 0x429a50 Table_CountField3f
    Company2* NthActive(int i);                // 0x429a90 Table_NthField3f
};
class Players : public Collection {
public:
    int CountActive();                         // 0x477820 Table_CountField4
    Player* NthActive(int i);                  // 0x477860 Table_NthField4
};
class Stations : public Collection {
public:
    void CountTargets();                       // 0x481910 Stations_CountTargets
    void RemovePairKey(int key);               // 0x4814c0 Table_RemovePairKey
    void RecordNearby(void* o);                // 0x481480 Collection_RecordNearby
};
class CargoTypes {
public:
    void UpdateAverages(int);                  // 0x41ea50 CargoTypes_UpdateAverages
    void Recount();                            // 0x41e970 CargoTypes_Recount
    void MarkAvailable();                      // 0x41eac0 CargoTypes_MarkAvailable
};
class CarTypes {
public:
    void AnnounceNew();                        // 0x41e010 CarTypes_AnnounceNew
};
extern CargoTypes* g_cargoTypes;               // 0x62ba8c
extern unsigned char* g_newGame;               // 0x6cec7c
extern int g_6d40dc;
extern Collection* g_6ceb9c;                   // the players
void PushSeed();                               // 0x518c80
void PopSeed();                                // 0x518ca0
void Net_SendPendingRecords();                 // 0x473b40
struct div_t { int quot; int rem; };
extern "C" div_t __cdecl div(int a, int b);  // 0x5a16da
extern "C" int __cdecl abs(int);              // (intrinsic)
// Per-record year hooks of other tables.
class YearRecord {
public:
    void BuildingYearNop();                    // 0x40ca60 Nop40ca60
    void BuildingRollStats();                  // 0x40c9a0 Building_RollStats
    void SiteRollStats();                      // 0x47d700 Site_RollStats
    void TerritoryRollStats();                 // 0x487690 Station_RollStats
    void CityRollover();                       // 0x420c30 Obj_YearRollover
};
class IndustryTypes : public Collection {
public:
    void BuildCargoLists();                    // 0x412bd0 Industries_BuildCargoLists
};
class CarRecord {
public:
    void ApplyPriceFactor();                   // 0x41bee0 Car_ApplyPriceFactor
};
extern Collection* g_cars;                     // 0x62ba84
extern int g_5f2b6c;                           // the shared seed
void __fastcall SetSeed(int seed);             // 0x518c70
int GetSeed();                                 // 0x518c60
int __stdcall Net_AllHaveVersion(float v);     // 0x46d2b0

class Trains : public Collection {
public:
    void Advance(float minutes);               // 0x4b24a0 Trains_Advance
};

// The ground and air vehicles (0x62b244).
class Vehicles : public Collection {
public:
    void Remove(unsigned id);
    void* Add(int type);
    void* AddNamed(const char* name);
    void Destruct();
    void Clear();                              // 0x518600 Collection_Clear
    void DestructBase();                       // 0x518bd0 Collection_Destruct
    void SaveWithRecords(int stream, int recordSize);
    int LoadWithRecords(int stream, int recordSize);
    Vehicles* Construct();
    void BaseConstruct();                      // 0x517ce0 Collection_SetVtbl
    void Init(int, int, int, int, int, int, int);   // 0x518570 Collection_Init
    void LoadTypes();                          // 0x40acb0 Airplanes_LoadTypes
    void MaybeSpawn(float chance);
    unsigned MaybeSpawnFlight(float chance, int force);
    int LoadBase(int stream, int recordSize);  // 0x518680 Collection_Load
    void Save(int stream, int recordSize);     // 0x517d90 Collection_Save
    void DriveAllV(float dt);
    unsigned Allocate(void* rec, int size, int, int);   // 0x518900 Collection_Allocate
    void Release(unsigned id);                 // 0x518a30 Collection_Release
    char pad0[0x88];
    int count88;
    int next8c;
    char types90[1];                           // 0x5c-byte type records
    void DriveAll(float minutes);              // 0x40b060 Vehicles_DriveAll (QUIRK: takes the bits)
};
extern Vehicles* g_vehicles;                   // 0x62b244
void Attach_TickAll();                         // 0x45ade0
// A vehicle type (0x5c bytes from +0x90 of the table).
struct VehicleType {
    char name[0x20];
    int retired20;
    int from24;                                // years in service
    int to28;
    char pad2c[0x5c - 0x2c];
};
char* __fastcall Num_Format(char* buf, int style, double v, int width, int a, int b, int c);   // 0x51b700

// A vehicle (0x396 bytes).
class Vehicle {
public:
    char pad0[0x23a];
    int obj23a;
    char pad23e[0x261 - 0x23e];
    unsigned char plane261;
    char pad262[0x2a1 - 0x262];
    float heading2a1;
    float Angle2();                            // 0x455730 SceneObj_Angle2
    void GetPos(float* x, float* y, float* z); // 0x52e720 SceneObj_GetPos
    void MoveTo(float x, float y, float z);    // 0x530720 Obj_MoveTo
    void SetAngles(float a, float b, float c); // 0x52e8b0 SceneObj_SetAngles
    void Teardown();                           // 0x4584e0 CameraObj_Teardown
    char DriveUpdate(float dt);                // 0x4588e0 Vehicle_DriveUpdate
    float CellX();                             // 0x455800 Obj_CellX
    float CellY();                             // 0x455810 Obj_CellY
    void Init(unsigned id, const void* type, int, float, float, float, float);   // 0x458310 Vehicle_Init
};
// The vehicle record a new one is built from (NamedObj456900).
class VehicleTemplate {
public:
    char data[0x398];
    VehicleTemplate();                         // 0x456900
    ~VehicleTemplate();                        // 0x456170
};
class Buildings : public Collection {
public:
    void ProduceQuarter();                     // 0x413580 Industries_ProduceQuarter
};
class Events : public Collection {
public:
    void Fire(int trigger, void* a, int b);    // 0x432f40 Events_Fire
};
class Loads {
public:
    void Age();                                // 0x468160 Loads_Age
    void RebuildDemand();                      // 0x468300 Lots_RebuildDemand
};
extern Events* g_events;                       // 0x62be18
// A collection's virtual functions (slot 2: delete a record).
class VCollection {
public:
    virtual void v0();
    virtual void v1();
    virtual void DeleteRecord(unsigned id);
};
extern "C" int __cdecl _stricmp(const char* a, const char* b);   // 0x5a57cf
// The sound system (0x6d402c).
class SoundSys {
public:
    void* LookupSample(unsigned key, int);     // 0x531ef0 Sound_LookupSample
    void Stop(unsigned key, int);              // 0x5317b0 Sound_Stop
    unsigned Play3D(const char* name, float, float, float, float, int, int, int prio, float);   // 0x531e50 Sound_Play3D
    int ListenerIdle();                        // 0x531dc0 Sound_ListenerIdle
    void ListenerDir(float, float, float, float, float, float);   // 0x531730 Sound_ListenerDir
    void ListenerPos(float, float, float);     // 0x531710 Sound_ListenerPos
    int* state;                                // +0
};
extern SoundSys* g_sound;                      // 0x6d402c
// The eight ambient sound slots (0x5ed238, 0x20 bytes each).
struct AmbientSlot {
    unsigned key;
    char pad4[0x10 - 4];
    int prio10;
    void* sample14;
    char pad18[0x1c - 0x18];
    const char* name1c;
};
extern AmbientSlot g_ambient[8];               // 0x5ed238
extern int g_62b248;
void Ambient_StopSlots();
// The ambient sound player (its members use no fields).
class Ambient {
public:
    void Ensure(int i);
    void Start();
};
// The 16 one-shot sounds (0x5ed088, 0x1b bytes: the longest delay, the next delay).
struct OneShot {
    int maxDelay;
    int delay;
    char pad8[0x1b - 8];
};
extern OneShot g_oneShots[16];                 // 0x5ed088
int __fastcall Rand(int lo, int hi);           // 0x518d70
// The engine (0x6d4024).
class Terrain3 {
public:
    float HeightAt(float x, float z);          // 0x534490 Terrain_HeightAt
};
class Engine {
public:
    unsigned char* Renderer();                 // 0x51f070 Engine_Renderer
    Terrain3* Get1C();                         // 0x51f090 Engine_Get1C
};
class TrackNode {
public:
    float Mid();                               // 0x48aab0 Obj_Mid1ed
};
extern Engine* g_engine;
// A record that saves itself (virtual slot 0x11).
class SavedRecord {
public:
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03();
    virtual void v04(); virtual void v05(); virtual void v06(); virtual void v07();
    virtual void v08(); virtual void v09(); virtual void v0a(); virtual void v0b();
    virtual void v0c(); virtual void v0d(); virtual void v0e(); virtual void v0f();
    virtual void v10();
    virtual void Save(int stream);             // slot 0x11
};
void __fastcall StreamMarker(int stream, int marker);   // 0x531340
void __fastcall Save_LogProgress(int stream, const char* what);   // 0x442660
int __fastcall StreamExpect(int stream, int marker, int, int);   // 0x531360
// A record that loads itself (virtual slot 0x10).
class LoadedRecord {
public:
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03();
    virtual void v04(); virtual void v05(); virtual void v06(); virtual void v07();
    virtual void v08(); virtual void v09(); virtual void v0a(); virtual void v0b();
    virtual void v0c(); virtual void v0d(); virtual void v0e(); virtual void v0f();
    virtual int Load(int stream);              // slot 0x10
};
extern char vtbl_5c8a0c[];                     // the vehicle table's vtable
extern Loads* g_loads;                         // 0x6ada90
class Camera {
public:
    char pad0[0x60];
    void* follow60;
};
extern Camera* g_camera;                       // 0x62be68

// 32 entries of 0x1a bytes (pointers at +0x5bd), each with a buffer at +6.
class Entries5bd {
public:
    char pad0[0x5bd];
    unsigned char** entries5bd;
    void Alloc();
    void Free();
};

extern "C" void* __cdecl malloc(unsigned size);   // 0x5a125d (the CRT's)
extern "C" void __cdecl free(void* p);            // 0x5a1145
extern "C" void* __cdecl memset(void* d, int c, unsigned n);
extern "C" void* __cdecl memcpy(void* d, const void* s, unsigned n);
extern "C" unsigned __cdecl strlen(const char* s);
extern "C" char* __cdecl strcpy(char* d, const char* s);
struct _iobuf;
extern "C" _iobuf* __cdecl fopen(const char* name, const char* mode);   // 0x5a1887
extern "C" int __cdecl fscanf(_iobuf* f, const char* fmt, ...);       // 0x5a17e1
extern "C" int __cdecl fgetc(_iobuf* f);                               // 0x5a1791
extern "C" int __cdecl fclose(_iobuf* f);                              // 0x5a1740
void __fastcall Fatal(const char* text);                                 // 0x51e980
// An airplane type as read (0x5c bytes).
struct PlaneRec {
    char name[0x20];
    int i[3];
    float f[12];
};

class EngineType {
public:
    char pad0[0x10];
    int kind10;                                // 2: electric
};

// The track network (the track piece collection 0x6cfca8).
class TrackNet {
public:
    void AiDoubleTrack(unsigned company);      // 0x4059e0 TrackNet_AiDoubleTrack
    void DecayWear();                          // 0x493190 Table_DecayWear
    int BuildRoute(int cityA, int pieceA, int typeA, int cityB, int pieceB, int typeB, int estimate,
                   float* outCost, int company); // 0x402cb0 AI_BuildRoute
};

// A record with a car type (+0x72 in 0x62ba88).
class CarTyped {
public:
    char pad0[0x72];
    unsigned carType72;
    void* CarType();
};
extern Collection* g_carTypes;                 // 0x62ba88

// The network session (0x6cd8d8).
class Session {
public:
    char pad0[0x8f48];
    char host8f48[1];                          // the host's name
    void Send(const char* to, unsigned type, int size, const void* data, int flags, int x);   // 0x469d30 Net_Send
    void SendToHost(unsigned type, int size, const void* data);
    void RunFrameMessages();                   // 0x46b9f0 Net_RunFrameMessages
    void WeeklyCheck();                        // 0x46b360 Net_WeeklyCheck
};
extern Session* g_session;                     // 0x6cd8d8

int __fastcall AI_ConnectCities(int cityA, int cityB, int estimate, float* outCost, int company);

int __fastcall AI_PickEngineType(unsigned company);   // 0x4078a0
int __fastcall SimRand(int lo, int hi);                // 0x518be0
extern Collection* g_engineTypes;              // 0x6ada84

// A building's state record (its vtable slot 0x20).
class BuildingState {
public:
    char pad0[0x3f];
    int buyable3f;
    char pad43[0x4f - 0x43];
    char name4f[1];
};

class Region {
public:
    char pad0[0xeb];
    int keyCountEb;
    unsigned char* keysEf;                     // 6 bytes each: u16 site, int value
    int HasKey(unsigned short k);              // 0x42b2d0 Obj_HasKey
    int HasValue(int v);                       // 0x42c820 Chain_HasValue
};

// A building (vtable: slot 0x20 is its state record).
class Building {
public:
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03();
    virtual void v04(); virtual void v05(); virtual void v06(); virtual void v07();
    virtual void v08(); virtual void v09(); virtual void v0a(); virtual void v0b();
    virtual void v0c(); virtual void v0d(); virtual void v0e(); virtual void v0f();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v1a(); virtual void v1b();
    virtual void v1c(); virtual void v1d(); virtual void v1e(); virtual void v1f();
    virtual BuildingState* State();            // slot 0x20
    char pad4[0x276 - 4];
    int owner276;
    char pad27a[0x2a4 - 0x27a];
    unsigned id2a4;
    char pad2a8[0x3d5 - 0x2a8];
    int built3d5;
    char Flag3d4();                            // 0x40c990 Obj_Flag3d4
    int StateKindIs4();                        // 0x40d360 Obj_StateKindIs4
    float Price(unsigned company);             // 0x40d540 Building_Price
    double Remaining(int year);                // 0x40cac0 Obj_Remaining
    Region* GetRegion();                       // 0x455f60 Obj_Region
    float CellX();                             // 0x455800 Obj_CellX
    float CellY();                             // 0x455810 Obj_CellY
};

class Player {
public:
    char pad0[0x291];
    signed char trait291;
    void MonthNop();                           // 0x476080 Nop476080
    void UpdateCreditRate();                   // 0x476560 Company_UpdateCreditRate
    void YearNop();                            // 0x476090 Nop476090
    void RecordWealth();                       // 0x476810 Player_RecordWealth
};

class Company2 {
public:
    unsigned id;
    char name4[0x3b - 4];
    int owner3b;
    int computer3f;
    char pad43[0x5b - 0x43];
    int bonds5b;
    char pad5f[0x67 - 0x5f];
    float rate67;                              // +0x67, 12-byte entries
    char pad6b[0xd17 - 0x6b];
    unsigned char electricD17;
    unsigned char flagD18;
    char padd19[0xd1d - 0xd19];
    int waitD1d;
    char padd21[0xd25 - 0xd21];
    int reviewD25;
    int buyD29;
    char padd2d[0xd35 - 0xd2d];
    int homeD35;                               // home station node
    char padd39;
    int flagD3a;
    int flagD3e;
    char padd42[0xd56 - 0xd42];
    unsigned char flagD56;
    char padd57[0x7664 - 0xd57];
    int track7664;
    int track7668;
    int track766c;
    int CountCargoSites(int activeOnly);       // 0x426590 Company_CountCargoSites
    int HomeStation();
    void UpdateStationLinks();                 // 0x409720 Company_UpdateStationLinks
    void ReplanTrains();
    double Stat(int id, int year);             // 0x42a5d0 Company_Stat
    Player* Owner();                           // 0x426ef0 Company_Owner
    int ArgMax67();                            // 0x42a0e0 Obj_ArgMax67
    void TakeBuilding(unsigned building, float price);   // 0x4269b0 Company_TakeBuilding
    void AiBuyIndustry();
    int OwnerFlag1e1();                        // 0x425b90 Company_OwnerFlag1e1
    int PlanExpansion();                       // 0x406050 AI_PlanExpansion
    void ReviewTrains(int built);              // 0x409950 AI_ReviewTrains
    void YearFinance();                        // 0x401c50 Company_YearFinance
    void BuildStationLinks();                  // 0x4093d0 Company_BuildStationLinks
    void RateStations();                       // 0x407bd0 Company_RateStations
    void AiTurn();
    void MonthNop();                           // 0x423fc0 Obj_Nop423fc0
    void MonthEnd();                           // 0x4276d0 Company_MonthEnd
    void AnnualReview();                       // 0x428ad0 Company_AnnualReview
    void YearEnd();                            // 0x425bc0 Company_YearEnd
    int ConnectCityToPiece(int city, int piece, int estimate, float* outCost);
    void PostStat(int stat, float v, int);     // 0x42a080 Company_PostStat
};

extern char g_personality3f[];                 // 0x5f2d3f (0x27-byte rows)

class Log {
public:
    unsigned Add(const char* text, int kind, int company, int building);   // 0x4554e0 Log_Add
};

class Cities : public Collection {
public:
    void RandomBoom();                         // 0x422100 Cities_RandomBoom
    void Grow();                               // 0x422320 Cities_Grow
    void UpdateAll(float part, int);           // 0x421c20 Cities_UpdateAll
    const char* NearestName(float x, float y); // 0x4220b0 Table_NearestName
};

const char* __fastcall GetString(unsigned id);                            // 0x5193f0
char* __fastcall FormatText(char* dst, const char* fmt, const char* a1, const char* a2, const char* a3,
                            const char* a4, const char* a5, const char* a6, const char* a7, const char* a8);  // 0x518de0
const char* __fastcall LocalizeName(const char* name, int);               // 0x51c920

class TrackPiece {
public:
    char pad0[0x202];
    int node202;
    char pad206[0x216 - 0x206];
    unsigned char kind216;
    char pad217[0x22e - 0x217];
    unsigned short owner22e;
};

class Train {
public:
    char pad0[4];
    int orders4;
    char pad8[0x51 - 8];
    int owner51;
    char pad55[0xe8 - 0x55];
    int stateE8;
    void SetRunning(int mode);                 // 0x4abd70 Train_SetRunning
    void RemoveOrder(int i);                   // 0x4b3000 TrainOrders_Remove
    void AiNextOrder();                        // 0x409770 AiTrain_NextOrder
    void YearlyUpkeep();                       // 0x4aead0 Train_YearlyUpkeep
    void SmoothSpeed();                        // 0x4a8ec0 Train_SmoothSpeed
    void YearNop();                            // 0x4a7320 Nop4a7320
    void RollStats();                          // 0x4a72b0 Train_RollStats
};

extern Collection* g_tracks;                   // 0x6cfca8
extern Collection* g_trains;                   // 0x6cfcbc
extern char g_personality[];                   // 0x5f2d43 (0x27-byte rows)
extern Collection* g_buildings;                // 0x62b26c
extern Cities* g_cities;                       // 0x62bae0
extern Log* g_messageLog;                      // 0x6acd34

class Territory {
public:
    char pad0[0x2d];
    int closed2d;
};

int __fastcall AI_PlanFirstRoute(int test, int rival, int company);   // 0x404ce0
int AI_TestFirstRoute();

extern World* g_world;                         // 0x6cec78
extern Collection* g_territories;              // 0x6cfc9c
extern Collection* g_companies;                  // 0x62be10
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

// A string buffer member (0x53afd0 frees it).
class StrBuf {
public:
    char* p;
    void Free();                               // 0x53afd0 String_Free
};
class BuildingVirtuals;
// A building object as its vtable functions see it (src/game/Buildings.cpp).
class BuildingState;
class BuildingObj {
public:
    char pad0[0x14];
    unsigned char* frames14;                   // animations (24 bytes each), frames +0xc
    char pad18[0x21 - 0x18];
    int frame21;
    char pad25[0x3a - 0x25];
    int anim3a;
    char pad3e[0x42 - 0x3e];
    unsigned char flag42;
    char pad43[0xcb - 0x43];
    unsigned short cellXcb;
    unsigned short cellYcd;
    char padcf[0x173 - 0xcf];
    unsigned type173;
    char pad177[0x246 - 0x177];
    void* attached246;
    char pad24a[0x24e - 0x24a];
    unsigned char* site24e;
    int shape252;
    char pad256[0x272 - 0x256];
    unsigned chain272;
    unsigned owner276;
    char pad27a[0x2a2 - 0x27a];
    unsigned short v2a2;
    unsigned short id2a4;
    char pad2a6[0x2a8 - 0x2a6];
    int v2a8;
    float sum2ac;
    float sum2b0;
    float sum2b4;
    float sum2b8;
    float sum2bc;
    float a2c0[10];
    float a2e8[10];
    float a310[10];
    float a338[10];
    float a360[10];
    int cell388;
    int cell38c;
    char pad390[2];
    float pin392;                              // a pinned height (0: none)
    float pinY396;
    char pad39a[0x3ae - 0x39a];
    char name3ae[0x3cc - 0x3ae];
    unsigned ref3cc;
    unsigned ref3d0;
    unsigned char flag3d4;
    int rand3d5;
    int rand3d9;
    int rand3dd;
    char pad3e1[0x79c - 0x3e1];
    StrBuf buf79c;
    StrBuf buf7a0;
    void* Ref3cc();
    void* Station3d0();
    void* Ref2a8();
    void* OwnerCompany();
    int StateB9();
    int StateKindIs4();
    void RefreshUpgrade();
    void DropModel();
    void Upgrade();                            // 0x45c310
    void DropAttached();                       // 0x45c3c0
    int CheckActive();
    void NotifySiteOn();
    void NotifySiteOff();
    int NotActiveSite();
    int TypeAvailable();
    double CargoOutput(int cargo);
    void DropSharedDemand(unsigned short k);   // 0x40d270 Building_DropSharedDemand
    int GetCell(unsigned short* x, unsigned short* y);
    void TouchRegionSites();                   // 0x40cd10 Obj_TouchRegionSites
    unsigned char* RegionAt();
    Region* GetRegion();                       // 0x455f60 Obj_Region
    void TouchRegionSitesB();
    void RegisterWithSites();
    int LoadRenamed(int stream);
    void ResolveType3ae();                     // 0x40cd70 Obj_ResolveType3ae
    void ChargeUpkeep();                       // 0x40d380 Building_ChargeUpkeep
    float FrameTimeWithAttached();             // 0x40d4c0 Model_FrameTimeWithAttached
    float Price(unsigned company);             // 0x40d540 Building_Price
    void SettleOnNode();                       // 0x40e360 Obj_SettleOnNode
    void MoveTo(float x, float y, float z);    // 0x530720 Obj_MoveTo
    void MoveToCell(float x, float z, int lift, float level);   // 0x40eba0 Building_MoveTo
    // The current animation frame (0x45 bytes), inline as the original has it.
    unsigned char* CurFrame() { return frames14 ? *(unsigned char**)(frames14 + anim3a * 0x18 + 0xc) + frame21 * 0x45 : 0; }
    int Load(int stream);                      // 0x45c150 Building_Load
    void SelectTrackTool();
    void Select();                             // 0x45b400 ModelObj_Select
    void RefreshHighlight();
    void RestoreSiteB();
    void Produce(int);                         // 0x4101e0 Industry_Produce
    void RollStats();
    float ProfitScore();                       // 0x40fcc0 Building_ProfitScore
    int SharesRegionKey(unsigned bid);
    double RecipeNetValue(unsigned char* rec);
    void Reground();                           // 0x40ee10 Obj_Reground
    void Setup(int id, BuildingObj* type, float x, float y, unsigned angle, unsigned char place, int a7);   // 0x40f6d0 Building_Setup
    void SetColor(int r, int g, int b);        // (vtable 0x58)
    unsigned TypeQuery(int a);
    BuildingVirtuals* V() { return (BuildingVirtuals*)this; }
    void Nop();
    char Flag3d4();
    float Float2c0(int i);
    float Float2e8(int i);
    float Float310(int i);
    float Float338(int i);
    float Float360(int i);
    double Remaining(int i);
    void Set2a2(unsigned short v);
    int SetWorld66ba(int v);
    float Const5c8900();
    int Slot68RoundedA();
    int Slot68RoundedB();
    unsigned char GridByte();
    void* AnimFrame();
    void SetByte42Off();
    void SetByte42On();
    int Byte42();
    int Return0A();
    int Return1A();
    int Return0B();
    int Return0C();
    int Return0D();
    int Return1B();
    int TypeKindIs1();
    int TypeByteBa();
    int TypeKind1Class3();
    int Has2a8();
    int BuildingState8c();
    float CellX();                             // 0x455800 Obj_CellX
    float CellY();                             // 0x455810 Obj_CellY
    Station* GetStation();                     // 0x47de00 Obj_Building
    unsigned char* Type() { unsigned t = type173; return (unsigned char*)g_62b268->Get(t); }
};
// Its virtual functions that the stubs call.
class BuildingVirtuals {
public:
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03();
    virtual void v04(); virtual void v05(); virtual void v06(); virtual void v07();
    virtual void v08(); virtual void v09(); virtual void v0a(); virtual void v0b();
    virtual void v0c(); virtual void v0d(); virtual void v0e(); virtual void v0f();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void v14();
    virtual int Slot54(int v);                 // slot 0x15
    virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual float Slot68();                    // slot 0x1a
    virtual void v1b();
    virtual int IsActive();                    // slot 0x1c (0x70)
    virtual void v1d(); virtual void v1e(); virtual void v1f();
    virtual unsigned char* State();            // slot 0x20 (0x80)
};
class BuildingVirtuals2 {
public:
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03();
    virtual void v04(); virtual void v05(); virtual void v06(); virtual void v07();
    virtual void v08(); virtual void v09(); virtual void v0a(); virtual void v0b();
    virtual void v0c(); virtual void v0d(); virtual void v0e(); virtual void v0f();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13();
    virtual void v14();
    virtual void SetHighlight(int);            // slot 0x15 (0x54)
    virtual void SetColor(int r, int g, int b); // slot 0x16 (0x58)
};
class StaticRecords {
public:
    void* Find(unsigned char* obj);
};
extern char g_staticRecords[];                 // 0x5ef3e0, 28 x 0xb0
extern "C" int __cdecl _strnicmp(const char* a, const char* b, unsigned n);   // 0x5a5f26
int __fastcall ToUpper(int c);                 // 0x51d660
unsigned __stdcall HeatColor(float t);          // 0x51dfc0
int __stdcall Bracket5(int value);             // 0x421490
class CityCell {
public:
    int CargoQuota(int i);                     // 0x42c960 City_CargoQuota
    void AddBuilding(unsigned short id);       // 0x42c9a0 City_AddBuilding
    void RemoveBuilding(unsigned short id);    // 0x42c9f0 City_RemoveBuilding
};
void __stdcall SetGlobal5ee030(int v);         // 0x414470
int GetQueueCount62ba64();                     // 0x414480
void* __cdecl GameNew(unsigned size);          // 0x53b070
void __cdecl GameDelete(void* p);              // 0x53b080
class App {
public:
    void LoadingPump(int, int);                // 0x4834e0 Loading_Pump
};
struct PrefixValue { const char* prefix; int value; };
extern PrefixValue g_prefixes[15];             // 0x5edca8
extern Collection* g_62b2fc;                   // building types
extern float g_5c8900;
class View {
public:
    void SetToolMode(unsigned mode, int requested);   // 0x4ddbd0 View_SetToolMode
};
extern View* g_gameWindow;                     // 0x6d0818
class GridMap {
public:
    char pad0[0x2129];
    unsigned char* regions2129;                // 0x1d7-byte cells
    char pad212d[0x2145 - 0x212d];
    int width2145;
    unsigned char* RegionAt(int x, int y);
    unsigned char GridByte(float x, float y);  // 0x44ad60 Map_GridByte
    unsigned GridByteU(float x, float y);      // 0x44ad60 (callers that pass it on whole)
    float NearestLandHeight(int x, int y, int radius);   // 0x44ae40 Map_NearestLandHeight
};
// A record table with the generic per-record loops (src/game/Buildings.cpp).
class Table : public Collection {
public:
    void BaseConstruct();                      // 0x517ce0 Collection_SetVtbl
    void Init(int, int, int, int, int, int, int);   // 0x518570 Collection_Init
    void Clear();                              // 0x518600 Collection_Clear
    void DestructBase();                       // 0x518bd0 Collection_Destruct
    void Release(unsigned id);                 // 0x518a30 Collection_Release
    unsigned FindByName2(const char* name, int);    // 0x412af0 Table_FindByName2
    void LoadAll();                            // 0x412fb0 BuildingTypes_LoadAll
    void Destruct93cc();
    void Destruct9414();
    Table* Construct9414();
    Table* ConstructBuildingTypes();
    void Remove(unsigned id);
    void* GetByName(const char* name);
    void SetPriorities();
    void BuildCargoLists();
    void RefreshAll();
    void DropSharedDemand(unsigned short k);
    int CountField3d0(int v);
    void TouchRegionSites();
    int SumCapacity(int v);
    int CountActive();
    int CountKind4Idle();
    void SaveB(int stream, int recordSize);
    void ProduceQuarter();
    int CountClass3();
    int CountClass4();
    void ColorProfit();
    void ColorBooms(int value);
    void PickName(char* dst, int value);
    void RefreshAvailable();
    unsigned FindByName2B(const char* name, int);
    void RestoreQueued();
    unsigned Add(BuildingObj* type, float x, float y, unsigned angle, int a7, unsigned char place);
    unsigned FindByName4(const char* name);     // 0x416e20 Collection_FindByName4
    unsigned char* RestoreSite(unsigned id, BuildingObj* o, int);   // 0x418a60 Sites_Restore
};
extern char vtbl_5c93cc[], vtbl_5c9414[], vtbl_5c8c50[];
// An industry (building) type record (0x62b268).
struct TypeEntry {                             // 36 bytes at 0x5ed33c
    const char* name;
    char pad4[0x10 - 4];
    int count10;
    int a14;
    int b18;
    int value1c;
    char pad20[4];
};
extern TypeEntry g_typeEntries[];
class IndustryType {
public:
    char pad0[0x26];
    unsigned short year26;
    char pad28[0x32 - 0x28];
    unsigned char kind32;
    int count33;                               // vehicle entries (0xbc bytes)
    StrBuf entries37;
    char pad3b[0xa1 - 0x3b];
    float inA1[3];
    float outAd[3];
    unsigned char b9;
    unsigned char ba;
    unsigned char bb;
    int priorityBc;
    char padc0[0xe4 - 0xc0];
    int e4;
    char pade8[0x78c - 0xe8];
    int noneUndefined78c;
    int someUnused790;
    char pad794[0x798 - 0x794];
    int entry798;
    StrBuf buf79c;
    StrBuf buf7a0;                             // (its cargos, u16 each)
    char pad7a4[4];
    int cargoCount7a8;
    int enabled7ac;
    int TypeRecord(char* name, int* a, int* b, int* count);
    int HandlesCargo(int cargo);
    void UpdateEntryFlags();
    void SetPriority2();
    int StaticEntry(char* name, int* a, int* b);
    int TypeValue(int* out);
    int AllUnusedSomeUndefined();
    int CountAvailableVehicles(int flag);
    unsigned FindRecord62b2fc();
    void FreeBuffers();
    int Available();                           // 0x412510 Obj_Available
    void CargoStats(int cargo, int p, float* base, float* share, float* in, float* inShare);   // 0x412650 Industry_CargoStats
    float InputShare(int cargo, int p);
    double OutputTotal(int cargo, int p);
    void SetPriority();                        // 0x4128e0 Obj_SetPriority
    void BuildCargoLists();                    // 0x411ee0 Industry_BuildCargoLists
    void RefreshHighlight();                   // 0x40d2d0 Obj_RefreshHighlight
    void Teardown();                           // 0x40e080 Building_Teardown
    unsigned VehicleAvailable(int a, int flag);   // 0x412560 Vehicle_Available
};
// The model object base (0x45b680 its constructor).
class ModelObj {
public:
    void BaseConstruct();                      // 0x45b680 ModelObj_Construct
    void BaseDestruct();                       // 0x45b040 ModelObj_Destructor
    void SaveNamedPair(int stream);            // 0x45b560 Obj_SaveNamedPair
    ModelObj* Construct();
    void Destruct();
    void Save(int stream);
};
extern void* g_62b2f8;
extern int g_62ba6c, g_62ba64;
extern int* g_62ba70;
void FreeBuffer62b2f8();
int PopQueue62ba70();
void Nop411d90();
#pragma pack(pop)

#endif
