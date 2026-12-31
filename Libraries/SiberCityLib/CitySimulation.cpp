/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CitySimulation.h"
#include "CardText.h"


//////////////////////////////////////////////////////////////////////////
//
// The city outlives it.  It begins on the first day at iMinute, with everyone where they'd be.  iThreads is how many work at
// it, with whoever calls Tick.  Streets are filled here if at all: the trains are numbered after the traffic, and the rides count who's aboard each.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Init(CCity* pcCity, int32 iMinute, size uiPeopleMost, size uiVehiclesMost, int32 iThreads, bool bFillStreets)
{
	Ptr<CCityBehaviour>	pBehaviour;
	CPeoplePlan			cPlan;
	SCityParts			sParts;
	SInt32Vec2			sFoot;

	mcThreads.Init(iThreads);
	mcPaths.Init();
	mcWays.Init();
	mcRides.Init();
	mcRoutes.Init();
	mcHomes.Init();
	mcTraffic.Init();
	mcRailway.Init();
	miDay = 1;
	miMinute = iMinute % MINUTES_IN_DAY;
	miTick = 0;
	miTicks = 0;
	mcPaths.Make(pcCity->GetLayout(), pcCity->GetGrid(), &mcThreads);
	mcPaths.DropCutOff();
	mcWays.Make(pcCity->GetGrid(), pcCity->GetRooms(), &mcPaths, &mcThreads);
	mcHomes.Make(pcCity, &mcWays, &mcPaths);
	mcTraffic.Make(pcCity, &mcPaths, uiVehiclesMost, miMinute);
	if (bFillStreets)
	{
		mcTraffic.FillStreets(uiVehiclesMost);
	}
	mcRailway.Make(pcCity, miMinute);
	mcRides.Make(pcCity, &mcPaths, &mcTraffic, &mcRailway);
	mcRides.SetMinute(miMinute);
	mcRoutes.Make(pcCity->GetGrid(), pcCity->GetRooms(), &mcPaths, &mcWays, &mcRides);

	sParts.pcCity = pcCity;
	sParts.pcPaths = &mcPaths;
	sParts.pcWays = &mcWays;
	sParts.pcRoutes = &mcRoutes;
	sParts.pcHomes = &mcHomes;
	sParts.pcTraffic = &mcTraffic;
	sParts.pcThreads = &mcThreads;
	cPlan.Init();
	cPlan.Make(&mcHomes, pcCity->GetSeed(), uiPeopleMost);
	if (mcRides.GetStops()->FindPlatformNear(SInt32Vec2(0, 0), &sFoot) != CITY_NONE)
	{
		cPlan.AddVisitors();
	}
	pBehaviour = OPMalloc<CCityBehaviour>(&sParts, &cPlan, (uint16)miMinute);
	cPlan.Kill();

	PreInit();
	mpBehaviour = pBehaviour;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Class(void)
{
	U_Unknown(CCityThreads, mcThreads);
	U_Unknown(CFootPaths, mcPaths);
	U_Unknown(CIndoorWays, mcWays);
	U_Unknown(CCityRides, mcRides);
	U_Unknown(CCityRoutes, mcRoutes);
	U_Unknown(CCityHomes, mcHomes);
	U_Unknown(CCityTraffic, mcTraffic);
	U_Unknown(CCityRailway, mcRailway);
	M_Pointer(mpBehaviour);
	U_Int32(miDay);
	U_Int32(miMinute);
	U_Int32(miTick);
	U_Int32(miTicks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Free(void)
{
	mcRailway.Kill();
	mcTraffic.Kill();
	mcHomes.Kill();
	mcRoutes.Kill();
	mcRides.Kill();
	mcWays.Kill();
	mcPaths.Kill();
	mcThreads.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It's made from its city, and only its people are saved.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityBehaviour* CCitySimulation::GetBehaviour(void) { return &mpBehaviour; }
CCityThreads* CCitySimulation::GetThreads(void) { return &mcThreads; }
CCityTraffic* CCitySimulation::GetTraffic(void) { return &mcTraffic; }
CCityRailway* CCitySimulation::GetRailway(void) { return &mcRailway; }
CIndoorWays* CCitySimulation::GetWays(void) { return &mcWays; }
CCityRides* CCitySimulation::GetRides(void) { return &mcRides; }
CCityHomes* CCitySimulation::GetHomes(void) { return &mcHomes; }
CFootPaths* CCitySimulation::GetPaths(void) { return &mcPaths; }
int32 CCitySimulation::GetTicks(void) const { return miTicks; }
int32 CCitySimulation::GetDay(void) const { return miDay; }
int32 CCitySimulation::GetMinute(void) const { return miMinute; }


//////////////////////////////////////////////////////////////////////////
//
// Such as "day 1, 08:05".
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::AppendTime(CChars* pszDest) const
{
	pszDest->Append("day ")->Append(miDay)->Append(", ");
	AppendMinuteOfDay(pszDest, miMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second of living, walking and driving.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Tick(void)
{
	mpBehaviour->Tick();
	mcTraffic.Tick();
	mcRailway.Tick();

	miTicks++;
	miTick++;
	if (miTick == TICKS_IN_MINUTE)
	{
		miTick = 0;
		miMinute++;
		if (miMinute == MINUTES_IN_DAY)
		{
			miMinute = 0;
			miDay++;
		}
		mcTraffic.SetMinute(miMinute);
		mcRailway.SetMinute(miMinute);
		mcRides.SetMinute(miMinute);
	}
}
