// Byte-matching sources (phase 2) for the original's building object
// (src/game/Buildings.cpp): the small vtable functions first. See match/AI.cpp.
#include "types.h"

// 0x40c990 BuildingObj::Flag3d4
// (Obj_Flag3d4) Its byte +0x3d4.
char BuildingObj::Flag3d4() { return flag3d4; }

// 0x40ca60 BuildingObj::Nop
// (Nop40ca60) A vtable stub.
void BuildingObj::Nop() {}

// 0x40ca70 BuildingObj::Float2c0
// (Obj_Float2c0) Entry i of its first stats history.
float BuildingObj::Float2c0(int i) { return a2c0[i]; }

// 0x40ca80 BuildingObj::Float2e8
// (Obj_Float2e8)
float BuildingObj::Float2e8(int i) { return a2e8[i]; }

// 0x40ca90 BuildingObj::Float310
// (Obj_Float310)
float BuildingObj::Float310(int i) { return a310[i]; }

// 0x40caa0 BuildingObj::Float338
// (Obj_Float338)
float BuildingObj::Float338(int i) { return a338[i]; }

// 0x40cab0 BuildingObj::Float360
// (Obj_Float360)
float BuildingObj::Float360(int i) { return a360[i]; }

// 0x40cac0 BuildingObj::Remaining
// (Obj_Remaining) Year i's revenue less its two costs.
double BuildingObj::Remaining(int i) {
    float revenue = a310[i];
    float cost1 = a338[i];
    float cost2 = a360[i];
    return revenue - cost1 - cost2;
}

// 0x40cb00 BuildingObj::Set2a2
// (Obj_Set2a2)
void BuildingObj::Set2a2(unsigned short v) { v2a2 = v; }

// 0x40cb10 BuildingObj::SetWorld66ba
// (Obj_SetWorld66ba) Stores v in the world (+0x66ba) and passes it to its slot 0x54.
int BuildingObj::SetWorld66ba(int v) {
    g_world->v66ba = v;
    return ((BuildingVirtuals*)this)->Slot54(g_world->v66ba);
}

// 0x40cb40 BuildingObj::Const5c8900
// (Const5c8900_40cb40) A vtable stub: 3.0.
float BuildingObj::Const5c8900() { return g_5c8900; }

// 0x40cb50 BuildingObj::Slot68RoundedA
// (Obj_Slot68Rounded_40cb50) Its slot 0x68 value plus 20, truncated.
int BuildingObj::Slot68RoundedA() { return (int)(((BuildingVirtuals*)this)->Slot68() + 20.0f); }

// 0x40cb60 BuildingObj::Slot68RoundedB
// (Obj_Slot68Rounded_40cb60) The same in another vtable.
int BuildingObj::Slot68RoundedB() { return (int)(((BuildingVirtuals*)this)->Slot68() + 20.0f); }

// 0x40cb70 BuildingObj::GridByte
// (Obj_GridByte) The map grid byte at its cell.
unsigned char BuildingObj::GridByte() { return ((GridMap*)g_map)->GridByte(CellX(), CellY()); }

// 0x40cba0 BuildingObj::AnimFrame
// (Obj_AnimFrame) Its current animation frame record (0 without animations).
void* BuildingObj::AnimFrame() {
    if (frames14) return (void*)(*(int*)(frames14 + anim3a * 24 + 0xc) + frame21 * 0x45);
    return 0;
}

// 0x40cbc0 BuildingObj::SetByte42Off
// (Obj_SetByte42_40cbc0)
void BuildingObj::SetByte42Off() { flag42 = 0; }

// 0x40cbd0 BuildingObj::SetByte42On
// (Obj_SetByte42_40cbd0)
void BuildingObj::SetByte42On() { flag42 = 1; }

// 0x40cbe0 BuildingObj::Return0A
// (Return0_40cbe0)
int BuildingObj::Return0A() { return 0; }

// 0x40cbf0 BuildingObj::Byte42
// (Obj_Byte42_40cbf0)
int BuildingObj::Byte42() { return flag42; }

// 0x40cc00 BuildingObj::Return1A
// (Return1_40cc00)
int BuildingObj::Return1A() { return 1; }

// 0x40cc10 BuildingObj::Return0B
// (Return0_40cc10)
int BuildingObj::Return0B() { return 0; }

// 0x40cc20 BuildingObj::Return0C
// (Return0_40cc20)
int BuildingObj::Return0C() { return 0; }

// 0x40cc30 BuildingObj::Return0D
// (Return0_40cc30)
int BuildingObj::Return0D() { return 0; }

// 0x40cc40 BuildingObj::TypeKindIs1
// (Obj_TypeKindIs1) Its type's kind (+0x32) is 1.
int BuildingObj::TypeKindIs1() { return Type()[0x32] == 1; }

// 0x40cc60 BuildingObj::TypeByteBa
// (Obj_TypeByteBa) Its type's byte +0xba.
int BuildingObj::TypeByteBa() { return Type()[0xba]; }

// 0x40cc80 BuildingObj::TypeKind1Class3
// (Obj_TypeKind1Class3) Its type is of kind 1 and class 3.
int BuildingObj::TypeKind1Class3() {
    unsigned char* t = Type();
    return t[0x32] == 1 && t[0x8c] == 3 ? 1 : 0;
}

// 0x40ccb0 BuildingObj::Has2a8
// (Obj_Has2a8)
int BuildingObj::Has2a8() { return v2a8 != 0; }

// 0x40ccc0 BuildingObj::Return1B
// (Return1_40ccc0)
int BuildingObj::Return1B() { return 1; }

// 0x40ccd0 GridMap::RegionAt
// (Grid_RegionAt) The region cell (x, y).
unsigned char* GridMap::RegionAt(int x, int y) { return regions2129 + (width2145 * y + x) * 0x1d7; }

// 0x40ccf0 BuildingObj::BuildingState8c
// (Obj_BuildingState8c) The byte +0x8c of its building's state record.
int BuildingObj::BuildingState8c() { return ((unsigned char*)((Station*)this)->GetBuilding()->State())[0x8c]; }

// 0x40cec0 BuildingObj::Ref3cc
// (Obj_Ref3cc) Its building type record (0x62b2fc).
void* BuildingObj::Ref3cc() { unsigned t = ref3cc; return g_62b2fc->Get(t); }

// 0x40cee0 BuildingObj::Station3d0
// (Obj_Station3d0) Its 0x62b268 record by +0x3d0.
void* BuildingObj::Station3d0() { unsigned t = ref3d0; return g_62b268->Get(t); }

// 0x40d170 BuildingObj::RefreshUpgrade
// (Building_RefreshUpgrade) Upgrades it when its type's industry type has +0x4b.
void BuildingObj::RefreshUpgrade() {
    unsigned t = ((BuildingObj*)g_62b2fc->Get(ref3cc))->type173;
    if (*(int*)((unsigned char*)g_62b268->Get(t) + 0x4b)) Upgrade();
}

// 0x40d1b0 BuildingObj::DropModel
// (IndustryObj_DropModel) The same test, then its attached model dropped.
void BuildingObj::DropModel() {
    unsigned t = ((BuildingObj*)g_62b2fc->Get(ref3cc))->type173;
    if (*(int*)((unsigned char*)g_62b268->Get(t) + 0x4b)) DropAttached();
}

// 0x40d1f0 BuildingObj::Ref2a8
// (Obj_Ref2a8) Its station (+0x2a8), if any.
void* BuildingObj::Ref2a8() { return v2a8 ? g_stations->Get(v2a8) : 0; }

// 0x40d210 BuildingObj::OwnerCompany
// (Obj_OwnerCompany) Its owning company (+0x276), if any.
void* BuildingObj::OwnerCompany() { return owner276 ? g_companies->Get(owner276) : 0; }

// 0x40d230 BuildingObj::CheckActive
// (Obj_CheckActive) Active, with an active station.
int BuildingObj::CheckActive() {
    if (V()->IsActive() && ((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->Active()) return 1;
    return 0;
}

// 0x40d350 BuildingObj::StateB9
// (Obj_StateB9) Its state record's signed byte +0xb9.
int BuildingObj::StateB9() { return (signed char)V()->State()[0xb9]; }

// 0x40d360 BuildingObj::StateKindIs4
// (Obj_StateKindIs4) Its state record's kind (+0x32) is 4.
int BuildingObj::StateKindIs4() { return V()->State()[0x32] == 4; }

// 0x40dba0 BuildingObj::NotifySiteOn
// (Obj_NotifySiteOn) When active, its station is told (1) and +0x42 cleared.
void BuildingObj::NotifySiteOn() {
    if (!V()->IsActive()) return;
    ((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->Notify(1);
    flag42 = 0;
}

// 0x40dbf0 BuildingObj::NotifySiteOff
// (Obj_NotifySiteOff) When active, its station is told (0) and +0x42 set.
void BuildingObj::NotifySiteOff() {
    if (!V()->IsActive()) return;
    ((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->Notify(0);
    flag42 = 1;
}

// 0x40e030 BuildingObj::NotActiveSite
// (Obj_NotActiveSite) Not CheckActive.
int BuildingObj::NotActiveSite() {
    int a = V()->IsActive() && ((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->Active() ? 1 : 0;
    return !a;
}

// 0x40c950 ModelObj::Construct
// (ModelObj40c950_Construct)
ModelObj* ModelObj::Construct() {
    BaseConstruct();
    *(void**)this = vtbl_5c8c50;
    return this;
}

// 0x40c970 ModelObj::Destruct
// (ModelObj40c950_Destructor)
void ModelObj::Destruct() {
    *(void**)this = vtbl_5c8c50;
    BaseDestruct();
}

// 0x40c980 ModelObj::Save
// (Thunk40c980)
void ModelObj::Save(int stream) { SaveNamedPair(stream); }

// 0x40fb70 BuildingObj::TypeQuery
// (Obj_TypeQuery) Its state record's 0x412560 with (attached != 0).
unsigned BuildingObj::TypeQuery(int a) { return ((IndustryType*)V()->State())->VehicleAvailable(a, attached246 != 0); }

// 0x411d90 Nop411d90
// (Obj_Nop411d90)
void Nop411d90() {}

// 0x412960 IndustryType::OutputTotal
// (Industry_OutputTotal) Its total output of cargo (base + share) for p.
double IndustryType::OutputTotal(int cargo, int p) {
    float base, share, in, inShare;
    CargoStats(cargo, p, &base, &share, &in, &inShare);
    return base + share;
}

// 0x4129a0 IndustryType::InputShare
// (Industry_InputShare) Its input of cargo per output share for p.
float IndustryType::InputShare(int cargo, int p) {
    float base, share, in, inShare;
    CargoStats(cargo, p, &base, &share, &in, &inShare);
    return inShare;
}

// 0x412a90 Table::Destruct93cc
// (Collection5c93cc_Destruct)
void Table::Destruct93cc() {
    *(void**)this = vtbl_5c93cc;
    Clear();
    DestructBase();
}

// 0x412ab0 Table::SetPriorities
// (Table_SetPriorities)
void Table::SetPriorities() {
    for (int i = 0; i < Count(); i++) ((IndustryType*)At(i))->SetPriority();
}

// 0x412b70 Table::GetByName
// (Table_GetByName) The record named `name`, or null.
void* Table::GetByName(const char* name) {
    unsigned id = FindByName2(name, 0);
    return id ? Get(id) : 0;
}

// 0x412bd0 Table::BuildCargoLists
// (Industries_BuildCargoLists)
void Table::BuildCargoLists() {
    for (int i = 0; i < Count(); i++) ((IndustryType*)At(i))->BuildCargoLists();
}

// 0x4131f0 Table::ConstructBuildingTypes
// (BuildingTypes_Construct)
Table* Table::ConstructBuildingTypes() {
    BaseConstruct();
    *(void**)this = vtbl_5c93cc;
    Init(1, 0x7c8, 10, 5, 1, 0, 0);
    LoadAll();
    return this;
}

// 0x413230 Table::Construct9414
// (Collection5c9414_Construct)
Table* Table::Construct9414() {
    BaseConstruct();
    *(void**)this = vtbl_5c9414;
    Init(0, 0, 10, 20, 0, 0, 0);
    return this;
}

// 0x413260 Table::Destruct9414
// (Collection5c9414_Destruct)
void Table::Destruct9414() {
    *(void**)this = vtbl_5c9414;
    Clear();
    DestructBase();
}

// 0x413550 Table::Remove
// (Buildings_Remove) The record torn down, then its slot released.
void Table::Remove(unsigned id) {
    ((IndustryType*)Get(id))->Teardown();
    Release(id);
}

// 0x413620 Table::RefreshAll
// (Table_RefreshAll)
void Table::RefreshAll() {
    for (int i = 0; i < Count(); i++) ((IndustryType*)At(i))->RefreshHighlight();
}

// 0x413dd0 BuildingObj::TypeAvailable
// (Obj_TypeAvailable) Its industry type is available.
int BuildingObj::TypeAvailable() { return ((IndustryType*)Type())->Available(); }

// 0x413f30 FreeBuffer62b2f8
// (FreeBuffer62b2f8)
void FreeBuffer62b2f8() {
    if (g_62b2f8) {
        free(g_62b2f8);
        g_62b2f8 = 0;
    }
}

// 0x413f50 PopQueue62ba70
// (PopQueue62ba70) The next queued value, or -1.
int PopQueue62ba70() {
    int v = -1;
    if (g_62ba6c && g_62ba64 > 0) {
        v = *g_62ba70++;
        g_62ba64--;
    }
    return v;
}

// 0x40fa50 BuildingObj::RegionAt
// (Obj_RegionAt) The region record (4 x 4 cells) at its position.
unsigned char* BuildingObj::RegionAt() {
    int col = (int)(CellX() / 4.0f);
    int row = (int)(CellY() / 4.0f);
    GridMap* m = (GridMap*)g_map;
    return m->regions2129 + (m->width2145 * row + col) * 0x1d7;
}

// 0x40fba0 BuildingObj::CargoOutput
// (Building_CargoOutput) Its type's industry output of cargo times its count (+0x3cc +0x141).
double BuildingObj::CargoOutput(int cargo) {
    float n = (float)*(int*)((unsigned char*)Ref3cc() + 0x141);
    return ((IndustryType*)V()->State())->OutputTotal(cargo, attached246 != 0) * n;
}

// 0x411cb0 IndustryType::FreeBuffers
// (Obj_FreeBuffers) Its three buffers.
void IndustryType::FreeBuffers() {
    buf79c.Free();
    buf7a0.Free();
    entries37.Free();
}

// 0x411d50 IndustryType::AllUnusedSomeUndefined
// (Obj_AllUnusedSomeUndefined) No vehicle entry in use, and one without a type (+0x2c).
int IndustryType::AllUnusedSomeUndefined() {
    int found = 0;
    unsigned char* e = (unsigned char*)entries37.p;
    for (int i = 0; i < count33; i++, e += 0xbc) {
        if (*(int*)e != 0) return 0;
        if (*(int*)(e + 0x2c) == 0) found = 1;
    }
    return found ? 1 : 0;
}

// 0x411e10 IndustryType::TypeValue
// (Obj_TypeValue) Its type table entry's value, when it has a count.
int IndustryType::TypeValue(int* out) {
    int i = entry798;
    if (i != -1 && g_typeEntries[i].count10 > 0) {
        *out = g_typeEntries[i].value1c;
        return 1;
    }
    return 0;
}

// 0x412510 IndustryType::Available
// (Obj_Available) Enabled, and (all available, or its year reached).
int IndustryType::Available() {
    if (enabled7ac) {
        if (g_game->allAvailable17c) return 1;
        if (g_world->sandbox46c38) {
            if (g_world->startYear5 >= year26) return 1;
        } else if (g_world->year >= year26) {
            return 1;
        }
    }
    return 0;
}

// 0x4125f0 IndustryType::CountAvailableVehicles
// (Obj_CountAvailableVehicles) Unused, defined and available vehicle entries.
int IndustryType::CountAvailableVehicles(int flag) {
    int n = 0;
    int count = count33;
    if (count <= 0) return 0;
    unsigned char* e = (unsigned char*)entries37.p;
    for (int i = count; i != 0; i--, e += 0xbc)
        if (*(int*)e == 0 && *(int*)(e + 0x2c) != 0 && VehicleAvailable((int)e, flag)) n++;
    return n;
}

// 0x412880 IndustryType::FindRecord62b2fc
// (Obj_FindRecord62b2fc) The building type whose +0x173 is its +0xe4, or 0.
unsigned IndustryType::FindRecord62b2fc() {
    for (int i = 0; i < g_62b2fc->Count(); i++)
        if (((BuildingObj*)g_62b2fc->At(i))->type173 == (unsigned)e4) return g_62b2fc->IdAt(i, 0);
    return 0;
}

// 0x413860 Table::TouchRegionSites
// (Table_TouchRegionSites) With option +0x1c3, every record's region sites.
void Table::TouchRegionSites() {
    if (!g_game->regionSites1c3) return;
    for (int i = 0; i < Count(); i++) ((BuildingObj*)At(i))->TouchRegionSites();
}

// 0x4138b0 Table::DropSharedDemand
// (Buildings_DropSharedDemand)
void Table::DropSharedDemand(unsigned short k) {
    for (int i = 0; i < Count(); i++) ((BuildingObj*)At(i))->DropSharedDemand(k);
}

// 0x4138f0 Table::CountField3d0
// (Table_CountField3d0) Records with +0x3d0 == v.
int Table::CountField3d0(int v) {
    int n = 0;
    for (int i = 0; i < Count(); i++)
        if ((int)((BuildingObj*)At(i))->ref3d0 == v) n++;
    return n;
}

// 0x413940 Table::SumCapacity
// (Table_SumCapacity) Their types' counts (at least 1 each) with +0x3d0 == v.
int Table::SumCapacity(int v) {
    int sum = 0;
    for (int i = 0; i < Count(); i++) {
        BuildingObj* r = (BuildingObj*)At(i);
        if ((int)r->ref3d0 != v) continue;
        int c = *(int*)((unsigned char*)r->Ref3cc() + 0x141);
        sum += c < 1 ? 1 : c;
    }
    return sum;
}

// 0x4139a0 Table::CountActive
// (Table_CountActive) Records with flag +0x3d4 == 1 that are active.
int Table::CountActive() {
    int n = 0;
    for (int i = 0; i < Count(); i++) {
        if (((BuildingObj*)At(i))->Flag3d4() != 1) continue;
        if (((BuildingObj*)At(i))->CheckActive()) n++;
    }
    return n;
}

// 0x413d80 BuildingObj::GetCell
// (Obj_GetCell) Its cell (+0xcb / +0xcd) when its type has kind 1.
int BuildingObj::GetCell(unsigned short* x, unsigned short* y) {
    unsigned char* r = (unsigned char*)g_62b268->Get(type173);
    if (r[0x32] != 1) return 0;
    *y = cellYcd;
    *x = cellXcb;
    return 1;
}


// 0x40cd10 BuildingObj::TouchRegionSitesB
// (Obj_TouchRegionSites) With option +0x1c3, looks up every site of its region's key list.
void BuildingObj::TouchRegionSitesB() {
    if (!g_game->regionSites1c3 || flag3d4 != 1) return;
    Region* r = GetRegion();
    for (int i = 0; i < r->keyCountEb; i++) g_stations->Get(*(unsigned short*)(r->keysEf + i * 6));
}

// 0x40ce60 BuildingObj::LoadRenamed
// (Building_LoadRenamed) Loads it, its old type name "Radio Station" renamed first.
int BuildingObj::LoadRenamed(int stream) {
    char* name = name3ae;
    if (!_stricmp(name, "Radio Station")) memcpy(name, "RadioStation", 13);
    ResolveType3ae();
    return Load(stream);
}

// 0x40d120 BuildingObj::SelectTrackTool
// (ModelObj_SelectTrackTool) The track tool for it (mode 5 by +0x2a8 when active, else
// mode 10 by +0x2a4), then it is selected.
void BuildingObj::SelectTrackTool() {
    if (V()->IsActive()) {
        g_gameWindow->SetToolMode(5, v2a8);
        Select();
        return;
    }
    g_gameWindow->SetToolMode(10, id2a4);
    Select();
}

// 0x40db30 BuildingObj::RegisterWithSites
// (Building_RegisterWithSites) Registers it (+0x2a4) with the value of every site in its
// region's key list.
void BuildingObj::RegisterWithSites() {
    Region* r = GetRegion();
    for (int i = 0; i < r->keyCountEb; i++) {
        unsigned char* e = r->keysEf + i * 6;
        unsigned t_ = *(unsigned short*)e;
        Station* site = (Station*)g_stations->Get(t_);
        e = r->keysEf + i * 6;
        site->AddKeyUnique(id2a4, *(int*)(e + 2));
    }
}

// 0x411ce0 IndustryType::UpdateEntryFlags
// (Obj_UpdateEntryFlags) For kind 2: +0x790 = some entry unused, +0x78c = every entry
// has a type, or none is unused.
void IndustryType::UpdateEntryFlags() {
    noneUndefined78c = 0;
    someUnused790 = 0;
    if (kind32 != 2) return;
    noneUndefined78c = 1;
    unsigned char* e = (unsigned char*)entries37.p;
    for (int i = 0; i < count33; i++, e += 0xbc) {
        if (*(int*)e == 0) someUnused790 = 1;
        if (*(int*)(e + 0x2c) == 0) noneUndefined78c = 0;
    }
    if (someUnused790 == 0) noneUndefined78c = 1;
}

// 0x411da0 IndustryType::StaticEntry
// (Obj_StaticEntry) Its static type table entry: the name copied, two values out.
int IndustryType::StaticEntry(char* name, int* a, int* b) {
    int i = entry798;
    const int* rec = (const int*)g_typeEntries + i * 9;
    if (rec[1] == 0) return 0;
    if (i == -1) return 0;
    const char* s = (const char*)rec[0];
    while ((*name++ = *s++) != 0) {
    }
    *a = rec[2];
    *b = rec[3];
    return 1;
}


// 0x40d2d0 BuildingObj::RefreshHighlight
// (Obj_RefreshHighlight) Unhighlighted, then (world option +0x4ae7) when active with an
// active, flagged (+0x5bc) station it is coloured (0x5f, 0x5f, 0xff).
void BuildingObj::RefreshHighlight() {
    ((BuildingVirtuals2*)this)->SetHighlight(0);
    if (!g_world->highlight4ae7) return;
    if (!V()->IsActive()) return;
    if (!((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->Active()) return;
    if (!((Station*)(v2a8 ? g_stations->Get(v2a8) : 0))->flag5bc) return;
    ((BuildingVirtuals2*)this)->SetColor(0x5f, 0x5f, 0xff);
}

// 0x412af0 Table::FindByName2B
// (Table_FindByName2) The id of the record named `name` (+4), first letters compared
// uppercased first; 0 if none.
unsigned Table::FindByName2B(const char* name, int) {
    for (int i = 0; i < Count(); i++) {
        const char* r = (const char*)At(i) + 4;
        if ((char)ToUpper(name[0]) != (char)ToUpper(r[0])) continue;
        if (_stricmp(r, name) == 0) return IdAt(i, 0);
    }
    return 0;
}

// 0x4128e0 IndustryType::SetPriority2
// (Obj_SetPriority) Sort priority +0xbc: 3 if +0x78c, 4 for kind 2, else 99999, overridden
// by the name-prefix table.
void IndustryType::SetPriority2() {
    priorityBc = 0x1869f;
    if (noneUndefined78c)
        priorityBc = 3;
    else if (kind32 == 2)
        priorityBc = 4;
    for (PrefixValue* e = g_prefixes; e < g_prefixes + 15; e++)
        if (_strnicmp((const char*)this + 4, e->prefix, strlen(e->prefix)) == 0) priorityBc = e->value;
}

// 0x4133b0 Table::RestoreQueued
// (Buildings_RestoreQueued) The sites of the queued buildings, then every building regrounded.
void Table::RestoreQueued() {
    for (int n = GetQueueCount62ba64(); n > 0; n--) {
        ((BuildingObj*)Get(PopQueue62ba70()))->RestoreSiteB();
        ((App*)g_game)->LoadingPump(0, 0);
    }
    for (int i = 0; i < g_buildings->Count(); i++) ((BuildingObj*)g_buildings->At(i))->Reground();
}

// 0x4134d0 Table::Add
// (Buildings_Add) A new building copied from a template, set up as type t at (x, y).
unsigned Table::Add(BuildingObj* type, float x, float y, unsigned angle, int a7, unsigned char place) {
    ModelObj* tmp = (ModelObj*)GameNew(0x3e1);
    if (tmp) tmp = tmp->Construct();
    unsigned id = ((Vehicles*)this)->Allocate(tmp, 0x3e1, 0, 0);
    ((BuildingObj*)Get(id))->Setup(id, type, x, y, angle, place, a7);
    if (tmp) {
        tmp->Destruct();
        GameDelete(tmp);
    }
    return id;
}

// 0x413b40 Table::CountKind4Idle
// (Table_CountKind4Idle) Records with flag +0x3d4 == 1, state kind 4 and state byte +0xb9 == 0.
int Table::CountKind4Idle() {
    int n = 0;
    for (int i = 0; i < Count(); i++) {
        if (((BuildingObj*)At(i))->Flag3d4() != 1) continue;
        if (!((BuildingObj*)At(i))->StateKindIs4()) continue;
        if (((BuildingObj*)At(i))->StateB9() == 0) n++;
    }
    return n;
}

// 0x413eb0 StaticRecords::Find
// (FindStaticRecord) The static record (28 x 0xb0 bytes) whose name (+0x10) is obj +0x123.
void* StaticRecords::Find(unsigned char* obj) {
    for (int k = 0; k < 28; k++) {
        const char* name = *(const char**)(g_staticRecords + 0x10 + k * 0xb0);
        if (name && _stricmp(name, (const char*)obj + 0x123) == 0) return g_staticRecords + k * 0xb0;
    }
    return 0;
}

// 0x40c9a0 BuildingObj::RollStats
// (Building_RollStats) The year's stats added to the totals, the histories shifted.
static inline void AddInto(float* sum, float* cur) { *sum = (float)((double)*sum + *cur); }
void BuildingObj::RollStats() {
    AddInto(&sum2ac, a2c0);
    sum2b0 = (float)((double)a2e8[0] + sum2b0);
    AddInto(&sum2b4, a310);
    AddInto(&sum2b8, a338);
    AddInto(&sum2bc, a360);
    for (int k = 9; k >= 1; k--)
        for (int a = 0; a < 5; a++) *(int*)(a2c0 + a * 10 + k) = *(int*)(a2c0 + a * 10 + k - 1);
    for (int a = 0; a < 5; a++) *(int*)(a2c0 + a * 10) = 0;
}

// 0x411e50 IndustryType::TypeRecord
// (Obj_TypeRecord) Its type table entry with a count: name, two values and the count.
int IndustryType::TypeRecord(char* name, int* a, int* b, int* count) {
    int i = entry798;
    if (i == -1 || g_typeEntries[i].count10 <= 0) return 0;
    strcpy(name, g_typeEntries[i].name);
    *a = g_typeEntries[entry798].a14;
    *b = g_typeEntries[entry798].b18;
    *count = g_typeEntries[entry798].count10;
    return 1;
}

// 0x4129d0 IndustryType::HandlesCargo
// (Industry_HandlesCargo) One of its cargos, an output above 0.001, or a production rate.
int IndustryType::HandlesCargo(int cargo) {
    for (int i = 0; i < cargoCount7a8; i++)
        if (((unsigned short*)buf7a0.p)[i] == cargo) return 1;
    float base, share, in, inShare;
    CargoStats(cargo, 0, &base, &share, &in, &inShare);
    if ((double)base + share > 0.001) return 1;
    int idx = *(int*)((unsigned char*)g_cargoTypes + 0x9a + cargo * 4);
    if (idx == -1) return 0;
    if (outAd[idx] > 0.0f) return 1;
    return inA1[idx] > 0.0f ? 1 : 0;
}

// 0x413440 Table::SaveB
// (Buildings_Save) Markers 0x36b1 / 0x36b2 / 0x36b3 around the table and every record.
void Table::SaveB(int stream, int recordSize) {
    StreamMarker(stream, 0x36b1);
    ((Vehicles*)this)->Save(stream, recordSize);
    Save_LogProgress(stream, (const char*)0x5c9438);
    StreamMarker(stream, 0x36b2);
    for (int i = 0; i < Count(); i++) ((SavedRecord*)At(i))->Save(stream);
    Save_LogProgress(stream, (const char*)0x5c9420);
    StreamMarker(stream, 0x36b3);
}

// 0x413580 Table::ProduceQuarter
// (Industries_ProduceQuarter) A quarter of the industries (by the week) produce.
void Table::ProduceQuarter() {
    int n = Count();
    int week = g_world->day11 / 7;
    for (int i = week % 4; i < n; i += 4) {
        BuildingObj* b = (BuildingObj*)At(i);
        if (b->Flag3d4() != 1) continue;
        b->Produce(0);
        b->rand3d9 = Rand(0, 9);
        b->rand3dd = Rand(0, 9);
    }
}

static __forceinline int CountOfClass(Table* c, unsigned char cls) {
    int n = 0;
    for (int i = 0; i < c->Count(); i++) {
        if (((BuildingObj*)c->At(i))->Flag3d4() != 1) continue;
        BuildingObj* r = (BuildingObj*)c->At(i);
        if (!r->V()->IsActive()) continue;
        BuildingObj* b = (BuildingObj*)((Station*)((BuildingObj*)c->At(i))->Ref2a8())->GetBuilding();
        if (b->V()->State()[0x8c] == cls) n++;
    }
    return n;
}

// 0x413a00 Table::CountClass3
// (Records_CountClass3) Active records whose building's state is of class 3.
int Table::CountClass3() { return CountOfClass(this, 3); }

// 0x413aa0 Table::CountClass4
// (Records_CountClass4)
int Table::CountClass4() { return CountOfClass(this, 4); }

// 0x40faa0 BuildingObj::RecipeNetValue
// (Recipe_NetValue) A recipe's value at its region: the output's quota less the inputs'.
double BuildingObj::RecipeNetValue(unsigned char* rec) {
    int cellX = (int)(CellX() / 4.0f);
    int cellY = (int)(CellY() / 4.0f);
    GridMap* m = (GridMap*)g_map;
    CityCell* city = (CityCell*)(m->regions2129 + (m->width2145 * cellY + cellX) * 0x1d7);
    float out = (float)((double)(float)city->CargoQuota(*(int*)(rec + 0x1c)) * *(float*)(rec + 4));
    float in = 0.0f;
    for (int k = 0; k < *(int*)(rec + 0x2c); k++) {
        float q = (float)city->CargoQuota(*(int*)(rec + 0x44 + k * 0x1c));
        in = (float)((double)q * *(float*)(rec + 0x48 + k * 0x1c) + in);
    }
    return ((double)out - in) / *(float*)(rec + 4);
}

// 0x40fbe0 BuildingObj::SharesRegionKey
// (Obj_SharesRegionKey) Its region and building bid's region share a site key.
int BuildingObj::SharesRegionKey(unsigned bid) {
    int cx = (int)(CellX() / 4.0f);
    int cy = (int)(CellY() / 4.0f);
    GridMap* map = (GridMap*)g_map;
    Region* cell = (Region*)(map->regions2129 + (map->width2145 * cy + cx) * 0x1d7);
    if (cell->keyCountEb <= 0) return 0;
    Region* r = (Region*)((BuildingObj*)g_buildings->Get(bid))->RegionAt();
    for (int i = 0; i < cell->keyCountEb; i++) {
        unsigned short k = *(unsigned short*)(cell->keysEf + i * 6);
        for (int j = 0; j < r->keyCountEb; j++)
            if (k == *(unsigned short*)(r->keysEf + j * 6)) return 1;
    }
    return 0;
}

// 0x412ca0 Table::PickName
// (Types_PickName) A random commercial type name weighted for the value's bracket.
void Table::PickName(char* dst, int value) {
    int b = Bracket5(value);
    int r = SimRand(0, *(int*)((char*)this + 0x8c + b * 4) - 1);
    for (int pass = 0; pass < 5; pass++) {
        for (int i = 0; i < Count(); i++) {
            unsigned char* rec = (unsigned char*)At(i);
            if (rec[0x32] != 3) continue;
            r -= *(int*)(rec + 0x8d + b * 4);
            if (r < 0) {
                const char* s = (const char*)rec + 4;
                while ((*dst++ = *s++) != 0) {
                }
                return;
            }
        }
    }
    const unsigned char* def = (const unsigned char*)"Commercial";
    for (int k = 0; k < 11; k++) dst[k] = def[k];
}

// 0x413660 Table::ColorBooms
// (Cities_ColorBooms) Cities with a boom: hot for the given value, cold for the others.
void Table::ColorBooms(int value) {
    for (int i = 0; i < Count(); i++) {
        BuildingObj* e = (BuildingObj*)At(i);
        int v = e->owner276;
        if (!v) continue;
        unsigned col = HeatColor((float)(v == value ? 1 : 0));
        ((BuildingVirtuals2*)e)->SetColor(col >> 16, col >> 8, col);
    }
}

// 0x4136e0 Table::ColorProfit
// (Buildings_ColorProfit) Each idle building of a producing industry by its profit score.
void Table::ColorProfit() {
    for (int i = 0; i < Count(); i++) {
        BuildingObj* e = (BuildingObj*)At(i);
        if (e->V()->IsActive()) continue;
        if (!*(int*)(e->V()->State() + 0x3f)) continue;
        float s = e->ProfitScore();
        ((BuildingVirtuals2*)e)->SetHighlight(HeatColor(s));
    }
}

// 0x40d270 BuildingObj::DropSharedDemand
// (Building_DropSharedDemand) When its region holds key k, the demand records of its chain
// (+0x272) whose source shares a region key are deleted.
void BuildingObj::DropSharedDemand(unsigned short k) {
    if (!((Region*)RegionAt())->HasKey(k)) return;
    Collection* demand = (Collection*)g_loads;
    for (unsigned id = chain272; id;) {
        unsigned char* rec = (unsigned char*)demand->Get(id);
        unsigned next = *(unsigned*)(rec + 4);
        if (SharesRegionKey(*(unsigned short*)(rec + 0xe))) ((VCollection*)demand)->DeleteRecord(id);
        id = next;
    }
}

// 0x40e450 BuildingObj::RestoreSiteB
// (Obj_RestoreSite) Its site recreated from the saved records by its type's name and shape.
void BuildingObj::RestoreSiteB() {
    char name[0x100];
    strcpy(name, (const char*)g_62b2fc->Get(ref3cc) + 4);
    unsigned id = ((Table*)g_62b2fc)->FindByName4(name);
    SetGlobal5ee030(shape252);
    unsigned char* s = ((Table*)g_62b2fc)->RestoreSite(id, this, 0);
    site24e = s;
    shape252 = *(int*)(s + 0x732);
    *(BuildingObj**)(s + 0x73a) = this;
}

// 0x412560 IndustryType::VehicleAvailable
// (Vehicle_Available) A vehicle entry is available: its cargos exist, the year is in its
// span, it fits the flag; and (unless all cargos count) all its inputs exist.
unsigned IndustryType::VehicleAvailable(int recv, int flag) {
    unsigned char* rec = (unsigned char*)recv;
    const int* avail = (const int*)((unsigned char*)g_cargoTypes + 0x16e);
    int ok = 0;
    bool pass = true;
    if (*(int*)rec == 0 && avail[*(int*)(rec + 0x1c)] == 0) pass = false;
    if (pass) {
        int year = g_world->year;
        if (year < *(short*)(rec + 0x20) || year > *(short*)(rec + 0x22))
            pass = false;
        else if (*(int*)(rec + 0x24) && flag == 0)
            pass = false;
        else if (*(int*)(rec + 0x28) && flag != 0)
            pass = false;
        else
            ok = 1;
    }
    if (g_world->allCargo4afb == 0 && ok) {
        int n = *(int*)(rec + 0x2c);
        unsigned char* e = rec + 0x44;
        for (int i = 0; i < n; i++, e += 0x1c)
            if (avail[*(int*)e] == 0) ok = 0;
    }
    return ok;
}

// 0x412c10 Table::RefreshAvailable
// (Types_RefreshAvailable) Each type's +0x7ac: plain kind-2 types by the world's list, all
// others available; then the cargo types.
void Table::RefreshAvailable() {
    if (!g_world) return;
    for (int i = 0; i < Count(); i++) {
        IndustryType* r = (IndustryType*)At(i);
        if (!r->ba && !r->bb && r->kind32 == 2)
            r->enabled7ac = g_world->LookupNamed1((const char*)r + 4);
        else
            r->enabled7ac = 1;
    }
    if (g_cargoTypes) g_cargoTypes->MarkAvailable();
}

// 0x40cd70 BuildingObj::ResolveType3ae
// (Obj_ResolveType3ae) Resolves the type name +0x3ae in 0x62b2fc (names at +4): the id to
// +0x3cc, the type's +0x173 to +0x3d0; fatal (string 0xad) when unknown.
void BuildingObj::ResolveType3ae() {
    ref3cc = 0;
    ref3d0 = 0;
    for (int i = 0; i < g_62b2fc->Count(); i++) {
        if (!_stricmp(name3ae, (char*)g_62b2fc->At(i) + 4)) {
            ref3cc = g_62b2fc->IdAt(i, 0);
            ref3d0 = ((BuildingObj*)g_62b2fc->At(i))->type173;
            break;
        }
    }
    if (!ref3cc) {
        char msg[0x12c];
        FormatText(msg, GetString(0xad), name3ae, 0, 0, 0, 0, 0, 0, 0);
        Fatal(msg);
    }
}

// 0x40d380 BuildingObj::ChargeUpkeep
// (Building_ChargeUpkeep) Charges the upkeep of its class (state +0xb9) to the owner
// company (stat 3) and adds it to this year's costs (+0x310).
void BuildingObj::ChargeUpkeep() {
    int cls = (signed char)V()->State()[0xb9];
    unsigned player = 0;
    Company2* comp = 0;
    float cost = 0.0f;
    if (owner276) {
        comp = (Company2*)g_companies->Get(owner276);
        if (comp) player = comp->owner3b;
    }
    switch (cls) {
    case 0:
        cost = g_world->EffectMul(0x68, owner276, player, ((GridMap*)g_map)->GridByteU(CellX(), CellY())) * 600.0f;
        break;
    case 1:
        cost = g_world->EffectMul(0x66, owner276, player, ((GridMap*)g_map)->GridByteU(CellX(), CellY())) * 1800.0f;
        break;
    case 2:
        cost = g_world->EffectMul(0x67, owner276, player, ((GridMap*)g_map)->GridByteU(CellX(), CellY())) * 300.0f;
        break;
    }
    if (comp) comp->PostStat(3, cost, 1);
    a310[0] += cost;
}

// 0x40d4c0 BuildingObj::FrameTimeWithAttached
// (Model_FrameTimeWithAttached, vtable) Its frame time, at least that of its attached
// model (+0x246).
float BuildingObj::FrameTimeWithAttached() {
    float t = 0.0f;
    unsigned char* f = CurFrame();
    if (f) t = *(float*)(f + 0x18);
    BuildingObj* a = (BuildingObj*)attached246;
    if (a) {
        unsigned char* g = a->CurFrame();
        if (g && !(t > *(float*)(g + 0x18))) t = *(float*)(g + 0x18);
    }
    return t;
}

// 0x40d540 BuildingObj::Price
// (Building_Price) Purchase price for `company`: its type's value (+0x22, plus +0x43 with
// an attached model) blended over its first 5 years with its average yearly profit, at
// least 0.7 x the value, rounded to 10K / 50K / 100K steps, times the price effects.
float BuildingObj::Price(unsigned company) {
    float base = (float)*(unsigned*)(V()->State() + 0x22);
    if (attached246) base = (float)*(int*)(V()->State() + 0x43) + base;
    unsigned player = 0;
    if (company) player = ((Company2*)g_companies->Get(company))->owner3b;
    int years = g_world->year - rand3d5 + 1;
    float weighted = 0.0f, weights = 0.0f;
    int span = 0, n = 0;
    if (years >= 0) {
        span = years;
        n = years > 5 ? 5 : years;
    }
    for (int k = 0; k < n; k++) {
        float profit = a310[k] - a338[k] - a360[k];
        float w = (float)(6 - k);
        if (k == 0) {
            int m = g_world->month - 1;
            if (m < 1) continue;
            profit = (float)(12.0 / m * profit);
            w = (float)(m / 12.0 * w);
        }
        weights = w + weights;
        weighted = w * profit + weighted;
    }
    float div = 1.0f > weights ? 1.0f : weights;
    float avg = weighted / div;
    avg = (float)(avg / 0.09);
    double r = span * 0.2;
    float kf = (float)(1.0 < r ? 1.0 : r);
    float v = (float)((1.0 - kf) * base + kf * avg);
    double cap = base * 0.7;
    if (v < cap) v = (float)cap;
    int price;
    if (v < 400000.0f) {
        price = (int)(v / 10000.0 + 0.5) * 10000;
        if (price < 10000) price = 10000;
    } else if (v < 1000000.0f) {
        price = (int)(v / 50000.0 + 0.5) * 50000;
        if (price < 50000) price = 50000;
    } else {
        price = (int)(v / 100000.0f + 0.5) * 100000;
        if (price < 100000) price = 100000;
    }
    float fp = (float)price;
    return g_world->EffectMul(0x3c, company, player, ((GridMap*)g_map)->GridByteU(CellX(), CellY())) * fp;
}

// 0x40e360 BuildingObj::SettleOnNode
// (Obj_SettleOnNode) A 1 / 3 kind on a live track node (+0x2a8 -> +8): drops it to the
// node's height less 7, at its own cell position.
void BuildingObj::SettleOnNode() {
    BuildingObj* type = (BuildingObj*)g_62b2fc->Get(ref3cc);
    unsigned char* kind = type->Type();
    if (kind[0x32] != 1 || kind[0x8c] != 3) return;
    if (!v2a8 || !g_stations->Get(v2a8)) return;
    unsigned char* place = v2a8 ? (unsigned char*)g_stations->Get(v2a8) : 0;
    unsigned node = *(unsigned*)(place + 8);
    if (node == 0xffffffff || !g_tracks->IsValid(node)) return;
    float h = ((TrackNode*)g_tracks->Get(node))->Mid();
    h = h - 7.0f;
    MoveTo(CellX() * 92.0f, h, CellY() * 92.0f);
}

// 0x40ee10 BuildingObj::Reground
// (Obj_Reground) Back on the ground at its own cell position: the terrain, or (kinds
// with +0xba) the nearest land within 6 cells less 70; whole units in multiplayer.
void BuildingObj::Reground() {
    float cx = CellX();
    float cz = CellY();
    float z = cz * 92.0f;
    float x = cx * 92.0f;
    float y = g_engine->Get1C()->HeightAt(x, z);
    BuildingObj* type = (BuildingObj*)g_62b2fc->Get(ref3cc);
    unsigned char* kind = type->Type();
    if (kind[0xba]) {
        float h = ((GridMap*)g_map)->NearestLandHeight((int)cx, (int)cz, 6);
        y = h - 70.0f;
    }
    if (g_world->IsMultiplayer()) y = (float)(int)y;
    MoveTo(x, y, z);
    SettleOnNode();
}

// 0x40eba0 BuildingObj::MoveToCell
// (Building_MoveTo) Moves the building to map position (x, z) in cells: re-files it in
// the map's cell table (+0x388 / +0x38c) and, for station buildings, in the station
// index; the height is the terrain's plus `lift`, or the nearest land's less 70 (types
// whose kind has +0xba), whole units in multiplayer. A nonzero `level` pins the height
// (+0x392 / +0x396), kept while the new height stays within half a unit.
void BuildingObj::MoveToCell(float x, float z, int lift, float level) {
    if (V()->State()[0x32] == 4) ((Stations*)g_stations)->RemovePairKey(*(int*)&id2a4);
    GridMap* m = (GridMap*)g_map;
    ((CityCell*)(m->regions2129 + (m->width2145 * cell38c + cell388) * 0x1d7))->RemoveBuilding(id2a4);
    cell388 = (int)(x / 4.0f);
    cell38c = (int)(z / 4.0f);
    m = (GridMap*)g_map;
    ((CityCell*)(m->regions2129 + (m->width2145 * cell38c + cell388) * 0x1d7))->AddBuilding(id2a4);
    if (V()->State()[0x32] == 4) ((Stations*)g_stations)->RecordNearby(this);
    float wz = z * 92.0f;
    float wx = x * 92.0f;
    float y = g_engine->Get1C()->HeightAt(wx, wz) + (float)lift;
    unsigned char* kind = ((BuildingObj*)g_62b2fc->Get(ref3cc))->Type();
    if (kind[0xba]) {
        float h = ((GridMap*)g_map)->NearestLandHeight((int)x, (int)z, 6);
        y = h - 70.0f;
    }
    if (g_world->IsMultiplayer()) y = (float)(int)y;
    float py = y;
    if (level != 0.0f) {
        pin392 = level;
        pinY396 = y;
    }
    if (pin392 != 0.0f && fabs(pinY396 - y) < 0.5) py = pin392;
    MoveTo(wx, py, wz);
    if (v2a8 && g_stations->Get(v2a8)) {
        Station* st = v2a8 ? (Station*)g_stations->Get(v2a8) : 0;
        st->Move(x, z, 0, -1);
    }
    SettleOnNode();
}
