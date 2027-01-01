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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityWalkers.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/FireEscapes.h"
#include "SiberCityLib/PropOrder.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define ESCAPE_CITY		256		//Game cells, each way.
#define ESCAPE_WALKS	40		//Of those that are gone down.
#define ESCAPE_TICKS	4000	//The most that one takes.
#define ESCAPE_PEOPLE	2000
#define ESCAPE_THREADS	4
#define ESCAPE_MINUTES	(12 * 60)


//////////////////////////////////////////////////////////////////////////
//
// Whether there's something solid at a place.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSolidAt(CCityGrid* pcGrid, SInt32Vec3 sPlace, int32 iUp)
{
	uint16	uiKind;

	uiKind = pcGrid->GetKind(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS, sPlace.z / WALK_UNITS + iUp);
	return (uiKind != FK_Air) && (uiKind != FK_Railing) && (uiKind != FK_Door);
}


//////////////////////////////////////////////////////////////////////////
//
// Every storey of one but the highest has a flight, the lowest has a flight or a ladder under it, and a flight's foot is somewhere that can be walked away from.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeShapes(STestCity* psCity)
{
	CCityGrid*		pcGrid;
	SCityProp*		psProp;
	SFireEscape*	psEscape;
	size			uiProps;
	size			ui;
	int32			aiKinds[4];
	int32			iDoors;
	int32			iStoreys;
	int32			iStorey;
	int32			iWrong;
	int32			x;
	int32			y;

	pcGrid = psCity->cCity.GetGrid();
	memset(aiKinds, 0, sizeof(aiKinds));
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				aiKinds[0] += (psProp->uiProp == PR_FireEscape) ? 1 : 0;
				aiKinds[1] += (psProp->uiProp == PR_FireEscapeTop) ? 1 : 0;
				aiKinds[2] += (psProp->uiProp == PR_FireEscapeFoot) ? 1 : 0;
				aiKinds[3] += (psProp->uiProp == PR_DropLadder) ? 1 : 0;
			}
		}
	}

	iDoors = 0;
	iStoreys = 0;
	iWrong = 0;
	for (ui = 0; ui < psCity->cRoutes.GetEscapes()->NumEscapes(); ui++)
	{
		psEscape = psCity->cRoutes.GetEscapes()->Get(ui);
		iWrong += psCity->cPaths.IsWalkable(psEscape->sStreet.x, psEscape->sStreet.y) ? 0 : 1;
		for (iStorey = 1; pcGrid->GetStoreyLevel(psEscape->sCell.x, psEscape->sCell.y, iStorey) < pcGrid->GetLevels(psEscape->sCell.x, psEscape->sCell.y); iStorey++)
		{
			iStoreys += (psCity->cCity.GetRooms()->GetRoomAt(psEscape->sCell.x, psEscape->sCell.y, iStorey) != CITY_NONE) ? 1 : 0;		//The highest that it's counted by is the roof.
			if ((psEscape->uiDoors & (1u << iStorey)) != 0)
			{
				iDoors++;
				iWrong += psCity->cWays.GetFloors()->CanStand(psCity->cRoutes.GetEscapes()->GetInside(ui, iStorey)) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(aiKinds[1]), " fire escapes: ", IntToString(aiKinds[2]), " have a flight to the ground and ", IntToString(aiKinds[3]), " a ladder; ", IntToString((int32)psCity->cRoutes.GetEscapes()->NumEscapes()), " can be gone down, from ", IntToString(iDoors), " of ", IntToString(iStoreys), " storeys", NULL);
	AssertInt(0, iWrong);
	AssertTrue(aiKinds[0] > 0);
	AssertTrue(aiKinds[2] > 0);
	AssertTrue(aiKinds[2] + aiKinds[3] <= aiKinds[1]);
	AssertTrue(psCity->cRoutes.GetEscapes()->NumEscapes() > 10);
	AssertTrue(iDoors * 2 > iStoreys);
	AssertTrue(iDoors < iStoreys);		//Some have only a window.
}


//////////////////////////////////////////////////////////////////////////
//
// A yard that one comes down in and that's shut in all round has a gate put in its fence, with steps where the ground outside is higher or lower, so
// that more than two of three that have a flight can be gone down: fewer could without the gates.  Some go out by the steps of a gate or by a bank.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeGates(STestCity* psCity)
{
	CArrayTemplate<SInt32Vec3>	asWay;
	CCityGrid*					pcGrid;
	SCityProp*					psProp;
	size						uiProps;
	size						uiEscape;
	size						ui;
	int32						iFlights;
	int32						iStorey;
	int32						iBySteps;
	int32						x;
	int32						y;
	bool						bSteps;

	pcGrid = psCity->cCity.GetGrid();
	iFlights = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				iFlights += (psProp->uiProp == PR_FireEscapeFoot) ? 1 : 0;
			}
		}
	}

	asWay.Init();
	iBySteps = 0;
	for (uiEscape = 0; uiEscape < psCity->cRoutes.GetEscapes()->NumEscapes(); uiEscape++)
	{
		for (iStorey = 1; (iStorey < 32) && ((psCity->cRoutes.GetEscapes()->Get(uiEscape)->uiDoors & (1u << iStorey)) == 0); iStorey++)
		{
		}
		if (iStorey == 32)
		{
			continue;
		}
		psCity->cRoutes.GetEscapes()->GetWayDown(&asWay, uiEscape, iStorey);
		bSteps = false;
		for (ui = 0; ui < asWay.NumElements(); ui++)
		{
			for (uiProps = pcGrid->GetProps(asWay.Get(ui)->x / (WALK_UNITS * PATTERN_SIZE), asWay.Get(ui)->y / (WALK_UNITS * PATTERN_SIZE), &psProp); uiProps > 0; uiProps--, psProp++)
			{
				bSteps = bSteps || IsSteps(psProp->uiProp) || IsBank(psProp->uiProp);
			}
		}
		iBySteps += bSteps ? 1 : 0;
	}
	asWay.Kill();
	gcLogger.Info2(IntToString((int32)psCity->cCity.GetMade()->uiYardGates), " yards got a gate, ", IntToString((int32)psCity->cCity.GetMade()->uiGateSteps), " of them with steps of its own; ",
		IntToString((int32)psCity->cRoutes.GetEscapes()->NumEscapes()), " of ", IntToString(iFlights), " flights can be gone down, ", IntToString(iBySteps), " by steps or a bank", NULL);
	AssertTrue(psCity->cCity.GetMade()->uiYardGates > 3);
	AssertTrue(psCity->cCity.GetMade()->uiGateSteps <= psCity->cCity.GetMade()->uiYardGates);
	AssertTrue((int32)psCity->cRoutes.GetEscapes()->NumEscapes() * 3 > iFlights * 2);
	AssertTrue(iBySteps > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The line down one is over the steps and the gratings all the way, and through none of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeLines(STestCity* psCity)
{
	CArrayTemplate<SInt32Vec3>	asWay;
	SInt32Vec3					sFrom;
	SInt32Vec3					sTo;
	SInt32Vec3					sAt;
	size						uiEscape;
	size						ui;
	int32						iStorey;
	int32						iAt;
	int32						iThrough;
	int32						iUnder;
	int32						iFar;

	asWay.Init();
	iThrough = 0;
	iUnder = 0;
	iFar = 0;
	for (uiEscape = 0; uiEscape < psCity->cRoutes.GetEscapes()->NumEscapes(); uiEscape++)
	{
		for (iStorey = 1; iStorey < 32; iStorey++)
		{
			if ((psCity->cRoutes.GetEscapes()->Get(uiEscape)->uiDoors & (1u << iStorey)) == 0)
			{
				continue;
			}
			psCity->cRoutes.GetEscapes()->GetWayDown(&asWay, uiEscape, iStorey);
			for (ui = 2; ui < asWay.NumElements(); ui++)
			{
				sFrom = *asWay.Get(ui - 1);
				sTo = *asWay.Get(ui);
				for (iAt = 0; iAt <= 32; iAt++)
				{
					sAt.Init(sFrom.x + (sTo.x - sFrom.x) * iAt / 32, sFrom.y + (sTo.y - sFrom.y) * iAt / 32, sFrom.z + (sTo.z - sFrom.z) * iAt / 32);
					iFar++;
					iThrough += (IsSolidAt(psCity->cCity.GetGrid(), sAt, 3) || IsSolidAt(psCity->cCity.GetGrid(), sAt, 5)) ? 1 : 0;		//Their knees and their waist.
					iUnder += (IsSolidAt(psCity->cCity.GetGrid(), sAt, 0) || IsSolidAt(psCity->cCity.GetGrid(), sAt, -1) || IsSolidAt(psCity->cCity.GetGrid(), sAt, -2) || IsSolidAt(psCity->cCity.GetGrid(), sAt, 1)) ? 0 : 1;
				}
			}
			AssertInt(0, asWay.Tail()->z / WALK_UNITS - psCity->cPaths.GetRoom()->GetSurface(asWay.Tail()->x / WALK_UNITS, asWay.Tail()->y / WALK_UNITS) / WALK_UNITS);
		}
	}
	gcLogger.Info2(IntToString(iFar), " places on the way down, ", IntToString(iThrough), " through something and ", IntToString(iUnder), " over nothing", NULL);
	AssertInt(0, iThrough);
	AssertInt(0, iUnder);
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a building by one where that's asked for and is shorter, and never in by one.  They walk down it without a jump, and get to where they were going.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeWalks(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CCityWalkers				cWalkers;
	SCityWalker*				psWalker;
	SFireEscape*				psEscape;
	SInt32Vec3					sLast;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiEscape;
	size						ui;
	int32						iStorey;
	int32						iTicks;
	int32						iWalks;
	int32						iJumps;
	int32						iWrong;
	int32						iSeen;
	int32						iBy;
	bool						bThere;

	asRoute.Init();
	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 1);
	psWalker = cWalkers.Get(0);
	iWalks = 0;
	iJumps = 0;
	iWrong = 0;
	for (uiEscape = 0; (uiEscape < psCity->cRoutes.GetEscapes()->NumEscapes()) && (iWalks < ESCAPE_WALKS); uiEscape++)
	{
		psEscape = psCity->cRoutes.GetEscapes()->Get(uiEscape);
		if (psEscape->uiDoors == 0)
		{
			continue;		//It has only windows by it.
		}
		for (iStorey = 31; (iStorey > 0) && ((psEscape->uiDoors & (1u << iStorey)) == 0); iStorey--)
		{
		}
		sFrom = psCity->cRoutes.GetEscapes()->GetInside(uiEscape, iStorey);
		sTo = MakeCellPlace(psEscape->sStreet);

		iBy = 0;
		psCity->cRoutes.Plan(&asRoute, sTo, sFrom, true, WALK_CELL_TICKS, true);
		for (ui = 0; ui < asRoute.NumElements(); ui++)
		{
			iBy += (asRoute.Get(ui)->uiKind == RL_Escape) ? 1 : 0;
		}
		psCity->cRoutes.Plan(&asRoute, sFrom, sTo, true);
		for (ui = 0; ui < asRoute.NumElements(); ui++)
		{
			iBy += (asRoute.Get(ui)->uiKind == RL_Escape) ? 1 : 0;
		}
		AssertInt(0, iBy);
		psCity->cRoutes.Plan(&asRoute, sFrom, sTo, true, WALK_CELL_TICKS, true);
		for (ui = 0; ui < asRoute.NumElements(); ui++)
		{
			iBy += (asRoute.Get(ui)->uiKind == RL_Escape) ? 1 : 0;
		}
		if (iBy == 0)
		{
			continue;		//The door's as near.
		}

		iWalks++;
		cWalkers.SetShown(psEscape->sCell, 20);
		cWalkers.Start(0, sFrom, sTo);
		bThere = cWalkers.Advance(0, 1);
		sLast = psWalker->sPlace;
		iSeen = 0;
		for (iTicks = 0; !bThere && (iTicks < ESCAPE_TICKS); iTicks++)
		{
			bThere = cWalkers.Advance(0, 1);
			if (cWalkers.IsSeen(0))
			{
				iSeen += cWalkers.IsClimbing(0) ? 1 : 0;
				iJumps += (Greater(GetWalkFar(psWalker->sPlace, sLast), abs(psWalker->sPlace.z - sLast.z)) > WALK_UNITS) ? 1 : 0;
			}
			sLast = psWalker->sPlace;
		}
		iWrong += (bThere && (GetPlaceCell(cWalkers.GetPlace(0)).x == psEscape->sStreet.x) && (GetPlaceCell(cWalkers.GetPlace(0)).y == psEscape->sStreet.y) && (iSeen > 0)) ? 0 : 1;
		cWalkers.Stop(0);
	}
	gcLogger.Info2(IntToString(iWalks), " went down a fire escape", NULL);
	AssertTrue(iWalks > 5);
	AssertInt(0, iJumps);
	AssertInt(0, iWrong);
	cWalkers.Kill();
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's with somebody follows them down it: on it all the way, and never beside it in the air.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeCompany(STestCity* psCity)
{
	CCityWalkers				cWalkers;
	CArrayTemplate<uint16>		auiArrived;
	SFireEscape*				psEscape;
	SInt32Vec3					sPlace;
	SInt32Vec3					sLast;
	SPlace						sFrom;
	size						uiEscape;
	int32						iStorey;
	int32						iBack;
	int32						iTicks;
	int32						iTogether;
	int32						iJumps;
	int32						iOff;
	bool						bBeside;

	auiArrived.Init();
	iTogether = 0;
	iJumps = 0;
	iOff = 0;
	for (uiEscape = 0; (uiEscape < psCity->cRoutes.GetEscapes()->NumEscapes()) && (iTogether < 3); uiEscape++)
	{
		psEscape = psCity->cRoutes.GetEscapes()->Get(uiEscape);
		for (iStorey = 31; (iStorey > 0) && ((psEscape->uiDoors & (1u << iStorey)) == 0); iStorey--)
		{
		}
		if (iStorey == 0)
		{
			continue;
		}
		for (iBack = 7; iBack > 3; iBack--)
		{
			sFrom = MakeCityPlace(GetBesideWall(psEscape->sCell, psEscape->eSide, -iBack), iStorey);
			if (psCity->cWays.GetFloors()->CanStand(sFrom))
			{
				break;		//Far enough from the door for them to come together.
			}
		}
		if (iBack == 3)
		{
			continue;
		}
		cWalkers.Init();
		cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 2, 1);
		cWalkers.SetShown(psEscape->sCell, 20);
		cWalkers.Start(0, sFrom, MakeCellPlace(psEscape->sStreet));
		cWalkers.Start(1, sFrom, MakeCellPlace(psEscape->sStreet));
		bBeside = false;
		sLast.Init(0, 0, 0);
		auiArrived.ReInit();
		for (iTicks = 0; (iTicks < ESCAPE_TICKS) && auiArrived.IsEmpty(); iTicks++)
		{
			cWalkers.Tick(&auiArrived);
			if (!bBeside)
			{
				bBeside = cWalkers.GetCompany()->WalkBeside(1, 0);
				sLast = cWalkers.Get(1)->sPlace;
				continue;
			}
			sPlace = cWalkers.Get(1)->sPlace;
			if (cWalkers.IsClimbing(0) && cWalkers.GetCompany()->IsBeside(1))
			{
				iTogether += (cWalkers.Get(0)->uiStep == 3) ? 1 : 0;
				iJumps += (Greater(GetWalkFar(sPlace, sLast), abs(sPlace.z - sLast.z)) > WALK_UNITS) ? 1 : 0;
				iOff += ((cWalkers.Get(0)->uiStep >= 4) && !IsSolidAt(psCity->cCity.GetGrid(), sPlace, 0) && !IsSolidAt(psCity->cCity.GetGrid(), sPlace, -1) && !IsSolidAt(psCity->cCity.GetGrid(), sPlace, -2) && !IsSolidAt(psCity->cCity.GetGrid(), sPlace, 1)) ? 1 : 0;
			}
			sLast = sPlace;
		}
		cWalkers.Kill();
	}
	AssertTrue(iTogether > 0);
	AssertInt(0, iJumps);
	AssertInt(0, iOff);
	auiArrived.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on their way to the door goes by one instead, once the stairs are blocked.  Whoever isn't leaving doesn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapeFromBlocked(STestCity* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CFireEscapes*				pcEscapes;
	SPlace						sFrom;
	SPlace						sTo;
	SPlace						sNear;
	size						ui;
	int32						iStorey;
	int32						iLeft;

	asRoute.Init();
	pcEscapes = psCity->cRoutes.GetEscapes();
	iLeft = 0;
	for (ui = 0; ui < pcEscapes->NumEscapes(); ui++)
	{
		if (pcEscapes->Get(ui)->uiDoors == 0)
		{
			continue;
		}
		for (iStorey = 31; (iStorey > 0) && ((pcEscapes->Get(ui)->uiDoors & (1u << iStorey)) == 0); iStorey--)
		{
		}
		sFrom = pcEscapes->GetInside(ui, iStorey);
		sTo = MakeCellPlace(pcEscapes->Get(ui)->sStreet);
		psCity->cRoutes.Plan(&asRoute, sFrom, sTo, true);
		if ((asRoute.NumElements() != 2) || (asRoute.Get(0)->uiKind != RL_Indoors) || (asRoute.Get(1)->uiKind != RL_Street))
		{
			continue;
		}
		sNear = sFrom;
		AssertBool(false, psCity->cRoutes.LeaveByEscape(&asRoute, 1, sNear));
		AssertBool(true, psCity->cRoutes.LeaveByEscape(&asRoute, 0, sNear));
		AssertSize(3, asRoute.NumElements());
		AssertInt(RL_Indoors, asRoute.Get(0)->uiKind);
		AssertInt(RL_Escape, asRoute.Get(1)->uiKind);
		AssertInt(RL_Street, asRoute.Get(2)->uiKind);
		AssertTrue(asRoute.Get(0)->sFrom.Is(sFrom));
		AssertTrue(asRoute.Get(1)->sFrom.Is(asRoute.Get(0)->sTo));
		AssertTrue(asRoute.Get(2)->sFrom.Is(asRoute.Get(1)->sTo));
		AssertTrue(asRoute.Get(2)->sTo.Is(sTo));
		iLeft++;
	}
	AssertTrue(iLeft > 5);
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a day some of a city's people go down one of their own accord, where it's a good deal nearer, but far from all.
//
//////////////////////////////////////////////////////////////////////////
static void TestEscapesInUse(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityWalkers*			pcWalkers;
	CArrayTemplate<uint8>	auiWas;
	uint8					uiNow;
	uint16					uiWho;
	int32					iMinute;
	int32					iTick;
	int32					iTrips;
	int32					iDown;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, (size)ESCAPE_PEOPLE, (size)0, ESCAPE_THREADS);
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	auiWas.Init();
	auiWas.Resize(pSimulation->GetBehaviour()->NumWhos());
	auiWas.Zero();
	iTrips = 0;
	iDown = 0;
	for (iMinute = 0; iMinute < ESCAPE_MINUTES; iMinute++)
	{
		for (iTick = 0; iTick < TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
		}
		for (uiWho = 0; uiWho < auiWas.NumElements(); uiWho++)
		{
			uiNow = 0;
			if (pcWalkers->IsWalking(uiWho))
			{
				uiNow = (!pcWalkers->IsThere(pcWalkers->Get(uiWho)) && !pcWalkers->Get(uiWho)->asRoute.IsEmpty() && (pcWalkers->Get(uiWho)->GetLeg()->uiKind == RL_Escape)) ? 2 : 1;
			}
			iTrips += ((uiNow != 0) && (*auiWas.Get(uiWho) == 0)) ? 1 : 0;
			iDown += ((uiNow == 2) && (*auiWas.Get(uiWho) != 2)) ? 1 : 0;
			*auiWas.Get(uiWho) = uiNow;
		}
	}
	gcLogger.Info2(IntToString(iDown), " of ", IntToString(iTrips), " trips were down a fire escape", NULL);
	AssertTrue(iDown > 0);
	AssertTrue(iDown * 10 < iTrips);
	auiWas.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestFireEscapes(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 1, ESCAPE_CITY, ESCAPE_CITY);
	TestEscapeShapes(&sCity);
	TestEscapeGates(&sCity);
	TestEscapeLines(&sCity);
	TestEscapeWalks(&sCity);
	TestEscapeCompany(&sCity);
	TestEscapeFromBlocked(&sCity);
	TestEscapesInUse(&sCity.cCity);
	KillTestCity(&sCity);

	ObjectsKill(false);
	TestStatistics();
}

