/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TrafficStress

Codaphela TrafficStress is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TrafficStress is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TrafficStress.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
// film SEED MINUTE TICKS WHAT OUT: finds the best place in so many ticks, then films it. WHAT: past, meet, urgent, bus, overtake.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vector>
#include <map>
#include <set>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/AreaSways.h"
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CitySmoke.h"
#include "SiberCityLib/CityAir.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityWalkers.h"
int main(int n, char** v) { int seed = atoi(v[1]), minute = atoi(v[2]), T = atoi(v[3]); const char* what = v[4]; const char* o = v[5]; int W = 720, H = 440;
 gcLogger.Init(); TypesInit(); TypeConverterInit(); MemoryInit(); DataIOInit(); ObjectsInit(); gcObjects.DisableValidation(); { CCity m; m.Init(); MakeCity(&m, seed, CITY_CELLS_IN_KILOMETRE, CITY_CELLS_IN_KILOMETRE, CITY_RELIEF); CPictureStore t; t.Init(m.GetGrid(), m.GetPictures(), "SiberCity/Pictures");
 int best = 0, from = 0, len = 0; SInt32Vec2 at(0, 0); 
 { Ptr<CCitySimulation> s = OPMalloc<CCitySimulation>(&m, minute, SIMULATION_PEOPLE_MOST, TRAFFIC_VEHICLES_MOST, 3); ORoot()->Add(s); CCityTraffic* c = s->GetTraffic(); size nv = c->NumVehicles(); std::vector<int> began(nv, -1); std::vector<std::set<int>> before(nv), passed(nv); std::vector<SInt32Vec3> st(nv);
  for (int i = 0; i < (n > 7 ? 0 : T); i++) { s->Tick(); for (size u = 0; u < nv; u++) { SCityVehicle* q = c->GetVehicle(u); bool in = !strcmp(what, "urgent") ? (q->uiLane != CITY_NONE && !q->bOffRoad && c->IsUrgent(q) && c->GetNetwork()->GetLane(q->uiLane)->uiRoad == TR_Street) : (!strcmp(what, "bus") ? (q->iStands > 0) : (!strcmp(what, "overtake") ? (q->uiLane != CITY_NONE && c->GetNetwork()->GetLane(q->uiLane)->uiLane == 1 && c->GetNetwork()->GetLane(q->uiLane)->uiRoad == TR_Street && (q->bChangesLane || (began[u] >= 0 && i - began[u] < 160))) : (q->uiWeaves == PW_Past)));
    if (!in || q->bCrossing) { if (began[u] >= 0) { int k = passed[u].size(); if (k > best && i - began[u] < 600) { best = k; from = began[u]; len = i - began[u]; at.Init((st[u].x + q->sPlace.x) / 2 / TRAFFIC_CELL, (st[u].y + q->sPlace.y) / 2 / TRAFFIC_CELL); } } began[u] = -1; before[u].clear(); passed[u].clear(); continue; }
    if (began[u] < 0) { began[u] = i; st[u] = q->sPlace; }
    if (!strcmp(what, "bus")) { CCityWalkers* wk = s->GetBehaviour()->GetWalkers(); for (size z = 0; z < wk->NumWalking(); z++) { SCityWalker* p = wk->Get(wk->GetWalking(z)); if (p->uiRide == u && (p->uiLeg == WK_GettingOn || p->uiLeg == WK_GettingOff)) passed[u].insert(wk->GetWalking(z)); } continue; }
    if (!strcmp(what, "overtake")) { for (size z = 0; z < nv; z++) { SCityVehicle* r = c->GetVehicle(z); if (r->uiLane == CITY_NONE || r->uiLane != c->GetNetwork()->GetLane(q->uiLane)->uiBeside || r->iSpeed == 0) continue; if (r->iAlong > q->iAlong) before[u].insert(z); else if (before[u].count(z) && r->iAlong + 2 * TRAFFIC_CELL < q->iAlong) passed[u].insert(z); } continue; }
    if (!strcmp(what, "meet")) { for (size z = 0; z < nv; z++) { SCityVehicle* r = c->GetVehicle(z); if (z != u && r->uiWeaves == PW_Past && c->GetNetwork()->GetLane(r->uiLane)->uiSide == ((c->GetNetwork()->GetLane(q->uiLane)->uiSide + 2) & 3) && abs(r->sPlace.x - q->sPlace.x) + abs(r->sPlace.y - q->sPlace.y) < 8 * TRAFFIC_CELL) passed[u].insert(z); } continue; }
    for (uint16 z = c->GetNetwork()->GetLane(q->uiLane)->uiFirst; z != CITY_NONE; z = c->GetVehicle(z)->uiBehind) { SCityVehicle* r = c->GetVehicle(z); if (z == u || r->uiKind == VK_Scooter) continue; if (r->iAlong > q->iAlong) before[u].insert(z); else if (before[u].count(z)) passed[u].insert(z); } } } s = NULL; }
 if (n > 7) { from = atoi(v[6]); len = atoi(v[7]); at.Init(atoi(v[8]), atoi(v[9])); best = 1; } printf("city %d %s: best %d from tick %d for %d at %d,%d\n", seed, what, best, from, len, at.x, at.y); fflush(stdout);
 if (best == 0 || n < 6) _exit(0);
 Ptr<CCitySimulation> s = OPMalloc<CCitySimulation>(&m, minute, SIMULATION_PEOPLE_MOST, TRAFFIC_VEHICLES_MOST, 3); ORoot()->Add(s);
 CAreaSways w; w.Init(m.GetGrid(), &t, "SiberCity/Pictures"); CAreaChanges c; c.Init(m.GetGrid(), &t, m.GetRooms()); CAreaDoors d; d.Init(&t); CAreaMovers mv; mv.Init(m.GetGrid(), &t, "SiberCity/Pictures"); CCityAir air; air.Init(m.GetGrid(), false); CSmokeSources ss; ss.Init(m.GetGrid()); CCitySmoke sm; sm.Init(&ss);
 for (int i = 0; i < from - 30; i++) s->Tick();
 Ptr<CCityArea> a = OTMalloc<CCityArea>(m.GetGrid(), &t, W, H, s->GetThreads()); ORoot()->Add(a); a->Choose(at, 41, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND); c.Find(a); d.Find(a); w.Find(a, s->GetThreads());
 long long now = 0; int F = Lesser((len + 70) / 2, 170);
 for (int i = 0; i < F; i++) { for (int k = 0; k < 2; k++) { now += 50; s->Tick(); } air.MoveTo(now, a->GetMiddle(), s->GetTraffic()); mv.Find(a, &s, (int)(now / 50), &air, now); c.Choose(a, &s, (int)(now / 50)); d.Choose(a, &s, s->GetTicks()); w.Choose(a, &air, now, s->GetThreads()); mv.Blend(a, 1.0f); sm.Find(&a, &air, now, &mv, mv.GetProps()->GetFlames()); a->Draw(&sm); char q[500]; snprintf(q, 500, "%s-%04d.png", o, i); SavePNG(a->GetImage(), q); }
 } fflush(stdout); _exit(0); }
