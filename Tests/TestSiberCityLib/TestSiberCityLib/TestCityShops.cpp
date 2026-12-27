/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// What's done at a shop belongs to a service, and isn't free unless it's meant to be.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopTables(void)
{
	bool	abDone[SV_Num];
	uint16	uiTask;
	uint16	uiShop;
	uint8	uiService;
	int32	iFree;
	int32	iDone;

	for (uiService = 0; uiService < SV_Num; uiService++)
	{
		abDone[uiService] = false;
	}
	iFree = 0;
	iDone = 0;
	for (uiTask = 0; uiTask < PTA_End; uiTask++)
	{
		uiService = GetServiceOf(uiTask);
		if (uiService == SV_None)
		{
			AssertInt(0, GetServicePrice(uiTask, 1));
			AssertInt(0, GetServiceQueue(uiTask));
			continue;
		}
		abDone[uiService] = true;
		iDone++;
		iFree += (GetServicePrice(uiTask, 1) == 0) ? 1 : 0;
		for (uiShop = 0; uiShop < 20; uiShop++)
		{
			AssertTrue(GetServicePrice(uiTask, uiShop) < 100);
		}
	}
	AssertInt(16, iDone);
	AssertInt(3, iFree);	//Pawning, borrowing and hanging about.
	for (uiService = 0; uiService < SV_Num; uiService++)
	{
		AssertTrue(abDone[uiService] || (uiService == SV_Food) || (uiService == SV_Laundry));
	}
	AssertTrue(IsUnattended(SV_Laundry));
	AssertTrue(IsUnattended(SV_Shrine));
	AssertFalse(IsUnattended(SV_Ward));
	AssertFalse(IsUnattended(SV_Bar));
	AssertInt(SV_None, GetServiceOf(PTA_Tidy));
	AssertInt(QUEUE_AT_CLINIC, GetServiceQueue(PTA_SeeMedic));
}


//////////////////////////////////////////////////////////////////////////
//
// Each shop is one area that's found from its rooms, and those near a lot are for what they're looked for, the nearest
// first.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopAreas(CCityMaker* pcMaker, CCityHomes* pcHomes, CIndoorWays* pcWays, CFootPaths* pcPaths)
{
	SHomeArea*	psArea;
	SCityLot*	psLot;
	SInt32Vec2	sDoor;
	uint32		uiSpot;
	uint16		uiArea;
	uint16		uiShop;
	uint8		uiService;
	int32		iShops;
	int32		iFor;
	int32		iWrong;
	int32		iNear;
	int32		iFar;
	int32		iLast;
	int32		i;

	iShops = 0;
	iFor = 0;
	iWrong = 0;
	iNear = 0;
	for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
	{
		psArea = pcHomes->GetArea(uiArea);
		if (psArea->uiArea == HA_Shop)
		{
			iShops++;
			iFor += (psArea->uiServices != 0) ? 1 : 0;
			iWrong += (pcHomes->GetAreaOf(psArea->uiHome) == uiArea) ? 0 : 1;
			for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
			{
				if (pcHomes->GetSpot(uiSpot)->uiRoom != CITY_NONE)
				{
					iWrong += (pcHomes->GetAreaAt(pcHomes->GetSpot(uiSpot)->sPlace) == uiArea) ? 0 : 1;
				}
			}
			continue;
		}
		iWrong += (psArea->uiServices == 0) ? 0 : 1;
		if (psArea->uiArea == HA_Outdoors)
		{
			continue;
		}
		psLot = pcMaker->mcRecords.GetLot(psArea->uiLot);
		pcPaths->Measure(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		for (uiService = 0; uiService < SV_Num; uiService++)
		{
			iLast = 0;
			for (i = 0; i < SHOPS_NEAR; i++)
			{
				uiShop = pcHomes->GetNearShop(psArea->uiLot, uiService, i);
				if (uiShop == BEHAVIOUR_NONE)
				{
					break;
				}
				sDoor = pcWays->GetDoor(pcWays->GetRoomWay(pcMaker->mcRooms.GetHome(pcHomes->GetArea(uiShop)->uiHome)->uiFirstRoom)->uiDoor)->sOutside;
				iFar = pcPaths->GetMeasured(sDoor);
				iWrong += ((iFar >= iLast) && ((pcHomes->GetArea(uiShop)->uiServices & (1 << uiService)) != 0)) ? 0 : 1;
				iLast = iFar;
				iNear++;
			}
		}
	}
	AssertTrue(iShops > 20);
	AssertTrue(iFor * 10 > iShops * 8);
	AssertTrue(iNear > 100);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Nearly every shop has somebody to see to it.
//
//////////////////////////////////////////////////////////////////////////
static void CheckKeepers(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	CArrayTemplate<uint8>	abKept;
	SHomeArea*				psArea;
	SPost*					psPost;
	uint32					uiSpot;
	uint16					uiArea;
	uint16					uiPost;
	uint8					uiNone;
	int32					iShops;
	int32					iKept;
	bool					bPosts;

	abKept.Init();
	uiNone = 0;
	for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
	{
		abKept.Add(&uiNone);
	}
	for (uiPost = 0; uiPost < pcPeople->NumPosts(); uiPost++)
	{
		psPost = pcPeople->GetPost(uiPost);
		if ((psPost->uiWho != BEHAVIOUR_NONE) && (pcPeople->GetWorkOf(uiPost) != NULL))
		{
			*abKept.Get(psPost->uiWorkplace) = 1;
		}
	}
	iShops = 0;
	iKept = 0;
	for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
	{
		psArea = pcHomes->GetArea(uiArea);
		if (psArea->uiArea != HA_Shop)
		{
			continue;
		}
		bPosts = false;
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			bPosts = bPosts || (pcHomes->GetWorkKindOf(uiSpot) != WORK_KIND_NONE);
		}
		iShops += bPosts ? 1 : 0;
		iKept += (bPosts && (*abKept.Get(uiArea) != 0)) ? 1 : 0;
	}
	abKept.Kill();
	AssertTrue(iShops > 20);
	AssertTrue(iKept * 10 >= iShops * 9);
}


//////////////////////////////////////////////////////////////////////////
//
// From the afternoon until late people go out: they eat, drink and play in the shops, and the bars don't open before
// there's anyone behind them.  Nobody who isn't grown drinks, or goes to the baths, or is ever undressed.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityGoesOut(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SDoing*					psDoing;
	SOffer*					psOffer;
	int32					aiAt[SV_Num];
	uint16					uiWho;
	uint16					uiArea;
	uint8					uiService;
	int32					iBarsEarly;
	int32					iBarsLate;
	int32					iYoung;
	int32					iBare;
	int32					iInShops;
	int32					iMinute;
	int32					i;
	bool					bGrown;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 13 * 60, 20000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	CheckKeepers(pcPeople, pcHomes);
	for (i = 0; i < SV_Num; i++)
	{
		aiAt[i] = 0;
	}
	iBarsEarly = 0;
	iBarsLate = 0;
	iYoung = 0;
	iBare = 0;
	iInShops = 0;
	for (iMinute = 0; iMinute < 10 * 60; iMinute++)
	{
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pSimulation->Tick();
		}
		if (iMinute % 10 != 0)
		{
			continue;
		}
		for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
		{
			if (((pcHomes->GetArea(uiArea)->uiServices & (1 << SV_Bar)) != 0) && pcPeople->IsOpen(uiArea, SV_Bar))
			{
				iBarsEarly += (iMinute < 2 * 60) ? 1 : 0;
				iBarsLate += (iMinute >= 7 * 60) ? 1 : 0;
			}
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			bGrown = pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown;
			iBare += (!bGrown && ((pcPeople->GetLook(uiWho)->auiStyles[PS_Top] == WT_Bare) || (pcPeople->GetLook(uiWho)->auiStyles[PS_Middle] == WM_Bare))) ? 1 : 0;
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			if (pcPeople->GetSteps()->IsFree(uiWho) || (psDoing->sWant.uiOffer == ITEM_NONE))
			{
				continue;
			}
			psOffer = pcPeople->GetOffers()->Get(psDoing->sWant.uiOffer);
			uiService = GetServiceOf(psOffer->uiTask);
			if ((uiService == SV_None) || (pcHomes->GetArea(psOffer->uiArea)->uiArea != HA_Shop) || (pcHomes->GetAreaAt(pcPeople->GetPlace(uiWho)) != psOffer->uiArea))
			{
				continue;
			}
			aiAt[uiService]++;
			iInShops++;
			iYoung += (!bGrown && ((uiService == SV_Bar) || (uiService == SV_Baths) || (uiService == SV_Cards) || (uiService == SV_Pawn))) ? 1 : 0;
		}
	}
	AssertTrue(iInShops > 1000);
	AssertTrue(aiAt[SV_Eating] > 100);
	AssertTrue(aiAt[SV_Bar] > 50);
	AssertTrue(aiAt[SV_Games] > 10);
	AssertInt(0, iBarsEarly);
	AssertTrue(iBarsLate > 0);
	AssertInt(0, iYoung);
	AssertInt(0, iBare);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityShops(void)
{
	CCityMaker	cMaker;
	CFootPaths	cPaths;
	CIndoorWays	cWays;
	CCityHomes	cHomes;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cWays.Init();
	cWays.Make(&cMaker.mcGrid, &cMaker.mcRooms, &cPaths);
	cHomes.Init();
	cHomes.Make(&cMaker, &cWays, &cPaths);

	TestShopTables();
	TestShopAreas(&cMaker, &cHomes, &cWays, &cPaths);
	TestCityGoesOut(&cMaker);

	cHomes.Kill();
	cWays.Kill();
	cPaths.Kill();
	cMaker.Kill();
	ObjectsKill(false);
	TestStatistics();
}

