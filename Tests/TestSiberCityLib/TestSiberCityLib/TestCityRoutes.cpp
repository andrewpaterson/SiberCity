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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BuildingCrossings.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityWalkers.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// Each part of a trip begins where the one before it ends, or on the other
// side of a door or a crossing's own end.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBreaks(CArrayTemplate<SRouteLeg>* pasRoute, SPlace sFrom, SPlace sTo)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	size		ui;
	int32		iBreaks;

	if (pasRoute->IsEmpty())
	{
		return 1;
	}
	iBreaks = pasRoute->Get(0)->sFrom.Is(sFrom) ? 0 : 1;
	iBreaks += pasRoute->Tail()->sTo.Is(sTo) ? 0 : 1;
	for (ui = 1; ui < pasRoute->NumElements(); ui++)
	{
		sOne = GetPlaceCell(pasRoute->Get(ui - 1)->sTo);
		sOther = GetPlaceCell(pasRoute->Get(ui)->sFrom);
		iBreaks += (abs(sOne.x - sOther.x) + abs(sOne.y - sOther.y) > 1) ? 1 : 0;
		iBreaks += (GetPlaceStorey(pasRoute->Get(ui - 1)->sTo) != GetPlaceStorey(pasRoute->Get(ui)->sFrom)) ? 1 : 0;
	}
	return iBreaks;
}


/** A walkway or a bridge joins two doors, by steps that can be walked up, and there's a floor all the way and nothing to be walked through. **/
static void TestCrossings(STestCity* psCity)
{
	CCityGrid*		pcGrid;
	SRoomCrossing*	psCrossing;
	SInt32Vec3		sSpot;
	size			ui;
	int32			iWalkways;
	int32			iBridges;
	int32			iWrong;
	int32			iWide;
	int32			i;
	int32			z;

	pcGrid = psCity->cCity.GetGrid();
	AssertSize(0, psCity->cCity.GetMade()->uiCrossingsBlocked);
	AssertTrue(psCity->cCity.GetRooms()->NumCrossings() > 4);
	AssertSize(psCity->cCity.GetRooms()->NumCrossings(), psCity->cRoutes.NumCrossings());
	iWalkways = 0;
	iBridges = 0;
	iWrong = 0;
	for (ui = 0; ui < psCity->cRoutes.NumCrossings(); ui++)
	{
		psCrossing = &psCity->cRoutes.GetCrossing(ui)->sCrossing;
		iWide = GetCrossingWidth(psCrossing);
		iWalkways += (psCrossing->uiKind == CX_Walkway) ? 1 : 0;
		iBridges += (psCrossing->uiKind == CX_Bridge) ? 1 : 0;
		iWrong += (GetCrossingFloor(pcGrid, psCrossing, iWide) == pcGrid->GetGroundHeight(psCrossing->asEnds[1].x, psCrossing->asEnds[1].y) + psCrossing->uiStorey * LEVELS_IN_STOREY * PATTERN_SIZE + PROP_FOOT) ? 0 : 1;
		for (i = 1; i < iWide; i++)
		{
			iWrong += (abs(GetCrossingFloor(pcGrid, psCrossing, i) - GetCrossingFloor(pcGrid, psCrossing, i - 1)) <= 2) ? 0 : 1;
			sSpot = psCity->cRoutes.GetSpotOver(ui, i);
			sSpot.Init(sSpot.x / WALK_UNITS, sSpot.y / WALK_UNITS, sSpot.z / WALK_UNITS);
			iWrong += (pcGrid->GetPatternKind(sSpot.x, sSpot.y, sSpot.z - 1) == ((psCrossing->uiKind == CX_Walkway) ? FK_CatwalkGrating : FK_TreadPlate)) ? 0 : 1;
			for (z = 0; z < PERSON_HEIGHT; z++)
			{
				iWrong += (pcGrid->GetKind(sSpot.x, sSpot.y, sSpot.z + z) == FK_Air) ? 0 : 1;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iWalkways > 0);
	AssertTrue(iBridges > 0);
}


/** From one building to the one over the road is by the walkway or the bridge between them, and it's walked on in sight from end to end. **/
static void TestRouteOver(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CCityWalkers				cWalkers;
	SCityWalker*				psWalker;
	SRouteCrossing*				psCrossing;
	SInt32Vec3					sLast;
	size						ui;
	int32						iWrong;
	int32						iTicks;
	int32						iFar;
	int32						iEnd;
	bool						bThere;

	asRoute.Init();
	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 1);
	psWalker = cWalkers.Get(0);
	iWrong = 0;
	for (ui = 0; ui < psCity->cRoutes.NumCrossings(); ui++)
	{
		psCrossing = psCity->cRoutes.GetCrossing(ui);
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			psCity->cRoutes.Plan(&asRoute, psCrossing->asPlaces[iEnd], psCrossing->asPlaces[1 - iEnd]);
			iWrong += CountBreaks(&asRoute, psCrossing->asPlaces[iEnd], psCrossing->asPlaces[1 - iEnd]);
			AssertSize(3, asRoute.NumElements());
			AssertInt(RL_Over, asRoute.Get(1)->uiKind);

			cWalkers.SetShown(psCrossing->sCrossing.asEnds[0], 20);
			cWalkers.Start(0, psCrossing->asPlaces[iEnd], psCrossing->asPlaces[1 - iEnd]);
			bThere = cWalkers.Advance(0, 1);
			sLast = psWalker->sPlace;
			iFar = 0;
			for (iTicks = 0; !bThere && (iTicks < 2000); iTicks++)
			{
				bThere = cWalkers.Advance(0, 1);
				if (cWalkers.IsSeen(0) && (psWalker->uiLeg == WK_Over))
				{
					//They never jump.
					iFar++;
					iWrong += (GetWalkFar(psWalker->sPlace, sLast) > psWalker->uiPace) ? 1 : 0;
					iWrong += (abs(psWalker->sPlace.z - sLast.z) > WALK_UNITS) ? 1 : 0;
				}
				sLast = psWalker->sPlace;
			}
			iWrong += bThere ? 0 : 1;
			iWrong += cWalkers.GetPlace(0).Is(psCrossing->asPlaces[1 - iEnd]) ? 0 : 1;
			AssertTrue(iFar > 0);
			cWalkers.Stop(0);
		}
	}
	AssertInt(0, iWrong);
	cWalkers.Kill();
	asRoute.Kill();
}


/** From any door to any other there's a way with no breaks, by another building only where that's shorter. **/
static void TestRoutesBetween(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SInt32Vec2>	asWay;
	SRouteCrossing*				psCrossing;
	SStreetDoor*				psDoor;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiDoor;
	size						ui;
	size						uiLeg;
	int32						iWrong;
	int32						iLonger;
	int32						iOver;
	int32						iStreet;

	asRoute.Init();
	asWay.Init();
	iWrong = 0;
	iLonger = 0;
	iOver = 0;
	for (ui = 0; ui < psCity->cRoutes.NumCrossings(); ui++)
	{
		psCrossing = psCity->cRoutes.GetCrossing(ui);
		for (uiDoor = ui % 7; uiDoor < psCity->cWays.GetDoors()->NumDoors(); uiDoor += 7)
		{
			psDoor = psCity->cWays.GetDoors()->Get(uiDoor);
			sFrom = (uiDoor % 2 == 0) ? psCrossing->asPlaces[0] : MakeCityPlace(psDoor->sInside, 0);
			sTo = (uiDoor % 2 == 0) ? MakeCityPlace(psDoor->sInside, 0) : psCrossing->asPlaces[1];
			if ((psCity->cWays.GetDoors()->GetDoorOf(sFrom) == CITY_NONE) || (psCity->cWays.GetDoors()->GetDoorOf(sTo) == CITY_NONE) || psCity->cWays.IsSameLot(sFrom, sTo))
			{
				continue;
			}
			psCity->cRoutes.Plan(&asRoute, sFrom, sTo);
			iWrong += CountBreaks(&asRoute, sFrom, sTo);
			iStreet = -1;
			for (uiLeg = 0; uiLeg < asRoute.NumElements(); uiLeg++)
			{
				iOver += (asRoute.Get(uiLeg)->uiKind == RL_Over) ? 1 : 0;
				if (asRoute.Get(uiLeg)->uiKind == RL_Street)
				{
					iStreet = psCity->cPaths.FindWay(&asWay, GetPlaceCell(asRoute.Get(uiLeg)->sFrom), GetPlaceCell(asRoute.Get(uiLeg)->sTo)) ? (int32)asWay.NumElements() : 0;
				}
			}

			//The least that's walked indoors to go by a crossing is its own length.
			if ((asRoute.NumElements() > 3) && (iStreet >= 0) &&
				psCity->cPaths.FindWay(&asWay, psCity->cWays.GetDoors()->Get(psCity->cWays.GetDoors()->GetDoorOf(sFrom))->sOutside, psCity->cWays.GetDoors()->Get(psCity->cWays.GetDoors()->GetDoorOf(sTo))->sOutside))
			{
				iLonger += (iStreet >= (int32)asWay.NumElements() + 60) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iLonger);
	AssertTrue(iOver > 10);
	asWay.Kill();
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From one room of a building to another there's a way that's seen on every leg, by the street if there's none inside.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoutesInOneLot(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SIndoorStep>	asSteps;
	CArrayTemplate<SInt32Vec2>	asWay;
	SLotRooms*					psLot;
	SCityRoom*					psFrom;
	SCityRoom*					psTo;
	SRouteLeg*					psLeg;
	SInt32Vec2					sStand;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiLot;
	size						uiFrom;
	size						uiTo;
	size						uiLeg;
	int32						iTried;
	int32						iWrong;
	int32						iNoWay;
	int32						iByStreet;

	asRoute.Init();
	asSteps.Init();
	asWay.Init();
	iTried = 0;
	iWrong = 0;
	iNoWay = 0;
	iByStreet = 0;
	for (uiLot = 0; uiLot < psCity->cCity.GetRooms()->NumLots(); uiLot++)
	{
		psLot = psCity->cCity.GetRooms()->GetLot(uiLot);
		if (psLot->uiFirstCell == UINT32_MAX)
		{
			continue;			//It has no rooms, nor a count of them.
		}
		for (uiFrom = psLot->uiFirstRoom; uiFrom < (size)psLot->uiFirstRoom + psLot->uiRooms; uiFrom += 5)
		{
			uiTo = psLot->uiFirstRoom + (uiFrom * 7 + 3) % psLot->uiRooms;
			psFrom = psCity->cCity.GetRooms()->GetRoom(uiFrom);
			psTo = psCity->cCity.GetRooms()->GetRoom(uiTo);
			sStand.Init(psFrom->uiX * PATTERN_SIZE + psFrom->uiWidth * PATTERN_SIZE / 2, psFrom->uiY * PATTERN_SIZE + psFrom->uiDepth * PATTERN_SIZE / 2);
			sFrom = MakeCityPlace(sStand, psFrom->uiStorey);
			sStand.Init(psTo->uiX * PATTERN_SIZE + psTo->uiWidth * PATTERN_SIZE / 2, psTo->uiY * PATTERN_SIZE + psTo->uiDepth * PATTERN_SIZE / 2);
			sTo = MakeCityPlace(sStand, psTo->uiStorey);
			if ((uiFrom == uiTo) || (psCity->cWays.GetDoors()->GetDoorOf(sFrom) == CITY_NONE) || (psCity->cWays.GetDoors()->GetDoorOf(sTo) == CITY_NONE) || !psCity->cWays.GetFloors()->CanStand(sFrom) || !psCity->cWays.GetFloors()->CanStand(sTo))
			{
				continue;
			}
			iTried++;
			psCity->cRoutes.Plan(&asRoute, sFrom, sTo);
			iWrong += CountBreaks(&asRoute, sFrom, sTo);
			iByStreet += (asRoute.NumElements() > 1) ? 1 : 0;
			for (uiLeg = 0; uiLeg < asRoute.NumElements(); uiLeg++)
			{
				psLeg = asRoute.Get(uiLeg);
				if (psLeg->uiKind == RL_Indoors)
				{
					iNoWay += psCity->cWays.FindWay(&asSteps, psLeg->sFrom, psLeg->sTo) ? 0 : 1;
				}
				else if (psLeg->uiKind == RL_Street)
				{
					iNoWay += psCity->cPaths.FindWay(&asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo)) ? 0 : 1;
				}
			}
		}
	}
	gcLogger.Info2("From room to room of a building: ", IntToString(iTried), " ways, ", IntToString(iByStreet), " by the street, and ", IntToString(iNoWay), " parts of them with no way", NULL);
	AssertTrue(iTried > 200);
	AssertInt(0, iWrong);
	AssertTrue(iNoWay * 150 <= iTried);		//The middle of a room may be a corner that's shut in by its furniture.
	asWay.Kill();
	asSteps.Kill();
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing that stands in a street is in the way of what goes over it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCrossingsClear(void)
{
	CCity		cCity;
	uint32		uiSeed;
	size		uiCrossings;

	uiCrossings = 0;
	for (uiSeed = 5; uiSeed < 8; uiSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, uiSeed, 256, 256);
		AssertSize(0, cCity.GetMade()->uiCrossingsBlocked);
		uiCrossings += cCity.GetRooms()->NumCrossings();
		cCity.Kill();
	}
	AssertTrue(uiCrossings > 20);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRoutes(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 4, 256, 256);

	TestCrossings(&sCity);
	TestRouteOver(&sCity);
	TestRoutesBetween(&sCity);
	TestRoutesInOneLot(&sCity);

	KillTestCity(&sCity);
	TestCrossingsClear();
	ObjectsKill(false);
	TestStatistics();
}
