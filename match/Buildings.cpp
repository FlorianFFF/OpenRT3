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
void* BuildingObj::OwnerCompany() { return owner276 ? g_players->Get(owner276) : 0; }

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
