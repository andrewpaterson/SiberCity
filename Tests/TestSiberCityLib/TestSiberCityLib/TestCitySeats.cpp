/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/OutdoorSpots.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/RoomSpots.h"
#include "TestLib/Assert.h"


#define SEATS_PEOPLE	2000
#define SEATS_FROM		(7 * 60)
#define SEATS_MINUTES	(12 * 60)
#define TEST_POOL_ACROSS	(PATTERN_SIZE * WALK_UNITS + 10 * WALK_UNITS / 4)	//From one who sits in a pool to who sits across from them.


//What's sat on that nobody used to sit on.
static const uint16	gauiSeats[] = {PR_BarrelTable, PR_BusShelter, PR_Lounger, PR_RoofLounge, PR_WeightsBench, PR_HoldingBench, PR_TreatmentCouch};


//////////////////////////////////////////////////////////////////////////
//
// Whatever has a seat in it is sat on by somebody, but for what's only for show.
//
//////////////////////////////////////////////////////////////////////////
static void TestEverySeatIsUsed(void)
{
	static const uint16	auiShown[] =
	{
		PR_HighChair, PR_Pram,		//A baby's only ever drawn lying down.
		PR_Wheelchair,
		PR_CoatPegs,				//It's shoes that are on its bench.
		PR_IndoorBench,				//No city has one.
	};
	CPropTable			cTable;
	const SPropShape*	psShape;
	uint16				uiKind;
	uint16				uiProp;
	size				ui;
	int32				iSeats;
	int32				iCell;
	bool				bSeat;
	bool				bShown;

	cTable.Init();
	iSeats = 0;
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		psShape = cTable.Get(uiProp);
		bSeat = false;
		for (iCell = 0; iCell < PATTERN_SIZE * PATTERN_SIZE * psShape->iHeight; iCell++)
		{
			uiKind = GetLevelsKind(psShape->asCells, iCell % PATTERN_SIZE, iCell / PATTERN_SIZE % PATTERN_SIZE, iCell / (PATTERN_SIZE * PATTERN_SIZE));
			bSeat |= (uiKind == FK_Bench) || (uiKind == FK_SwivelChair) || (uiKind == FK_BarStool) || (uiKind == FK_BoothSeat);
		}
		if (!bSeat || (GetPlainProp(uiProp) != uiProp) || ((uiProp > 0) && (GetThingSize((uint16)(uiProp - 1), CS_North).x > 1)))		//The second half of something goes with the first.
		{
			continue;
		}
		iSeats++;
		bShown = false;
		for (ui = 0; ui < sizeof(auiShown) / sizeof(uint16); ui++)
		{
			bShown |= auiShown[ui] == uiProp;
		}
		if (IsUsed(uiProp) || IsUsedOutdoors(uiProp) || bShown)
		{
			continue;
		}
		gcLogger.Info2("Nobody uses the ", psShape->szName, NULL);
		AssertTrue(false);
	}
	AssertTrue(iSeats > 20);
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a bath lies along it, and in a pool they sit at its ends and look across to each other, all with the water over their hips.
//
//////////////////////////////////////////////////////////////////////////
static void TestBaths(CCityHomes* pcHomes, CCityGrid* pcGrid)
{
	SRoomSpot*	psSpot;
	SRoomSpot*	psOther;
	SInt32Vec2	sAhead;
	SInt32Vec3	sAt;
	uint16		uiBath;
	int32		iBaths;
	int32		iPool;
	int32		iAcross;
	uint32		ui;
	uint32		uiOther;

	iBaths = 0;
	iPool = 0;
	iAcross = 0;
	for (ui = 0; ui < pcHomes->NumSpots(); ui++)
	{
		psSpot = pcHomes->GetSpot(ui);
		if ((psSpot->uiTask != PTA_Bathe) && (psSpot->uiTask != PTA_BatheOut))
		{
			AssertInt(0, GetWaterOver(psSpot->uiProp));
			continue;
		}
		AssertTrue(GetWaterOver(psSpot->uiProp) > 2 * WALK_UNITS);
		if (psSpot->uiTask == PTA_Bathe)
		{
			iBaths++;
			sAhead = GetSideStep((ECitySide)psSpot->uiBodyFacing);
			sAt.Init(psSpot->sBody.x / WALK_UNITS, psSpot->sBody.y / WALK_UNITS, (psSpot->sBody.z + GetWaterOver(psSpot->uiProp)) / WALK_UNITS - 1);
			uiBath = pcGrid->GetKind(sAt.x, sAt.y, sAt.z);
			AssertTrue(pcGrid->GetKind(sAt.x + 2 * sAhead.x, sAt.y + 2 * sAhead.y, sAt.z) == uiBath);
			AssertTrue(pcGrid->GetKind(sAt.x - 2 * sAhead.x, sAt.y - 2 * sAhead.y, sAt.z) == uiBath);
			AssertTrue(pcGrid->GetKind(sAt.x + 3 * sAhead.y, sAt.y + 3 * sAhead.x, sAt.z) != uiBath);
			AssertTrue(pcGrid->GetKind(sAt.x - 3 * sAhead.y, sAt.y - 3 * sAhead.x, sAt.z) != uiBath);
			continue;
		}
		iPool++;
		sAhead = GetSideStep((ECitySide)psSpot->uiBodyFacing);
		for (uiOther = 0; uiOther < pcHomes->NumSpots(); uiOther++)
		{
			psOther = pcHomes->GetSpot(uiOther);
			if ((psOther->uiTask == PTA_BatheOut) && (psOther->uiBodyFacing == GetOppositeSide((ECitySide)psSpot->uiBodyFacing)) && (psOther->sBody.z == psSpot->sBody.z) &&
				(psOther->sBody.x - psSpot->sBody.x == sAhead.x * TEST_POOL_ACROSS) && (psOther->sBody.y - psSpot->sBody.y == sAhead.y * TEST_POOL_ACROSS))
			{
				iAcross++;
			}
		}
	}
	gcLogger.Info2(IntToString(iBaths), " baths, and ", IntToString(iPool), " places in pools", NULL);
	AssertTrue(iBaths > 5);
	AssertTrue(iPool > 0);
	AssertInt(iPool, iAcross);
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day some of those who wait their turn sit down for it: each on a seat of their own, drawn sitting on it, and off it again once they're
// served.
//
//////////////////////////////////////////////////////////////////////////
static void TestWaitSeated(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint32>	auiSeats;
	SPersonShown			sShown;
	SDoing*					psDoing;
	uint32					uiSpot;
	uint16					uiWho;
	int32					iQueuing;
	int32					iSeated;
	int32					iShown;
	int32					iStanding;
	int32					iShared;
	int32					iKept;
	int32					iEarly;
	int32					aiSat[sizeof(gauiSeats) / sizeof(uint16)];
	size					ui;
	int32					iMinute;
	int32					i;

	pcPeople = pcSimulation->GetBehaviour();
	auiSeats.Init();
	iQueuing = 0;
	iSeated = 0;
	iShown = 0;
	iStanding = 0;
	iShared = 0;
	iKept = 0;
	iEarly = 0;
	memset(aiSat, 0, sizeof(aiSat));
	for (iMinute = 0; iMinute < SEATS_MINUTES; iMinute++)
	{
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pcSimulation->Tick();
		}
		auiSeats.ReInit();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && sShown.bOn)
			{
				for (ui = 0; ui < sizeof(gauiSeats) / sizeof(uint16); ui++)
				{
					aiSat[ui] += (sShown.uiOn == gauiSeats[ui]) ? 1 : 0;
				}
			}
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			if (!pcPeople->GetSpots()->IsWaitingSeated(uiWho))
			{
				if (pcPeople->GetSpots()->IsQueuing(uiWho))
				{
					iQueuing++;
					iEarly += ((psDoing->uiFound != ITEM_NONE) && (pcPeople->GetRoomAt(pcPeople->GetPlace(uiWho)) != pcPeople->GetRoomAt(pcPeople->GetOffers()->Get(psDoing->uiFound)->sPlace))) ? 1 : 0;
				}
				continue;
			}
			iQueuing++;
			iSeated++;
			uiSpot = pcPeople->GetSpots()->FindOf(uiWho);
			iShared += (auiSeats.Find(&uiSpot) != ARRAY_ELEMENT_NOT_FOUND) ? 1 : 0;
			auiSeats.Add(&uiSpot);
			iKept += pcPeople->GetOffers()->IsHeldBy(psDoing->uiFound, uiWho, pcPeople->GetNow()) ? 0 : 1;
			if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && !pcPeople->GetWalkers()->IsSeen(uiWho))
			{
				iShown++;
				iStanding += (sShown.bOn && (sShown.uiOn == pcPeople->GetSpot(uiSpot)->uiProp)) ? 0 : 1;		//Whoever talks moves their arms.
			}
		}
	}
	gcLogger.Info2(IntToString(iQueuing), " minutes in a queue, ", IntToString(iSeated), " of them sitting down, seen ", IntToString(iShown), " times and ", IntToString(iStanding), " of those not on a seat", NULL);
	for (ui = 0; ui < sizeof(gauiSeats) / sizeof(uint16); ui++)
	{
		gcLogger.Info2("Minutes sat on a ", pcPeople->GetParts()->pcCity->GetGrid()->GetPropTable()->Get(gauiSeats[ui])->szName, ": ", IntToString(aiSat[ui]), NULL);
		AssertTrue((aiSat[ui] > 0) || (gauiSeats[ui] == PR_TreatmentCouch));		//A surgery's seldom so full.
	}
	AssertTrue(iSeated > 20);
	AssertTrue(iShown > 10);
	AssertInt(0, iStanding);
	AssertInt(0, iShared);
	AssertInt(0, iKept);
	AssertInt(0, iEarly);		//It's anybody's till they're there.
	auiSeats.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySeats(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 6, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, SEATS_FROM, SEATS_PEOPLE);
	TestEverySeatIsUsed();
	TestBaths(pSimulation->GetHomes(), cCity.GetGrid());
	TestWaitSeated(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}
