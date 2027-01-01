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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityWalkers.h"
#include "SiberCityLib/PersonCard.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define ROADSIDE_SIZE		384		//Big enough for wide streets, and pavements that fill up.
#define ROADSIDE_VEHICLES	230
#define ROADSIDE_TRIED		40		//Vehicles that are met.
#define ROADSIDE_APART		(24 * TRAFFIC_CELL)		//On the motorway, that nobody slows down for the next for.
#define ROADSIDE_MOST		28
#define ROADSIDE_LONG		20		//Game cells that they all walk along a pavement for.
#define ROADSIDE_STREETS	8
#define ROADSIDE_BRUSH		32
#define ROADSIDE_TICKS		4000
#define ROADSIDE_CUTS		40
#define PEAK_WARM			10		//City minutes until it's watched, and for how many.
#define LOOK_AT_WALLS	8		//Ticks from one look at who's in a wall to the next.
#define PEAK_MINUTES		8
#define PEAK_LEAPS			80		//WALK_UNITS a tick: further than anybody runs.


struct STestRoadside : public STestCity
{
	CCityWalkers	cWalkers;
	CCityTraffic	cTraffic;
};


struct SRoadsideRun
{
	int32	iThere;
	int32	iTicks;			//Until the last was.
	int32	iOut;			//Ticks that somebody was in the road.
	int32	iRan;
	int32	iPushes;
	int32	iUnder;			//And under a vehicle.
	int32	iLeaps;
};


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's further out than those who brush the kerb as they round a corner.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWellOut(CFootPaths* pcPaths, SInt32Vec3 sPlace)
{
	return !pcPaths->IsWalkable((sPlace.x - ROADSIDE_BRUSH) / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) && !pcPaths->IsWalkable((sPlace.x + ROADSIDE_BRUSH) / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) &&
		!pcPaths->IsWalkable(sPlace.x / TRAFFIC_CELL, (sPlace.y - ROADSIDE_BRUSH) / TRAFFIC_CELL) && !pcPaths->IsWalkable(sPlace.x / TRAFFIC_CELL, (sPlace.y + ROADSIDE_BRUSH) / TRAFFIC_CELL);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody sets off, with traffic about.
//
//////////////////////////////////////////////////////////////////////////
static void RunRoadside(STestRoadside* psCity, SPlace* asFrom, SPlace* asTo, uint16 uiNum, uint8 uiRoadFrom, uint8 uiCutsFrom, SRoadsideRun* psRun)
{
	CArrayTemplate<uint16>	auiArrived;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SInt32Vec3				asBefore[ROADSIDE_MOST];
	uint16					ui;
	bool					bOut;

	memset(psRun, 0, sizeof(SRoadsideRun));
	pcWalkers = &psCity->cWalkers;
	pcWalkers->Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, &psCity->cTraffic, uiNum, 3);
	pcWalkers->SetShown(GetPlaceCell(asFrom[0]), 60);
	auiArrived.Init();
	for (ui = 0; ui < uiNum; ui++)
	{
		pcWalkers->GetRoadside()->SetRoadFrom(ui, uiRoadFrom);
		pcWalkers->GetRoadside()->SetCutsFrom(ui, uiCutsFrom);
		pcWalkers->Start(ui, asFrom[ui], asTo[ui]);
	}
	for (; (psRun->iTicks < ROADSIDE_TICKS) && (psRun->iThere < uiNum); psRun->iTicks++)
	{
		for (ui = 0; ui < uiNum; ui++)
		{
			asBefore[ui] = pcWalkers->Get(ui)->sPlace;
		}
		pcWalkers->Tick(&auiArrived);
		psCity->cTraffic.Tick();
		psRun->iThere += (int32)auiArrived.NumElements();
		psRun->iPushes += (int32)pcWalkers->GetRoadside()->NumShoves();
		for (ui = 0; ui < uiNum; ui++)
		{
			psWalker = pcWalkers->Get(ui);
			if (!pcWalkers->GetRoadside()->IsInRoad(ui))
			{
				continue;
			}
			bOut = IsWellOut(&psCity->cPaths, psWalker->sPlace);
			psRun->iOut += bOut ? 1 : 0;
			psRun->iRan += (bOut && pcWalkers->GetRoadside()->IsRunning(ui)) ? 1 : 0;
			psRun->iUnder += IsUnderAny(&psCity->cTraffic, psWalker->sPlace) ? 1 : 0;
			psRun->iLeaps += (GetWalkFar(psWalker->sPlace, asBefore[ui]) > PEAK_LEAPS) ? 1 : 0;
		}
	}
	auiArrived.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The next stretch of pavement along x that has a road right beside it all the way.
//
//////////////////////////////////////////////////////////////////////////
static bool FindRoadside(STestRoadside* psCity, SInt32Vec2* psFrom)
{
	int32	i;
	int32	iSide;
	bool	bClear;

	for (psFrom->y++; psFrom->y < ROADSIDE_SIZE - 1; psFrom->y++)
	{
		for (; psFrom->x + ROADSIDE_LONG < ROADSIDE_SIZE; psFrom->x++)
		{
			for (iSide = -1; iSide <= 1; iSide += 2)
			{
				bClear = true;
				for (i = 0; bClear && (i < ROADSIDE_LONG); i++)
				{
					bClear = psCity->cPaths.IsWalkable(psFrom->x + i, psFrom->y) && !psCity->cTraffic.GetNetwork()->IsOnCrossing(SInt32Vec2(psFrom->x + i, psFrom->y)) && psCity->cPaths.GetRoom()->IsRoad(psFrom->x + i, psFrom->y + iSide);
				}
				if (bClear)
				{
					return true;
				}
			}
		}
		psFrom->x = 0;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's plenty of its lane left in front of a vehicle, and nothing else on that.
//
//////////////////////////////////////////////////////////////////////////
static bool HasLaneAhead(CCityTraffic* pcTraffic, SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	SInt32Vec2		sStep;
	size			ui;

	psLane = pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	if (psVehicle->bCrossing || (psVehicle->iAlong < 0) || (psVehicle->iAlong + 14 * TRAFFIC_CELL > psLane->iLength) ||
		(psVehicle->sPlace.x != psLane->sStart.x + sStep.x * psVehicle->iAlong) || (psVehicle->sPlace.y != psLane->sStart.y + sStep.y * psVehicle->iAlong))
	{
		return false;
	}
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psOther = pcTraffic->GetVehicle(ui);
		if ((psOther != psVehicle) && (psOther->uiLane == psVehicle->uiLane) && (psOther->iAlong > psVehicle->iAlong) && (psOther->iAlong < psVehicle->iAlong + 14 * TRAFFIC_CELL))
		{
			return false;
		}
	}
	return true;
}


/** What's to come by somebody at the edge of a road doesn't come much sooner than is said, which it would if it was held up. **/
static void TestTicksUntilBy(STestRoadside* psCity)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	size			ui;
	uint8			uiKind;
	int32			iSaid;
	int32			iTicks;
	int32			iTried;
	int32			iSooner;

	pcTraffic = &psCity->cTraffic;
	pcTraffic->GetPeople()->Clear();
	iTried = 0;
	iSooner = 0;
	for (ui = 0; (ui < pcTraffic->NumVehicles()) && (iTried < ROADSIDE_TRIED); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane == CITY_NONE)
		{
			continue;
		}
		psLane = pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane);
		if ((psLane->uiRoad != TR_Street) || !HasLaneAhead(pcTraffic, psVehicle))
		{
			continue;
		}
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		sPlace.Init(psVehicle->sPlace.x + sStep.x * 10 * TRAFFIC_CELL + sStep.y * 4 * WALK_UNITS, psVehicle->sPlace.y + sStep.y * 10 * TRAFFIC_CELL - sStep.x * 4 * WALK_UNITS);
		uiKind = VK_Max;
		iSaid = pcTraffic->GetPeople()->GetTicksUntilBy(sPlace, 200, &uiKind);
		AssertTrue(iSaid < 200);
		AssertTrue(uiKind < VK_Max);
		for (iTicks = 0; (iTicks < 400) && !IsUnderAny(pcTraffic, SInt32Vec3(sPlace.x, sPlace.y, psVehicle->sPlace.z)); iTicks++)
		{
			pcTraffic->Tick();
		}
		iTried++;
		iSooner += (iTicks < iSaid * 2 / 3) ? 1 : 0;
	}
	AssertTrue(iTried > 20);
	AssertInt(0, iSooner);
}


/** Nobody on foot is in the way of what's on the motorway, which is over them, nor waits for it.  Those with something in front of them, or
	with somebody to let in from a slip road, may slow down for that, and so may those who go over to a slower lane. **/
static void TestOverhead(STestRoadside* psCity)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	size			ui;
	uint8			uiKind;
	int32			iTick;
	int32			iTried;
	int32			iSlowed;

	pcTraffic = &psCity->cTraffic;
	iTried = 0;
	iSlowed = 0;
	for (ui = 0; (ui < pcTraffic->NumVehicles()) && (iTried < ROADSIDE_TRIED); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if ((psVehicle->uiLane == CITY_NONE) || (pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiRoad != TR_Motorway) || (psVehicle->uiNext != CITY_NONE) || !HasLaneAhead(pcTraffic, psVehicle) ||
			((psVehicle->uiAhead != CITY_NONE) && (pcTraffic->GetVehicle(psVehicle->uiAhead)->iAlong - psVehicle->iAlong < ROADSIDE_APART)) || ((pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->iLetIn > psVehicle->iAlong) && (pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->iLetIn < psVehicle->iAlong + ROADSIDE_APART)))
		{
			continue;
		}
		pcTraffic->GetPeople()->Clear();
		sStep = GetSideStep((ECitySide)pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiSide);
		sPlace.Init(psVehicle->sPlace.x + sStep.x * 4 * TRAFFIC_CELL, psVehicle->sPlace.y + sStep.y * 4 * TRAFFIC_CELL);
		uiKind = VK_Max;
		AssertInt(20, pcTraffic->GetPeople()->GetTicksUntilBy(sPlace, 20, &uiKind));
		pcTraffic->GetPeople()->AddInRoad(sPlace);
		for (iTick = 0; iTick < 6; iTick++)
		{
			pcTraffic->Tick();
			iSlowed += (psVehicle->bSlows && !psVehicle->bChangesLane) ? 1 : 0;
		}
		iTried++;
	}
	pcTraffic->GetPeople()->Clear();
	gcLogger.Info2("Walked under ", IntToString(iTried), " on the motorway", NULL);
	AssertTrue(iTried > 5);
	AssertInt(0, iSlowed);
}


/** Vehicles stop for whoever stands in their lane, wherever that is, and drive on once they're gone. **/
static void TestStopsForPeople(STestRoadside* psCity)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	size			ui;
	int32			iTick;
	int32			iTried;
	int32			iUnder;
	int32			iStopped;
	int32			iGoesOn;

	pcTraffic = &psCity->cTraffic;
	iTried = 0;
	iUnder = 0;
	iStopped = 0;
	iGoesOn = 0;
	for (ui = 0; (ui < pcTraffic->NumVehicles()) && (iTried < ROADSIDE_TRIED); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane == CITY_NONE)
		{
			continue;
		}
		psLane = pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane);
		if ((psLane->uiRoad != TR_Street) || !HasLaneAhead(pcTraffic, psVehicle))
		{
			continue;
		}
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		sPlace.Init(psVehicle->sPlace.x + sStep.x * 10 * TRAFFIC_CELL, psVehicle->sPlace.y + sStep.y * 10 * TRAFFIC_CELL);
		for (iTick = 0; iTick < 300; iTick++)
		{
			pcTraffic->GetPeople()->Clear();
			pcTraffic->GetPeople()->AddInRoad(sPlace);
			pcTraffic->Tick();
			iUnder += IsUnderAny(pcTraffic, SInt32Vec3(sPlace.x, sPlace.y, psVehicle->sPlace.z)) ? 1 : 0;
		}
		iTried++;
		iStopped += (psVehicle->iSpeed == 0) ? 1 : 0;
		pcTraffic->GetPeople()->Clear();
		for (iTick = 0; iTick < 40; iTick++)
		{
			pcTraffic->Tick();
		}
		iGoesOn += (psVehicle->iSpeed > 0) ? 1 : 0;
	}
	AssertTrue(iTried > 20);
	AssertInt(0, iUnder);
	AssertTrue(iStopped >= iTried * 9 / 10);		//Some change lanes and get by.
	AssertTrue(iGoesOn >= iTried * 8 / 10);
}


/** Those who all go one way along a pavement and are met by as many step off into the road, if they would, and get there. **/
static void TestFullPavements(STestRoadside* psCity)
{
	SRoadsideRun	sRun;
	SRoadsideRun	sKept;
	SPlace			asFrom[ROADSIDE_MOST];
	SPlace			asTo[ROADSIDE_MOST];
	SInt32Vec2		sFrom;
	int32			iStreets;
	int32			iOut;
	int32			iPushes;
	int32			iRan;
	int32			i;

	sFrom.Init(0, 0);
	iOut = 0;
	iPushes = 0;
	iRan = 0;
	for (iStreets = 0; (iStreets < ROADSIDE_STREETS) && FindRoadside(psCity, &sFrom); iStreets++)
	{
		for (i = 0; i < ROADSIDE_MOST; i++)
		{
			asFrom[i] = GetStreetPlace(SInt32Vec2((i & 1) ? sFrom.x + ROADSIDE_LONG - 1 - i / 8 : sFrom.x + i / 8, sFrom.y));
			asTo[i] = GetStreetPlace(SInt32Vec2((i & 1) ? sFrom.x : sFrom.x + ROADSIDE_LONG - 1, sFrom.y));
		}
		RunRoadside(psCity, asFrom, asTo, ROADSIDE_MOST, 0, 0, &sKept);
		AssertInt(ROADSIDE_MOST, sKept.iThere);
		AssertInt(0, sKept.iOut);
		RunRoadside(psCity, asFrom, asTo, ROADSIDE_MOST, 3, 0, &sRun);
		AssertInt(ROADSIDE_MOST, sRun.iThere);
		AssertInt(0, sRun.iUnder);
		AssertInt(0, sRun.iLeaps);
		iOut += sRun.iOut;
		iPushes += sRun.iPushes;
		iRan += sRun.iRan;
	}
	gcLogger.Info2(IntToString(iStreets), " full pavements: in the road for ", IntToString(iOut), " ticks, ", IntToString(iRan), " of them at a run, with ", IntToString(iPushes), " pushes", NULL);
	AssertInt(ROADSIDE_STREETS, iStreets);
	AssertTrue(iOut > 500);
	AssertTrue(iPushes > 0);
}


/** Somebody who's in a hurry goes straight over a road, at a run and when nothing's coming, and anybody else by the crossing. **/
static void TestCuttingAcross(STestRoadside* psCity)
{
	SRoadsideRun	sRun;
	SRoadsideRun	sKept;
	SPlace			sFrom;
	SPlace			sTo;
	int32			iTried;
	int32			iOver;
	int32			iSooner;
	int32			iWide;
	int32			x;
	int32			y;

	iTried = 0;
	iOver = 0;
	iSooner = 0;
	for (y = 4; (y < ROADSIDE_SIZE - 12) && (iTried < ROADSIDE_CUTS); y++)
	{
		for (x = 4 + y % 11; (x < ROADSIDE_SIZE - 4) && (iTried < ROADSIDE_CUTS); x += 11)
		{
			for (iWide = 0; (iWide <= 8) && psCity->cPaths.GetRoom()->IsRoad(x, y + 1 + iWide); iWide++)
			{
			}
			if ((iWide < 2) || (iWide > 8) || !psCity->cPaths.IsWalkable(x, y) || !psCity->cPaths.IsWalkable(x, y + 1 + iWide) || psCity->cTraffic.GetNetwork()->IsOnCrossing(SInt32Vec2(x, y)) || psCity->cTraffic.GetNetwork()->IsOnCrossing(SInt32Vec2(x, y + 1 + iWide)))
			{
				continue;
			}
			sFrom = GetStreetPlace(SInt32Vec2(x, y));
			sTo = GetStreetPlace(SInt32Vec2(x, y + 1 + iWide));
			RunRoadside(psCity, &sFrom, &sTo, 1, 0, 0, &sKept);
			RunRoadside(psCity, &sFrom, &sTo, 1, 0, 6, &sRun);
			AssertInt(0, sKept.iOut);
			AssertInt(1, sRun.iThere);		//Whoever keeps to a crossing a long way off isn't there yet.
			AssertInt(0, sRun.iUnder);
			AssertInt(0, sRun.iLeaps);
			AssertInt(sRun.iOut, sRun.iRan);
			iTried++;
			iOver += (sRun.iOut > 0) ? 1 : 0;
			iSooner += ((sRun.iOut > 0) && (sRun.iTicks < sKept.iTicks)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iOver), " of ", IntToString(iTried), " went straight over, ", IntToString(iSooner), " of them sooner than by the crossing", NULL);
	AssertInt(ROADSIDE_CUTS, iTried);
	AssertTrue(iOver > ROADSIDE_CUTS / 3);
	AssertTrue(iSooner >= iOver * 9 / 10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnRoad(CCitySimulation* pcSimulation, SInt32Vec2 sCell) { return pcSimulation->GetTraffic()->GetNetwork()->IsOnCrossing(sCell) || pcSimulation->GetPaths()->GetRoom()->IsRoad(sCell.x, sCell.y); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody's next step but one takes them onto, from their way itself.
//
//////////////////////////////////////////////////////////////////////////
static EWayKerb FindKerbAhead(CCitySimulation* pcSimulation, SCityWalker* psWalker)
{
	SInt32Vec2	sNext;

	if (((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()) || IsOnRoad(pcSimulation, *psWalker->asWay.Get(psWalker->uiStep)))
	{
		return WB_None;
	}
	sNext = *psWalker->asWay.Get(psWalker->uiStep + 1);
	return !IsOnRoad(pcSimulation, sNext) ? WB_None : (pcSimulation->GetPaths()->GetRoom()->IsRoad(sNext.x, sNext.y) ? WB_Road : WB_Crossing);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the road's all round them.  Whoever goes round a corner may have a few centimetres of it under them, and hasn't gone out into it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWellInRoad(CFootPaths* pcPaths, SInt32Vec3 sPlace)
{
	int32	i;

	for (i = 0; i < 4; i++)
	{
		if (!pcPaths->GetRoom()->IsRoad((sPlace.x + (((i & 1) != 0) ? WALK_UNITS : -WALK_UNITS)) / TRAFFIC_CELL, (sPlace.y + (((i & 2) != 0) ? WALK_UNITS : -WALK_UNITS)) / TRAFFIC_CELL))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who stands at the kerb looks over the road, and would look along it to where the vehicles come from.
//
//////////////////////////////////////////////////////////////////////////
static bool DoesFaceRoad(CCityWalkers* pcWalkers, uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sSide;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;

	psWalker = pcWalkers->Get(uiWho);
	sFrom = *psWalker->asWay.Get(psWalker->uiStep);
	sTo = *psWalker->asWay.Get(psWalker->uiStep + 1);
	sSide = GetSideStep((ECitySide)psWalker->uiFacing);
	return ((sTo.x - sFrom.x) * sSide.x + (sTo.y - sFrom.y) * sSide.y > 0) && (pcWalkers->GetMeetings()->FindLook(uiWho) == (uint8)GetSideAfter(psWalker->uiFacing));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who waits at the kerb has another there so near that they overlap.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBunched(CCityWalkers* pcWalkers, uint16 uiWho)
{
	SPassed*	psMe;
	SPassed*	psOther;
	size		ui;

	psMe = pcWalkers->GetPassing()->Get(uiWho);
	for (ui = 0; ui < psMe->psPassing->uiNear; ui++)
	{
		psOther = pcWalkers->GetPassing()->Get(psMe->psPassing->auiNear[ui]);
		if ((psOther != NULL) && (psOther->psPassing != NULL) && psOther->bWaits && (GetPassFar(psMe->sPlace, psOther->sPlace) < PASS_NEAREST_CLOSE))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the middle of somebody's in a wall or a door frame.  They walk through the doors themselves, which open for them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMiddleInWall(CCityGrid* pcGrid, SInt32Vec3 sPlace)
{
	SInt32Vec2	sFine;
	uint16		uiKind;

	sFine = GetWalkFine(sPlace);
	uiKind = pcGrid->GetPatternKind(sFine.x, sFine.y, (sPlace.z + WALK_UNITS / 2) / WALK_UNITS + 2);
	return IsFineKindSolid(uiKind) && (gasFineKinds[uiKind].eClass != FC_Door);
}


//////////////////////////////////////////////////////////////////////////
//
// Eight minutes of a big city: how many walked in the road by choice.
//
//////////////////////////////////////////////////////////////////////////
static int32 WatchRoads(CCity* pcCity, int32 iMinute)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	CPersonCard				cCard;
	uint16					uiWho;
	int32					iTick;
	int32					iOut;
	int32					iUnder;
	int32					iWrong;
	int32					iUntold;
	int32					iKerbs;
	int32					iWrongKerbs;
	int32					iWaits;
	int32					iTurnedAway;
	int32					iBunched;
	int32					iIndoors;
	int32					iInWall;
	int32					iRed;
	int32					iRedUnder;
	int32					iRedWrong;
	int32					iRedUntold;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, 100000);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	iOut = 0;
	iRed = 0;
	iRedUnder = 0;
	iRedWrong = 0;
	iRedUntold = 0;
	iUnder = 0;
	iWrong = 0;
	iUntold = 0;
	iKerbs = 0;
	iWrongKerbs = 0;
	iWaits = 0;
	iTurnedAway = 0;
	iBunched = 0;
	iIndoors = 0;
	iInWall = 0;
	for (iTick = 0; iTick < PEAK_WARM * TICKS_IN_MINUTE; iTick++)
	{
		pcPeople->SetShown(SInt32Vec2(ROADSIDE_SIZE / 2, ROADSIDE_SIZE / 2), 2 * ROADSIDE_SIZE);
		pSimulation->Tick();
	}
	for (iTick = 0; iTick < PEAK_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pcPeople->SetShown(SInt32Vec2(ROADSIDE_SIZE / 2, ROADSIDE_SIZE / 2), 2 * ROADSIDE_SIZE);
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			if (psWalker->uiLeg == WK_Street)
			{
				iKerbs += (pcWalkers->GetRoadside()->GetKerb(psWalker) != WB_None) ? 1 : 0;
				iWrongKerbs += (pcWalkers->GetRoadside()->GetKerb(psWalker) != FindKerbAhead(&pSimulation, psWalker)) ? 1 : 0;
				if (pcWalkers->GetRoadside()->IsAtKerb(psWalker) && (psWalker->sPassing.uiState == PS_None) && (psWalker->uiStood > 1))
				{
					iWaits++;
					iTurnedAway += DoesFaceRoad(pcWalkers, uiWho) ? 0 : 1;
					iBunched += (pcWalkers->GetPassing()->IsWalker(uiWho) && IsBunched(pcWalkers, uiWho)) ? 1 : 0;
				}
			}
			if ((psWalker->uiLeg == WK_Indoors) && (iTick % LOOK_AT_WALLS == 0) && pcWalkers->GetPassing()->IsWalker(uiWho) && !pcWalkers->GetMeetings()->IsOnStair(uiWho))
			{
				iIndoors++;
				iInWall += IsMiddleInWall(pcCity->GetGrid(), psWalker->sPlace) ? 1 : 0;
			}
			if (pcWalkers->GetRoadside()->IsOnRed(psWalker))
			{
				iRed++;
				iRedUnder += IsUnderAny(pSimulation->GetTraffic(), psWalker->sPlace) ? 1 : 0;
				iRedWrong += ((pcPeople->GetCreature(uiWho)->uiAge <= CAG_Child) || (pcPeople->GetCreature(uiWho)->uiAge == CAG_Old) || !pcWalkers->GetRoadside()->DoesRun(psWalker)) ? 1 : 0;
				cCard.Init();
				cCard.Make(pcPeople, uiWho);
				iRedUntold += cCard.cReason.szText.Contains("unning across against the lights") ? 0 : 1;
				cCard.Kill();
			}
			if (!pcWalkers->GetRoadside()->IsInRoad(uiWho))
			{
				continue;
			}
			iOut += (pcWalkers->GetRoadside()->GetRoadside(uiWho) == RO_Out) ? 1 : 0;
			iUnder += (IsUnderAny(pSimulation->GetTraffic(), psWalker->sPlace) && IsWellInRoad(pcPeople->GetParts()->pcPaths, psWalker->sPlace)) ? 1 : 0;
			iWrong += (((pcPeople->GetCreature(uiWho)->uiAge <= CAG_Child) || (pcPeople->GetCreature(uiWho)->uiAge == CAG_Old)) && IsWellInRoad(pcPeople->GetParts()->pcPaths, psWalker->sPlace)) ? 1 : 0;
			if (pcWalkers->GetRoadside()->GetRoadside(uiWho) == RO_Out)
			{
				cCard.Init();
				cCard.Make(pcPeople, uiWho);
				iUntold += cCard.cReason.szText.Contains("alking in the road, as the pavement's full") ? 0 : 1;
				cCard.Kill();
			}
		}
	}
	gcLogger.Info2(IntToString(iKerbs), " times somebody walks towards a kerb, and ", IntToString(iWaits), " that they wait at one, ", IntToString(iTurnedAway), " of them turned away and ", IntToString(iBunched), " bunched", NULL);
	gcLogger.Info2("Of ", IntToString(iIndoors), " who walk indoors ", IntToString(iInWall), " are in a wall", NULL);
	gcLogger.Info2("People ran across against the lights for ", IntToString(iRed), " ticks", NULL);
	AssertTrue(iRed > 100);
	AssertInt(0, iRedUnder);
	AssertInt(0, iRedWrong);
	AssertInt(0, iRedUntold);
	AssertInt(0, iUnder);
	AssertInt(0, iWrong);
	AssertInt(0, iUntold);
	AssertInt(0, iWrongKerbs);
	AssertInt(0, iTurnedAway);
	AssertTrue(iBunched * 20 < iWaits);
	AssertTrue(iIndoors > 1000);
	AssertTrue(iInWall * 1000 < iIndoors);
	AssertTrue(iWaits > 100);
	AssertTrue(iKerbs > 500);
	pSimulation = NULL;
	return iOut;
}


/** In the morning rush people walk in the road where the pavements are full, and at midday hardly anybody does. **/
static void TestRushHour(CCity* pcCity)
{
	int32	iMorning;
	int32	iMidday;

	iMorning = WatchRoads(pcCity, 8 * 60);
	iMidday = WatchRoads(pcCity, 12 * 60);
	gcLogger.Info2("In the road for ", IntToString(iMorning), " ticks in the morning, and ", IntToString(iMidday), " at midday", NULL);
	AssertTrue(iMorning > 300);		//It's thousands in some towns, and hundreds in others.
	AssertTrue(iMidday * 2 < iMorning);		//One who steps aside for a moment is some 60 ticks, and from none to 30 do.
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRoadside(void)
{
	STestRoadside*	psCity;

	BeginTests();
	ObjectsInit();
	psCity = new STestRoadside;
	InitTestCity(psCity, 109, ROADSIDE_SIZE, ROADSIDE_SIZE);
	psCity->cWalkers.Init();
	psCity->cTraffic.Init();
	psCity->cTraffic.Make(&psCity->cCity, &psCity->cPaths, ROADSIDE_VEHICLES);
	psCity->cTraffic.FillStreets(ROADSIDE_VEHICLES);

	TestTicksUntilBy(psCity);
	TestOverhead(psCity);
	TestStopsForPeople(psCity);
	TestFullPavements(psCity);
	TestCuttingAcross(psCity);
	TestRushHour(&psCity->cCity);

	psCity->cTraffic.Kill();
	psCity->cWalkers.Kill();
	KillTestCity(psCity);
	delete psCity;
	ObjectsKill(false);
	TestStatistics();
}

