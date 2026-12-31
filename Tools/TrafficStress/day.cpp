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
// day SEED FROM_HOUR HOURS: the real game, with its people: how the scooters and the rest get on in the town's streets.
#include "BaseLib/Logger.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestCityHelpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#define WV(v) (int)(v)->uiWeaves
int main(int argc, char** argv)
{
	TypesInit(); TypeConverterInit(); MemoryInit(); DataIOInit(); ObjectsInit();
	CCity m; m.Init(); MakeCity(&m, atoi(argv[1]));
	Ptr<CCitySimulation> s = OPMalloc<CCitySimulation>(&m, atoi(argv[2])*60);
	CCityTraffic* t=s->GetTraffic(); long n[3]={0},st[3]={0},far[3]={0},past=0,touch=0,urg=0,urgfar=0; int longest[3]={0}; std::vector<int> still(t->NumVehicles(),0); int starts=0; std::vector<int> was(t->NumVehicles(),0);
	int ticks=atoi(argv[3])*60*TICKS_IN_MINUTE;
	for (int k=0;k<ticks;k++) { s->Tick(); if (k<200) continue; touch+=CountTouching(t);
		for (size i=0;i<t->NumVehicles();i++) { SCityVehicle* v=t->GetVehicle(i); if (v->uiLane==CITY_NONE||v->bOffRoad||t->GetTrips()->IsStanding(v)||t->GetNetwork()->GetLane(v->uiLane)->uiRoad!=TR_Street) { still[i]=0; was[i]=0; continue; }
			int c=v->uiKind==VK_Scooter?0:(v->uiKind==VK_Bus?2:1); if (t->IsUrgent(v)) { urg++; urgfar+=v->iSpeed; continue; }
			n[c]++; st[c]+=v->iSpeed==0; far[c]+=v->iSpeed; still[i]=v->iSpeed==0?still[i]+1:0; if (still[i]>longest[c]) longest[c]=still[i]; past+=WV(v)==1; if (WV(v)==1&&was[i]!=1) starts++; was[i]=WV(v); } }
	double q=20/292.57*3.6; auto sp=[&](int c){ return n[c]?far[c]*q/n[c]:0; };
	printf("city %s scooters %ld %ld %ld others %ld %ld %ld buses %ld %ld %ld past %ld starts %d touch %ld longest %d %d urgent %ld %ld | %.2f %.2f %.2f km/h\n",argv[1],n[0],st[0],far[0],n[1],st[1],far[1],n[2],st[2],far[2],past,starts,touch,longest[0],longest[1],urg,urgfar,sp(0),sp(1),sp(2)); fflush(stdout); _exit(0);
}
