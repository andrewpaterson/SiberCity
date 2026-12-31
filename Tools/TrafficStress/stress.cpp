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
// stress SEED TICKS SCOOTERS AMBULANCES SIZE: trips between random places on full streets; every scooter against every vehicle, every tick.
#include "BaseLib/Logger.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/VehicleColours.h"
#include "TestCityHelpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#define WV(v) (int)(v)->uiWeaves
class T2 : public CCityTraffic { public: using CCityTraffic::GetRoomAhead; using CCityTraffic::GetRoomToLetIn; using CCityTraffic::AskToCross; };
class W2 : public CTrafficWeaving { public: using CTrafficWeaving::IsTowards; };
int main(int argc, char** argv)
{
	int seed=atoi(argv[1]), ticks=atoi(argv[2]), scoot=atoi(argv[3]), amb=atoi(argv[4]), size_=argc>5?atoi(argv[5]):256;
	TypesInit(); TypeConverterInit(); MemoryInit(); DataIOInit(); ObjectsInit();
	{
	CCity* m=new CCity; m->Init(); MakeCity(m, seed,size_,size_);
	CFootPaths* p=new CFootPaths; InitTestPaths(p,m);
	T2* t=new T2; t->Init(); t->Make(m,p,1000); t->FillStreets(1000);
	CDriveWays* w=t->GetTrips()->GetDriveWays();
	size places=m->GetGrid()->GetParking()->NumElements();
	std::vector<char> taken(places,0); std::vector<int> began(t->NumVehicles(),-1), still(t->NumVehicles(),0), expect(t->NumVehicles(),0);
	std::vector<int> from(t->NumVehicles()),to(t->NumVehicles());
	uint32 r=1234+seed; auto rnd=[&](uint32 n){ r=r*1103515245+12345; return (r>>8)%n; };
	long touch=0, prs=0, done=0, ttrip=0, expd=0, sc=0, stand=0, far=0, weave=0, others=0, ofar=0, ostand=0, adone=0, atrip=0, meets=0; int longest=0, longestS=0; int shown=0;
	std::vector<char> was; 
	for (int tick=0; tick<ticks; tick++)
	{
		int ns=0,na=0; for (size i=0;i<began.size();i++) if (began[i]>=0) { if (t->GetVehicle(i)->uiKind==VK_Scooter) ns++; else na++; }
		for (int k=0;k<4;k++) {
			bool a = na<amb; if (!a && ns>=scoot) break;
			uint16 f=rnd(places), o=rnd(places);
			if (f==o||taken[f]||taken[o]||IsPlaceInRoad(m,f)||(IsPlaceInRoad(m,o)&&!a)||!w->IsReached(f)||!w->IsReached(o)||w->GetEnd(f)->uiLane==w->GetEnd(o)->uiLane) continue;
			uint16 v=t->GetTrips()->SetOff(a?VK_Ambulance:VK_Scooter, a?BEACON_RED:0, f,o, (uint16)rnd(1000));
			if (v==CITY_NONE) continue;
			taken[f]=taken[o]=1; from[v]=f; to[v]=o; began[v]=tick; (a?na:ns)++;
		}
		t->Tick();
		if (getenv("JUNC")) { int jn,every,f0; sscanf(getenv("JUNC"),"%d,%d,%d",&jn,&f0,&every); if (tick>=f0&&tick%every==0) { STrafficJunction* J=t->GetNetwork()->GetJunction(jn); printf("J t%d urg%d holds:",tick,J->uiUrgentNear); for (int i=0;i<J->iVehicles;i++) { int q=J->auiVehicles[i]; SCityVehicle* v=t->GetVehicle(q); printf(" %d(%s l%d>%d a%d cr%d lv%d w%d sp%d)",q,gasVehicleKinds[v->uiKind].szName,v->uiLane,v->uiNext,v->iAlong,v->bCrossing,v->uiLeaving==CITY_NONE?-1:v->uiLeaving,WV(v),v->iSpeed); } printf(" |"); for (size l=0;l<t->GetNetwork()->NumLanes();l++) { STrafficLane* L=t->GetNetwork()->GetLane(l); if (L->uiTo!=jn||L->uiFirst==CITY_NONE) continue; SCityVehicle* v=t->GetVehicle(L->uiFirst); if (still[L->uiFirst]<300) continue; int nl=v->uiNext==CITY_NONE?-9:(t->GetNetwork()->GetLane(v->uiNext)->uiLast==CITY_NONE?-2:t->GetVehicle(t->GetNetwork()->GetLane(v->uiNext)->uiLast)->iAlong); printf(" L%d:g%d %d>%d st%d let%d nl%d",(int)l,(int)t->GetLights()->Get(J,(ECitySide)L->uiSide),L->uiFirst,v->uiNext,still[L->uiFirst],v->bLetIn,nl); } printf("\n"); } }
		if (getenv("WHO")) { int a,b,f,e; sscanf(getenv("WHO"),"%d,%d,%d,%d",&a,&b,&f,&e); if (tick>=f&&tick<=e) for (int i : {a,b}) { SCityVehicle* v=t->GetVehicle(i); printf("t%d %d %s w%d lane%d along%d aside%d sp%d cr%d let%d mw%d off%d head%d ahead%d behind%d (%d,%d)\n",tick,i,gasVehicleKinds[v->uiKind].szName,WV(v),v->uiLane,v->iAlong,v->iAside,v->iSpeed,v->bCrossing,v->bLetIn,v->bMakesWay,v->bOffRoad,v->uiHeading,v->uiAhead,v->uiBehind,v->sPlace.x,v->sPlace.y); } }
		for (size i=0;i<t->NumVehicles();i++) if (began[i]>=0 && t->GetTrips()->IsThere(i)) {
			if (t->GetVehicle(i)->uiKind==VK_Scooter) { done++; ttrip+=tick-began[i]; } else { adone++; atrip+=tick-began[i]; }
			if (t->GetTrips()->IsStandingIn(to[i])) t->GetTrips()->TakeAway(to[i]); else t->GetTrips()->End(i);
			began[i]=-1; taken[from[i]]=taken[to[i]]=0; still[i]=0; }
		for (size i=0;i<t->NumVehicles();i++) {
			SCityVehicle* v=t->GetVehicle(i);
			if (!t->IsAbout(v)) { still[i]=0; continue; }
			if (v->uiLane==CITY_NONE || v->bOffRoad) continue;
			still[i]=v->iSpeed==0?still[i]+1:0;
			STrafficLane* l=t->GetNetwork()->GetLane(v->uiLane);
			if (l->uiRoad!=TR_Street) continue;
			if (v->uiKind==VK_Scooter) { sc++; stand+=v->iSpeed==0; far+=v->iSpeed; weave+=WV(v)==1; if (still[i]>longestS) longestS=still[i]; }
			else if (v->uiKind!=VK_Bus && !t->IsUrgent(v)) { others++; ostand+=v->iSpeed==0; ofar+=v->iSpeed; if (still[i]>longest) longest=still[i]; if (getenv("LONGEST")&&still[i]>=2300&&still[i]%400==0) printf("LONG t%d %d %s lane%d kind%d along%d/%d aside%d mw%d ahead%d next%d cr%d light%d waited%d offroad%d\n",(int)tick,(int)i,gasVehicleKinds[v->uiKind].szName,v->uiLane,v->uiLane==CITY_NONE?-1:t->GetNetwork()->GetLane(v->uiLane)->uiKind,v->iAlong,v->uiLane==CITY_NONE?-1:t->GetNetwork()->GetLane(v->uiLane)->iLength,v->iAside,v->bMakesWay,v->uiAhead,v->uiNext,v->bCrossing,v->uiLane==CITY_NONE||t->GetNetwork()->GetLane(v->uiLane)->uiTo==CITY_NONE?-1:(int)t->GetLights()->Get(t->GetNetwork()->GetJunction(t->GetNetwork()->GetLane(v->uiLane)->uiTo),(ECitySide)t->GetNetwork()->GetLane(v->uiLane)->uiSide),v->iWaited,v->bOffRoad); }
		}
		for (size i=0;i<t->NumVehicles();i++) {
			SCityVehicle* v=t->GetVehicle(i);
			if (!t->IsAbout(v)||(v->bOffRoad&&v->uiLane==CITY_NONE)) continue;
			for (size j=0;j<t->NumVehicles();j++) {
				SCityVehicle* o=t->GetVehicle(j);
				if (j<=i||!t->IsAbout(o)||(o->bOffRoad&&o->uiLane==CITY_NONE)) continue;
				if (abs(o->sPlace.x-v->sPlace.x)>1200||abs(o->sPlace.y-v->sPlace.y)>1200||abs(o->sPlace.z-v->sPlace.z)>=TEST_ANOTHER_ROAD) continue;
				if (WV(v)==1&&WV(o)==1&&v->uiLane!=o->uiLane) meets++;
				if (DoVehiclesTouch(v,o)||DoVehiclesTouch(o,v)) { touch++; static int lastseen[2048][2048]; int& ls=lastseen[i][j]; bool fresh=ls==0||tick-ls>1; ls=tick+0; if (fresh && shown++<60)
					printf("  touch t%d %s %d(w%d lane%d along%d/%d aside%d sp%d cr%d head%d off%d) %s %d(w%d lane%d along%d aside%d sp%d cr%d mw%d head%d off%d) d(%d,%d)\n",tick,gasVehicleKinds[v->uiKind].szName,(int)i,WV(v),v->uiLane,v->iAlong,t->GetNetwork()->GetLane(v->uiLane==CITY_NONE?0:v->uiLane)->iLength,v->iAside,v->iSpeed,v->bCrossing,v->uiHeading,v->bOffRoad,gasVehicleKinds[o->uiKind].szName,(int)j,WV(o),o->uiLane,o->iAlong,o->iAside,o->iSpeed,o->bCrossing,o->bMakesWay,o->uiHeading,o->bOffRoad,o->sPlace.x-v->sPlace.x,o->sPlace.y-v->sPlace.y); }
			}
		}
	}
	if (getenv("STUCK")) { int n=0; for (size l=0;l<t->GetNetwork()->NumLanes()&&n<12;l++) { STrafficLane* L=t->GetNetwork()->GetLane(l); if (L->uiFirst==CITY_NONE||still[L->uiFirst]<2200) continue; n++;
		printf("lane %d letin %d len %d from %d to %d side %d lane# %d; light%d nextlast(%d) junction holds",(int)l,L->iLetIn,L->iLength,L->uiFrom,L->uiTo,L->uiSide,L->uiLane,L->uiTo==CITY_NONE?-1:(int)t->GetLights()->Get(t->GetNetwork()->GetJunction(L->uiTo),(ECitySide)L->uiSide),t->GetVehicle(L->uiFirst)->uiNext==CITY_NONE?-1:(t->GetNetwork()->GetLane(t->GetVehicle(L->uiFirst)->uiNext)->uiLast==CITY_NONE?-2:t->GetVehicle(t->GetNetwork()->GetLane(t->GetVehicle(L->uiFirst)->uiNext)->uiLast)->iAlong)); if (L->uiTo!=CITY_NONE) { STrafficJunction* J=t->GetNetwork()->GetJunction(L->uiTo); for (int i=0;i<J->iVehicles;i++) { SCityVehicle* v=t->GetVehicle(J->auiVehicles[i]); printf(" %d(%s lane%d next%d along%d cr%d leaving%d w%d still%d)",J->auiVehicles[i],gasVehicleKinds[v->uiKind].szName,v->uiLane,v->uiNext,v->iAlong,v->bCrossing,v->uiLeaving,WV(v),still[J->auiVehicles[i]]); } } printf("\n");
		int c=0; for (uint16 i=L->uiFirst;i!=CITY_NONE&&c<6;i=t->GetVehicle(i)->uiBehind,c++) { SCityVehicle* v=t->GetVehicle(i); printf("   %d %s along %d aside %d let %d next %d w%d still %d stands %d mw%d tripat%d last%d end%d\n",i,gasVehicleKinds[v->uiKind].szName,v->iAlong,v->iAside,v->bLetIn,v->uiNext,WV(v),still[i],v->iStands,v->bMakesWay,v->uiTrip==CITY_NONE?-1:t->GetTrips()->Get(i)->uiState,v->uiTrip==CITY_NONE?-1:(int)(v->uiNext==CITY_NONE),v->uiTrip==CITY_NONE?-1:(int)w->GetEnd(t->GetTrips()->Get(i)->uiTo)->iAlong); }
		for (size i=0;i<t->NumVehicles();i++) if (WV(t->GetVehicle(i))==1&&t->GetVehicle(i)->uiLane==l) printf("   past: %d along %d aside %d still %d\n",(int)i,t->GetVehicle(i)->iAlong,t->GetVehicle(i)->iAside,still[i]); } }
	if (getenv("STUCK")) { bool seen[400]={0}; int n=0; for (size l=0;l<t->GetNetwork()->NumLanes()&&n<4;l++) { STrafficLane* L=t->GetNetwork()->GetLane(l); if (L->uiFirst==CITY_NONE||still[L->uiFirst]<2200) continue; uint16 nx=t->GetVehicle(L->uiFirst)->uiNext; if (nx==CITY_NONE||nx>=400||seen[nx]) continue; seen[nx]=true; n++;
		STrafficLane* X=t->GetNetwork()->GetLane(nx); printf(" NEXT lane%d kind%d len%d to%d:",nx,X->uiKind,X->iLength,X->uiTo); int c=0; for (uint16 u=X->uiLast;u!=CITY_NONE&&c<40;u=t->GetVehicle(u)->uiAhead) { SCityVehicle* o=t->GetVehicle(u); if (c<6||o->uiAhead==CITY_NONE) printf(" [%d %s w%d along%d aside%d still%d mw%d cr%d ahead%d next%d state%d stands%d end%d ROOM%d]",u,gasVehicleKinds[o->uiKind].szName,WV(o),o->iAlong,o->iAside,still[u],o->bMakesWay,o->bCrossing,o->uiAhead,o->uiNext,o->uiTrip==CITY_NONE?-1:t->GetTrips()->Get(u)->uiState,o->iStands,o->uiTrip==CITY_NONE?-1:(int)w->GetEnd(t->GetTrips()->Get(u)->uiTo)->iAlong,t->GetRoomAhead(o)); c++; } printf(" n%d\n",c); } }
	if (getenv("STUCK")) { int n=0; for (size i=0;i<t->NumVehicles()&&n<14;i++) { SCityVehicle* v=t->GetVehicle(i); if (!v->uiWeaves||v->uiLane==CITY_NONE||still[i]<900||v->bCrossing) continue; int along=v->iAlong; int r=t->GetRoomAhead(v); if (v->uiWeaves==2 && r<=0) continue; if (v->uiWeaves==1&&t->GetWeaving()->GetRoomBeside(v,v->iAside)<=30) continue; n++;
		printf(" HOLD %d w%d lane%d along%d aside%d still%d ahead%d(next %d) ROOM ahead%d beside%d weaving%d stop%d last%d bl%d towards%d let%d\n",(int)i,v->uiWeaves,v->uiLane,along,v->iAside,still[i],v->uiAhead,t->GetUrgent()->GetNextAhead(v),r,t->GetWeaving()->GetRoomBeside(v,v->iAside),t->GetWeaving()->GetRoomTo(v,0),v->uiNext==CITY_NONE?t->GetTrips()->GetStop(v,t->GetTrips()->Get(i))-along:-1,v->uiNext==CITY_NONE,t->GetWeaving()->IsBesideLine(v),((W2*)t->GetWeaving())->IsTowards(v,false),v->bLetIn); uint16 b=v->uiWeaves==1?t->GetNetwork()->GetLane(v->uiLane)->uiFirst:v->uiBehind; if (b!=CITY_NONE) { SCityVehicle* o=t->GetVehicle(b); STrafficLane* L=t->GetNetwork()->GetLane(v->uiLane); STrafficJunction* J=t->GetNetwork()->GetJunction(L->uiTo==CITY_NONE?0:L->uiTo); printf("    line's %d %s w%d along%d aside%d still%d mw%d urg%d letbefore%d next%d nextlast%d ROOM%d ahead%d junction n%d urgentnear%d kind%d\n",b,gasVehicleKinds[o->uiKind].szName,WV(o),o->iAlong,o->iAside,still[b],o->bMakesWay,t->IsUrgent(o),o->uiLetBefore,o->uiNext,o->uiNext==CITY_NONE||t->GetNetwork()->GetLane(o->uiNext)->uiLast==CITY_NONE?-1:t->GetVehicle(t->GetNetwork()->GetLane(o->uiNext)->uiLast)->iAlong,t->GetRoomAhead(o),o->uiAhead,J->iVehicles,J->uiUrgentNear,L->uiKind); } } }
	if (getenv("STUCK")) for (size i=0;i<t->NumVehicles();i++) { SCityVehicle* v=t->GetVehicle(i); if (began[i]>=0&&t->IsUrgent(v)&&v->uiLane!=CITY_NONE&&still[i]>500) { STrafficLane* L=t->GetNetwork()->GetLane(v->uiLane); printf(" URGENT %d lane%d/%d to%d along%d/%d aside%d still%d next%d ahead%d:",(int)i,v->uiLane,L->uiKind,L->uiTo,v->iAlong,L->iLength,v->iAside,still[i],v->uiNext,v->uiAhead);
		for (size j=0;j<t->NumVehicles();j++) { SCityVehicle* o=t->GetVehicle(j); if (j!=i&&t->IsAbout(o)&&abs(o->sPlace.x-v->sPlace.x)<2600&&abs(o->sPlace.y-v->sPlace.y)<2600) printf(" [%d %s w%d lane%d along%d aside%d mw%d sp%d off%d state%d end%d last%d]",(int)j,gasVehicleKinds[o->uiKind].szName,WV(o),o->uiLane,o->iAlong,o->iAside,o->bMakesWay,o->iSpeed,o->bOffRoad,o->uiTrip==CITY_NONE?-1:t->GetTrips()->Get(j)->uiState,o->uiTrip==CITY_NONE?-1:(int)w->GetEnd(t->GetTrips()->Get(j)->uiTo)->iAlong,o->uiNext==CITY_NONE); } printf("\n"); } }
	double k=20/292.57*3.6;
	printf("seed %d touch %ld | scooters: %ld trips, %.0f ticks each, %.1f km/h, stand %.1f%%, weaving %.1f%%, longest stand %d, meet %ld | others %.1f km/h, stand %.1f%%, longest %d | ambulances %ld, %.0f ticks | lane changes %d\n",seed,touch,done,done?(double)ttrip/done:0,sc?far*k/sc:0,sc?100.0*stand/sc:0,sc?100.0*weave/sc:0,longestS,meets,others?ofar*k/others:0,others?100.0*ostand/others:0,longest,adone,adone?(double)atrip/adone:0,t->GetOvertaking()->NumChanges());
	fflush(stdout);
	}
	_exit(0);
}
