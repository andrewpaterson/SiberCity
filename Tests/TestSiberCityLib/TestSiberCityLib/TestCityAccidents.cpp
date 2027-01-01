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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/FootRoom.h"
#include "SiberCityLib/TrafficSpeeds.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_ACCIDENTS_TOWN		256
#define TEST_ACCIDENTS_PEOPLE	3000
#define TEST_ACCIDENTS_VEHICLES	120
#define TEST_ACCIDENTS_THREADS	4
#define TEST_ACCIDENTS			24								//How many are hit,
#define TEST_ACCIDENTS_TRIES	(900 * TICKS_IN_MINUTE)			//in at most as long.
#define TEST_ACCIDENTS_STOPS	(8 * TICKS_IN_MINUTE)			//What hit them has stopped by then, out of the junction if it was in one,
#define TEST_ACCIDENTS_STANDS	(5 * TICKS_IN_MINUTE)			//stands there for longer than this,
#define TEST_ACCIDENTS_GOES		(60 * TICKS_IN_MINUTE)			//and has gone on by now.
#define TEST_ACCIDENTS_THROWN	8								//Game cells that they may lie from it.
#define TEST_ACCIDENTS_FALLING	40								//Ticks in which they're seen to go down.
#define TEST_ACCIDENTS_AFTER	(12 * 60)						//Minutes until nobody lies there any more.


//Somebody who was run over, and what by.
struct STestAccident
{
	uint16		uiWho;
	uint16		uiTraffic;
	bool		bHit;
	bool		bOver;			//They got across.
	bool		bDied;
	int32		iTicks;			//Since then.
	int32		iStood;			//How long it has stood since.
	bool		bGone;			//It has gone on.
};


//////////////////////////////////////////////////////////////////////////
//
// Everybody who could misjudge a gap does.
//
//////////////////////////////////////////////////////////////////////////
static void AddMisjudging(CCityBehaviour* pcPeople, CArrayTemplate<STestAccident>* pasAccidents)
{
	STestAccident	sAccident;
	size			ui;

	for (ui = 0; ui < pcPeople->GetWalkers()->NumWalking(); ui++)
	{
		memset(&sAccident, 0, sizeof(STestAccident));
		sAccident.uiWho = pcPeople->GetWalkers()->GetWalking(ui);
		sAccident.uiTraffic = pcPeople->GetAccidents()->FindDanger(sAccident.uiWho);
		if (sAccident.uiTraffic != CITY_NONE)
		{
			pcPeople->GetAccidents()->Misjudge(sAccident.uiWho, sAccident.uiTraffic);
			pasAccidents->Add(&sAccident);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hit lies on a pavement, where somebody can get to them, and what hit them stops.
//
//////////////////////////////////////////////////////////////////////////
static void PassAccident(CCityBehaviour* pcPeople, STestAccident* psAccident)
{
	SCityVehicle*	psVehicle;
	SHurt*			psHurt;
	SPersonShown	sShown;
	SInt32Vec2		sCell;

	psVehicle = pcPeople->GetParts()->pcTraffic->GetVehicle(psAccident->uiTraffic);
	if (psAccident->bOver)
	{
		return;
	}
	psHurt = pcPeople->GetHurt()->Find(psAccident->uiWho);
	if (!psAccident->bHit && (psHurt != NULL) && (psHurt->uiBy == HB_Vehicle))
	{
		psAccident->bHit = true;
		sCell = GetPlaceCell(pcPeople->GetPlace(psAccident->uiWho));
		AssertInt(HS_Down, psHurt->uiState);
		AssertTrue((psHurt->uiFlags & HURT_CALLED) != 0);
		AssertTrue(pcPeople->GetWalkers()->GetPaths()->IsWalkable(sCell.x, sCell.y));
		AssertFalse(pcPeople->GetWalkers()->GetPaths()->GetRoom()->IsRoad(sCell.x, sCell.y));
		AssertTrue(GetCellsApart(sCell, SInt32Vec2(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL)) <= TEST_ACCIDENTS_THROWN);
		AssertFalse(pcPeople->GetWalkers()->IsWalking(psAccident->uiWho));
		AssertTrue(pcPeople->GetHurt()->FindFall(psAccident->uiWho)->bThrown);
	}
	else if (!psAccident->bHit && !pcPeople->GetWalkers()->Get(psAccident->uiWho)->sPassing.bMisjudges)
	{
		psAccident->bOver = true;
	}
	if (!psAccident->bHit)
	{
		return;
	}
	psAccident->bDied = psAccident->bDied || ((psHurt != NULL) && (psHurt->uiState == HS_Dead));
	if (psAccident->bGone)
	{
		return;
	}
	if (psAccident->iTicks < TEST_ACCIDENTS_FALLING)
	{
		AssertTrue(pcPeople->GetPeopleShown()->GetShown(psAccident->uiWho, &sShown));
		AssertTrue((sShown.ePose >= PO_FallingHit) && (sShown.ePose <= PO_Fallen));		//Never on their feet again.
	}
	psAccident->iTicks++;
	psAccident->iStood += (psVehicle->iSpeed == 0) ? 1 : 0;
	psAccident->bGone = (psVehicle->iSpeed > 0) && (psAccident->iTicks > TEST_ACCIDENTS_STOPS);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's left lying, and some of them don't live.
//
//////////////////////////////////////////////////////////////////////////
static void TestAfterwards(Ptr<CCitySimulation> pSimulation, CArrayTemplate<STestAccident>* pasAccidents)
{
	CCityBehaviour*	pcPeople;
	STestAccident*	psAccident;
	SHurt*			psHurt;
	int32			iHit;
	int32			iDead;
	int32			iLying;
	size			ui;

	pcPeople = pSimulation->GetBehaviour();
	TickMinutes(&pSimulation, TEST_ACCIDENTS_AFTER);
	iHit = 0;
	iDead = 0;
	iLying = 0;
	for (ui = 0; ui < pasAccidents->NumElements(); ui++)
	{
		psAccident = pasAccidents->Get(ui);
		psHurt = pcPeople->GetHurt()->Find(psAccident->uiWho);
		iHit += psAccident->bHit ? 1 : 0;
		iDead += psAccident->bDied ? 1 : 0;
		iLying += (psAccident->bHit && (psHurt != NULL) && (psHurt->uiState == HS_Down)) ? 1 : 0;
	}
	gcLogger.Info2("Of ", SizeToString(pasAccidents->NumElements()), " who misjudged a gap ", IntToString(iHit), " were hit, and ", IntToString(iDead), " of them died", NULL);
	AssertInt(0, iLying);
	AssertTrue(pcPeople->GetAccidents()->NumHit() >= iHit);		//The city may have had one or two of its own.
	AssertTrue(iHit >= TEST_ACCIDENTS);
	AssertTrue(iDead > 0);
	AssertTrue(iDead * 2 < iHit);
}


//////////////////////////////////////////////////////////////////////////
//
// Something fast, or heavy, kills more of those that it hits, and something that's both the most.
//
//////////////////////////////////////////////////////////////////////////
static void TestGrave(void)
{
	CCityAccidents	cAccidents;
	int32			iSlow;
	int32			iFast;
	int32			iHeavy;
	int32			iBoth;

	cAccidents.Init(NULL);
	iSlow = cAccidents.GetGraveOneIn(VK_Car, TRAFFIC_STREET_SPEED);
	iFast = cAccidents.GetGraveOneIn(VK_Car, TRAFFIC_MAIN_SPEED);
	iHeavy = cAccidents.GetGraveOneIn(VK_Truck, TRAFFIC_STREET_SPEED);
	iBoth = cAccidents.GetGraveOneIn(VK_Bus, TRAFFIC_MAIN_SPEED);
	AssertTrue(iSlow > iFast);
	AssertTrue(iSlow > iHeavy);
	AssertTrue(iFast > iBoth);
	AssertTrue(iHeavy > iBoth);
	AssertTrue(iBoth > 1);
	cAccidents.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What hits somebody stands for some minutes and then goes on.
//
//////////////////////////////////////////////////////////////////////////
static void TestAccidents(CCity* pcCity)
{
	Ptr<CCitySimulation>			pSimulation;
	CArrayTemplate<STestAccident>	asAccidents;
	CCityBehaviour*					pcPeople;
	STestAccident*					psAccident;
	int32							iTick;
	int32							iSince;		//The last of them.
	size							ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, (size)TEST_ACCIDENTS_PEOPLE, (size)TEST_ACCIDENTS_VEHICLES, TEST_ACCIDENTS_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	asAccidents.Init();
	iSince = 0;
	for (iTick = 0; (iTick < TEST_ACCIDENTS_TRIES) && (iSince < TEST_ACCIDENTS_GOES); iTick++)
	{
		if (pcPeople->GetAccidents()->NumHit() < TEST_ACCIDENTS)
		{
			AddMisjudging(pcPeople, &asAccidents);
		}
		else
		{
			iSince++;
		}
		pSimulation->Tick();
		for (ui = 0; ui < asAccidents.NumElements(); ui++)
		{
			PassAccident(pcPeople, asAccidents.Get(ui));
		}
	}
	AssertInt(TEST_ACCIDENTS_GOES, iSince);
	for (ui = 0; ui < asAccidents.NumElements(); ui++)
	{
		psAccident = asAccidents.Get(ui);
		AssertFalse(pcPeople->GetWalkers()->Get(psAccident->uiWho)->sPassing.bMisjudges);
		if (psAccident->bHit)
		{
			AssertTrue(psAccident->iStood > TEST_ACCIDENTS_STANDS);
			AssertTrue(psAccident->bGone);
		}
	}
	TestAfterwards(pSimulation, &asAccidents);
	asAccidents.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityAccidents(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestGrave();

	cCity.Init();
	MakeCity(&cCity, 1, TEST_ACCIDENTS_TOWN, TEST_ACCIDENTS_TOWN);
	TestAccidents(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

