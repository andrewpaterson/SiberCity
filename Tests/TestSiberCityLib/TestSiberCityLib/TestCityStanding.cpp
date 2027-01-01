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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/SeatSteps.h"
#include "SiberCityLib/StandingPlaces.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define STANDING_PEOPLE		2000
#define STANDING_MINUTES	40
#define STANDING_IN_ROOM	6		//As many as are given places about one spot.
#define STANDING_JUMP		256		//Further than anybody goes in a tick, in WALK_UNITS.
#define STANDING_THROWN		(WALK_UNITS * PATTERN_SIZE)	//Further than anybody steps aside to stand somewhere: a game cell.


//////////////////////////////////////////////////////////////////////////
//
// A place is one person's until they leave it, and those who find one near the same spot are all in its room and out of one another's way.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlacesOfTheirOwn(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	const SCityParts*		psParts;
	CStandingPlaces			cStanding;
	SPlace					asPlaces[STANDING_IN_ROOM];
	SPlace					sSpot;
	SPlace					sMine;
	uint32					uiSpot;
	uint16					uiWho;
	uint16					uiOther;
	int32					iRooms;
	bool					bAll;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 100);
	psParts = pSimulation->GetBehaviour()->GetParts();
	cStanding.Init();
	cStanding.Make(psParts->pcHomes, psParts->pcWays, psParts->pcPaths, psParts->pcTraffic, STANDING_IN_ROOM);
	iRooms = 0;
	for (uiSpot = 0; uiSpot < psParts->pcHomes->NumSpots(); uiSpot += 401)
	{
		sSpot = psParts->pcHomes->GetSpot(uiSpot)->sPlace;
		if ((psParts->pcHomes->GetSpot(uiSpot)->uiUse == SU_Floor) || (psParts->pcWays->GetRoomAt(sSpot) == CITY_NONE))
		{
			continue;
		}
		AssertTrue(cStanding.IsFront(sSpot));
		bAll = true;
		for (uiWho = 0; uiWho < STANDING_IN_ROOM; uiWho++)
		{
			bAll = bAll && cStanding.FindFree(uiWho, sSpot, &asPlaces[uiWho]);
			if (!bAll)
			{
				break;
			}
			AssertFalse(cStanding.IsFront(asPlaces[uiWho]));
			AssertTrue(cStanding.CanStand(asPlaces[uiWho]));
			AssertInt(psParts->pcWays->GetRoomAt(sSpot), psParts->pcWays->GetRoomAt(asPlaces[uiWho]));
			AssertTrue(cStanding.Take(uiWho, asPlaces[uiWho]));
			AssertInt(uiWho, cStanding.GetWho(asPlaces[uiWho]));
			for (uiOther = 0; uiOther < uiWho; uiOther++)
			{
				AssertTrue(Greater(abs(GetPlaceFine(asPlaces[uiWho]).x - GetPlaceFine(asPlaces[uiOther]).x), abs(GetPlaceFine(asPlaces[uiWho]).y - GetPlaceFine(asPlaces[uiOther]).y)) >= 2);
			}
		}
		if (bAll)
		{
			iRooms++;
			AssertFalse(cStanding.Take(0, asPlaces[1]));
			AssertFalse(cStanding.GetMine(0, &sMine));
			AssertInt(STANDING_NOBODY, cStanding.GetWho(asPlaces[0]));
			AssertTrue(cStanding.Take(0, asPlaces[0]));
		}
		for (uiWho = 0; uiWho < STANDING_IN_ROOM; uiWho++)
		{
			cStanding.Leave(uiWho);
		}
	}
	AssertTrue(iRooms > 10);
	cStanding.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The room that a seat or a bed takes up, in fine cells.  False if nothing of that kind's there.
//
//////////////////////////////////////////////////////////////////////////
static bool FindSeat(CCityGrid* pcGrid, SRoomSpot* psSpot, SInt32Vec3* psCorner, SInt32Vec2* psSize)
{
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	size		uiProps;
	int32		x;
	int32		y;

	sCell.Init(psSpot->sBody.x / TRAFFIC_CELL, psSpot->sBody.y / TRAFFIC_CELL);
	for (y = Greater(sCell.y - 2, 0); y <= Lesser(sCell.y + 2, pcGrid->GetDepth() - 1); y++)
	{
		for (x = Greater(sCell.x - 2, 0); x <= Lesser(sCell.x + 2, pcGrid->GetWidth() - 1); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				*psCorner = pcGrid->GetPropPlace(x, y, psProp);
				*psSize = pcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[psProp->uiPlace >> PROP_TURN_SHIFT];
				if ((GetPlainProp(psProp->uiProp) == psSpot->uiProp) && (abs(psCorner->z * WALK_UNITS - psSpot->sBody.z) < TRAFFIC_CELL) &&
					(psSpot->sBody.x >= psCorner->x * WALK_UNITS) && (psSpot->sBody.x <= (psCorner->x + psSize->x) * WALK_UNITS) &&
					(psSpot->sBody.y >= psCorner->y * WALK_UNITS) && (psSpot->sBody.y <= (psCorner->y + psSize->y) * WALK_UNITS))
				{
					GetWholeThing(pcGrid->GetPropTable(), psProp->uiProp, GetPropTurn(psProp), psCorner, psSize);		//Nobody goes through the rest of their own bed.
					return true;
				}
				psProp++;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody goes through anything between a seat or a bed and the floor that they get off it to.
//
//////////////////////////////////////////////////////////////////////////
static void TestNothingBeforeSeats(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	const SCityParts*		psParts;
	SRoomSpot*				psSpot;
	SInt32Vec3				sCorner;
	SInt32Vec2				sSize;
	SInt32Vec2				sFine;
	SInt32Vec2				sAt;
	uint32					uiSpot;
	int32					iSeats;
	int32					iThrough;
	int32					i;
	int32					z;
	bool					bThrough;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 100);
	psParts = pSimulation->GetBehaviour()->GetParts();
	iSeats = 0;
	iThrough = 0;
	for (uiSpot = 0; uiSpot < psParts->pcHomes->NumSpots(); uiSpot++)
	{
		psSpot = psParts->pcHomes->GetSpot(uiSpot);
		if (((psSpot->uiUse != SU_Sit) && (psSpot->uiUse != SU_Lie)) || (psParts->pcWays->GetRoomAt(psSpot->sPlace) == CITY_NONE) || !FindSeat(pcCity->GetGrid(), psSpot, &sCorner, &sSize))
		{
			continue;
		}
		iSeats++;
		bThrough = false;
		sFine = GetPlaceFine(psSpot->sPlace);
		for (i = 0; i <= 16; i++)
		{
			sAt.Init((psSpot->sBody.x * (16 - i) + (sFine.x * WALK_UNITS + WALK_UNITS / 2) * i) / 16 / WALK_UNITS, (psSpot->sBody.y * (16 - i) + (sFine.y * WALK_UNITS + WALK_UNITS / 2) * i) / 16 / WALK_UNITS);
			for (z = 1; ((sAt.x < sCorner.x) || (sAt.x >= sCorner.x + sSize.x) || (sAt.y < sCorner.y) || (sAt.y >= sCorner.y + sSize.y)) && (z < 7); z++)
			{
				bThrough = bThrough || IsFineKindSolid(pcCity->GetGrid()->GetKind(sAt.x, sAt.y, sCorner.z + z));
			}
		}
		iThrough += bThrough ? 1 : 0;
	}
	AssertInt(0, iThrough);
	AssertTrue(iSeats > 1000);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's to be on a seat goes over to it, and off it again.  Nobody who wasn't seen a moment ago does, nor anybody who walks.
//
//////////////////////////////////////////////////////////////////////////
static void TestSteppingOver(void)
{
	CSeatSteps	cSteps;
	SInt32Vec3	sPlace;
	uint32		uiWalked;
	uint8		uiFacing;
	int32		iTick;
	bool		bBehind;

	cSteps.Init();
	cSteps.Make(1);
	uiFacing = CS_South;
	uiWalked = 0;
	bBehind = true;
	sPlace.Init(1000, 1000, 0);
	AssertFalse(cSteps.Move(0, 0, 0, false, false, &sPlace, &uiFacing, &uiWalked));
	for (iTick = 1; iTick <= 10; iTick++)
	{
		sPlace.Init(1000 + SEAT_STEP_PACE * 10, 1000, SEAT_STEP_PACE * 5);
		AssertBool(iTick < 10, cSteps.Move(0, iTick, 0, true, false, &sPlace, &uiFacing, &uiWalked));
		AssertInt(1000 + SEAT_STEP_PACE * iTick, sPlace.x);
	}
	AssertInt(CS_East, uiFacing);
	AssertInt(SEAT_STEP_PACE * 5, sPlace.z);

	sPlace.Init(1000, 1000, 0);
	AssertTrue(cSteps.Move(0, 11, 0, false, true, &sPlace, &uiFacing, &uiWalked));
	AssertInt(CS_West, uiFacing);
	AssertInt(1000 + SEAT_STEP_PACE * 10 - SEAT_STEP_CATCH, sPlace.x);
	for (iTick = 1; iTick <= 20; iTick++)
	{
		sPlace.Init(1000 - PACE_FASTEST * RUN_FASTER * iTick, 1000, 0);		//They run, and are drawn where they are before long.
		bBehind = cSteps.Move(0, 11 + iTick, 0, false, true, &sPlace, &uiFacing, &uiWalked);
	}
	AssertFalse(bBehind);

	sPlace.Init(1000, 1000, 0);
	AssertFalse(cSteps.Move(0, 32 + SEAT_STEP_FORGOTTEN, 0, false, true, &sPlace, &uiFacing, &uiWalked));
	AssertInt(1000, sPlace.x);
	sPlace.Init(1000 + SEAT_STEP_SHUFFLE, 1000, 0);
	AssertFalse(cSteps.Move(0, 33 + SEAT_STEP_FORGOTTEN, 0, false, true, &sPlace, &uiFacing, &uiWalked));
	cSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two are so near that they'd touch.
//
//////////////////////////////////////////////////////////////////////////
static bool IsStoodNear(SPlace sPlace, SPlace sOther)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sTo;

	sFine = GetPlaceFine(sPlace);
	sTo = GetPlaceFine(sOther);
	return (GetPlaceStorey(sPlace) == GetPlaceStorey(sOther)) && (Greater(abs(sFine.x - sTo.x), abs(sFine.y - sTo.y)) < STAND_APART);
}


//////////////////////////////////////////////////////////////////////////
//
// In the evening hardly anybody stands where another does, and nobody's on a seat or a bed, or off it, from one tick to the next.  Nor is
// anybody anywhere else on their storey, however they're interrupted on their way.
//
//////////////////////////////////////////////////////////////////////////
static void TestOnePlaceEach(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SInt32Vec3>	asWas;
	CArrayTemplate<int32>		aiStorey;	//The storey that they were on then.
	CArrayTemplate<uint8>		auiWas;		//0 if they weren't seen, 1 on the floor and 2 on something.
	CArrayTemplate<SPlace>		asStood;
	SPersonShown				sShown;
	SPlace						sPlace;
	uint8						uiNow;
	uint16						uiWho;
	size						ui;
	int32						iTick;
	int32						iShared;
	int32						iNear;
	int32						iStood;
	int32						iOnOff;
	int32						iJumps;
	int32						iThrown;	//More than a game cell away in a tick.
	bool						bSeen;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 20 * 60, STANDING_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	ShowWholeCity(pcPeople, pcCity);
	asStood.Init();
	uiNow = 0;
	InitFilled(&asWas, pcPeople->NumWhos(), SInt32Vec3(0, 0, 0));
	InitFilled(&aiStorey, pcPeople->NumWhos(), (int32)0);
	InitFilled(&auiWas, pcPeople->NumWhos(), (uint8)0);
	iShared = 0;
	iNear = 0;
	iStood = 0;
	iOnOff = 0;
	iJumps = 0;
	iThrown = 0;
	for (iTick = 0; iTick < STANDING_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		asStood.ReInit();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			bSeen = (pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)) || pcPeople->GetWalkers()->IsSeen(uiWho)) && pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && !sShown.bBaby && !sShown.bRaised;
			uiNow = (uint8)(bSeen ? (sShown.bOn ? 2 : 1) : 0);
			if ((uiNow != 0) && (*auiWas.Get(uiWho) != 0) && (uiNow != *auiWas.Get(uiWho)))
			{
				iOnOff++;
				iJumps += (GetWalkFar(sShown.sPlace, *asWas.Get(uiWho)) > STANDING_JUMP) ? 1 : 0;
			}
			iThrown += ((uiNow != 0) && (*auiWas.Get(uiWho) != 0) && (sShown.iStorey == *aiStorey.Get(uiWho)) && (GetWalkFar(sShown.sPlace, *asWas.Get(uiWho)) > STANDING_THROWN)) ? 1 : 0;
			*auiWas.Get(uiWho) = uiNow;
			if (uiNow != 0)
			{
				*asWas.Get(uiWho) = sShown.sPlace;
				*aiStorey.Get(uiWho) = sShown.iStorey;
			}
			if ((iTick % (TICKS_IN_MINUTE * 5) != 0) || (uiNow != 1) || pcPeople->GetWalkers()->IsWalking(uiWho))
			{
				continue;
			}
			sPlace = pcPeople->GetPlace(uiWho);
			for (ui = 0; ui < asStood.NumElements(); ui++)
			{
				iShared += asStood.Get(ui)->Is(sPlace) ? 1 : 0;
				iNear += IsStoodNear(*asStood.Get(ui), sPlace) ? 1 : 0;
			}
			asStood.Add(&sPlace);
			iStood++;
		}
	}
	gcLogger.Info2("Got on or off a seat or a bed ", IntToString(iOnOff), " times, and jumped ", IntToString(iJumps), " of them.  Two stood in one place ", IntToString(iShared), " times in ", IntToString(STANDING_MINUTES / 5), " looks, and nearer than they need ", IntToString(iNear), " times of ", IntToString(iStood), NULL);
	AssertTrue(iOnOff > 500);
	AssertInt(0, iJumps);
	AssertInt(0, iThrown);
	AssertTrue(iShared <= STANDING_MINUTES / 5 * 2);
	AssertTrue(iNear * 25 <= iStood);		//Those in queues, mostly.
	asStood.Kill();
	auiWas.Kill();
	aiStorey.Kill();
	asWas.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityStanding(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 160, 160);
	TestSteppingOver();
	TestPlacesOfTheirOwn(&cCity);
	TestNothingBeforeSeats(&cCity);
	TestOnePlaceEach(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

