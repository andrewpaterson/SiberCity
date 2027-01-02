/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/WayPoints.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_WAY_SEED		4
#define TEST_WAY_CELLS		192
#define TEST_WAY_PEOPLE		900
#define TEST_WAY_MINUTE		(7 * 60 + 20)
#define TEST_WAY_TICKS		2400
#define TEST_WAY_EVERY		20			//Ticks.
#define TEST_WAY_STREET		(26 * TRAFFIC_CELL)		//The longest that somebody's walked straight on a street, and
#define TEST_WAY_LANE		(4 * TRAFFIC_CELL)		//that's between two points of what's driven, at most.
#define TEST_WAY_NEAR		TRAFFIC_CELL			//As far from where they want to be as it ends, in a street.


struct STestWays
{
	int32	iPeople;
	int32	iRiders;		//Who were on something by then, and who were in what they drive.
	int32	iDrivers;
	int32	iTrips;			//Vehicles that go from one place to park to another, buses, and any others.
	int32	iBuses;
	int32	iAbout;
	int32	aiKinds[WY_Max];
	int32	iStraight;		//Legs that there's no way along.
	int32	iOffStart;		//Those that don't begin where they are,
	int32	iOffGoal;		//that don't end where they want to be,
	int32	iGaps;			//with a gap,
	int32	iParts;			//and whose parts don't follow each other.
};


//////////////////////////////////////////////////////////////////////////
//
// How many points are too far from the one before, by how they're got to.  A train's way is straight, and whoever's out of the city isn't on any.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountGaps(CWayPoints* pcPoints)
{
	SWayPoint*	psFrom;
	SWayPoint*	psTo;
	size		ui;
	int32		iFar;
	int32		iGaps;

	iGaps = 0;
	for (ui = 1; ui < pcPoints->NumPoints(); ui++)
	{
		psFrom = pcPoints->GetPoint(ui - 1);
		psTo = pcPoints->GetPoint(ui);
		iFar = abs(psTo->sPlace.x - psFrom->sPlace.x) + abs(psTo->sPlace.y - psFrom->sPlace.y);
		switch (psTo->uiKind)
		{
		case WY_Street:
			iGaps += (iFar > TEST_WAY_STREET) ? 1 : 0;
			break;
		case WY_Indoors:
			iGaps += ((iFar > TRAFFIC_CELL) && (abs(psTo->sPlace.z - psFrom->sPlace.z) > STOREY_HEIGHT * WALK_UNITS)) ? 1 : 0;	//Nobody goes through a floor but by a stair or a lift.
			break;
		case WY_Drive:
			iGaps += (!psTo->bAway && (iFar > TEST_WAY_LANE)) ? 1 : 0;
			break;
		case WY_Ride:
			iGaps += (!psTo->bAway && (iFar > TEST_WAY_LANE) && (psTo->sPlace.x != psFrom->sPlace.x) && (psTo->sPlace.y != psFrom->sPlace.y) && (psFrom->uiKind == WY_Ride)) ? 1 : 0;
			break;
		default:
			break;
		}
	}
	return iGaps;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each part begins where the one before it ended, and the last is as far as the points go.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInParts(CWayPoints* pcPoints)
{
	size	ui;
	size	uiAt;

	uiAt = 0;
	for (ui = 0; ui < pcPoints->NumParts(); ui++)
	{
		if ((pcPoints->GetPart(ui)->uiFrom != uiAt) || (pcPoints->GetPart(ui)->uiTo < uiAt))
		{
			return false;
		}
		uiAt = pcPoints->GetPart(ui)->uiTo;
	}
	return uiAt + 1 == pcPoints->NumPoints();
}


//////////////////////////////////////////////////////////////////////////
//
// Of somebody who's on their way.  Where they are is where what they're in is, as it is for whoever's with them, and they want to be at their goal, or at
// its door if it can't be gone into yet.
//
//////////////////////////////////////////////////////////////////////////
static void CheckPerson(CWayPoints* pcPoints, CCitySimulation* pcSimulation, uint16 uiWho, STestWays* psWays)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;			//Who they go beside, or themselves.
	SWayPoint*		psFirst;
	SWayPoint*		psLast;
	SInt32Vec2		sGoal;
	size			ui;
	int32			iStorey;

	psWalker = pcSimulation->GetBehaviour()->GetWalkers()->Get(uiWho);
	psWith = (psWalker->uiLeg == WK_Beside) ? pcSimulation->GetBehaviour()->GetWalkers()->Get(psWalker->uiBeside) : psWalker;
	pcPoints->FindPerson(uiWho);
	if (pcPoints->NumPoints() == 0)
	{
		return;
	}
	psWays->iPeople++;
	psWays->iRiders += (psWalker->uiLeg == WK_Riding) ? 1 : 0;
	psWays->iDrivers += (psWalker->uiLeg == WK_Driving) ? 1 : 0;
	psFirst = pcPoints->GetPoint(0);
	if ((psWith->uiLeg != WK_Riding) && (psWith->uiLeg != WK_Driving))
	{
		psWays->iOffStart += ((psFirst->sPlace.x != psWalker->sPlace.x) || (psFirst->sPlace.y != psWalker->sPlace.y) || (psFirst->sPlace.z != psWalker->sPlace.z)) ? 1 : 0;
	}
	psWays->iGaps += CountGaps(pcPoints);
	psWays->iParts += IsInParts(pcPoints) ? 0 : 1;
	for (ui = 0; ui < pcPoints->NumParts(); ui++)
	{
		psWays->aiKinds[pcPoints->GetPart(ui)->uiKind]++;
		psWays->iStraight += pcPoints->GetPart(ui)->bStraight ? 1 : 0;
	}
	if (!psWalker->bLeaves && !psWalker->bOnDuty && !psWalker->bDrives && (psWalker->uiLeg != WK_Beside))
	{
		psLast = pcPoints->GetPoint(pcPoints->NumPoints() - 1);
		sGoal = GetPlaceFine(psWalker->sGoal);
		iStorey = (GetPlaceStorey(psWalker->sGoal) == CITY_PLACE_INSIDE) ? 0 : GetPlaceStorey(psWalker->sGoal);
		psWays->iOffGoal += ((abs(psLast->sPlace.x - sGoal.x * WALK_UNITS) > TEST_WAY_NEAR) || (abs(psLast->sPlace.y - sGoal.y * WALK_UNITS) > TEST_WAY_NEAR) || (psLast->iStorey != iStorey)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of something that's driven, from its middle.  A trip ends by the place that it's to park in.
//
//////////////////////////////////////////////////////////////////////////
static void CheckVehicle(CWayPoints* pcPoints, CCitySimulation* pcSimulation, uint16 uiVehicle, STestWays* psWays)
{
	SCityVehicle*	psVehicle;
	SCityTrip*		psTrip;
	SWayPoint*		psLast;
	SInt32Vec3		sTo;

	psVehicle = pcSimulation->GetTraffic()->GetVehicle(uiVehicle);
	pcPoints->FindVehicle(uiVehicle);
	if (pcPoints->NumPoints() == 0)
	{
		return;
	}
	psWays->iOffStart += ((pcPoints->GetPoint(0)->sPlace.x != psVehicle->sPlace.x) || (pcPoints->GetPoint(0)->sPlace.y != psVehicle->sPlace.y)) ? 1 : 0;
	psWays->iGaps += CountGaps(pcPoints);
	psWays->iParts += IsInParts(pcPoints) ? 0 : 1;
	if (psVehicle->uiTrip == CITY_NONE)
	{
		psWays->iBuses += (psVehicle->uiLine != CITY_NONE) ? 1 : 0;
		psWays->iAbout += (psVehicle->uiLine == CITY_NONE) ? 1 : 0;
		return;
	}
	psWays->iTrips++;
	psTrip = pcSimulation->GetTraffic()->GetTrips()->GetOf(psVehicle);
	if (!pcSimulation->GetTraffic()->GetTrips()->GetDriveWays()->GetEnd(psTrip->uiTo)->bOutside && (psTrip->uiState != TS_There) && (psTrip->uiState != TS_Standing))
	{
		sTo = pcSimulation->GetTraffic()->GetTrips()->GetDriveWays()->GetFeet()->GetVehicleAt(psTrip->uiTo);
		psLast = pcPoints->GetPoint(pcPoints->NumPoints() - 1);
		psWays->iOffGoal += ((abs(psLast->sPlace.x - sTo.x) > TEST_WAY_NEAR) || (abs(psLast->sPlace.y - sTo.y) > TEST_WAY_NEAR)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether everybody and everything that's driven is at the same places in two cities.
//
//////////////////////////////////////////////////////////////////////////
static bool AreSame(CCitySimulation* pcOne, CCitySimulation* pcOther)
{
	size	ui;

	for (ui = 0; ui < pcOne->GetBehaviour()->GetWalkers()->NumPeople(); ui++)
	{
		if (memcmp((SWalkerNow*)pcOne->GetBehaviour()->GetWalkers()->Get((uint16)ui), (SWalkerNow*)pcOther->GetBehaviour()->GetWalkers()->Get((uint16)ui), sizeof(SWalkerNow)) != 0)
		{
			return false;
		}
	}
	for (ui = 0; ui < pcOne->GetTraffic()->NumVehicles(); ui++)
	{
		if (memcmp(pcOne->GetTraffic()->GetVehicle(ui), pcOther->GetTraffic()->GetVehicle(ui), sizeof(SCityVehicle)) != 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Through a morning as people go to work: of everybody who's on their way, and everything that's driven.  The city goes as the same one does
// that nobody asks.
//
//////////////////////////////////////////////////////////////////////////
static void TestWaysOfMorning(CCity* pcCity)
{
	Ptr<CCitySimulation>	pAsked;
	Ptr<CCitySimulation>	pPlain;
	CWayPoints				cPoints;
	STestWays				sWays;
	size					ui;
	int32					iTick;
	int32					iFound;

	pAsked = OPMalloc<CCitySimulation>(pcCity, TEST_WAY_MINUTE, TEST_WAY_PEOPLE);
	pPlain = OPMalloc<CCitySimulation>(pcCity, TEST_WAY_MINUTE, TEST_WAY_PEOPLE);
	ShowWholeCity(pAsked->GetBehaviour(), pcCity);
	ShowWholeCity(pPlain->GetBehaviour(), pcCity);
	cPoints.Init(&pAsked);
	memset(&sWays, 0, sizeof(STestWays));
	for (iTick = 0; iTick < TEST_WAY_TICKS; iTick++)
	{
		pAsked->Tick();
		pPlain->Tick();
		for (ui = 0; (iTick % TEST_WAY_EVERY == 0) && (ui < pAsked->GetBehaviour()->GetWalkers()->NumPeople()); ui++)
		{
			CheckPerson(&cPoints, &pAsked, (uint16)ui, &sWays);
		}
		for (ui = 0; (iTick % TEST_WAY_EVERY == 0) && (ui < pAsked->GetTraffic()->NumVehicles()); ui++)
		{
			CheckVehicle(&cPoints, &pAsked, (uint16)ui, &sWays);
		}
	}
	AssertTrue(sWays.iPeople > 0);
	AssertTrue(sWays.iDrivers > 0);
	AssertTrue(sWays.iTrips > 0);
	AssertInt(0, sWays.iOffStart);
	AssertInt(0, sWays.iOffGoal);
	AssertInt(0, sWays.iGaps);
	AssertInt(0, sWays.iParts);
	AssertTrue(AreSame(&pAsked, &pPlain));

	//All that's after the leg that somebody's on is only found once.
	for (ui = 0; (ui < pAsked->GetBehaviour()->GetWalkers()->NumPeople()); ui++)
	{
		cPoints.FindPerson((uint16)ui);
		if (cPoints.NumParts() > 2)
		{
			break;
		}
	}
	AssertTrue(cPoints.NumParts() > 2);
	iFound = cPoints.NumFound();
	cPoints.FindPerson((uint16)ui);
	AssertInt(iFound, cPoints.NumFound());
	AssertTrue(cPoints.NumParts() > 2);
	AssertInt(0, IsInParts(&cPoints) ? 0 : 1);

	cPoints.Kill();
	pPlain = NULL;
	pAsked = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWayPoints(void)
{
	CCity	cCity;

	BeginTests();

	ObjectsInit();
	cCity.Init();
	MakeCity(&cCity, TEST_WAY_SEED, TEST_WAY_CELLS, TEST_WAY_CELLS, 40);
	gcObjects.DisableValidation();
	TestWaysOfMorning(&cCity);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	cCity.Kill();
	ObjectsKill(false);

	TestStatistics();
}

