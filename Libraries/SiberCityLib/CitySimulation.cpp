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
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/Objects.h"
#include "CityFounding.h"
#include "CitySimulation.h"
#include "ParkingPlaces.h"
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

	iMinute = iMinute % MINUTES_IN_DAY;
	msRecipe = *pcCity->GetRecipe();
	muiCityHash = pcCity->GetHash();
	muiVehiclesMost = (uint32)uiVehiclesMost;
	InitParts(iThreads);
	MakeWays(pcCity);
	mcTraffic.Make(pcCity, &mcPaths, uiVehiclesMost, iMinute);
	if (bFillStreets)
	{
		mcTraffic.FillStreets(uiVehiclesMost);
	}
	mcRailway.Make(pcCity, iMinute);
	MakeRides(pcCity, &sParts);
	mcRides.SetMinute(iMinute);

	cPlan.Init();
	cPlan.Make(&mcHomes, pcCity->GetSeed(), uiPeopleMost);
	cPlan.AddVisitors(mcRides.GetStops()->FindPlatformNear(SInt32Vec2(0, 0), &sFoot) != CITY_NONE, (mcTraffic.GetTrips()->Num() > 0) ? NumPlacesOutside(pcCity->GetGrid()) : 0);
	pBehaviour = OPMalloc<CCityBehaviour>(&sParts, &cPlan, (uint16)iMinute);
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
void CCitySimulation::InitParts(int32 iThreads)
{
	mcThreads.Init(iThreads);
	mcPaths.Init();
	mcWays.Init();
	mcRides.Init();
	mcRoutes.Init();
	mcHomes.Init();
	mcTraffic.Init();
	mcRailway.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// What nothing that happens in the city changes, and the traffic needs.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::MakeWays(CCity* pcCity)
{
	mcPaths.Make(pcCity->GetLayout(), pcCity->GetGrid(), &mcThreads);
	mcPaths.DropCutOff();
	mcWays.Make(pcCity->GetGrid(), pcCity->GetRooms(), &mcPaths, &mcThreads);
	mcHomes.Make(pcCity, &mcWays, &mcPaths);
}


//////////////////////////////////////////////////////////////////////////
//
// Once there's traffic and there are trains.  With this the parts are all there, and psParts says where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::MakeRides(CCity* pcCity, SCityParts* psParts)
{
	mcRides.Make(pcCity, &mcPaths, &mcTraffic, &mcRailway);
	mcRoutes.Make(pcCity->GetGrid(), pcCity->GetRooms(), &mcPaths, &mcWays, &mcRides);

	psParts->pcCity = pcCity;
	psParts->pcPaths = &mcPaths;
	psParts->pcWays = &mcWays;
	psParts->pcRoutes = &mcRoutes;
	psParts->pcHomes = &mcHomes;
	psParts->pcTraffic = &mcTraffic;
	psParts->pcThreads = &mcThreads;
}


//////////////////////////////////////////////////////////////////////////
//
// Once it's been read, from where it was when it was saved.  The city has to have been made again as it was (GetRecipe).  False if
// it isn't the same one: another is made from that now, and nothing would be where its people know it to be.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::GoOn(CCity* pcCity, int32 iThreads)
{
	SCityParts	sParts;

	if (pcCity->GetHash() != muiCityHash)
	{
		return gcLogger.Error2(__METHOD__, " The city isn't the one that the simulation was saved in.", NULL);
	}
	mcThreads.Kill();
	mcThreads.Init(iThreads);
	MakeWays(pcCity);
	mcTraffic.GoOn(pcCity, &mcPaths, muiVehiclesMost, GetMinute(), GetTicks());
	mcRailway.GoOn(pcCity, GetMinute());
	MakeRides(pcCity, &sParts);
	TellMinute();
	mpBehaviour->GoOn(&sParts);
	return true;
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
	U_Data(SCityRecipe, msRecipe);
	U_UInt32(muiCityHash);
	U_UInt32(muiVehiclesMost);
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
// What isn't made again from its city.  Its people are an object of their own.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(mcTraffic.WriteChance(pcFile));
	return mcRailway.WriteChance(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// It wants its city before anything else (GoOn).
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::Load(CObjectReader* pcFile)
{
	InitParts(1);
	ReturnOnFalse(mcTraffic.ReadChance(pcFile));
	return mcRailway.ReadChance(pcFile);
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
const SCityRecipe* CCitySimulation::GetRecipe(void) { return &msRecipe; }


//////////////////////////////////////////////////////////////////////////
//
// By the people's clock.  Theirs turns to the next minute with its first tick, and this as soon as the last one's over.  Days are from 1.
//
//////////////////////////////////////////////////////////////////////////
int32 CCitySimulation::GetTicks(void) { return (int32)mpBehaviour->GetTicks(); }
int32 CCitySimulation::GetMinute(void) { return (mpBehaviour->GetMinuteOfDay() + (mpBehaviour->IsMinuteOver() ? 1 : 0)) % MINUTES_IN_DAY; }
int32 CCitySimulation::GetDay(void)
{
	bool	bNext;

	bNext = mpBehaviour->IsMinuteOver() && (mpBehaviour->GetMinuteOfDay() == MINUTES_IN_DAY - 1);
	return mpBehaviour->GetDay() - CITY_FIRST_DAY + (bNext ? 2 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::TellMinute(void)
{
	int32	iMinute;

	iMinute = GetMinute();
	mcTraffic.SetMinute(iMinute);
	mcRailway.SetMinute(iMinute);
	mcRides.SetMinute(iMinute);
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
	TellMinute();
}
