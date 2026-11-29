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

// 0x40b010 Vehicles::AddNamed
// (Vehicles_AddNamed) A vehicle of the type named `name` (case-insensitive); null if none.
void* Vehicles::AddNamed(const char* name) {
    for (int k = 0; k < 0x20; k++)
        if (!_stricmp(types90 + k * 0x5c, name)) return k == -1 ? 0 : Add(k);
    return 0;
}

// 0x40b060 Vehicles::DriveAllV
// (Vehicles_DriveAll) Drives every vehicle (last first) and deletes those whose move failed.
void Vehicles::DriveAllV(float dt) {
    for (int i = Count() - 1; i >= 0; i--) {
        if (((Vehicle*)At(i))->DriveUpdate(dt)) continue;
        ((VCollection*)this)->DeleteRecord(IdAt(i, 0));
    }
}

// 0x40b760 Ambient::Ensure
// (AmbientSound_Ensure) Keeps ambient sound i alive: re-finds its sample, else starts it again.
void Ambient::Ensure(int i) {
    if (g_ambient[i].key) {
        g_ambient[i].sample14 = g_sound->LookupSample(g_ambient[i].key, 1);
        if (g_ambient[i].sample14) {
            *(int*)((char*)g_ambient[i].sample14 + 0x44) = 0;
            if (g_ambient[i].sample14) return;
        }
    }
    g_ambient[i].key = g_sound->Play3D(g_ambient[i].name1c, 0.0f, 0.0f, 0.0f, 0.0f, 1, 1, g_ambient[i].prio10, 0.0f);
}

// 0x40b7d0 Ambient_StopSlots
// (Ambient_StopSlots) Stops and clears the eight ambient sound slots.
void Ambient_StopSlots() {
    for (int i = 0; i < 8; i++) {
        if (g_ambient[i].key) {
            g_ambient[i].sample14 = g_sound->LookupSample(g_ambient[i].key, 1);
            if (g_ambient[i].sample14) g_sound->Stop(g_ambient[i].key, 1);
        }
        g_ambient[i].key = 0;
        g_ambient[i].sample14 = 0;
    }
    g_62b248 = 0;
}

// 0x40a9c0 World::EndOfDay
// (World_EndOfDay) The day's end: terrain corners age, the week ends every 7th day (else
// the clock steps on), car prices update, a running multiplayer game runs its frame
// messages and weekly check; the seed moves on unless every peer runs version 1.02.
void World::EndOfDay() {
    if (IsMultiplayer() && mpRunning66ae) {
        g_world->PauseTools();
        SetSeed(g_5f2b6c);
    }
    g_map->AgeCorners();
    if (day11 % 7 == 0)
        EndOfWeek();
    else
        SetTime(minutes15 + 1);
    for (int i = 0; i < g_cars->Count(); i++) ((CarRecord*)g_cars->At(i))->ApplyPriceFactor();
    if (IsMultiplayer() && mpRunning66ae) {
        g_session->RunFrameMessages();
        g_session->WeeklyCheck();
        g_world->RestoreOptions();
    }
    if (IsMultiplayer() && Net_AllHaveVersion(1.02f)) return;
    int clock = g_world->minutes15;
    unsigned char* date = (unsigned char*)&g_world->year;
    SetSeed(clock + GetSeed() + date[4] * 0x25);
}

// 0x40ab50 World::Advance
// (World_Advance) The clock advances by `minutes` (not while an outer advance runs, unless
// `nested`): every quarter-day boundary crossed is stepped (a nested advance to it, the
// map's quarter economy, the day end on the 4th quarter or one clock step); the rest
// advances directly.
void World::Advance(int minutes, int nested) {
    if (!nested && g_62b240) return;
    ++g_62b240;
    int left = minutes;
    GameDate target = DateAddMinutes(minutes, *(GameDate*)&year);
    GameDate* now = (GameDate*)&year;
    if (target.year > now->year || target.month > now->month || target.day > now->day || target.quarter > now->quarter) {
        GameDate end = MakeDate(now->year, now->month, now->day, 0x17, 0x3b);
        int first = DateDiffMinutes(end, *now) % 0x168;
        Advance(first, 1);
        g_map->QuarterEconomy();
        if (now->quarter == 4)
            EndOfDay();
        else
            SetTime(minutes15 + 1);
        left += -1 - first;
        while (now->year != target.year || now->month != target.month || now->day != target.day ||
               now->quarter != target.quarter) {
            Advance(0x167, 1);
            g_map->QuarterEconomy();
            if (now->quarter == 4)
                EndOfDay();
            else
                SetTime(minutes15 + 1);
            left -= 0x168;
        }
    }
    if (left > 0) AdvanceMinutes(left);
    --g_62b240;
}

// 0x40b6a0 Vehicles::SaveWithRecords
// (Collection_SaveWithRecords2af9) The table between markers 0x2af9 / 0x2afa, then every
// record saving itself, then marker 0x2afb.
void Vehicles::SaveWithRecords(int stream, int recordSize) {
    StreamMarker(stream, 0x2af9);
    Save(stream, recordSize);
    StreamMarker(stream, 0x2afa);
    for (int i = 0; i < Count(); i++) ((SavedRecord*)At(i))->Save(stream);
    StreamMarker(stream, 0x2afb);
}

// 0x40b720 Vehicles::Destruct
// (Vehicles_Destruct) Removes every vehicle, clears and destructs the table.
void Vehicles::Destruct() {
    *(void**)this = vtbl_5c8a0c;
    while (Count()) Remove(IdAt(0, 0));
    Clear();
    DestructBase();
}

// 0x40b830 Ambient::Start
// (Ambient_Start) Unless the listener is idle: the eight looping sounds started (the
// cache off meanwhile), random start delays for the 16 one-shots, a default listener and
// the renderer flag +0x3698 = 0x30; sets 0x62b248.
void Ambient::Start() {
    if (g_sound->ListenerIdle()) return;
    g_sound->state[5] = 0;
    for (int i = 0; i < 8; i++) Ensure(i);
    for (int k = 0; k < 16; k++)
        g_oneShots[k].delay = (int)((double)Rand(0, 1000) * (double)g_oneShots[k].maxDelay * 0.5 / 1000.0);
    g_sound->ListenerDir(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    g_sound->ListenerPos(0.0f, 0.0f, 0.0f);
    *(int*)(g_engine->Renderer() + 0x3698) = 0x30;
    g_sound->state[5] = 1;
    g_62b248 = 1;
}

// 0x40b5d0 Vehicles::LoadWithRecords
// (NamedObjs456900_Load) The table between markers 0x2af9 / 0x2afa, then every record
// (given a fresh record's vtable) loading itself, then marker 0x2afb.
int Vehicles::LoadWithRecords(int stream, int recordSize) {
    int n = StreamExpect(stream, 0x2af9, 0, 0);
    n += LoadBase(stream, recordSize);
    n += StreamExpect(stream, 0x2afa, 0, 0);
    for (int i = 0; i < Count(); i++) {
        LoadedRecord* r = (LoadedRecord*)At(i);
        VehicleTemplate tmp;
        *(void**)r = *(void**)&tmp;
        n += r->Load(stream);
    }
    return StreamExpect(stream, 0x2afb, 0, 0) + n;
}

// 0x40aeb0 Vehicles::Construct
// (Airplanes_Construct) The airplane type table: a collection (vtable 0x5c8a0c), its types
// cleared, then loaded.
Vehicles* Vehicles::Construct() {
    BaseConstruct();
    *(void**)this = vtbl_5c8a0c;
    Init(0, 0, 5, 10, 0, 0, 0);
    for (int k = 0; k < 0x2e0; k++) ((int*)types90)[k] = 0;
    next8c = 9999;
    count88 = 0;
    LoadTypes();
    return this;
}

// 0x40b0b0 Vehicles::MaybeSpawn
// (Vehicles_MaybeSpawn) Maybe launches a random ambient vehicle while fewer than the year's
// cap fly: of the types in service the one with the best random score, logged at its cell.
void Vehicles::MaybeSpawn(float chance) {
    World* w = g_world;
    if (w->sandbox46c38) return;
    unsigned short year = w->year;
    int cap = year > 0x7bc ? 6 : year > 0x79e ? 4 : year > 0x78a ? 2 : 1;
    if (*(int*)((char*)g_map + 0x2159) * *(int*)((char*)g_map + 0x2155) > 0x31704) cap = (int)((double)cap * 1.5);
    if (w->cars4c9a > cap) return;
    int y = year;
    if (next8c > y) return;
    float r = (float)Rand(0, (int)(725760.0 / (double)cap));
    if (r > chance) return;
    int best = -1;
    int bestScore = -1;
    for (int k = 0; k < count88; k++) {
        VehicleType* t = (VehicleType*)types90 + k;
        if (t->from24 > y || t->to28 < y || t->retired20) continue;
        int s = Rand(10, 100);
        if (s > bestScore) {
            bestScore = s;
            best = k;
        }
    }
    Vehicle* v = (Vehicle*)Add(best);
    g_world->cars4c9a++;
    char ys[0x20], xs[0x20], msg[0x12c];
    FormatText(msg, GetString(0xaa), types90 + best * 0x5c, Num_Format(xs, 1, (double)(int)v->CellX(), 10, 1, 0, 0),
               Num_Format(ys, 1, (double)(int)v->CellY(), 10, 1, 0, 0), 0, 0, 0, 0, 0);
    g_messageLog->Add(msg, 7, v->obj23a, 0);
}

// 0x40acb0 Vehicles::LoadTypes
// (Airplanes_LoadTypes) Up to 32 airplane types from data\Other\AirplaneTypes.txt (';' lines
// are comments): name, 3 ints, 11 floats; +0x8c = the earliest year of those in service.
void Vehicles::LoadTypes() {
    char path[0x12c];
    FormatText(path, (const char*)0x5c89ec, 0, 0, 0, 0, 0, 0, 0, 0);
    _iobuf* f = fopen(path, (const char*)0x5c89e8);
    if (!f) {
        char text[0x12c];
        FormatText(text, GetString(0xac), path, 0, 0, 0, 0, 0, 0, 0);
        Fatal(text);
    }
    next8c = 9999;
    count88 = 0;
    while (!(*((unsigned char*)f + 0xc) & 0x10)) {
        char line[0x400];
        fscanf(f, (const char*)0x5c89e4, line);
        if (line[0] != ';') {
            PlaneRec r;
            char* d = r.name;
            for (const char* s = line; (*d++ = *s++) != 0;) {
            }
            fscanf(f, (const char*)0x5c89b8, &r.i[0], &r.i[1], &r.i[2], &r.f[0], &r.f[1], &r.f[2], &r.f[7], &r.f[5],
                   &r.f[6], &r.f[3], &r.f[8], &r.f[9], &r.f[10], &r.f[11]);
            if ((double)r.f[3] < 0.1) *(unsigned*)&r.f[3] = 0x3dcccccd;
            r.f[4] = (float)(1.0 / r.f[3]);
            ((PlaneRec*)types90)[count88] = r;
            int n = count88;
            char* e = (char*)this + count88 * 0x5c;
            if (next8c > *(int*)(e + 0xb4) && !*(int*)(e + 0xb0)) next8c = *(int*)(e + 0xb4);
            count88 = ++n;
            if (n >= 0x20) break;
        } else if (fgetc(f) != '\n') {
            while (!(*((unsigned char*)f + 0xc) & 0x10) && fgetc(f) != '\n') {
            }
        }
    }
    fclose(f);
}

// 0x40b2d0 Vehicles::MaybeSpawnFlight
// (Vehicles_MaybeSpawnFlight) Maybe a flight of geese: a leader and 2..5 more in a V behind
// it, logged at the leader's cell. Returns the leader's id, or 0.
unsigned Vehicles::MaybeSpawnFlight(float chance, int force) {
    World* w = g_world;
    if (w->sandbox46c38) return 0;
    if (!force) {
        if (w->planes4c9e > 0x60) return 0;
        float r = (float)Rand(0, 0x2f400);
        if (r > chance) return 0;
    }
    Vehicle* lead = (Vehicle*)AddNamed("goose");
    g_world->planes4c9e++;
    float heading = lead->Angle2();
    float x, y, z;
    lead->GetPos(&x, &y, &z);
    float ha = heading - 0.39269909f;
    float hb = heading + 0.39269909f;
    float c[2], s[2];
    c[0] = (float)(sin(ha) * 50.0);
    c[1] = (float)(sin(hb) * 50.0);
    s[0] = (float)(cos(ha) * 50.0);
    s[1] = (float)(cos(hb) * 50.0);
    int n = Rand(3, 6) - 1;
    for (int k = 0; k < n; k++) {
        int side = k & 1;
        float row = (float)((k >> 1) + 1);
        float j1 = (float)Rand(-30, 30);
        float dx = j1 / 5.0f + row * c[side];
        float j2 = (float)Rand(-30, 30);
        float dz = j2 / 5.0f + row * s[side];
        Vehicle* v = (Vehicle*)AddNamed("goose");
        v->MoveTo(dx + x, y - row, dz + z);
        v->heading2a1 = heading;
        v->SetAngles(0.0f, heading, 0.0f);
        g_world->planes4c9e++;
    }
    char ys[0x20], xs[0x20], msg[0x12c];
    FormatText(msg, GetString(0xab), Num_Format(xs, 1, (double)(int)lead->CellX(), 10, 1, 0, 0),
               Num_Format(ys, 1, (double)(int)lead->CellY(), 10, 1, 0, 0), 0, 0, 0, 0, 0, 0);
    g_messageLog->Add(msg, 7, lead->obj23a, 0);
    return lead->obj23a;
}

// 0x40a590 World::EndOfMonth
// (World_EndOfMonth) The month's end: the economy tick (February, August), companies,
// players and trains, cargo averages, station routes, trigger 3, city booms, the year's
// events (March), the year end (December) or a clock step, new car types (June), the
// companies' and players' month, trigger 2, margin calls, the cities' monthly update, the
// autosave by the option +0xf4, then the AIs, track wear and the overview.
void World::EndOfMonth() {
    int m = month;
    if (month == 2 || month == 8) EconomyTick(-1);
    for (int i = 0; i < ((Companies*)g_companies)->CountActive(); i++) ((Companies*)g_companies)->NthActive(i)->MonthNop();
    for (int i = 0; i < ((Players*)g_6ceb9c)->CountActive(); i++) ((Players*)g_6ceb9c)->NthActive(i)->MonthNop();
    for (int i = 0; i < g_trains->Count(); i++) ((Train*)g_trains->At(i))->SmoothSpeed();
    g_cargoTypes->UpdateAverages(0);
    ((Stations*)g_stations)->CountTargets();
    for (int i = 0; i < g_stations->Count(); i++) ((Station*)g_stations->At(i))->UpdateRoutes();
    g_events->Fire(3, 0, 0);
    if (month != 3 && month != 0xc && month != 2 && month != 8) g_cities->RandomBoom();
    if (month == 3) YearEvents();
    if (month == 0xc)
        YearEnd();
    else
        SetTime(minutes15 + 1);
    if (month == 6) ((CarTypes*)g_carTypes)->AnnounceNew();
    for (int i = 0; i < ((Companies*)g_companies)->CountActive(); i++) ((Companies*)g_companies)->NthActive(i)->MonthEnd();
    for (int i = 0; i < ((Players*)g_6ceb9c)->CountActive(); i++) ((Players*)g_6ceb9c)->NthActive(i)->UpdateCreditRate();
    g_events->Fire(2, 0, 0);
    g_world->MarginCalls();
    if (!g_game->editor90 && !g_world->noCityGrowth4aeb && (!g_newGame[0x82] || !g_game->autoCompanies24b)) {
        if (!IsMultiplayer()) {
            g_cities->UpdateAll(1.0f / 12.0f, 0);
        } else if (g_6d40dc) {
            PushSeed();
            g_cities->UpdateAll(1.0f / 12.0f, 0);
            Net_SendPendingRecords();
            PopSeed();
        }
    }
    if (!IsMultiplayer() && !sandbox46c38) {
        int every = g_game->autosaveF4;
        if (every) {
            if (every < 3) {
                if ((m == 6 || m == 0xc || (every == 1 && (m == 3 || m == 9))) && !IsMultiplayer()) Save(0, 2, 0);
            } else if (m == 0xc) {
                if (every == 3)
                    Save(0, 2, 0);
                else if (every == 4 && div(year, 2).rem == 0)
                    Save(0, 2, 0);
                else if (g_game->autosaveF4 == 5 && div(year, 5).rem == 0)
                    Save(0, 2, 0);
            }
        }
    }
    AiTick();
    ((TrackNet*)g_tracks)->DecayWear();
    g_map->Redraw(0);
}

// 0x40a160 World::YearEnd
// (World_YearEnd) The year's reviews of the companies, players, trains and industries,
// city growth, trigger 1; the year review is due (+0x4d) unless the game is scripted;
// then the clock, the stats roll, cargo lists, era and speed factors, the growth rate by
// decades, every table's year rollover, trigger 0, cargo counts, demand and the map cells.
void World::YearEnd() {
    YearNop();
    for (int i = 0; i < ((Companies*)g_companies)->CountActive(); i++) ((Companies*)g_companies)->NthActive(i)->AnnualReview();
    for (int i = 0; i < ((Players*)g_6ceb9c)->CountActive(); i++) ((Players*)g_6ceb9c)->NthActive(i)->YearNop();
    for (int i = 0; i < g_trains->Count(); i++) ((Train*)g_trains->At(i))->YearNop();
    for (int i = 0; i < g_buildings->Count(); i++) ((YearRecord*)g_buildings->At(i))->BuildingYearNop();
    g_cities->Grow();
    g_events->Fire(1, 0, 0);
    if (!g_game->noYearReviewF8 && !sandbox46c38 && !g_world->noCityGrowth4aeb && !g_newGame[0x82]) {
        if (!special4a73 || !((double)abs(g_world->minutes15 - g_world->specialStart4c88) < 20160.0)) yearReview4d = 1;
    }
    SetTime(minutes15 + 1);
    RollStats();
    ((IndustryTypes*)g_62b268)->BuildCargoLists();
    UpdateEraFactor();
    UpdateSpeedScale();
    int decades = (year - startYear5) / 10;
    float rate = g_world->eraRates[decades < 4 ? decades : 4];
    if (decades >= 0x96)
        rate = 0.0f;
    else if (decades >= 0x64)
        rate = (float)(rate * 0.4);
    else if (decades >= 0x46)
        rate = (float)(rate * 0.75);
    growthBde = (float)((rate + 1.0) * growthBde);
    for (int i = 0; i < ((Companies*)g_companies)->CountActive(); i++) ((Companies*)g_companies)->NthActive(i)->YearEnd();
    for (int i = 0; i < ((Players*)g_6ceb9c)->CountActive(); i++) ((Players*)g_6ceb9c)->NthActive(i)->RecordWealth();
    for (int i = 0; i < g_trains->Count(); i++) ((Train*)g_trains->At(i))->RollStats();
    for (int i = 0; i < g_buildings->Count(); i++) ((YearRecord*)g_buildings->At(i))->BuildingRollStats();
    for (int i = 0; i < g_stations->Count(); i++) ((YearRecord*)g_stations->At(i))->SiteRollStats();
    for (int i = 0; i < g_territories->Count(); i++) ((YearRecord*)g_territories->At(i))->TerritoryRollStats();
    for (int i = 0; i < g_cities->Count(); i++) ((YearRecord*)g_cities->At(i))->CityRollover();
    g_events->Fire(0, 0, 0);
    g_cargoTypes->Recount();
    g_loads->RebuildDemand();
    g_map->RefreshCells();
}
