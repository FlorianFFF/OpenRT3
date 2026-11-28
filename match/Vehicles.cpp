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

