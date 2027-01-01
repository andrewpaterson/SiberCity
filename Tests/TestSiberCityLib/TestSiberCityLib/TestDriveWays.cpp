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
#include <math.h>
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/StreetBuilder.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_TRIPS_AT_ONCE		25
#define TEST_TRIPS_TICKS		24000
#define TEST_TRIPS_SETS_OFF		14000	//Whoever sets off by then has the rest of the time to get there.
#define TEST_TRIPS_PEOPLE		4000
#define TEST_TRIPS_OTHERS		40		//Vehicles that just drive about.
#define TEST_OUTSIDE_AT_ONCE	16
#define TEST_OUTSIDE_APART		7		//Places from one that something parks in to the next,
#define TEST_OUTSIDE_TICKS		20000
#define TEST_OUTSIDE_BY			14		//and game cells from a place outside that it's first or last seen.
#define TEST_BEFORE_PEOPLE		200		//The same, where one comes out before another.
#define TEST_BEFORE_TICKS		6000	//The one behind has so long to come along,
#define TEST_BEFORE_APART		1500	//and is so far behind it, which is just enough.
#define TEST_BEFORE_ENDS		2600	//How near the junction the other comes out, at most.
#define TEST_BEFORE_TIMES		5
#define TEST_BEFORE_GONE		6000	//Ticks that both have to go on in, which is a few times through the lights.


//////////////////////////////////////////////////////////////////////////
//
// A vehicle that stands in a place to park.
//
//////////////////////////////////////////////////////////////////////////
static void InitParked(SCityVehicle* psDest, CCity* pcCity, size uiPlace)
{
	SParkingPlace*	psPlace;

	psPlace = pcCity->GetGrid()->GetParking()->Get(uiPlace);
	memset(psDest, 0, sizeof(SCityVehicle));
	psDest->sPlace = GetParkedMiddle(pcCity->GetGrid(), psPlace);
	psDest->uiHeading = (uint8)(psPlace->uiFacing * VEHICLE_HEADINGS_A_SIDE);
	psDest->uiKind = (psPlace->uiKeptFor == VK_Scooter) ? (uint8)VK_Scooter : (uint8)VK_Car;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of one that's shrunk by a tenth, as its corners are round and it only points twelve ways, is over the other.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOver(SCityVehicle* psFirst, SCityVehicle* psSecond)
{
	float	fFirst;
	float	fSecond;
	float	fX;
	float	fY;
	float	fLong;
	float	fWide;
	int32	iAlong;
	int32	iAside;

	fFirst = (float)psFirst->uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS;
	fSecond = (float)psSecond->uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS;
	for (iAlong = -2; iAlong <= 2; iAlong++)
	{
		for (iAside = -1; iAside <= 1; iAside++)
		{
			fLong = (float)(iAlong * gasVehicleKinds[psFirst->uiKind].iLength) * 0.225f;
			fWide = (float)(iAside * gasVehicleKinds[psFirst->uiKind].iWide * WALK_UNITS) * 0.45f;
			fX = (float)(psFirst->sPlace.x - psSecond->sPlace.x) + fLong * sinf(fFirst) + fWide * cosf(fFirst);
			fY = (float)(psFirst->sPlace.y - psSecond->sPlace.y) - fLong * cosf(fFirst) + fWide * sinf(fFirst);
			fLong = fX * sinf(fSecond) - fY * cosf(fSecond);
			fWide = fX * cosf(fSecond) + fY * sinf(fSecond);
			if ((fabsf(fLong) < (float)gasVehicleKinds[psSecond->uiKind].iLength * 0.45f) && (fabsf(fWide) < (float)(gasVehicleKinds[psSecond->uiKind].iWide * WALK_UNITS) * 0.45f))
			{
				return true;
			}
		}
	}
	return false;
}


static bool DoTouch(SCityVehicle* psFirst, SCityVehicle* psSecond) { return IsOver(psFirst, psSecond) || IsOver(psSecond, psFirst); }


//////////////////////////////////////////////////////////////////////////
//
// Nearly every place can be driven to and from.  A way out begins where the vehicle stands and ends in its lane, and one in ends where
// it stands and points as it does there.  Along both there's nothing solid but what's parked in the place itself, and no vehicle
// that's parked in another is touched.
//
//////////////////////////////////////////////////////////////////////////
static void TestWays(CCity* pcCity, CCityTraffic* pcTraffic, CFootPaths* pcPaths)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	CDriveWays*						pcWays;
	SDriveWay						sWay;
	SDriveEnd*						psEnd;
	SCityVehicle					sDriven;
	SCityVehicle					sParked;
	SCityVehicle					sOther;
	SInt32Vec2						sPlace;
	SInt32Vec2						sHeading;
	size							ui;
	size							uiOther;
	int32							iPlaces;
	int32							iReached;
	int32							iKerbs;
	int32							iBacked;
	int32							iWrong;
	int32							iSolid;
	int32							iTouched;
	int32							iSteps;
	int32							iIn;
	int32							iAt;

	pasPlaces = pcCity->GetGrid()->GetParking();
	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	iPlaces = 0;
	iReached = 0;
	iKerbs = 0;
	iBacked = 0;
	iWrong = 0;
	iSolid = 0;
	iTouched = 0;
	iSteps = 0;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		if (IsPlaceInRoad(pcCity, (uint16)ui) || IsPlaceOutside(pcCity, (uint16)ui))
		{
			continue;
		}
		iPlaces++;
		if (!pcWays->IsReached((uint16)ui))
		{
			continue;
		}
		iReached++;
		psEnd = pcWays->GetEnd(ui);
		if (psEnd->bKerb)
		{
			iKerbs++;
			continue;
		}
		iBacked += psEnd->bBacked ? 1 : 0;
		InitParked(&sParked, pcCity, ui);
		for (iIn = 0; iIn < 2; iIn++)
		{
			iWrong += ((iIn == 0) ? pcWays->FindWayOut((uint16)ui, &sWay) : pcWays->FindWayIn((uint16)ui, &sWay)) ? 0 : 1;
			pcWays->GetSpot(&sWay, (iIn == 0) ? 0 : sWay.iLength, &sPlace, &sHeading);
			iWrong += ((abs(sPlace.x - sParked.sPlace.x) <= 1) && (abs(sPlace.y - sParked.sPlace.y) <= 1) && (GetNearestHeading(sHeading.x, sHeading.y) == sParked.uiHeading)) ? 0 : 1;
			for (iAt = 0; iAt < sWay.iLength; iAt += TRAFFIC_CELL / 8)
			{
				pcWays->GetSpot(&sWay, iAt, &sPlace, &sHeading);
				iSteps++;
				sDriven = sParked;
				sDriven.sPlace.x = sPlace.x;
				sDriven.sPlace.y = sPlace.y;
				sDriven.uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
				if (pcCity->GetGrid()->HasSolid(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS, pcPaths->GetRoom()->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS) / WALK_UNITS + 2, 2) && (GetWalkFar(SInt32Vec3(sPlace.x, sPlace.y, 0), SInt32Vec3(sParked.sPlace.x, sParked.sPlace.y, 0)) > TRAFFIC_CELL * 5 / 4))
				{
					iSolid++;
				}
				for (uiOther = 0; uiOther < pasPlaces->NumElements(); uiOther++)
				{
					if ((uiOther == ui) || IsPlaceInRoad(pcCity, (uint16)uiOther) || IsPlaceOutside(pcCity, (uint16)uiOther) || (abs(pasPlaces->Get(uiOther)->uiX * TRAFFIC_CELL - sPlace.x) > 3 * TRAFFIC_CELL) || (abs(pasPlaces->Get(uiOther)->uiY * TRAFFIC_CELL - sPlace.y) > 3 * TRAFFIC_CELL))
					{
						continue;
					}
					InitParked(&sOther, pcCity, uiOther);
					iTouched += DoTouch(&sDriven, &sOther) ? 1 : 0;
				}
			}
		}
	}
	gcLogger.Info2(IntToString(iReached), " of ", IntToString(iPlaces), " places can be driven to: ", IntToString(iKerbs), " at kerbs, ", IntToString(iBacked), " backed into from the road; ",
		IntToString(iSolid), " of ", IntToString(iSteps), " steps in something solid, ", IntToString(iTouched), " touch what's parked", NULL);
	AssertTrue(iReached * 10 > iPlaces * 9);
	AssertTrue(iKerbs > 20);
	AssertTrue(iReached - iKerbs > 100);
	AssertInt(0, iWrong);
	AssertTrue(iSolid * 10000 < iSteps);
	AssertTrue(iTouched * 200 < iSteps);		//Where a wall leaves less than a lane to turn in, they pass within a hand's breadth.
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's driven over a kerb but where it's dropped, all as wide as that takes, and the pavement there's concrete.
//
//////////////////////////////////////////////////////////////////////////
static void TestDroppedKerbs(CCity* pcCity, CCityTraffic* pcTraffic)
{
	CDriveWays*	pcWays;
	SDriveWay	sWay;
	SDriveEnd*	psEnd;
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	SInt32Vec2	sLast;
	SInt32Vec2	sCell;
	SInt32Vec2	sStep;
	size		ui;
	int32		iAt;
	int32		iAside;
	int32		iKerbs;
	int32		iWrong;
	uint8		uiKerb;

	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	iKerbs = 0;
	iWrong = 0;
	for (ui = 0; ui < pcCity->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psEnd = pcWays->GetEnd(ui);
		if (!pcWays->IsReached((uint16)ui) || psEnd->bKerb || !pcWays->FindWayOut((uint16)ui, &sWay))
		{
			continue;
		}
		uiKerb = GetSideAfter(pcTraffic->GetNetwork()->GetLane(psEnd->uiLane)->uiSide);
		sStep = GetSideStep(GetSideAfter(uiKerb));
		sLast.Init(-1, -1);
		for (iAt = 0; iAt < sWay.iLength; iAt += TRAFFIC_CELL / 8)
		{
			pcWays->GetSpot(&sWay, iAt, &sPlace, &sHeading);
			if (pcCity->GetLayout()->GetGround(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) <= CG_Street)
			{
				break;
			}
			sLast = sPlace;
		}
		if ((sLast.x < 0) || (pcCity->GetLayout()->GetGround(sLast.x / TRAFFIC_CELL, sLast.y / TRAFFIC_CELL) != CG_Pavement))
		{
			continue;
		}
		iKerbs++;
		for (iAside = -1; iAside <= 1; iAside += 2)
		{
			sCell.Init((sLast.x + sStep.x * iAside * TRAFFIC_CELL * 3 / 8) / TRAFFIC_CELL, (sLast.y + sStep.y * iAside * TRAFFIC_CELL * 3 / 8) / TRAFFIC_CELL);
			iWrong += (IsWayIn(pcCity->GetGrid(), sCell, (ECitySide)uiKerb) && (pcCity->GetGrid()->GetGroundKind(sCell.x, sCell.y) != FK_PavingSlab)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iKerbs > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of a fine cell at the edge of a game cell's ground, clear of a drain and of what's along the sides next to that one.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetEdgeKind(CCityGrid* pcGrid, SInt32Vec2 sCell, ECitySide eSide, int32 z)
{
	STurnedPattern	sPattern;
	SInt32Vec2		sFine;

	sPattern = pcGrid->GetPattern(sCell.x, sCell.y, pcGrid->GetGroundLevel(sCell.x, sCell.y));
	GetSidePlace(eSide, PATTERN_SIZE - 2, 0, &sFine.x, &sFine.y);
	return GetTurnedKind(pcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, sFine.x, sFine.y, z);
}


//////////////////////////////////////////////////////////////////////////
//
// A road has a gutter along every kerb but those that are dropped, for people or for vehicles.
//
//////////////////////////////////////////////////////////////////////////
static void TestGutters(CCity* pcCity)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sKerb;
	int32		iSide;
	int32		iDropped;
	int32		iKerbs;
	int32		iWrong;
	bool		bGutter;

	iDropped = 0;
	iKerbs = 0;
	iWrong = 0;
	for (sCell.y = 0; sCell.y < pcCity->GetLayout()->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < pcCity->GetLayout()->GetWidth(); sCell.x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (pcCity->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street); iSide++)
			{
				sKerb = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
				if (pcCity->GetLayout()->GetGround(sKerb.x, sKerb.y) != CG_Pavement)
				{
					continue;
				}
				bGutter = GetEdgeKind(pcCity->GetGrid(), sCell, (ECitySide)iSide, ROAD_SURFACE_Z) == FK_Gutter;
				if (GetEdgeKind(pcCity->GetGrid(), sKerb, GetOppositeSide((ECitySide)iSide), PAVEMENT_SURFACE_Z) == FK_DroppedKerb)
				{
					iDropped++;
					iWrong += bGutter ? 1 : 0;
				}
				else if (GetEdgeKind(pcCity->GetGrid(), sKerb, GetOppositeSide((ECitySide)iSide), PAVEMENT_SURFACE_Z) == FK_ConcreteKerb)
				{
					iKerbs++;
					iWrong += bGutter ? 0 : 1;
				}
			}
		}
	}
	AssertTrue(iDropped > 100);
	AssertTrue(iKerbs > 1000);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// All along the roads an ambulance can stop: by the pavement, on the road's surface, where nothing else stands and others have room to go round
// it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlacesInRoads(CCity* pcCity, CCityTraffic* pcTraffic, CFootPaths* pcPaths)
{
	CDriveWays*		pcWays;
	SParkingPlace*	psPlace;
	SDriveEnd*		psEnd;
	SInt32Vec3		sMiddle;
	SInt32Vec2		sFoot;
	uint16			ui;
	int32			iPlaces;
	int32			iReached;
	int32			iWrong;

	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	iPlaces = 0;
	iReached = 0;
	iWrong = 0;
	for (ui = 0; ui < pcCity->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = pcCity->GetGrid()->GetParking()->Get(ui);
		psEnd = pcWays->GetEnd(ui);
		if (!IsPlaceInRoad(pcCity, ui))
		{
			iWrong += psEnd->bInRoad ? 1 : 0;
			continue;
		}
		iPlaces++;
		if (!pcWays->IsReached(ui))
		{
			continue;
		}
		iReached++;
		sMiddle = GetParkedMiddle(pcCity->GetGrid(), psPlace);
		sFoot = pcWays->GetFeet()->Get(ui)->sCell;
		iWrong += (psEnd->bInRoad && psEnd->bKerb && (pcCity->GetLayout()->GetGround(psPlace->uiX, psPlace->uiY) <= CG_Street)) ? 0 : 1;
		iWrong += (abs(sMiddle.z - pcPaths->GetRoom()->GetSurface(sMiddle.x / WALK_UNITS, sMiddle.y / WALK_UNITS)) <= 2 * WALK_UNITS) ? 0 : 1;
		iWrong += pcCity->GetGrid()->HasSolid(sMiddle.x / WALK_UNITS, sMiddle.y / WALK_UNITS, sMiddle.z / WALK_UNITS + 2, 2) ? 1 : 0;
		iWrong += (pcCity->GetLayout()->GetGround(sFoot.x, sFoot.y) == CG_Pavement) ? 0 : 1;
	}
	gcLogger.Info2("An ambulance can stop in the road in ", IntToString(iReached), " places of ", IntToString(iPlaces), NULL);
	AssertInt(0, iWrong);
	AssertTrue(iReached * 5 > iPlaces);
	AssertTrue(iReached > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// The lanes of a route join each other, from the one it begins on to the place's own.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoutes(CCity* pcCity, CCityTraffic* pcTraffic)
{
	CDriveWays*			pcWays;
	STrafficJunction*	psJunction;
	uint16				auiLanes[DRIVE_LANES_MOST];
	size				uiNum;
	size				ui;
	uint16				uiTo;
	int32				iFound;
	int32				iAsked;
	int32				iWrong;
	int32				iOut;
	int32				iSide;
	int32				iJoined;
	int32				i;

	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	uiNum = pcCity->GetGrid()->GetParking()->NumElements();
	iFound = 0;
	iAsked = 0;
	iWrong = 0;
	iOut = 0;
	for (ui = 0; ui < uiNum; ui += 7)
	{
		uiTo = (uint16)((ui * 31 + 17) % uiNum);
		if ((uiTo == ui) || !pcWays->IsReached((uint16)ui) || !pcWays->IsReached(uiTo))
		{
			continue;
		}
		iAsked++;
		if (pcWays->GetRoutes()->Find(pcWays->GetEnd(ui)->uiFromLane, pcWays->GetEnd(ui)->iFromAlong, uiTo, auiLanes) == INT32_MAX)
		{
			continue;
		}
		iFound++;
		iWrong += (auiLanes[0] == pcWays->GetEnd(ui)->uiFromLane) ? 0 : 1;
		for (i = 0; auiLanes[i + 1] != CITY_NONE; i++)
		{
			iWrong += (pcTraffic->GetNetwork()->GetLane(auiLanes[i + 1])->uiRoad == TR_Street) ? 0 : 1;
			if (pcTraffic->GetNetwork()->GetLane(auiLanes[i])->uiTo == CITY_NONE)
			{
				//Out of the city and back in by the road's other side.
				iOut++;
				iWrong += ((pcTraffic->GetNetwork()->GetLane(auiLanes[i + 1])->uiFrom == CITY_NONE) && (pcTraffic->GetNetwork()->GetLane(auiLanes[i + 1])->uiSide == GetOppositeSide(pcTraffic->GetNetwork()->GetLane(auiLanes[i])->uiSide))) ? 0 : 1;
				continue;
			}
			psJunction = pcTraffic->GetNetwork()->GetJunction(pcTraffic->GetNetwork()->GetLane(auiLanes[i])->uiTo);
			iJoined = 0;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				iJoined += ((psJunction->aauiOut[iSide][0] == auiLanes[i + 1]) || (psJunction->aauiOut[iSide][1] == auiLanes[i + 1])) ? 1 : 0;
			}
			iWrong += (iJoined == 1) ? 0 : 1;
		}
		iWrong += (auiLanes[i] == pcWays->GetEnd(uiTo)->uiLane) ? 0 : 1;
	}
	gcLogger.Info2(IntToString(iFound), " of ", IntToString(iAsked), " routes found, that leave the city ", IntToString(iOut), " times", NULL);
	AssertInt(0, iWrong);
	AssertInt(iAsked, iFound);
	AssertTrue(iOut <= iFound / 2);		//Of a town this small many roads are only turned round on past its edge.
}


//////////////////////////////////////////////////////////////////////////
//
// The ways from one place to all others, looked for at once, are as long as each of them by itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestReached(CDriveWays* pcWays, uint16 uiPlaces)
{
	uint16	uiFrom;
	uint16	uiTo;
	int32	iSame;
	int32	iOther;

	iSame = 0;
	iOther = 0;
	for (uiFrom = 3; uiFrom < uiPlaces; uiFrom += uiPlaces / 5)
	{
		for (uiTo = 0; uiTo < uiPlaces; uiTo += 5)
		{
			pcWays->GetRoutes()->ReachFrom(uiFrom);
			if (pcWays->GetRoutes()->GetTicksReached(uiTo) == pcWays->GetRoutes()->GetTicks(uiFrom, uiTo))
			{
				iSame++;
			}
			else
			{
				iOther++;
			}
		}
	}
	AssertInt(0, iOther);
	AssertTrue(iSame > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles go from place to place all over a city that has its people and its other traffic about.  Every one gets there, to a place
// that's its own, and touches neither another that drives nor one that's parked, and nobody's run over.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrips(CCity* pcCity)
{
	CArrayTemplate<int32>	aiHeld;			//By place: whether something stands there or is on its way there.
	CArrayTemplate<int32>	aiBegan;		//By vehicle: when it set off.
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CCityWalkers*			pcWalkers;
	COwnedVehicles*			pcOwned;
	SCityVehicle*			psVehicle;
	SCityVehicle			sParked;
	SCityWalker*			psWalker;
	size					uiPlaces;
	size					uiFirst;
	size					ui;
	size					uiPlace;
	uint32					uiRandom;
	uint16					uiFrom;
	uint16					uiTo;
	uint16					uiWho;
	int32					iTick;
	int32					iOut;
	int32					iThere;
	int32					iTouching;
	int32					iParked;
	int32					iRunOver;
	int32					iSqueezed;		//Past one that stands half across the pavement.
	int32					iLongest;
	int32					iRefused;
	int64					iTicks;
	bool					bScooter;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, TEST_TRIPS_PEOPLE, TEST_TRIPS_OTHERS);
	StopDriving(&pSimulation);
	pcTraffic = pSimulation->GetTraffic();
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	pcOwned = pSimulation->GetBehaviour()->GetVehicles();
	uiPlaces = pcCity->GetGrid()->GetParking()->NumElements();
	InitFilled(&aiHeld, uiPlaces, 0);
	InitFilled(&aiBegan, pcTraffic->NumVehicles(), -1);
	for (ui = 0; ui < pcOwned->NumVehicles(); ui++)
	{
		*aiHeld.Get(pcOwned->Get(ui)->uiPlace) = 1;
	}
	uiFirst = pcTraffic->NumVehicles() - pcTraffic->GetTrips()->Num();
	uiRandom = 12345;
	iOut = 0;
	iThere = 0;
	iTouching = 0;
	iParked = 0;
	iRunOver = 0;
	iSqueezed = 0;
	iLongest = 0;
	iRefused = 0;
	iTicks = 0;
	for (iTick = 0; iTick < TEST_TRIPS_TICKS; iTick++)
	{
		if ((iTick < TEST_TRIPS_SETS_OFF) && (iOut < TEST_TRIPS_AT_ONCE) && ((iTick & 7) == 0))
		{
			uiRandom = uiRandom * 1103515245 + 12345;
			uiFrom = (uint16)((uiRandom >> 8) % pcOwned->NumOffRoads());
			uiRandom = uiRandom * 1103515245 + 12345;
			uiTo = (uint16)((uiRandom >> 8) % pcOwned->NumOffRoads());
			bScooter = pcOwned->GetPlace(uiFrom)->uiKeptFor == VK_Scooter;
			if ((*aiHeld.Get(uiFrom) == 1) && (*aiHeld.Get(uiTo) == 0) && ((pcOwned->GetPlace(uiTo)->uiKeptFor == VK_Scooter) == bScooter) && pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiFrom) && pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiTo))
			{
				uiWho = pcTraffic->GetTrips()->SetOff(bScooter ? (uint8)VK_Scooter : (uint8)((uiRandom >> 20) % VEHICLE_KINDS), 1, uiFrom, uiTo);
				iRefused += (uiWho == CITY_NONE) ? 1 : 0;
				if (uiWho != CITY_NONE)
				{
					*aiHeld.Get(uiFrom) = 0;
					*aiHeld.Get(uiTo) = 2;
					*aiBegan.Get(uiWho) = iTick;
					iOut++;
				}
			}
		}
		pSimulation->Tick();
		for (ui = uiFirst; ui < pcTraffic->NumVehicles(); ui++)
		{
			if ((*aiBegan.Get(ui) >= 0) && pcTraffic->GetTrips()->IsThere((uint16)ui))
			{
				iThere++;
				iOut--;
				iTicks += iTick - *aiBegan.Get(ui);
				iLongest = Greater(iLongest, iTick - *aiBegan.Get(ui));
				*aiBegan.Get(ui) = -1;
				uiTo = pcTraffic->GetTrips()->Get((uint16)ui)->uiTo;
				if (pcTraffic->GetTrips()->IsStandingIn(uiTo))
				{
					pcTraffic->GetTrips()->TakeAway(uiTo);		//It's still in its lane.
					*aiHeld.Get(uiTo) = 0;
				}
				else
				{
					pcTraffic->GetTrips()->End((uint16)ui);
					*aiHeld.Get(uiTo) = 1;
				}
			}
		}
		if ((iTick & 7) != 0)
		{
			continue;
		}
		iTouching += CountTouching(pcTraffic);
		for (ui = uiFirst; ui < pcTraffic->NumVehicles(); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			for (uiPlace = 0; pcTraffic->IsAbout(psVehicle) && (uiPlace < pcOwned->NumOffRoads()); uiPlace++)		//What's in the road is a vehicle of the traffic's.
			{
				if ((*aiHeld.Get(uiPlace) == 1) && !IsPlaceOutside(pcCity, (uint16)uiPlace))
				{
					InitParked(&sParked, pcCity, uiPlace);
					if (GetWalkFar(sParked.sPlace, psVehicle->sPlace) < 3 * TRAFFIC_CELL)
					{
						iParked += DoTouch(psVehicle, &sParked) ? 1 : 0;
					}
				}
			}
			for (uiPlace = 0; pcTraffic->IsAbout(psVehicle) && (uiPlace < pcWalkers->NumWalking()); uiPlace++)
			{
				psWalker = pcWalkers->Get(pcWalkers->GetWalking(uiPlace));
				if ((psWalker->uiLeg == WK_Street) && (GetWalkFar(psWalker->sPlace, psVehicle->sPlace) < 2 * TRAFFIC_CELL) && IsUnderVehicle(psVehicle, psWalker->sPlace.x, psWalker->sPlace.y))
				{
					iRunOver += (psVehicle->iSpeed != 0) ? 1 : 0;
					iSqueezed += (psVehicle->iSpeed == 0) ? 1 : 0;
				}
			}
		}
	}
	gcLogger.Info2(IntToString(iThere), " trips, ", IntToString((int32)(iTicks / Greater(iThere, 1))), " ticks each and ", IntToString(iLongest), " at most, ", IntToString(iOut), " still on their way, ", IntToString(iRefused), " refused; touching: ",
		IntToString(iTouching), " driving, ", IntToString(iParked), " parked, ", IntToString(iRunOver), " people, and ", IntToString(iSqueezed), " squeezed past one that stood", NULL);
	AssertTrue(iThere > 100);
	AssertInt(0, iOut);
	AssertInt(0, iRefused);
	AssertTrue(iTouching <= 20);		//Of 3,000 times that all of them are looked at: corners that pass each other.
	AssertTrue(iParked <= 40);			//In 16 cities it was from 18 to 38,
	AssertTrue(iRunOver <= 8);			//In 12 cities it was from none to 6: whoever walks along the kerb as something pulls out from beside it.
	AssertTrue(iSqueezed <= 45);		//In 22 cities it was from none to 39, with half of them under 10.
	aiBegan.Kill();
	aiHeld.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What's beyond the edge of the city comes in by the road that it's at, parks, and goes out again by a road.  It's seen only in between.
//
//////////////////////////////////////////////////////////////////////////
static void TestOutside(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CDriveWays*				pcWays;
	COwnedVehicles*			pcOwned;
	SCityVehicle*			psVehicle;
	SParkingPlace*			psOutside;
	uint16					auiTrip[TEST_OUTSIDE_AT_ONCE];
	uint16					auiOutside[TEST_OUTSIDE_AT_ONCE];
	uint16					auiPlace[TEST_OUTSIDE_AT_ONCE];
	bool					abIn[TEST_OUTSIDE_AT_ONCE];		//It has been seen in the city.
	uint16					uiPlace;
	uint16					uiOutsides;
	int32					iReached;
	int32					iNum;
	int32					iTouching;
	int32					iThere;
	int32					iElsewhere;		//Seen first, or last, far from the road that it comes in or goes out by.
	int32					iWay;
	int32					iTick;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, 0, TEST_TRIPS_OTHERS);
	pcTraffic = pSimulation->GetTraffic();
	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	pcOwned = pSimulation->GetBehaviour()->GetVehicles();
	iReached = 0;
	uiOutsides = 0;
	iNum = 0;
	uiPlace = 0;
	for (i = 0; i < (int32)pcOwned->NumPlaces(); i++)
	{
		if (pcOwned->GetPlace(i)->uiKeptFor != PARKING_OUTSIDE)
		{
			continue;
		}
		uiOutsides++;
		iReached += pcWays->IsReached((uint16)i) ? 1 : 0;
		AssertFalse(pcOwned->IsFreeForKind((uint16)i, VK_Car));
		for (; (uiPlace < pcOwned->NumOffRoads()) && !pcOwned->IsFreeForKind(uiPlace, VK_Car); uiPlace += TEST_OUTSIDE_APART)
		{
		}
		if (pcWays->IsReached((uint16)i) && (iNum < TEST_OUTSIDE_AT_ONCE) && (uiPlace < pcOwned->NumOffRoads()))
		{
			auiOutside[iNum] = (uint16)i;
			auiPlace[iNum] = uiPlace;
			uiPlace += TEST_OUTSIDE_APART;
			iNum++;
		}
	}
	AssertTrue(uiOutsides > 0);
	AssertInt(uiOutsides, iReached);
	AssertTrue(iNum > 4);

	iTouching = 0;
	iElsewhere = 0;
	for (iWay = 0; iWay < 2; iWay++)
	{
		for (i = 0; i < iNum; i++)
		{
			auiTrip[i] = pcTraffic->GetTrips()->SetOff(VK_Car, 1, (iWay == 0) ? auiOutside[i] : auiPlace[i], (iWay == 0) ? auiPlace[i] : auiOutside[i]);
			AssertTrue(auiTrip[i] != CITY_NONE);
			abIn[i] = false;
		}
		iThere = 0;
		for (iTick = 0; (iTick < TEST_OUTSIDE_TICKS) && (iThere < iNum); iTick++)
		{
			pSimulation->Tick();
			iTouching += CountTouching(pcTraffic);
			iThere = 0;
			for (i = 0; i < iNum; i++)
			{
				psVehicle = pcTraffic->GetVehicle(auiTrip[i]);
				psOutside = pcOwned->GetPlace(auiOutside[i]);
				iThere += pcTraffic->GetTrips()->IsThere(auiTrip[i]) ? 1 : 0;
				if ((iWay == 0) && !abIn[i] && pcTraffic->IsAbout(psVehicle))
				{
					abIn[i] = true;
					iElsewhere += (abs(psVehicle->sPlace.x / TRAFFIC_CELL - psOutside->uiX) + abs(psVehicle->sPlace.y / TRAFFIC_CELL - psOutside->uiY) > TEST_OUTSIDE_BY) ? 1 : 0;
				}
				if ((iWay == 1) && !abIn[i] && pcTraffic->GetTrips()->IsThere(auiTrip[i]))
				{
					abIn[i] = true;
					iElsewhere += (abs(psVehicle->sPlace.x / TRAFFIC_CELL - psOutside->uiX) + abs(psVehicle->sPlace.y / TRAFFIC_CELL - psOutside->uiY) > TEST_OUTSIDE_BY) ? 1 : 0;
					AssertFalse(pcTraffic->IsAbout(psVehicle));
				}
			}
		}
		gcLogger.Info2(IntToString(iThere), " of ", IntToString(iNum), (iWay == 0) ? " came in from outside in " : " went out of the city in ", IntToString(iTick), " ticks, of ", IntToString((int32)uiOutsides), " places there, and ", IntToString(iTouching), " times two touched", NULL);
		AssertInt(iNum, iThere);
		for (i = 0; i < iNum; i++)
		{
			pcTraffic->GetTrips()->End(auiTrip[i]);
		}
	}
	AssertInt(0, iElsewhere);
	AssertInt(0, iTouching);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A place at the same lane's kerb, for one that comes along that before it gets to iAlong.  CITY_NONE if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindKerbBefore(CCityTraffic* pcTraffic, size uiPlaces, uint16 uiLane, int32 iAlong)
{
	SDriveEnd*	psEnd;
	uint16		uiPlace;

	for (uiPlace = 0; uiPlace < uiPlaces; uiPlace++)
	{
		psEnd = pcTraffic->GetTrips()->GetDriveWays()->GetEnd(uiPlace);
		if (pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiPlace) && psEnd->bKerb && (psEnd->uiLane == uiLane) && (psEnd->iAlong < iAlong - 2 * TEST_BEFORE_APART))
		{
			return uiPlace;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void FinishTrip(CCitySimulation* pcSimulation, uint16 uiTrip)
{
	int32	iTick;

	for (iTick = 0; (iTick < TEST_TRIPS_TICKS) && !pcSimulation->GetTraffic()->GetTrips()->IsThere(uiTrip); iTick++)
	{
		pcSimulation->Tick();
	}
	pcSimulation->GetTraffic()->GetTrips()->End(uiTrip);
}


//////////////////////////////////////////////////////////////////////////
//
// One comes out into a lane between the junction and another that the junction has let in already.  That one's to give its leave
// back, or neither would ever go: the junction would wait for the one behind, and that for the one before it.
//
//////////////////////////////////////////////////////////////////////////
static void TestComesOutBefore(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	SCityVehicle*			psBehind;
	SDriveEnd*				psEnd;
	size					uiPlaces;
	uint16					uiPlace;
	uint16					uiBefore;
	uint16					uiTo;
	uint16					uiTrip;
	uint16					uiBehind;
	int32					iTick;
	int32					iTimes;
	int32					iKept;
	int32					iStuck;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, TEST_BEFORE_PEOPLE, TEST_TRIPS_OTHERS);
	StopDriving(&pSimulation);
	pcTraffic = pSimulation->GetTraffic();
	uiPlaces = pSimulation->GetBehaviour()->GetVehicles()->NumOffRoads();
	iTimes = 0;
	iKept = 0;
	iStuck = 0;
	for (uiPlace = 0; (uiPlace < uiPlaces) && (iTimes < TEST_BEFORE_TIMES) && (iStuck == 0); uiPlace++)
	{
		psEnd = pcTraffic->GetTrips()->GetDriveWays()->GetEnd(uiPlace);
		uiTo = (uint16)((uiPlace + uiPlaces / 2) % uiPlaces);
		if (!pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiPlace) || !pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiTo) || !psEnd->bKerb || (pcTraffic->GetNetwork()->GetLane(psEnd->uiLane)->uiTo == CITY_NONE) ||
			(psEnd->iAlong < pcTraffic->GetNetwork()->GetLane(psEnd->uiLane)->iLength - TEST_BEFORE_ENDS))
		{
			continue;
		}
		uiBefore = FindKerbBefore(pcTraffic, uiPlaces, psEnd->uiLane, psEnd->iAlong);
		uiBehind = (uiBefore != CITY_NONE) ? pcTraffic->GetTrips()->SetOff(VK_Car, 1, uiBefore, uiTo) : (uint16)CITY_NONE;
		if (uiBehind == CITY_NONE)
		{
			continue;
		}
		psBehind = pcTraffic->GetVehicle(uiBehind);
		for (iTick = 0; (iTick < TEST_BEFORE_TICKS) && !((psBehind->uiLane == psEnd->uiLane) && psBehind->bLetIn); iTick++)
		{
			pSimulation->Tick();
		}
		uiTrip = (iTick < TEST_BEFORE_TICKS) ? pcTraffic->GetTrips()->SetOff(VK_Car, 1, uiPlace, uiBefore) : (uint16)CITY_NONE;
		if (uiTrip != CITY_NONE)
		{
			psBehind->iAlong = psEnd->iAlong - TEST_BEFORE_APART;		//As if it had stopped to let the other one out.
			psBehind->iSpeed = 0;
			pSimulation->Tick();
			if (psBehind->uiAhead == uiTrip)
			{
				iTimes++;
				iKept += psBehind->bLetIn ? 1 : 0;
				for (iTick = 0; (iTick < TEST_BEFORE_GONE) && (psBehind->uiLane == psEnd->uiLane); iTick++)
				{
					pSimulation->Tick();
				}
				iStuck += (psBehind->uiLane == psEnd->uiLane) ? 1 : 0;
			}
		}
		if (iStuck == 0)
		{
			FinishTrip(&pSimulation, uiBehind);
		}
		if ((iStuck == 0) && (uiTrip != CITY_NONE))
		{
			FinishTrip(&pSimulation, uiTrip);
		}
	}
	gcLogger.Info2(IntToString(iTimes), " came out before one that was let in, which kept its leave ", IntToString(iKept), " times and was stuck ", IntToString(iStuck), NULL);
	AssertInt(0, iKept);
	AssertInt(0, iStuck);
	AssertInt(TEST_BEFORE_TIMES, iTimes);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A stretch of a lane has nowhere to park along it just when none of all the places is there.
//
//////////////////////////////////////////////////////////////////////////
static void TestKerbsFree(CCityTraffic* pcTraffic)
{
	CDriveWays*		pcWays;
	SDriveEnd*		psEnd;
	uint16			uiLane;
	size			ui;
	int32			iFrom;
	int32			iFree;
	int32			iTaken;
	int32			iWrong;
	bool			bFree;

	pcWays = pcTraffic->GetTrips()->GetDriveWays();
	iFree = 0;
	iTaken = 0;
	iWrong = 0;
	for (uiLane = 0; uiLane < pcTraffic->GetNetwork()->NumLanes(); uiLane++)
	{
		for (iFrom = 0; iFrom < pcTraffic->GetNetwork()->GetLane(uiLane)->iLength; iFrom += TRAFFIC_CELL * 2)
		{
			bFree = true;
			for (ui = 0; ui < pcWays->NumEnds(); ui++)
			{
				psEnd = pcWays->GetEnd(ui);
				bFree = bFree && ((psEnd->uiLane != uiLane) || psEnd->bInRoad || psEnd->bOutside || (psEnd->iAlong <= iFrom) || (psEnd->iAlong >= iFrom + TRAFFIC_CELL * 3));
			}
			iFree += bFree ? 1 : 0;
			iTaken += bFree ? 0 : 1;
			iWrong += (pcWays->IsKerbFree(uiLane, iFrom, iFrom + TRAFFIC_CELL * 3) == bFree) ? 0 : 1;
		}
	}
	AssertTrue(iFree > 0);
	AssertTrue(iTaken > 0);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestDriveWays(void)
{
	CCity			cCity;
	CFootPaths		cPaths;
	CCityTraffic	cTraffic;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 10, 256, 256);
	InitTestPaths(&cPaths, &cCity);
	cTraffic.Init();
	cTraffic.Make(&cCity, &cPaths, 1);
	TestWays(&cCity, &cTraffic, &cPaths);
	TestDroppedKerbs(&cCity, &cTraffic);
	TestGutters(&cCity);
	TestPlacesInRoads(&cCity, &cTraffic, &cPaths);
	TestKerbsFree(&cTraffic);
	TestRoutes(&cCity, &cTraffic);
	TestReached(cTraffic.GetTrips()->GetDriveWays(), (uint16)cCity.GetGrid()->GetParking()->NumElements());
	cTraffic.Kill();
	cPaths.Kill();
	TestTrips(&cCity);
	TestOutside(&cCity);
	TestComesOutBefore(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

