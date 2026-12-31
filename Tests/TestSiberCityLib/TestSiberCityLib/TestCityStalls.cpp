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
#include "SiberCityLib/ShopTables.h"
#include "TestLib/Assert.h"


#define STALLS_PEOPLE		2000
#define STALLS_FROM			(4 * 60)		//Before they're up, so that they've gone about their morning as they do on any other day.
#define STALLS_DAY			(24 * 60)
#define STALLS_EVERY		10		//Minutes between two counts,
#define STALLS_SETTLED		30		//and after a stall's opening hour before somebody's to be there, and before its last.


//////////////////////////////////////////////////////////////////////////
//
// Each has one post, where whoever serves eats as well, and where others eat is by the stall and in the street.
//
//////////////////////////////////////////////////////////////////////////
static void TestStallPlaces(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	SHomeArea*	psArea;
	SRoomSpot*	psServes;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiArea;
	int32		iStalls;
	int32		iWrong;

	iStalls = 0;
	iWrong = 0;
	for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
	{
		if (!pcHomes->IsStall(uiArea))
		{
			continue;
		}
		iStalls++;
		psArea = pcHomes->GetArea(uiArea);
		psServes = pcHomes->GetSpot(psArea->uiFirstSpot);
		iWrong += ((psArea->uiSpots < 3) || (psServes->uiAt != PAT_Post) || (pcHomes->GetSpot(psArea->uiFirstSpot + 1)->uiTask != PTA_EatAtPost) || !pcHomes->GetSpot(psArea->uiFirstSpot + 1)->sPlace.Is(psServes->sPlace) || (pcHomes->GetWorkKindOf(psArea->uiFirstSpot) == WORK_KIND_NONE)) ? 1 : 0;
		for (uiSpot = psArea->uiFirstSpot + 2; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			psSpot = pcHomes->GetSpot(uiSpot);
			iWrong += ((psSpot->uiTask != PTA_EatAtStall) || (psSpot->uiOffer == ITEM_NONE) || !pcPeople->GetParts()->pcPaths->GetRoom()->CanStand(GetPlaceFine(psSpot->sPlace))) ? 1 : 0;
			iWrong += (abs(psSpot->sBody.x - psServes->sBody.x) + abs(psSpot->sBody.y - psServes->sBody.y) > 3 * PATTERN_SIZE * WALK_UNITS) ? 1 : 0;
		}
	}
	AssertTrue(iStalls > 15);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's this long since a post's hours began, and as long until they end.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWellWithin(CCityBehaviour* pcPeople, SPost* psPost)
{
	return pcPeople->GetWork()->IsDue(psPost->uiWho, 0) && pcPeople->GetWork()->IsDue(psPost->uiWho, STALLS_SETTLED) && pcPeople->GetWork()->IsDue(psPost->uiWho, (uint16)(STALLS_DAY - STALLS_SETTLED));
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day: somebody's at each that has anyone, in its hours, and serves there; people eat at them at midday and in the
// evening; and nobody sets off to one that's shut.
//
//////////////////////////////////////////////////////////////////////////
static void TestStallsServe(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	CArrayTemplate<uint32>	auiWent;
	SPost*					psPost;
	SDoing*					psDoing;
	uint32					uiOffer;
	uint16					uiPost;
	uint16					uiWho;
	uint16					uiArea;
	int32					iPosts;
	int32					iFilled;
	int32					iDue;
	int32					iThere;
	int32					iSetOff;
	int32					iShut;
	int32					iMidday;
	int32					iEvening;
	int32					iNight;
	int32					iMinute;
	int32					iHour;
	int32					i;

	pcPeople = pcSimulation->GetBehaviour();
	pcHomes = pcSimulation->GetHomes();
	auiWent.Init();
	uiOffer = ITEM_NONE;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiWent.Add(&uiOffer);
	}
	iPosts = 0;
	iFilled = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		psPost = pcPeople->GetWork()->Get(uiPost);
		if ((psPost->uiWorkplace != POST_NO_WORKPLACE) && pcHomes->IsStall(psPost->uiWorkplace))
		{
			iPosts++;
			iFilled += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		}
	}
	iDue = 0;
	iThere = 0;
	iSetOff = 0;
	iShut = 0;
	iMidday = 0;
	iEvening = 0;
	iNight = 0;
	for (iMinute = 0; iMinute < STALLS_DAY; iMinute++)
	{
		iHour = (STALLS_FROM + iMinute) / 60 % 24;
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pcSimulation->Tick();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			uiOffer = (!pcPeople->GetSteps()->IsFree(uiWho) && (psDoing->sWant.uiTask == PTA_EatAtStall)) ? psDoing->sWant.uiOffer : ITEM_NONE;
			if ((uiOffer != ITEM_NONE) && (uiOffer != *auiWent.Get(uiWho)))
			{
				iSetOff++;
				iShut += pcPeople->GetShops()->IsOpen(pcPeople->GetOffers()->Get(uiOffer)->uiArea, SV_Stall) ? 0 : 1;
			}
			*auiWent.Get(uiWho) = uiOffer;
			if ((uiOffer != ITEM_NONE) && (psDoing->uiStep >= 3))
			{
				iMidday += ((iHour >= 11) && (iHour < 15)) ? 1 : 0;
				iEvening += ((iHour >= 17) && (iHour < 21)) ? 1 : 0;
				iNight += ((iHour >= 3) && (iHour < 10)) ? 1 : 0;
			}
		}
		for (uiPost = 0; (iMinute % STALLS_EVERY == 0) && (uiPost < pcPeople->GetWork()->Num()); uiPost++)
		{
			psPost = pcPeople->GetWork()->Get(uiPost);
			uiArea = psPost->uiWorkplace;
			if ((uiArea != POST_NO_WORKPLACE) && (psPost->uiWho != BEHAVIOUR_NONE) && pcHomes->IsStall(uiArea) && !pcPeople->GetRounds()->IsCourier(psPost->uiWho) && IsWellWithin(pcPeople, psPost))
			{
				iDue++;
				iThere += pcPeople->GetPlace(psPost->uiWho).Is(psPost->sPlace) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iFilled), " of ", IntToString(iPosts), " stalls with somebody to serve, there ", IntToString(iThere), " times of ", IntToString(iDue), NULL);
	gcLogger.Info2(IntToString(iSetOff), " set off for one, ", IntToString(iShut), " of them to one that was shut", NULL);
	gcLogger.Info2("Minutes eaten at midday: ", IntToString(iMidday), ", in the evening ", IntToString(iEvening), ", at night ", IntToString(iNight), NULL);
	AssertTrue(iFilled * 10 >= iPosts * 8);
	AssertTrue(iThere * 10 >= iDue * 8);
	AssertTrue(iSetOff > 100);
	AssertTrue(iShut * 100 <= iSetOff);
	AssertTrue(iMidday > iFilled * 2);		//It was from 2 to 11 to a stall over ten cities.
	AssertTrue(iEvening > 200);			//By the clock, which goes 20 minutes for every 30 of a meal's.
	AssertTrue(iNight * 10 < iMidday);
	auiWent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityStalls(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 6, 256, 256);		//Large enough for some of its stalls to be near where people work, as well as where they live.
	pSimulation = OPMalloc<CCitySimulation>(&cCity, STALLS_FROM, STALLS_PEOPLE);
	TestStallPlaces(pSimulation->GetBehaviour(), pSimulation->GetHomes());
	TestStallsServe(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}

