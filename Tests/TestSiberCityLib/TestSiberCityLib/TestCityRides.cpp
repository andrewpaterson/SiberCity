//////////////////////////////////////////////////////////////////////////
//
// ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
// 
// Copyright (c) 2026 Andrew Paterson
// 
// This file is part of The Codaphela Project: Codaphela SiberCity
// 
// Codaphela SiberCity is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// Codaphela SiberCity is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.
// 
// ** ------------------------------------------------------------------------
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityWalkers.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_RIDE_TICKS		20000
#define TEST_RIDERS			60
#define TEST_LATE_TICKS		30000
#define TEST_CROWD			400		//Who ride from stop to stop all the while,
#define TEST_CROWD_TICKS	10000
#define TEST_TO_KERB		768			//How far before a stop a bus begins to go in to it.
#define TEST_KERB_TICKS		3000
#define TEST_KERB_JUMP		90			//Nor does it go in or out farther than this in a tick.


struct STestRides
{
	CCity			cCity;
	CFootPaths		cPaths;
	CIndoorWays		cWays;
	CCityTraffic	cTraffic;
	CCityRailway	cRailway;
	CCityRides		cRides;
	CCityRoutes		cRoutes;
};


//////////////////////////////////////////////////////////////////////////
//
// Every line goes along roads from one meeting to the next, and every second one is the way back of the one before.
//
//////////////////////////////////////////////////////////////////////////
static void TestLines(STestRides* psCity)
{
	CBusLines*		pcLines;
	SCityBusLine*	psLine;
	SCityBusStop*	psStop;
	SCityNode*		psNode;
	SCityNode*		psNext;
	size			ui;
	int32			iWrong;
	int32			i;

	pcLines = psCity->cCity.GetBuses();
	AssertTrue(pcLines->NumLines() >= 2);
	AssertSize(0, pcLines->NumLines() % 2);
	iWrong = 0;
	for (ui = 0; ui < pcLines->NumLines(); ui++)
	{
		psLine = pcLines->GetLine(ui);
		AssertTrue(psLine->uiNodes >= 2);
		AssertTrue(psLine->uiStops >= 2);
		for (i = 0; i + 1 < psLine->uiNodes; i++)
		{
			psNode = psCity->cCity.GetRoads()->GetNode(pcLines->GetNodeOf(ui, i));
			psNext = psCity->cCity.GetRoads()->GetNode(pcLines->GetNodeOf(ui, i + 1));
			iWrong += ((psNode->uiX == psNext->uiX) != (psNode->uiY == psNext->uiY)) ? 0 : 1;
		}
		if (ui % 2 == 1)
		{
			AssertInt(pcLines->GetLine(ui - 1)->uiNodes, psLine->uiNodes);
			iWrong += (pcLines->GetNodeOf(ui, 0) == pcLines->GetNodeOf(ui - 1, psLine->uiNodes - 1)) ? 0 : 1;
			iWrong += (pcLines->GetNodeOf(ui, psLine->uiNodes - 1) == pcLines->GetNodeOf(ui - 1, 0)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);

	//On the pavement, by the lane that a bus is in.
	for (ui = 0; ui < pcLines->NumStops(); ui++)
	{
		psStop = pcLines->GetStop(ui);
		iWrong += (psCity->cCity.GetLayout()->GetGround(psStop->uiX, psStop->uiY) == CG_Pavement) ? 0 : 1;
		iWrong += psCity->cPaths.IsWalkable(psStop->uiX, psStop->uiY) ? 0 : 1;
		iWrong += pcLines->IsAtStop(SInt32Vec2(psStop->uiX, psStop->uiY)) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertSize(pcLines->NumStops() + psCity->cRailway.NumStations() * 2, psCity->cRides.GetStops()->NumStops());
}


//////////////////////////////////////////////////////////////////////////
//
// From any stop to any other each ride brings them nearer, and it's by a line that calls at both ends of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestWays(STestRides* psCity)
{
	CCityRides*	pcRides;
	SRideWay*	psWay;
	size		uiFrom;
	size		uiTo;
	uint16		uiAt;
	int32		iWrong;
	int32		iRides;
	int32		iChanges;
	int32		iHops;

	pcRides = &psCity->cRides;
	iWrong = 0;
	iRides = 0;
	iChanges = 0;
	for (uiFrom = 0; uiFrom < pcRides->GetStops()->NumStops(); uiFrom++)
	{
		for (uiTo = 0; uiTo < pcRides->GetStops()->NumStops(); uiTo++)
		{
			psWay = pcRides->GetWays()->Get(uiFrom, uiTo);
			if (psWay->uiTicks == RIDE_FAR_NONE)
			{
				continue;
			}
			uiAt = (uint16)uiFrom;
			for (iHops = 0; (uiAt != uiTo) && (iHops < 20); iHops++)
			{
				psWay = pcRides->GetWays()->Get(uiAt, uiTo);
				if (psWay->uiLine != RIDE_ON_FOOT)
				{
					iRides++;
					iWrong += (pcRides->FindCall(psWay->uiLine, uiAt) < pcRides->FindCall(psWay->uiLine, psWay->uiNext)) ? 0 : 1;
					iWrong += (pcRides->FindCall(psWay->uiLine, psWay->uiNext) < pcRides->NumCalls(psWay->uiLine)) ? 0 : 1;
				}
				iWrong += (pcRides->GetWays()->Get(psWay->uiNext, uiTo)->uiTicks < psWay->uiTicks) ? 0 : 1;
				uiAt = psWay->uiNext;
			}
			iWrong += (uiAt == uiTo) ? 0 : 1;
			iChanges += (iHops > 1) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iRides > 20);
	AssertTrue(iChanges > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountAboard(STestRides* psCity)
{
	size	ui;
	int32	iAboard;

	iAboard = 0;
	for (ui = 0; ui < psCity->cTraffic.NumVehicles() + psCity->cRailway.NumTrains(); ui++)
	{
		iAboard += psCity->cRides.GetVehicles()->NumAboard((uint16)ui);
	}
	return iAboard;
}


//////////////////////////////////////////////////////////////////////////
//
// Each from a stop of their own to one far from it.
//
//////////////////////////////////////////////////////////////////////////
static void StartRiders(STestRides* psCity, CCityWalkers* pcWalkers, int32 iTicks)
{
	size	uiStops;
	uint16	uiWho;

	uiStops = psCity->cCity.GetBuses()->NumStops();
	for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
	{
		pcWalkers->Start(uiWho, GetStreetPlace(psCity->cRides.GetStops()->Get(uiWho % uiStops)->asFeet[0]), GetStreetPlace(psCity->cRides.GetStops()->Get((uiWho + uiStops / 2) % uiStops)->asFeet[0]));
		pcWalkers->Advance(uiWho, iTicks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// People wait at a stop, get on what comes, and are where they were going when they've got off.
//
//////////////////////////////////////////////////////////////////////////
static void TestRiding(STestRides* psCity)
{
	CCityWalkers			cWalkers;
	SCityWalker*			psWalker;
	SInt32Vec3				asLast[TEST_RIDERS];
	SInt32Vec3				sLast;
	SInt32Vec2				sCell;
	CArrayTemplate<uint16>	auiArrived;
	uint8					auiLegs[TEST_RIDERS];
	uint8					uiLast;
	uint16					uiWho;
	int32					iTicks;
	int32					iThere;
	int32					iWaited;
	int32					iRode;
	int32					iWrong;

	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, &psCity->cTraffic, TEST_RIDERS, 1);
	auiArrived.Init();
	StartRiders(psCity, &cWalkers, 1);
	for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
	{
		auiLegs[uiWho] = cWalkers.Get(uiWho)->uiLeg;
		asLast[uiWho] = cWalkers.Get(uiWho)->sPlace;
	}

	iThere = 0;
	iWaited = 0;
	iRode = 0;
	iWrong = 0;
	for (iTicks = 0; (iTicks < TEST_RIDE_TICKS) && (iThere < TEST_RIDERS); iTicks++)
	{
		psCity->cTraffic.Tick();
		cWalkers.Tick(&auiArrived);
		iThere += (int32)auiArrived.NumElements();
		for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
		{
			psWalker = cWalkers.Get(uiWho);
			uiLast = auiLegs[uiWho];
			sLast = asLast[uiWho];
			auiLegs[uiWho] = psWalker->uiLeg;
			asLast[uiWho] = psWalker->sPlace;
			iWaited += ((uiLast == WK_AtStop) && (psWalker->uiLeg == WK_GettingOn)) ? 1 : 0;
			iRode += ((uiLast == WK_Riding) && (psWalker->uiLeg != WK_Riding)) ? 1 : 0;

			//They never jump while they're seen, and there's somewhere to stand wherever they'd be let off.
			if (cWalkers.IsSeen(uiWho) && (uiLast != WK_Riding) && (uiLast != WK_None))
			{
				iWrong += (GetWalkFar(psWalker->sPlace, sLast) > psWalker->uiPace) ? 1 : 0;
			}
			if (psWalker->uiLeg == WK_Riding)
			{
				sCell = GetPlaceCell(cWalkers.GetPlace(uiWho));
				iWrong += psCity->cPaths.IsWalkable(sCell.x, sCell.y) ? 0 : 1;
			}
		}
	}
	AssertInt(TEST_RIDERS, iThere);
	AssertInt(iWaited, iRode);
	AssertTrue(iRode > TEST_RIDERS / 6);		//It's from 3 to 15 of 60 in a town of this size.
	AssertInt(0, iWrong);
	AssertInt(0, CountAboard(psCity));

	//Whoever stops half way leaves room for someone else.
	for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
	{
		cWalkers.Stop(uiWho);
	}
	AssertInt(0, CountAboard(psCity));
	StartRiders(psCity, &cWalkers, 600);
	AssertTrue(CountAboard(psCity) > 0);
	for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
	{
		cWalkers.Stop(uiWho);
	}
	AssertInt(0, CountAboard(psCity));
	auiArrived.Kill();
	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who still wait when the last has gone walk instead, down from a platform too, and nobody's left behind.
//
//////////////////////////////////////////////////////////////////////////
static void TestMissedTheLast(STestRides* psCity)
{
	CCityWalkers			cWalkers;
	CArrayTemplate<uint16>	auiArrived;
	CArrayTemplate<SRouteLeg>	asRoute;
	SInt32Vec2				sFrom;
	SInt32Vec2				sTo;
	uint16					uiWho;
	int32					iTicks;
	int32					iThere;
	int32					iWaiting;
	int32					iAboard;
	int32					iLater;
	size					ui;

	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, &psCity->cTraffic, TEST_RIDERS, 1);
	auiArrived.Init();
	StartRiders(psCity, &cWalkers, 1);
	iThere = 0;
	iWaiting = 0;
	for (iTicks = 0; (iTicks < TEST_LATE_TICKS) && (iWaiting < TEST_RIDERS / 10); iTicks++)
	{
		psCity->cTraffic.Tick();
		cWalkers.Tick(&auiArrived);
		iThere += (int32)auiArrived.NumElements();
		iWaiting = 0;
		for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
		{
			iWaiting += (cWalkers.Get(uiWho)->uiLeg == WK_AtStop) ? 1 : 0;
		}
	}
	AssertTrue(iWaiting >= TEST_RIDERS / 10);

	psCity->cRides.SetMinute(0);
	iLater = 0;
	iAboard = CountAboard(psCity);
	for (iTicks = 0; (iTicks < TEST_LATE_TICKS) && (iThere < TEST_RIDERS); iTicks++)
	{
		psCity->cTraffic.Tick();
		cWalkers.Tick(&auiArrived);
		iThere += (int32)auiArrived.NumElements();
		iLater += (CountAboard(psCity) > iAboard) ? 1 : 0;
		iAboard = CountAboard(psCity);
	}
	AssertInt(TEST_RIDERS, iThere);
	AssertInt(0, iLater);
	AssertInt(0, CountAboard(psCity));

	//Nor does anybody set out for one.
	sFrom = psCity->cRides.GetStops()->Get(0)->asFeet[0];
	sTo = psCity->cRides.GetStops()->Get(psCity->cRides.GetWays()->Get(0, (uint16)(psCity->cCity.GetBuses()->NumStops() / 2))->uiNext)->asFeet[0];
	asRoute.Init();
	psCity->cRoutes.Plan(&asRoute, GetStreetPlace(sFrom), GetStreetPlace(sTo));
	AssertTrue(asRoute.NumElements() > 0);
	for (ui = 0; ui < asRoute.NumElements(); ui++)
	{
		AssertInt(RL_Street, asRoute.Get(ui)->uiKind);
	}
	asRoute.Kill();
	AssertInt(INT32_MAX, psCity->cRides.GetTicksNow(1));
	psCity->cRides.SetMinute(12 * 60);
	AssertInt(1, psCity->cRides.GetTicksNow(1));

	auiArrived.Kill();
	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's still on a bus when it goes out of the city from its last stop was by that one last, and is while it comes back as another line.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarriedAway(STestRides* psCity)
{
	SCityVehicle*	psBus;
	SCityVehicle	sKept;
	SInt32Vec2		sLast;
	SInt32Vec2		sPlace;
	uint16			uiCalls;
	size			ui;
	int32			iBuses;

	iBuses = 0;
	for (ui = 0; ui < psCity->cTraffic.NumVehicles(); ui++)
	{
		psBus = psCity->cTraffic.GetVehicle(ui);
		if (psBus->uiLine == CITY_NONE)
		{
			continue;
		}
		iBuses++;
		sKept = *psBus;
		uiCalls = psCity->cRides.NumCalls(sKept.uiLine);
		sLast = psCity->cRides.GetStops()->Get(psCity->cRides.FindStop(sKept.uiLine, (uint16)(uiCalls - 1)))->asFeet[0];
		psBus->uiCall = uiCalls;
		psBus->iStands = 0;
		sPlace = psCity->cRides.GetVehicles()->GetLastStop(sKept.uiLine, (uint16)ui, 0);
		AssertInt(sLast.x, sPlace.x);
		AssertInt(sLast.y, sPlace.y);
		psBus->iStands = 1;		//Until it comes back.
		sPlace = psCity->cRides.GetVehicles()->GetLastStop(sKept.uiLine, (uint16)ui, 0);
		AssertInt(sLast.x, sPlace.x);
		AssertInt(sLast.y, sPlace.y);
		psBus->uiLine ^= 1;
		psBus->uiCall = 0;
		sPlace = psCity->cRides.GetVehicles()->GetLastStop(sKept.uiLine, (uint16)ui, 0);
		AssertInt(sLast.x, sPlace.x);
		AssertInt(sLast.y, sPlace.y);
		*psBus = sKept;
	}
	AssertTrue(iBuses > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A bus that takes people stands right by the kerb, and goes in to it and out again where nothing's parked: beside what is it's in the middle
// of its lane.
//
//////////////////////////////////////////////////////////////////////////
static void TestAtKerb(STestRides* psCity)
{
	CArrayTemplate<int32>	aiAside;
	STrafficLane*			psLane;
	SCityVehicle*			psBus;
	CCityTraffic*			pcTraffic;
	CBusRounds*				pcRounds;
	SBusCall*				psCall;
	SDriveEnd*				psEnd;
	size					ui;
	uint16					uiLine;
	uint16					uiCall;
	int32					iTicks;
	int32					iStood;
	int32					iOut;
	int32					iJumped;
	int32					iTouching;
	int32					iByParked;
	int32					iFar;
	int32					iKerb;

	pcTraffic = &psCity->cTraffic;
	pcRounds = pcTraffic->GetBuses()->GetRounds();
	iFar = (gasVehicleKinds[VK_Bus].iLength + gasVehicleKinds[VK_Car].iLength) / 2 + TEST_TO_KERB;
	iByParked = 0;
	for (uiLine = 0; uiLine < pcRounds->NumLines(); uiLine++)
	{
		for (uiCall = 0; uiCall < pcRounds->NumCalls(uiLine); uiCall++)
		{
			psCall = pcRounds->GetCall(uiLine, uiCall);
			for (ui = 0; ui < pcTraffic->GetTrips()->GetDriveWays()->NumEnds(); ui++)
			{
				psEnd = pcTraffic->GetTrips()->GetDriveWays()->GetEnd(ui);
				iByParked += (psEnd->bKerb && !psEnd->bInRoad && (psEnd->uiLane == psCall->uiLane) && (abs(psEnd->iAlong - psCall->iAlong) < iFar)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iByParked);

	InitFilled(&aiAside, pcTraffic->NumVehicles(), 0);
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		*aiAside.Get(ui) = pcTraffic->GetVehicle(ui)->iAside;
	}
	iStood = 0;
	iOut = 0;
	iJumped = 0;
	iTouching = 0;
	for (iTicks = 0; iTicks < TEST_KERB_TICKS; iTicks++)
	{
		pcTraffic->Tick();
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			psBus = pcTraffic->GetVehicle(ui);
			if (!pcTraffic->IsBus(psBus) || (psBus->uiLane == CITY_NONE))
			{
				continue;
			}
			psLane = pcTraffic->GetNetwork()->GetLane(psBus->uiLane);
			iKerb = pcTraffic->GetUrgent()->GetAsideToMakeWay(psLane);
			iStood += (psBus->iStands > 0) ? 1 : 0;
			iOut += ((psBus->iStands > 0) && (psBus->iAside < iKerb - WALK_UNITS / 4)) ? 1 : 0;
			iJumped += (abs(psBus->iAside - *aiAside.Get(ui)) > TEST_KERB_JUMP) ? 1 : 0;
			*aiAside.Get(ui) = psBus->iAside;
		}
		iTouching += ((iTicks & 3) == 0) ? CountTouching(pcTraffic) : 0;
	}
	AssertTrue(iStood > 1000);
	AssertInt(0, iOut);
	AssertInt(0, iJumped);
	AssertInt(0, iTouching);
	aiAside.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far somebody who has just got on a bus that stands, or is about to get off it, is from its door.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFarFromBusDoor(STestRides* psCity, SCityWalker* psWalker)
{
	SInt32Vec3	sDoor;

	sDoor = psCity->cRides.GetStops()->GetBusDoor(psWalker->uiRide);
	return GetWalkFar(sDoor, psWalker->sPlace) + abs(sDoor.z - psWalker->sPlace.z);
}


//////////////////////////////////////////////////////////////////////////
//
// Many ride from stop to stop and on again, so that there are people to get off wherever others wait: nobody gets on until
// they've all got off.  They get on and off by the bus's own door, and are never put anywhere else.
//
//////////////////////////////////////////////////////////////////////////
static void TestLettingOff(STestRides* psCity)
{
	CCityWalkers			cWalkers;
	SCityWalker*			psWalker;
	SCityWalker*			psOther;
	SRouteLeg*				psLeg;
	SRouteLeg*				psTheirs;
	CArrayTemplate<uint16>	auiArrived;
	uint8					auiLegs[TEST_CROWD];
	size					uiStops;
	size					ui;
	uint16					uiWho;
	uint16					uiOther;
	int32					iTicks;
	int32					iOn;
	int32					iOff;
	int32					iTooSoon;
	int32					iCrowded;
	int32					iByDoor;
	int32					iElsewhere;
	int32					iDown;
	int32					iInRoad;
	bool					bTooSoon;

	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, &psCity->cTraffic, TEST_CROWD, 1);
	auiArrived.Init();
	uiStops = psCity->cCity.GetBuses()->NumStops();
	for (uiWho = 0; uiWho < TEST_CROWD; uiWho++)
	{
		auiLegs[uiWho] = WK_None;
		auiArrived.Add(&uiWho);
	}
	iOn = 0;
	iOff = 0;
	iTooSoon = 0;
	iCrowded = 0;
	iByDoor = 0;
	iElsewhere = 0;
	iDown = 0;
	iInRoad = 0;
	for (iTicks = 0; iTicks < TEST_CROWD_TICKS; iTicks++)
	{
		for (ui = 0; ui < auiArrived.NumElements(); ui++)
		{
			uiWho = *auiArrived.Get(ui);
			uiOther = (uint16)((uiWho + iTicks) % uiStops);
			cWalkers.Start(uiWho, GetStreetPlace(psCity->cRides.GetStops()->Get(uiOther)->asFeet[0]), GetStreetPlace(psCity->cRides.GetStops()->Get((uiOther + uiStops / 2) % uiStops)->asFeet[0]));
		}
		psCity->cTraffic.Tick();
		cWalkers.Tick(&auiArrived);
		for (ui = 0; ui < psCity->cTraffic.NumVehicles(); ui++)
		{
			iCrowded += (psCity->cRides.GetVehicles()->NumAboard((uint16)ui) > GetCarrierHolds(VK_Bus)) ? 1 : 0;
		}
		for (uiWho = 0; uiWho < TEST_CROWD; uiWho++)
		{
			psWalker = cWalkers.Get(uiWho);
			iOff += ((auiLegs[uiWho] == WK_Riding) && (psWalker->uiLeg != WK_Riding)) ? 1 : 0;
			if (((auiLegs[uiWho] == WK_GettingOn) && (psWalker->uiLeg == WK_Riding)) || ((auiLegs[uiWho] == WK_Riding) && (psWalker->uiLeg == WK_GettingOff)))
			{
				if (!psCity->cRides.IsTrain(psWalker->GetLeg()->uiLine) && psCity->cRides.GetVehicles()->IsStanding(psWalker->uiRide))
				{
					iByDoor++;
					iElsewhere += (GetFarFromBusDoor(psCity, psWalker) != 0) ? 1 : 0;
				}
			}
			if ((auiLegs[uiWho] == WK_GettingOff) && (psWalker->uiLeg == WK_Street))
			{
				iDown++;
				iInRoad += (psCity->cCity.GetLayout()->GetGround(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL) == CG_Pavement) ? 0 : 1;
			}
			if ((auiLegs[uiWho] == WK_AtStop) && (psWalker->uiLeg == WK_GettingOn))
			{
				iOn++;
				psLeg = psWalker->asRoute.Get(psWalker->uiRoute);
				bTooSoon = false;
				for (uiOther = 0; uiOther < TEST_CROWD; uiOther++)
				{
					psOther = cWalkers.Get(uiOther);
					if ((psOther->uiLeg == WK_Riding) && (psOther->uiRide == psWalker->uiRide))
					{
						psTheirs = psOther->asRoute.Get(psOther->uiRoute);
						bTooSoon = bTooSoon || ((psTheirs->uiLine == psLeg->uiLine) && (psTheirs->uiCallTo == psLeg->uiCall));
					}
				}
				iTooSoon += bTooSoon ? 1 : 0;
			}
		}
		for (uiWho = 0; uiWho < TEST_CROWD; uiWho++)
		{
			auiLegs[uiWho] = cWalkers.Get(uiWho)->uiLeg;
		}
	}
	gcLogger.Info2(IntToString(iOn), " got on, ", IntToString(iTooSoon), " of them before others had got off, and ", IntToString(iOff), " got off", NULL);
	AssertTrue(iOn > TEST_CROWD / 5);
	AssertTrue(iOff > TEST_CROWD / 5);
	AssertInt(0, iTooSoon);
	AssertInt(0, iCrowded);
	gcLogger.Info2(IntToString(iByDoor), " times by a bus's door and ", IntToString(iElsewhere), " elsewhere, ", IntToString(iDown), " down on the pavement and ", IntToString(iInRoad), " in the road", NULL);
	AssertTrue(iByDoor > TEST_CROWD / 5);
	AssertInt(0, iElsewhere);
	AssertInt(0, iInRoad);
	for (uiWho = 0; uiWho < TEST_CROWD; uiWho++)
	{
		cWalkers.Stop(uiWho);
	}
	AssertInt(0, CountAboard(psCity));
	auiArrived.Kill();
	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's feet are on something, near enough, and there's
// nothing where the rest of them is.
//
//////////////////////////////////////////////////////////////////////////
static bool IsStoodOn(CCityGrid* pcGrid, SInt32Vec3 sPlace)
{
	int32	x;
	int32	y;
	int32	z;
	int32	i;
	bool	bOn;

	x = sPlace.x / WALK_UNITS;
	y = sPlace.y / WALK_UNITS;
	z = sPlace.z / WALK_UNITS;
	bOn = false;
	for (i = -3; i <= 1; i++)
	{
		bOn = bOn || IsFineKindSolid(pcGrid->GetKind(x, y, z + i));
	}
	for (i = 3; i < PERSON_HEIGHT; i++)
	{
		bOn = bOn && !IsFineKindSolid(pcGrid->GetKind(x, y, z + i));
	}
	return bOn;
}


//////////////////////////////////////////////////////////////////////////
//
// Up the stairs, along the platform, on to a train, off at another station and down to the street, always on something.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrains(STestRides* psCity)
{
	CCityWalkers			cWalkers;
	SCityWalker*			psWalker;
	CArrayTemplate<uint16>	auiArrived;
	SInt32Vec3				asLast[TEST_RIDERS];
	uint8					auiLegs[TEST_RIDERS];
	SRideStop*				psFrom;
	SRideStop*				psTo;
	size					uiStations;
	size					uiFirst;
	uint16					uiWho;
	int32					iTicks;
	int32					iThere;
	int32					iTrains;
	int32					iUp;
	int32					iWrong;

	uiStations = psCity->cRailway.NumStations();
	AssertTrue(uiStations >= 2);
	uiFirst = psCity->cRides.GetStops()->NumStops() - uiStations * 2;
	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, &psCity->cTraffic, TEST_RIDERS, 1);
	auiArrived.Init();
	for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
	{
		psFrom = psCity->cRides.GetStops()->Get(uiFirst + ((uiWho / 2) % uiStations) * 2 + (uiWho & 1));
		psTo = psCity->cRides.GetStops()->Get(uiFirst + ((uiWho / 2 + 1 + uiWho / 8 % (uiStations - 1)) % uiStations) * 2);
		AssertTrue((psFrom->uiFeet > 0) && (psTo->uiFeet > 0));
		cWalkers.Start(uiWho, GetStreetPlace(psFrom->asFeet[uiWho / 4 % psFrom->uiFeet]), GetStreetPlace(psTo->asFeet[0]));
		auiLegs[uiWho] = WK_None;
	}

	iThere = 0;
	iTrains = 0;
	iUp = 0;
	iWrong = 0;
	for (iTicks = 0; (iTicks < TEST_RIDE_TICKS) && (iThere < TEST_RIDERS); iTicks++)
	{
		psCity->cTraffic.Tick();
		psCity->cRailway.Tick();
		cWalkers.Tick(&auiArrived);
		iThere += (int32)auiArrived.NumElements();
		for (uiWho = 0; uiWho < TEST_RIDERS; uiWho++)
		{
			psWalker = cWalkers.Get(uiWho);
			if (cWalkers.GetRiding()->IsOnRide(psWalker) && psCity->cRides.IsTrain(psWalker->asRoute.Get(psWalker->uiRoute)->uiLine))
			{
				iTrains += ((psWalker->uiLeg == WK_GettingOff) && (auiLegs[uiWho] == WK_Riding)) ? 1 : 0;
				if (cWalkers.IsSeen(uiWho))
				{
					iUp++;
					iWrong += IsStoodOn(psCity->cCity.GetGrid(), psWalker->sPlace) ? 0 : 1;
				}
			}
			if (cWalkers.IsSeen(uiWho) && (auiLegs[uiWho] != WK_Riding) && (auiLegs[uiWho] != WK_None) && (auiLegs[uiWho] != WK_Waiting))
			{
				iWrong += (GetWalkFar(psWalker->sPlace, asLast[uiWho]) > psWalker->uiPace) ? 1 : 0;
				iWrong += (abs(psWalker->sPlace.z - asLast[uiWho].z) > 2 * WALK_UNITS) ? 1 : 0;
			}
			auiLegs[uiWho] = psWalker->uiLeg;
			asLast[uiWho] = psWalker->sPlace;
		}
	}
	AssertInt(TEST_RIDERS, iThere);
	AssertTrue(iTrains > TEST_RIDERS / 2);
	AssertTrue(iUp > iTrains * 200);
	AssertInt(0, iWrong);
	AssertInt(0, CountAboard(psCity));
	auiArrived.Kill();
	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without anything to ride everybody walks.
//
//////////////////////////////////////////////////////////////////////////
static void TestOnFoot(STestRides* psCity)
{
	CArrayTemplate<SRouteLeg>	asRoute;
	CCityRides					cRides;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	uint16						uiFrom;
	uint16						uiTo;
	size						ui;

	cRides.Init();
	sFrom = psCity->cRides.GetStops()->Get(0)->asFeet[0];
	sTo = psCity->cRides.GetStops()->Get(psCity->cCity.GetBuses()->NumStops() / 2)->asFeet[0];
	AssertInt(INT32_MAX, cRides.GetWays()->GetTicks(sFrom, sTo));
	AssertInt(INT32_MAX, cRides.GetWays()->FindStops(sFrom, sTo, &uiFrom, &uiTo));
	AssertInt(INT32_MAX, psCity->cRides.GetWays()->GetTicks(SInt32Vec2(-1, 4), sTo));
	cRides.Kill();

	//Nor does anybody wait for a bus to go round the corner.
	asRoute.Init();
	sTo = GetWalkCell(psCity->cRides.GetStops()->GetTurn(0, sFrom, 0, 3, SInt32Vec2(3, 3)));
	psCity->cRoutes.Plan(&asRoute, GetStreetPlace(sFrom), GetStreetPlace(sTo));
	AssertTrue(asRoute.NumElements() > 0);
	for (ui = 0; ui < asRoute.NumElements(); ui++)
	{
		AssertInt(RL_Street, asRoute.Get(ui)->uiKind);
	}
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRides(void)
{
	STestRides	sCity;

	BeginTests();
	ObjectsInit();

	sCity.cCity.Init();
	MakeCity(&sCity.cCity, 15, 384, 384);		//In many smaller ones nobody's way is far enough for a bus.
	InitTestPaths(&sCity.cPaths, &sCity.cCity);
	sCity.cWays.Init();
	sCity.cWays.Make(sCity.cCity.GetGrid(), sCity.cCity.GetRooms(), &sCity.cPaths);
	sCity.cTraffic.Init();
	sCity.cTraffic.Make(&sCity.cCity, &sCity.cPaths, TRAFFIC_VEHICLES_MOST);
	sCity.cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	sCity.cRailway.Init();
	sCity.cRailway.Make(&sCity.cCity);
	sCity.cRides.Init();
	sCity.cRides.Make(&sCity.cCity, &sCity.cPaths, &sCity.cTraffic, &sCity.cRailway);
	sCity.cRoutes.Init();
	sCity.cRoutes.Make(sCity.cCity.GetGrid(), sCity.cCity.GetRooms(), &sCity.cPaths, &sCity.cWays, &sCity.cRides);

	TestLines(&sCity);
	TestWays(&sCity);
	TestRiding(&sCity);
	TestMissedTheLast(&sCity);
	TestCarriedAway(&sCity);
	TestAtKerb(&sCity);
	TestLettingOff(&sCity);
	TestTrains(&sCity);
	TestOnFoot(&sCity);

	sCity.cRoutes.Kill();
	sCity.cRides.Kill();
	sCity.cRailway.Kill();
	sCity.cTraffic.Kill();
	sCity.cWays.Kill();
	sCity.cPaths.Kill();
	sCity.cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}

