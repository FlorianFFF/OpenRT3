// Byte-matching sources (phase 2) for the start of the exe (src/game/AI.cpp).
// Written for Visual C++ .NET 2002 (C++98, real __thiscall members); scored
// by tools/matchbuild.py against the exe. Behaviour is the same as the
// rewrite's functions named in each comment.
#include "types.h"

// 0x401000 City::SizeClass
// (Obj_SizeClass) Size class of the demand +0x30e: <= 5 -> 0, <= 13 -> 1,
// else 2, written to both outputs.
void City::SizeClass(int* a, int* b) {
    if (demand30e <= 5.0f) {
        *b = 0;
        *a = 0;
    } else if (demand30e <= 13.0f) {
        *b = 1;
        *a = 1;
    } else {
        *b = 2;
        *a = 2;
    }
}

// 0x401070 Record296::Rating
// (Obj_Rating296) Rating by +0x296: 9.4 / 8.4 / 7.4 / 6.4 from 85 / 70 / 50.
float Record296::Rating() {
    int v = value296;
    if (v >= 85) return 9.4f;
    if (v >= 70) return 8.4f;
    if (v >= 50) return 7.4f;
    return 6.4f;
}

// 0x4010b0 Collection::GetAt
// (Collection_GetAt) The record at position pos of list `list`.
void* Collection::GetAt(unsigned pos, int list) { return Get(IdAt(pos, list)); }

// 0x4010d0 0x406bf0 0x409e60 Collection::RecordAt
// (Collection_RecordAt / Collection_RecordAt2) The record at position pos of list 0.
void* Collection::RecordAt(unsigned pos) { return Get(IdAt(pos, 0)); }

// 0x4010f0 City::ServiceValue
// (City_ServiceValue) What serving the city is worth to the company.
float City::ServiceValue(unsigned company) {
    if (ghost23e) return 0.0f;
    float s = demand30a + demand306;
    int v = (int)((demand30e * 0.12 + s) / 30.0 * 400000.0);
    if (company) {
        unsigned region = g_map->RegionTypeAt(CellX(), CellY());
        Company* c = (Company*)g_companies->Get(company);
        if (!c->EntryFlag(region)) return 0.0f;
    }
    int rival = 0;
    int n = 0;
    for (int i = 0; i < g_stations->Count(); i++) {
        if (!RegionHasKey((unsigned short)g_stations->IdAt(i, 0))) continue;
        Station* st = (Station*)g_stations->At(i);
        if (st->GetBuilding()->Flag3d4() != 1) continue;
        if (company && st->ConnectedToHome(company)) return 0.0f;
        n++;
        if (g_game->EffectiveVersion() >= 0x67 && company && company != st->BuildingValue() &&
            g_companies->IsValid(st->BuildingValue()) && !((Company*)g_companies->Get(st->BuildingValue()))->OwnerFlag1e1())
            rival = 1;
    }
    if (n) v = (int)(1.5 / (n + 1.5) * v);
    if (rival) v = (int)(v * 1.6);
    return (float)v;
}

// 0x4013f0 AI_TestFirstRoute
// (AI_TestFirstRoute) Whether a first AI route could be planned at all, with the
// territories' closed flags lifted for the test run.
int AI_TestFirstRoute() {
    int closed[25];
    if (g_world->territoryLocks4b07) {
        for (int i = 0; i < 24; i++) {
            if (g_territories->IsValid(i)) {
                closed[i] = ((Territory*)g_territories->Get(i))->closed2d;
                ((Territory*)g_territories->Get(i))->closed2d = 0;
            }
        }
    }
    int ok = AI_PlanFirstRoute(1, 0, 0);
    if (g_world->territoryLocks4b07) {
        for (int i = 0; i < 24; i++) {
            if (g_territories->IsValid(i)) ((Territory*)g_territories->Get(i))->closed2d = closed[i];
        }
    }
    return ok;
}

// 0x4014b0 Company2::AiBuyIndustry
// (Company_AiBuyIndustry) The AI may buy the best industry above its threshold.
void Company2::AiBuyIndustry() {
    if (CountCargoSites(1) < 2) return;
    if (g_world->noIndustry4abf) return;
    if (Stat(0xd, 0x2329) < 300000.0) return;
    float limit = 0.09f;
    Player* chair = Owner();
    if (chair) {
        int trait = *(int*)(g_personality + chair->trait291 * 0x27);
        float f = (float)((double)(200 - trait) / 100.0 + 2.0);
        f = (float)(f / 3.0);
        limit = f * 0.09f;
    }
    if (bonds5b > 0) {
        int k = ArgMax67();
        double q = (&rate67)[k * 3] + 0.01;
        limit = (float)(limit > q ? (double)limit : q);
    }
    float best = limit;
    float bestPrice = 0;
    unsigned bestId = 0;
    for (int i = 0; i < g_buildings->Count(); i++) {
        Building* b = (Building*)g_buildings->At(i);
        if (b->owner276) continue;
        if (!b->State()->buyable3f) continue;
        if (b->StateKindIs4()) continue;
        float price = b->Price(id);
        if ((double)price > Stat(0xd, 0x2329)) continue;
        int age = g_world->year - b->built3d5;
        if (age < 3) continue;
        float sum = 0.0f;
        float weights = 0.0f;
        int w = 5;
        for (int j = 0; j < (age > 5 ? 5 : age); j++, w--) {
            float wf = (float)w;
            weights = wf + weights;
            sum = (float)(b->Remaining(j) * wf + sum);
        }
        float denom = 1.0f > weights ? 1.0f : weights;
        float avg = sum / denom;
        if (avg < 5000.0f) continue;
        float div = price > 1.0f ? price : 1.0f;
        float score = avg / div;
        int served = b->GetRegion()->HasValue(id);
        if (served)
            score = (float)(score * 1.1);
        else
            score = (float)(score * 0.85);
        if (score > best) {
            bestId = b->id2a4;
            best = score;
            bestPrice = price;
        }
    }
    if (!bestId) return;
    TakeBuilding(bestId, bestPrice);
    Building* b = (Building*)g_buildings->Get(bestId);
    const char* name = LocalizeName((const char*)b->State() + 0x4f, 0);
    const char* city = g_cities->NearestName(b->CellX(), b->CellY());
    char text[0x200];
    FormatText(text, GetString(0xb40), name4, name, city, 0, 0, 0, 0, 0);
    g_messageLog->Add(text, 0x11, id, b->id2a4);
}

// 0x401860 Company2::HomeStation
// (Company_HomeStation) The home station node (+0xd35), kept while it is an own
// station piece, else re-found among the track pieces.
int Company2::HomeStation() {
    TrackPiece* t;
    if (!g_tracks->IsValid(homeD35) || (t = (TrackPiece*)g_tracks->Get(homeD35))->owner22e != id || t->kind216 != 2)
        homeD35 = -1;
    if (homeD35 == -1 && track766c + track7668 + track7664 > 0) {
        for (int i = 0; i < g_tracks->Count(); i++) {
            TrackPiece* n = (TrackPiece*)g_tracks->At(i);
            if (n->owner22e == id && n->kind216 == 2) {
                homeD35 = n->node202;
                break;
            }
        }
    }
    return homeD35;
}

// 0x401940 Company2::ReplanTrains
// (AiCompany_ReplanTrains) Re-plans the AI company's trains, from the last.
void Company2::ReplanTrains() {
    flagD3e = 0;
    flagD3a = 0;
    UpdateStationLinks();
    for (int i = g_trains->Count() - 1; i >= 0; i--) {
        Train* t = (Train*)g_trains->At(i);
        if (t->owner51 != (int)id) continue;
        t->SetRunning(2);
        if (t->stateE8 == 0xa || t->stateE8 == 0x13)
            while (t->orders4) t->RemoveOrder(0);
        if (!t->orders4) t->AiNextOrder();
    }
}

// 0x4019e0 Company2::AiTurn
// (AI_CompanyTurn) An AI company's turn: build, review its trains, double track,
// buy industry, its year's finance, then its stations.
void Company2::AiTurn() {
    if (!computer3f) return;
    int gone = OwnerFlag1e1();
    if (gone) return;
    flagD18 = (unsigned char)gone;
    electricD17 = (unsigned char)gone;
    flagD56 = (unsigned char)gone;
    int engine = AI_PickEngineType(id);
    if (engine > 0 && ((EngineType*)g_engineTypes->Get(engine))->kind10 == 2) electricD17 = 1;
    int electric = g_world->electric4c74;
    g_world->electric4c74 = electricD17;
    int built = 0;
    if (!g_game->noAi29f && !g_world->rule4ab3 && !g_world->rule4aa3 && !g_world->rule4aa7 &&
        waitD1d < g_world->minutes15) {
        int wait = SimRand(0xb4, 0x168) * 0x5a0;
        Player* owner = Owner();
        int delay;
        if (owner)
            delay = (int)((double)(300 - *(int*)(g_personality3f + owner->trait291 * 0x27)) / 200.0 * (double)wait);
        else
            delay = wait * 2;
        waitD1d = g_world->minutes15 + delay;
        if (CountCargoSites(1) < 1) {
            AI_PlanFirstRoute(0, owner3b, id);
            if (CountCargoSites(1) < 1) goto stations;
            reviewD25 = 0;
        } else if (PlanExpansion()) {
            built = 1;
            reviewD25 = 0;
        } else {
            waitD1d += 0x1fa40;
        }
    }
    if (!reviewD25 || reviewD25 + 0x9d80 <= g_world->minutes15) {
        reviewD25 = g_world->minutes15;
        ReviewTrains(built);
    }
    if (g_world->month == 0xb) ((TrackNet*)g_tracks)->AiDoubleTrack(id);
    if (!g_game->noAiIndustry2a7 && !g_world->rule4ac3 && g_world->month >= 0xb &&
        (!buyD29 || buyD29 + 0x3b100 < g_world->minutes15)) {
        AiBuyIndustry();
        buyD29 = g_world->minutes15;
    }
    YearFinance();
stations:
    if (g_world->month == 1)
        BuildStationLinks();
    else
        RateStations();
    g_world->electric4c74 = electric;
}

// 0x402c00 Map_SlopeAngle
// (Map_SlopeAngle) Slope angle between two tile points (0.01 apart when they coincide).
float __stdcall Map_SlopeAngle(float ax, float ay, float bx, float by) {
    float ha = (float)g_map->HeightAtTile(ax, ay);
    float hb = (float)g_map->HeightAtTile(bx, by);
    float d = Distance2D(ax, ay, bx, by) * 92.0f;
    if (d == 0.0f) d = 0.01f;
    return (float)atan((ha - hb) / d);
}

// 0x402c90 StationTyped::Station173
// (Obj_Station173) Its record in 0x62b268.
void* StationTyped::Station173() { unsigned t = type173; return g_62b268->Get(t); }

// 0x404640 Company2::ConnectCityToPiece
// (AI_ConnectCityToPiece) Links city `city` to piece `piece` from a new station of
// the city's size class.
int Company2::ConnectCityToPiece(int city, int piece, int estimate, float* outCost) {
    int size, same;
    ((City*)g_cities->Get(city))->SizeClass(&size, &same);
    return ((TrackNet*)g_tracks)->BuildRoute(city, -1, size, 0, piece, -1, estimate, outCost, id);
}

// 0x404c60 AI_ConnectCities
// (AI_ConnectCities) Links cities a and b, each from a new station of its size class.
int __fastcall AI_ConnectCities(int cityA, int cityB, int estimate, float* outCost, int company) {
    City* c[2];
    c[0] = (City*)g_cities->Get(cityA);
    c[1] = (City*)g_cities->Get(cityB);
    int size[2], same[2];
    for (int k = 0; k < 2; k++) c[k]->SizeClass(&same[k], &size[k]);
    return ((TrackNet*)g_tracks)->BuildRoute(cityA, -1, size[0], cityB, -1, size[1], estimate, outCost, company);
}

// 0x407850 CarTyped::CarType
// (Obj_Cargo72) Its car type record, if any.
void* CarTyped::CarType() { return carType72 ? g_carTypes->Get(carType72) : 0; }

// 0x407870 Session::SendToHost
// (Net_SendToHost) A message to the host, reliable (flags 5).
void Session::SendToHost(unsigned type, int size, const void* data) { Send(host8f48, type, size, data, 5, 0); }

// 0x407780 Entries5bd::Alloc
// (Obj_AllocEntries) Allocates 32 zeroed 0x1a-byte entries, pointers at +0x5bd.
void Entries5bd::Alloc() {
    entries5bd = (unsigned char**)malloc(0x80);
    for (int i = 0; i < 32; i++) {
        entries5bd[i] = (unsigned char*)malloc(0x1a);
        memset(entries5bd[i], 0, 0x1a);
    }
}

// 0x4077e0 Entries5bd::Free
// (Obj_FreeEntries5bd) Frees the 32 entries (and each one's buffer +6), then the array.
void Entries5bd::Free() {
    for (int i = 0; i < 32; i++) {
        void* buf = *(void**)(entries5bd[i] + 6);
        if (buf) free(buf);
        free(entries5bd[i]);
    }
    free(entries5bd);
    entries5bd = 0;
}

// 0x409720 Company2::UpdateStationLinks
// (Company_UpdateStationLinks) Rebuilds the station links every 0x7ff80 minutes and
// rates the stations every 0x31380.
void Company2::UpdateStationLinks() {
    if (!flagD3e || g_world->minutes15 - flagD3e > 0x7ff80) BuildStationLinks();
    if (!flagD3a || g_world->minutes15 - flagD3a > 0x31380) RateStations();
}

// 0x401300 MapObject::PlatformOffset
// (Obj_PlatformOffset) Station platform offset for the object's diagonal parity.
// Score 0.767: the original stores the constants 0 / 4 / 0.0f through a register
// (xor eax, eax; mov [edx], eax), this source as immediates; not found yet.
void MapObject::PlatformOffset(int alongX, float* outX, float* outY, int* dir) {
    int x = (int)(CellX() * 4.0f);
    int m = (x - (int)(CellY() * -4.0f)) & 3;
    float a = 1.4375f;
    float b = 1.4375f;
    if (m != 0) {
        if (m == 1) {
            b = -1.4375f;
        } else if (m == 2) {
            a = -1.4375f;
            b = -1.4375f;
        } else {
            a = -1.4375f;
        }
    }
    if (alongX) {
        if (b < 0.0f) {
            *dir = 0;
            *outY = 0.0f;
            *outX = a;
            return;
        }
        *dir = 4;
        *outX = a;
        *outY = 0.0f;
        return;
    }
    *dir = a < 0.0f ? 6 : 2;
    *outX = 0.0f;
    *outY = b;
}

