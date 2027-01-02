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


#define TEST_CROSSINGS_APART	24	//Game cells.
#define TEST_THROUGH_WORTH		40	//Fine cells: whoever's spared more than that goes through.


#define TEST_OPEN_WAYS		100		//Of each kind of ground.
#define TEST_DOOR_TRIPS		300		//In by the door that's the best.
#define TEST_BETWEEN		60		//Sets of ends that a way's looked for between,
#define TEST_BETWEEN_ENDS	5		//and how many are in each,
#define TEST_BETWEEN_FAR	400		//with up to this much further beyond them, in fine cells.
#define TEST_OPEN_FAR		24		//Game cells.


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
// In a straight line, in 16ths of what they're in.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetStraightFar(SInt32Vec2 sOne, SInt32Vec2 sOther)
{
	int64	iX;
	int64	iY;

	iX = sOne.x - sOther.x;
	iY = sOne.y - sOther.y;
	return (int32)SquareRoot((iX * iX + iY * iY) * 256);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a trip is on foot, in fine cells, as it's walked.  -1 if a part of it has no way.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRouteFar(STestCity* psCity, CArrayTemplate<SRouteLeg>* pasRoute)
{
	CArrayTemplate<SInt32Vec2>	asWay;
	CArrayTemplate<SIndoorStep>	asSteps;
	SRouteLeg*					psLeg;
	SInt32Vec2					sAt;
	size						ui;
	size						uiStep;
	int32						iFar;

	asWay.Init();
	asSteps.Init();
	iFar = 0;
	for (ui = 0; (ui < pasRoute->NumElements()) && (iFar >= 0); ui++)
	{
		psLeg = pasRoute->Get(ui);
		if (psLeg->uiKind == RL_Street)
		{
			iFar = psCity->cPaths.FindWay(&asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo)) ? iFar + psCity->cPaths.GetFoundFar() : -1;
		}
		else if (psLeg->uiKind == RL_Over)
		{
			iFar += GetCellsApart(GetPlaceFine(psLeg->sFrom), GetPlaceFine(psLeg->sTo));
		}
		else if (psCity->cWays.FindWay(&asSteps, psLeg->sFrom, psLeg->sTo))
		{
			sAt = GetPlaceFine(psLeg->sFrom);
			for (uiStep = 0; uiStep < asSteps.NumElements(); uiStep++)
			{
				iFar += GetStraightFar(sAt, asSteps.Get(uiStep)->sPlace) / 16;
				sAt = asSteps.Get(uiStep)->sPlace;
			}
		}
		else
		{
			iFar = -1;
		}
	}
	asSteps.Kill();
	asWay.Kill();
	return iFar;
}


/** Nobody walks any further than they would by the middle of the door that's nearest their own room at each end, and many go by another of their building's
because it's shorter. **/
static void TestShortestDoors(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SRouteLeg>	asPlain;
	CArrayTemplate<SPlace>		asPlaces;
	SRouteLeg					sLeg;
	SCityRoom*					psRoom;
	SPlace						sPlace;
	SPlace						sFrom;
	SPlace						sTo;
	uint16						uiOut;
	uint16						uiIn;
	size						ui;
	size						uiOther;
	int32						iTried;
	int32						iLonger;
	int32						iShorter;
	int32						iFar;
	int32						iPlain;
	int64						iAll;
	int64						iAllPlain;

	asRoute.Init();
	asPlain.Init();
	asPlaces.Init();
	for (ui = 0; ui < psCity->cCity.GetRooms()->NumRooms(); ui += 11)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui);
		sPlace = MakeCityPlace(SInt32Vec2((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2), psRoom->uiStorey);
		if ((psCity->cWays.GetDoors()->GetDoorOf(sPlace) != CITY_NONE) && psCity->cWays.GetFloors()->CanStand(sPlace))
		{
			asPlaces.Add(&sPlace);
		}
	}
	iTried = 0;
	iAll = 0;
	iAllPlain = 0;
	iLonger = 0;
	iShorter = 0;
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		uiOther = (ui * 31 + 17) % asPlaces.NumElements();
		sFrom = *asPlaces.Get(ui);
		sTo = *asPlaces.Get(uiOther);
		if (psCity->cWays.IsSameLot(sFrom, sTo))
		{
			continue;
		}
		uiOut = psCity->cWays.GetDoors()->GetDoorOf(sFrom);
		uiIn = psCity->cWays.GetDoors()->GetDoorOf(sTo);
		asPlain.ReInit();
		memset(&sLeg, 0, sizeof(SRouteLeg));
		sLeg.uiKind = RL_Indoors;
		sLeg.sFrom = sFrom;
		sLeg.sTo = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiOut)->sInside, 0);
		asPlain.Add(&sLeg);
		sLeg.uiKind = RL_Street;
		sLeg.sFrom = GetStreetPlace(psCity->cWays.GetDoors()->Get(uiOut)->sOutside);
		sLeg.sTo = GetStreetPlace(psCity->cWays.GetDoors()->Get(uiIn)->sOutside);
		asPlain.Add(&sLeg);
		sLeg.uiKind = RL_Indoors;
		sLeg.sFrom = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiIn)->sInside, 0);
		sLeg.sTo = sTo;
		asPlain.Add(&sLeg);
		iPlain = GetRouteFar(psCity, &asPlain);

		psCity->cRoutes.Plan(&asRoute, sFrom, sTo, true);
		AssertInt(0, CountBreaks(&asRoute, sFrom, sTo));
		iFar = GetRouteFar(psCity, &asRoute);
		if ((iFar >= 0) && (iPlain >= 0))
		{
			iTried++;
			iLonger += (iFar > iPlain + iPlain / 20 + PATTERN_SIZE) ? 1 : 0;
			iAll += iFar;
			iAllPlain += iPlain;
			iShorter += (iFar < iPlain) ? 1 : 0;
		}
	}
	gcLogger.Info2("From room to room of the city: ", IntToString(iTried), " ways, ", IntToString(iShorter), " of them shorter than by the nearest doors and ", IntToString(iLonger), " longer, ", IntToString((int32)(iAll * 1000 / iAllPlain)), " thousandths as far", NULL);
	AssertTrue(iTried > 200);
	AssertInt(0, iLonger);
	AssertTrue(iShorter * 4 > iTried);
	AssertTrue(iAll * 100 < iAllPlain * 99);
	asPlaces.Kill();
	asPlain.Kill();
	asRoute.Kill();
}


/** Whoever's upstairs goes by the nearest of the stairs that come to their floor, but for the few rooms that it can't be got to from. **/
static void TestNearestStair(STestCity* psCity)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	uint16		uiCore;
	uint16		uiOwn;
	size		uiLot;
	size		uiRoom;
	size		ui;
	int32		iRooms;
	int32		iFurther;
	int32		iOwn;
	SInt32Vec2	sMiddle;

	iRooms = 0;
	iFurther = 0;
	for (uiLot = 0; uiLot < psCity->cCity.GetRooms()->NumLots(); uiLot++)
	{
		psLot = psCity->cCity.GetRooms()->GetLot(uiLot);
		if ((psLot->uiFirstCell == UINT32_MAX) || (psLot->uiCores < 2))
		{
			continue;
		}
		for (uiRoom = psLot->uiFirstRoom; uiRoom < (size)psLot->uiFirstRoom + psLot->uiRooms; uiRoom++)
		{
			psRoom = psCity->cCity.GetRooms()->GetRoom(uiRoom);
			uiOwn = psCity->cWays.GetDoors()->GetRoomWay(uiRoom)->uiCore;
			if ((psRoom->uiStorey == 0) || (uiOwn == CITY_NONE))
			{
				continue;
			}
			sMiddle.Init((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2);
			iOwn = GetCellsApart(sMiddle, GetStairFoot(psCity->cCity.GetRooms()->GetCore(uiOwn)));
			iRooms++;
			for (ui = uiRoom; ui < (size)psLot->uiFirstRoom + psLot->uiRooms; ui++)
			{
				//Another room of the same floor shows which stairs come to it.
				uiCore = psCity->cWays.GetDoors()->GetRoomWay(ui)->uiCore;
				if ((psCity->cCity.GetRooms()->GetRoom(ui)->uiStorey == psRoom->uiStorey) && (uiCore != CITY_NONE) && (GetCellsApart(sMiddle, GetStairFoot(psCity->cCity.GetRooms()->GetCore(uiCore))) < iOwn))
				{
					iFurther++;
					break;
				}
			}
		}
	}
	gcLogger.Info2("Upstairs: ", IntToString(iRooms), " rooms with stairs to choose from, ", IntToString(iFurther), " that don't go by the nearest", NULL);
	AssertTrue(iRooms > 20);
	AssertTrue(iFurther * 5 <= iRooms);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's air all along a straight line over level ground, wide enough for somebody, and no road.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOpenAllAlong(STestCity* psCity, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sAt;
	int32		iSteps;
	int32		iHigh;
	int32		iBeside;
	int32		i;
	int32		z;

	iSteps = GetLongerWay(sFrom, sTo) * 2;
	iHigh = psCity->cCity.GetGrid()->GetGroundHeight(sFrom.x >> PATTERN_SHIFT, sFrom.y >> PATTERN_SHIFT);
	for (i = 0; i <= iSteps; i++)
	{
		for (iBeside = 0; iBeside < 9; iBeside++)
		{
			sAt.Init(sFrom.x + (sTo.x - sFrom.x) * i / iSteps + iBeside % 3 - 1, sFrom.y + (sTo.y - sFrom.y) * i / iSteps + iBeside / 3 - 1);
			if (!psCity->cCity.GetLayout()->IsInside(sAt.x >> PATTERN_SHIFT, sAt.y >> PATTERN_SHIFT) || psCity->cPaths.GetRoom()->IsRoad(sAt.x >> PATTERN_SHIFT, sAt.y >> PATTERN_SHIFT))
			{
				return false;
			}
			if (psCity->cCity.GetGrid()->GetGroundHeight(sAt.x >> PATTERN_SHIFT, sAt.y >> PATTERN_SHIFT) != iHigh)
			{
				return false;
			}
			for (z = PROP_FOOT; z < PERSON_HEIGHT; z++)
			{
				if (psCity->cCity.GetGrid()->GetKind(sAt.x, sAt.y, iHigh + z) != FK_Air)
				{
					return false;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody goes up a bank by its steps when that's the short way, with their feet on each of them, and the same way down.
//
//////////////////////////////////////////////////////////////////////////
static void TestUpBankSteps(STestCity* psCity)
{
	CCityWalkers	cWalkers;
	SCityWalker*	psWalker;
	SInt32Vec2		asEnds[2];
	ECitySide		eUp;
	int32			iRise;
	int32			iBanks;
	int32			iBy;		//Times that they went by the steps,
	int32			iOff;		//ticks that their feet were somewhere else than on them,
	int32			iOn;		//and that they were on them.
	int32			iTick;
	int32			i;
	int32			x;
	int32			y;
	bool			bBy;

	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 1);
	psWalker = cWalkers.Get(0);
	iBanks = 0;
	iBy = 0;
	iOff = 0;
	iOn = 0;
	for (y = 1; y < psCity->cCity.GetGrid()->GetDepth() - 1; y++)
	{
		for (x = 1; x < psCity->cCity.GetGrid()->GetWidth() - 1; x++)
		{
			eUp = psCity->cPaths.GetStepsUp(x, y, &iRise);
			if ((eUp == CS_Max) || (iRise <= 2 * WALK_STEP_HEIGHT) || !psCity->cPaths.IsWalkable(x, y))
			{
				continue;
			}
			asEnds[0] = GetBeside(x, y, GetOppositeSide(eUp));
			asEnds[1] = GetBeside(x, y, eUp);
			if (!psCity->cPaths.IsWalkable(asEnds[0].x, asEnds[0].y) || !psCity->cPaths.IsWalkable(asEnds[1].x, asEnds[1].y) || !psCity->cPaths.CanStep(x, y, asEnds[0].x, asEnds[0].y) || !psCity->cPaths.CanStep(x, y, asEnds[1].x, asEnds[1].y))
			{
				continue;
			}
			iBanks++;
			for (i = 0; i < 2; i++)
			{
				bBy = false;
				cWalkers.Start(0, GetStreetPlace(asEnds[i]), GetStreetPlace(asEnds[1 - i]));
				for (iTick = 0; (iTick < 10 * TICKS_IN_MINUTE) && cWalkers.IsWalking(0); iTick++)
				{
					if ((psWalker->uiLeg == WK_Street) && (GetWalkCell(psWalker->sPlace).x == x) && (GetWalkCell(psWalker->sPlace).y == y))
					{
						bBy = true;
						iOn++;
						iOff += (abs(cWalkers.GetFeetHigh(psWalker) - psCity->cPaths.GetRoom()->GetSurface(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS)) > WALK_UNITS / 2) ? 1 : 0;
					}
					cWalkers.Advance(0, 1);
				}
				iBy += bBy ? 1 : 0;
				cWalkers.Stop(0);
			}
		}
	}
	gcLogger.Info2(IntToString(iBanks), " banks can be walked up, and they were ", IntToString(iBy), " times, for ", IntToString(iOn), " ticks", NULL);
	AssertTrue(iBanks > 3);
	AssertInt(2 * iBanks, iBy);
	AssertTrue(iOn > iBanks * 10);
	AssertInt(0, iOff);
	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far somebody really walks from one place to another, in 16ths of WALK_UNITS, and how far it is straight.  False if they don't get there.
//
//////////////////////////////////////////////////////////////////////////
static bool WalkBetween(CCityWalkers* pcWalkers, SPlace sFrom, SPlace sTo, int32* piWalked, int32* piStraight)
{
	SInt32Vec2	sFirst;
	SInt32Vec2	sLast;
	int32		iTicks;
	bool		bThere;

	*piWalked = 0;
	pcWalkers->SetShown(GetPlaceCell(sFrom), 4 * TEST_OPEN_FAR);
	pcWalkers->Start(0, sFrom, sTo);
	bThere = pcWalkers->Advance(0, 1);
	sFirst = GetFlat(pcWalkers->Get(0)->sPlace);
	sLast = sFirst;
	for (iTicks = 0; !bThere && (iTicks < 6000); iTicks++)
	{
		bThere = pcWalkers->Advance(0, 1);
		*piWalked += GetStraightFar(GetFlat(pcWalkers->Get(0)->sPlace), sLast);
		sLast = GetFlat(pcWalkers->Get(0)->sPlace);
	}
	*piStraight = GetStraightFar(sFirst, sLast);
	bThere = bThere && (GetCellsApart(GetPlaceCell(pcWalkers->GetPlace(0)), GetPlaceCell(sTo)) == 0);
	pcWalkers->Stop(0);
	return bThere;
}


/** How far it is indoors to a door is never less than the straight line, and is as far as it's walked with what's longer added. **/
static void TestDoorDetours(STestCity* psCity)
{
	CDoorDetours	cDetours;
	SCityRoom*		psRoom;
	SPlace			sPlace;
	SPlace			sInside;
	size			ui;
	uint16			uiDoor;
	int32			iTried;
	int32			iWrong;
	int32			iRound;
	int32			iLeast;
	int32			iLonger;
	int32			iWalked;

	cDetours.Init();
	cDetours.Make(&psCity->cWays);
	iTried = 0;
	iWrong = 0;
	iRound = 0;
	for (ui = 0; ui < psCity->cCity.GetRooms()->NumRooms(); ui += 7)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui);
		sPlace = MakeCellPlace(SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2), psRoom->uiStorey);
		uiDoor = psCity->cWays.GetDoors()->GetDoorOf(sPlace);
		if (uiDoor == CITY_NONE)
		{
			continue;
		}
		sInside = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor)->sInside, 0);
		iLeast = cDetours.GetLeastTo(sPlace, uiDoor, 0);
		iLonger = cDetours.GetLonger(sPlace, uiDoor);
		iWalked = cDetours.GetWalked(sPlace, sInside);
		if ((iWalked != DETOUR_NO_WAY) && (iLonger != DETOUR_NO_WAY))
		{
			iTried++;
			iWrong += ((iLonger < 0) || (iWalked < cDetours.GetLeast(sPlace, sInside)) || ((psRoom->uiStorey == 0) && (abs(iLeast + iLonger - iWalked) > 1))) ? 1 : 0;
			iRound += (iLonger >= PATTERN_SIZE * 2) ? 1 : 0;
		}
	}
	AssertTrue(iTried > 300);
	AssertInt(0, iWrong);
	AssertTrue(iRound > 0);
	cDetours.Kill();
}


/** Whoever goes in from the street doesn't walk past the best door and come back to it through the building: no other door that's let in by would be nearer. **/
static void TestBestDoorIn(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SInt32Vec2>	asWay;
	CDoorDetours				cDetours;
	SCityRoom*					psRoom;
	SStreetDoor*				psDoor;
	SPlace						sPlace;
	SInt32Vec2					sStreet;
	size						ui;
	size						uiDoor;
	uint16						uiOwn;
	int32						iTried;
	int32						iPast;
	int32						iOther;
	int32						iFar;
	int32						iBest;
	bool						bOther;

	asRoute.Init();
	asWay.Init();
	cDetours.Init();
	cDetours.Make(&psCity->cWays);
	iTried = 0;
	iPast = 0;
	iOther = 0;
	for (ui = 0; (ui < psCity->cCity.GetRooms()->NumRooms()) && (iTried < TEST_DOOR_TRIPS); ui += 5)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui);
		sPlace = MakeCellPlace(SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2), psRoom->uiStorey);
		uiOwn = psCity->cWays.GetDoors()->GetDoorOf(sPlace);
		sStreet = psCity->cWays.GetDoors()->Get((ui * 31 + 17) % psCity->cWays.GetDoors()->NumDoors())->sOutside;
		if ((uiOwn == CITY_NONE) || !psCity->cPaths.IsWalkable(sStreet.x, sStreet.y))
		{
			continue;
		}
		psCity->cRoutes.Plan(&asRoute, GetStreetPlace(sStreet), sPlace, true);
		iFar = 0;
		if ((asRoute.NumElements() != 2) || (asRoute.Get(0)->uiKind != RL_Street) || !psCity->cPaths.FindWay(&asWay, sStreet, GetPlaceCell(asRoute.Get(0)->sTo)))
		{
			continue;		//Over a crossing or through another building.
		}
		iFar = psCity->cPaths.GetFoundFar() + cDetours.GetWalked(asRoute.Get(1)->sFrom, sPlace);
		iBest = iFar;
		bOther = false;
		for (uiDoor = psCity->cWays.GetDoors()->Get(uiOwn)->uiPart; (uiDoor < psCity->cWays.GetDoors()->NumDoors()) && psCity->cWays.IsSameLot(MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor)->sInside, 0), sPlace); uiDoor++)
		{
			psDoor = psCity->cWays.GetDoors()->Get(uiDoor);
			if ((psDoor->uiPart == psCity->cWays.GetDoors()->Get(uiOwn)->uiPart) && psCity->cPaths.FindWay(&asWay, sStreet, psDoor->sOutside))
			{
				iBest = Lesser(iBest, psCity->cPaths.GetFoundFar() + cDetours.GetWalked(MakeCityPlace(psDoor->sInside, 0), sPlace));
				bOther = bOther || (uiDoor != uiOwn);
			}
		}
		iTried++;
		iOther += bOther ? 1 : 0;
		iPast += (iFar > iBest + PATTERN_SIZE * 2) ? 1 : 0;
	}
	AssertTrue(iOther > 50);
	AssertInt(0, iPast);
	cDetours.Kill();
	asWay.Kill();
	asRoute.Kill();
}


/** A way between two lots of ends is as short as the shortest of those between each of the one and each of the other, and is between the two that it says. **/
static void TestWaysBetween(STestCity* psCity)
{
	CArrayTemplate<SInt32Vec2>	asWay;
	CArrayTemplate<SWayEnd>		asFrom;
	CArrayTemplate<SWayEnd>		asTo;
	CRandom						cRandom;
	SWayEnd						sEnd;
	size						uiFrom;
	size						uiTo;
	size						uiOne;
	size						uiOther;
	int32						i;
	int32						iEnd;
	int32						iBest;
	int32						iFound;
	int32						iWrong;
	int32						iEnds;
	bool						bFound;

	asWay.Init();
	asFrom.Init();
	asTo.Init();
	cRandom.Init(TEST_BETWEEN);
	iWrong = 0;
	iEnds = 0;
	for (i = 0; i < TEST_BETWEEN; i++)
	{
		asFrom.ReInit();
		asTo.ReInit();
		for (iEnd = 0; iEnd < TEST_BETWEEN_ENDS * 2; iEnd++)
		{
			sEnd.sCell = psCity->cWays.GetDoors()->Get((size)cRandom.Next(0, (int32)psCity->cWays.GetDoors()->NumDoors() - 1))->sOutside;
			sEnd.iFar = cRandom.Next(0, TEST_BETWEEN_FAR) * ((i % 3 == 0) ? 0 : 1);
			((iEnd < TEST_BETWEEN_ENDS) ? &asFrom : &asTo)->Add(&sEnd);
		}
		iBest = INT32_MAX;
		for (uiOne = 0; uiOne < asFrom.NumElements(); uiOne++)
		{
			for (uiOther = 0; uiOther < asTo.NumElements(); uiOther++)
			{
				if (psCity->cPaths.FindWay(&asWay, asFrom.Get(uiOne)->sCell, asTo.Get(uiOther)->sCell))
				{
					iBest = Lesser(iBest, psCity->cPaths.GetFoundFar() + asFrom.Get(uiOne)->iFar + asTo.Get(uiOther)->iFar);
				}
			}
		}
		bFound = psCity->cPaths.FindWayBetween(&asWay, &asFrom, &asTo, &uiFrom, &uiTo);
		iFound = bFound ? psCity->cPaths.GetFoundFar() : INT32_MAX;
		iWrong += (bFound != (iBest != INT32_MAX)) || (bFound && (abs(iFound - iBest) > PATTERN_SIZE / 2)) ? 1 : 0;		//Each is rounded.
		iEnds += (bFound && (GetCellsApart(*asWay.Get(0), asFrom.Get(uiFrom)->sCell) + GetCellsApart(*asWay.Tail(), asTo.Get(uiTo)->sCell) == 0)) ? 1 : 0;
		if (bFound && psCity->cPaths.FindWay(&asWay, asFrom.Get(uiFrom)->sCell, asTo.Get(uiTo)->sCell))
		{
			iWrong += (abs(psCity->cPaths.GetFoundFar() + asFrom.Get(uiFrom)->iFar + asTo.Get(uiTo)->iFar - iFound) > PATTERN_SIZE / 2) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iEnds > TEST_BETWEEN / 2);
	cRandom.Kill();
	asTo.Kill();
	asFrom.Kill();
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of some parts of a trip aren't as they are in another from uiFirst on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOthers(CArrayTemplate<SRouteLeg>* pasRoute, size uiFirst, CArrayTemplate<SRouteLeg>* pasOnFoot)
{
	size	ui;
	int32	iOthers;

	iOthers = abs((int32)pasRoute->NumElements() - (int32)uiFirst - (int32)pasOnFoot->NumElements());
	for (ui = 0; (ui < pasOnFoot->NumElements()) && (uiFirst + ui < pasRoute->NumElements()); ui++)
	{
		iOthers += ((pasRoute->Get(uiFirst + ui)->uiKind == pasOnFoot->Get(ui)->uiKind) && pasRoute->Get(uiFirst + ui)->sFrom.Is(pasOnFoot->Get(ui)->sFrom) && pasRoute->Get(uiFirst + ui)->sTo.Is(pasOnFoot->Get(ui)->sTo)) ? 0 : 1;
	}
	return iOthers;
}


/** Whoever drives goes in by the door that's best from where they get out, and not by the one that was from home, and so do they if that turns out to be somewhere else. **/
static void TestDrivenDoors(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SRouteLeg>	asOnFoot;
	SCityRoom*					psRoom;
	SPlace						sFrom;
	SPlace						sTo;
	SInt32Vec2					asAt[3];
	size						ui;
	size						uiDrive;
	size						uiAt;
	int32						iTried;
	int32						iOthers;
	int32						iBreaks;

	asRoute.Init();
	asOnFoot.Init();
	iTried = 0;
	iOthers = 0;
	iBreaks = 0;
	for (ui = 0; ui + 400 < psCity->cCity.GetRooms()->NumRooms(); ui += 97)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui);
		sFrom = MakeCellPlace(SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2), psRoom->uiStorey);
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui + 400);
		sTo = MakeCellPlace(SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2), psRoom->uiStorey);
		if ((psCity->cWays.GetDoors()->GetDoorOf(sFrom) == CITY_NONE) || (psCity->cWays.GetDoors()->GetDoorOf(sTo) == CITY_NONE))
		{
			continue;
		}
		for (uiAt = 0; uiAt < 3; uiAt++)
		{
			asAt[uiAt] = psCity->cWays.GetDoors()->Get((ui * 13 + uiAt * 29) % psCity->cWays.GetDoors()->NumDoors())->sOutside;
		}
		iTried++;
		uiDrive = psCity->cRoutes.PlanDrive(&asRoute, sFrom, sTo, asAt[0], asAt[1]);
		iBreaks += CountBreaks(&asRoute, sFrom, sTo) + ((asRoute.Get(uiDrive)->uiKind == RL_Drive) ? 0 : 1);
		psCity->cRoutes.Plan(&asOnFoot, GetStreetPlace(asAt[1]), sTo, true);
		iOthers += CountOthers(&asRoute, uiDrive + 1, &asOnFoot);

		asRoute.Get(uiDrive)->sTo = GetStreetPlace(asAt[2]);
		psCity->cRoutes.PlanRest(&asRoute, uiDrive, sTo);
		iBreaks += CountBreaks(&asRoute, sFrom, sTo);
		psCity->cRoutes.Plan(&asOnFoot, GetStreetPlace(asAt[2]), sTo, true);
		iOthers += CountOthers(&asRoute, uiDrive + 1, &asOnFoot);
	}
	AssertTrue(iTried > 20);
	AssertInt(0, iBreaks);
	AssertInt(0, iOthers);
	asOnFoot.Kill();
	asRoute.Kill();
}


/** A wide door can be walked along from its middle to each end of it: two rooms side by side have a door each. **/
static void TestWideDoors(STestCity* psCity)
{
	CArrayTemplate<SIndoorStep>	asSteps;
	SStreetDoor*				psDoor;
	size						ui;
	int32						iWide;
	int32						iWalled;
	int32						iAlong;

	asSteps.Init();
	iWide = 0;
	iWalled = 0;
	for (ui = 0; ui < psCity->cWays.GetDoors()->NumDoors(); ui++)
	{
		psDoor = psCity->cWays.GetDoors()->Get(ui);
		iWide += (psDoor->uiBefore + psDoor->uiAfter > 0) ? 1 : 0;
		for (iAlong = -(int32)psDoor->uiBefore; iAlong <= (int32)psDoor->uiAfter; iAlong++)
		{
			iWalled += psCity->cWays.FindWay(&asSteps, MakeCityPlace(psDoor->sInside, 0), MakeCityPlace(psDoor->GetInside(iAlong), 0)) ? 0 : 1;
			iWalled += psCity->cPaths.IsWalkable(psDoor->GetOutside(iAlong).x, psDoor->GetOutside(iAlong).y) ? 0 : 1;
		}
	}
	AssertTrue(iWide > 100);
	AssertInt(0, iWalled);
	asSteps.Kill();
}


/** Nobody goes round two sides of open ground: under a building on columns as in a yard or a park, whoever's there goes nearly straight to wherever on the
pavement they can see. **/
static void TestStraightOverOpenGround(STestCity* psCity)
{
	static const char*	aszKinds[] = {"a yard's or a park's", "a building's"};
	CCityWalkers		cWalkers;
	CCityLayout*		pcLayout;
	SInt32Vec2			sFrom;
	SInt32Vec2			sTo;
	SPlace				sGround;
	uint32				uiRandom;
	uint16				uiDoor;
	int32				aiWays[2];
	int64				aiWalked[2];
	int64				aiStraight[2];
	int32				iKind;
	int32				iLost;
	int32				iWalked;
	int32				iStraight;
	int32				i;

	pcLayout = psCity->cCity.GetLayout();
	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 1);
	memset(aiWays, 0, sizeof(aiWays));
	memset(aiWalked, 0, sizeof(aiWalked));
	memset(aiStraight, 0, sizeof(aiStraight));
	iLost = 0;
	uiRandom = 1;
	for (i = 0; (i < 4000000) && ((aiWays[0] < TEST_OPEN_WAYS) || (aiWays[1] < TEST_OPEN_WAYS)); i++)
	{
		uiRandom = uiRandom * 1664525 + 1013904223;
		sFrom.Init((int32)((uiRandom >> 8) % pcLayout->GetWidth()), (int32)((uiRandom >> 16) % pcLayout->GetDepth()));
		uiRandom = uiRandom * 1664525 + 1013904223;
		sTo.Init(sFrom.x + (int32)((uiRandom >> 8) % (2 * TEST_OPEN_FAR + 1)) - TEST_OPEN_FAR, sFrom.y + (int32)((uiRandom >> 16) % (2 * TEST_OPEN_FAR + 1)) - TEST_OPEN_FAR);
		if ((GetCellsApart(sFrom, sTo) < 6) || (pcLayout->GetCell(sFrom.x, sFrom.y)->uiLot == CITY_NONE) || !psCity->cPaths.IsWalkable(sTo.x, sTo.y) || (pcLayout->GetCell(sTo.x, sTo.y)->uiLot != CITY_NONE))
		{
			continue;
		}
		sGround = MakeCityPlace(SInt32Vec2(sFrom.x * PATTERN_SIZE + PATTERN_SIZE / 2, sFrom.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0);
		if (psCity->cPaths.IsWalkable(sFrom.x, sFrom.y))
		{
			iKind = 0;
			sGround = GetStreetPlace(sFrom);
		}
		else
		{
			iKind = 1;
			uiDoor = psCity->cWays.GetDoors()->GetDoorOf(sGround);
			if ((psCity->cWays.GetRoomAt(sGround) != CITY_NONE) || (uiDoor == CITY_NONE) || (psCity->cWays.GetRoomAt(MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor)->sInside, 0)) != CITY_NONE) || !psCity->cWays.GetFloors()->CanStand(sGround))
			{
				continue;
			}
		}
		if ((aiWays[iKind] >= TEST_OPEN_WAYS) || !IsOpenAllAlong(psCity, GetPlaceFine(sGround), SInt32Vec2(sTo.x * PATTERN_SIZE + PATTERN_SIZE / 2, sTo.y * PATTERN_SIZE + PATTERN_SIZE / 2)))
		{
			continue;
		}
		if (!(((i & 1) == 0) ? WalkBetween(&cWalkers, sGround, GetStreetPlace(sTo), &iWalked, &iStraight) : WalkBetween(&cWalkers, GetStreetPlace(sTo), sGround, &iWalked, &iStraight)))
		{
			iLost++;
			continue;
		}
		aiWays[iKind]++;
		aiWalked[iKind] += iWalked / 16;
		aiStraight[iKind] += iStraight / 16;
	}
	AssertInt(0, iLost);
	for (i = 0; i < 2; i++)
	{
		gcLogger.Info2("Over ", aszKinds[i], " open ground: ", IntToString(aiWays[i]), " ways, ", IntToString((int32)(aiWalked[i] * 1000 / ((aiStraight[i] > 0) ? aiStraight[i] : 1))), " thousandths of the straight line", NULL);
		AssertTrue(aiWays[i] > TEST_OPEN_WAYS / 4);
		AssertTrue(aiWalked[i] * 100 <= aiStraight[i] * 108);
	}
	cWalkers.Kill();
}


/** No walkway or bridge is near another, and most spare whoever goes from a door at the one end to one at the other a way round. **/
static void TestCrossingsApart(STestCity* psCity)
{
	SRouteCrossing*	psCrossing;
	size			ui;
	size			uiOther;
	int32			iNear;
	int32			iPublic;
	int32			iSave;

	iNear = 0;
	iPublic = 0;
	iSave = 0;
	for (ui = 0; ui < psCity->cRoutes.NumCrossings(); ui++)
	{
		psCrossing = psCity->cRoutes.GetCrossing(ui);
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			iNear += (GetCellsApart(psCrossing->sCrossing.asEnds[0], psCity->cRoutes.GetCrossing(uiOther)->sCrossing.asEnds[0]) < TEST_CROSSINGS_APART) ? 1 : 0;
		}
		iPublic += (psCrossing->auiDoors[0] != CITY_NONE) ? 1 : 0;
		iSave += ((psCrossing->auiDoors[0] != CITY_NONE) && (psCrossing->iSaved > 0)) ? 1 : 0;
	}
	AssertInt(0, iNear);
	AssertTrue(iPublic > 0);
	AssertTrue(iSave * 2 > iPublic);		//Where the rooms are isn't known yet when they're picked.
	gcLogger.Info2("Walkways and bridges: ", SizeToString(psCity->cRoutes.NumCrossings()), ", ", IntToString(iPublic), " that anybody may use, ", IntToString(iSave), " of them a shorter way", NULL);
}


/** Somebody in the street goes up through a building and over its walkway to the street on the other side where that's shorter, and never otherwise. **/
static void TestRouteThrough(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CArrayTemplate<SInt32Vec2>	asWay;
	SRouteCrossing*				psCrossing;
	SPlace						asEnds[2];
	size						ui;
	size						uiLeg;
	int32						iWrong;
	int32						iOver;
	int32						iGoOver;
	int32						iFar;
	int32						iStreet;
	int32						iEnd;

	asRoute.Init();
	asWay.Init();
	iWrong = 0;
	iGoOver = 0;
	for (ui = 0; ui < psCity->cRoutes.NumCrossings(); ui++)
	{
		psCrossing = psCity->cRoutes.GetCrossing(ui);
		if (psCrossing->auiDoors[0] == CITY_NONE)
		{
			continue;
		}
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			asEnds[iEnd] = GetStreetPlace(psCity->cWays.GetDoors()->Get(psCrossing->auiDoors[iEnd])->sOutside);
		}
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			psCity->cRoutes.Plan(&asRoute, asEnds[iEnd], asEnds[1 - iEnd], true);
			iWrong += CountBreaks(&asRoute, asEnds[iEnd], asEnds[1 - iEnd]);
			iOver = 0;
			for (uiLeg = 0; uiLeg < asRoute.NumElements(); uiLeg++)
			{
				iOver += (asRoute.Get(uiLeg)->uiKind == RL_Over) ? 1 : 0;
			}
			iWrong += psCity->cPaths.FindWay(&asWay, GetPlaceCell(asEnds[iEnd]), GetPlaceCell(asEnds[1 - iEnd])) ? 0 : 1;
			iStreet = psCity->cPaths.GetFoundFar();
			iFar = GetRouteFar(psCity, &asRoute);
			iWrong += ((iFar >= 0) && ((iOver > 0) ? (iFar < iStreet) : (iFar == iStreet))) ? 0 : 1;
			iWrong += ((psCrossing->iSaved > TEST_THROUGH_WORTH) && (iOver == 0)) ? 1 : 0;
			iGoOver += (iOver > 0) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iGoOver > 0);
	asWay.Kill();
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
	AssertTrue(uiCrossings > 6);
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
	TestShortestDoors(&sCity);
	TestNearestStair(&sCity);
	TestUpBankSteps(&sCity);
	TestWideDoors(&sCity);
	TestStraightOverOpenGround(&sCity);

	KillTestCity(&sCity);

	InitTestCity(&sCity, 15, 256, 256);		//It has walkways that are a short way.
	TestCrossingsApart(&sCity);
	TestRouteThrough(&sCity);
	TestDoorDetours(&sCity);
	TestBestDoorIn(&sCity);
	TestWaysBetween(&sCity);
	TestDrivenDoors(&sCity);
	KillTestCity(&sCity);

	TestCrossingsClear();
	ObjectsKill(false);
	TestStatistics();
}
