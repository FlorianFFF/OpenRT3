// Byte-matching sources (phase 2) for the original's vehicle / world-clock object
// (src/game/Vehicles.cpp). See match/AI.cpp.
#include "types.h"

// 0x40a150 World::RefreshTime
// (World_RefreshTime) Re-applies the world clock.
void World::RefreshTime() { SetTime(minutes15); }


// 0x40aae0 World::AdvanceMinutes
// (World_AdvanceMinutes) Trains, vehicle spawns and their driving advance by that many
// minutes, then the clock, attachments and the weather.
void World::AdvanceMinutes(int minutes) {
    float f = (float)minutes;
    ((Trains*)g_trains)->Advance(f);
    g_vehicles->MaybeSpawn(f);
    g_vehicles->MaybeSpawnFlight(f, 0);
    g_vehicles->DriveAll(f);
    SetTime(minutes15 + minutes);
    Attach_TickAll();
    ApplyWeather();
}


// 0x40a910 World::EndOfWeek
// (World_EndOfWeek) Industries produce, trigger 5 fires, the month ends on day 28 (else
// the clock steps on), loads age, every train pays its upkeep and trigger 4 fires.
void World::EndOfWeek() {
    DebugValidate();
    ((Buildings*)g_buildings)->ProduceQuarter();
    g_events->Fire(5, 0, 0);
    if (day11 == 0x1c)
        EndOfMonth();
    else
        SetTime(minutes15 + 1);
    g_loads->Age();
    for (int i = 0; i < g_trains->Count(); i++) ((Train*)g_trains->At(i))->YearlyUpkeep();
    g_events->Fire(4, 0, 0);
    DebugValidate();
}

// 0x40af00 Vehicles::Remove
// (Vehicles_Remove) One fewer of its kind counted (not below 0), unfollowed, torn down
// and released.
void Vehicles::Remove(unsigned id) {
    Vehicle* v = (Vehicle*)Get(id);
    if (v->plane261)
        g_world->planes4c9e--;
    else
        g_world->cars4c9a--;
    g_world->planes4c9e = g_world->planes4c9e < 0 ? 0 : g_world->planes4c9e;
    g_world->cars4c9a = g_world->cars4c9a < 0 ? 0 : g_world->cars4c9a;
    if (v == g_camera->follow60) g_world->SetFollow(0, 0);
    v->Teardown();
    Release(id);
}

// 0x40afa0 Vehicles::Add
// (Vehicles_Add) A vehicle of type `type` (0x5c-byte records at +0x90), entering at a
// random map edge.
void* Vehicles::Add(int type) {
    VehicleTemplate tmp;
    unsigned id = Allocate(&tmp, 0x396, 0, 0);
    Vehicle* v = (Vehicle*)Get(id);
    v->Init(id, types90 + type * 0x5c, 1, 0.0f, 0.0f, 0.0f, 0.0f);
    return v;
}
