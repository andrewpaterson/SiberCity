/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMoney.h"
#include "SiberCityLib/CityRailway.h"
#include "SiberCityLib/CityRides.h"
#include "SiberCityLib/CityVisitors.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/Valuables.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_VISITS_BEGIN	(8 * 60)
#define TEST_VISITS_END		(24 * 60 + 60)		//By when the last train's gone.
#define TEST_VISITS_CHEAPEST	12				//What a present costs at least.


//What the visitors have done in a day.
struct STestVisits
{
	int32	iCame;
	int32	iLeft;
	int32	iByTrain;		//Of those who came, the ones who were on a train that was at the edge of the city,
	int32	iOutOfCity;		//and of those who left, the ones whose train was out of it.
	int32	iSpent;			//Money.
	int32	iSeenAway;		//Who's away, but is somewhere that they could be met.
	int32	iWaiting;		//The most at once who were on their way home.
	int32	iPresents;		//How many were bought,
	int32	iForPresents;	//and the money that was spent on them.
	int32	iBags;			//Minutes of somebody on their way home with a bag in their hand,
	int32	iNoBags;		//and of somebody who'd bought something and had none.
	int32	iNotGone;		//Whatever was still theirs here once they were away.
};


//////////////////////////////////////////////////////////////////////////
//
// They come after everybody else, have no home, work or friends here, and aren't among those who live in the city.
//
//////////////////////////////////////////////////////////////////////////
static void TestVisitorsMade(CCityBehaviour* pcPeople)
{
	CCityVisitors*	pcVisitors;
	SCityVisitor*	psVisitor;
	uint16			uiWho;
	size			ui;
	int32			iWrong;
	uint8			uiTie;

	pcVisitors = pcPeople->GetVisitors();
	AssertTrue(pcVisitors->NumVisitors() > 50);
	AssertTrue(pcVisitors->NumVisitors() * 40 < pcPeople->NumWhos());
	AssertInt(pcPeople->NumWhos(), pcVisitors->GetVisitor(0)->uiWho + (int32)pcVisitors->NumVisitors());
	AssertPointer(NULL, pcVisitors->Find(0));
	AssertPointer(NULL, pcVisitors->Find((uint16)(pcVisitors->GetVisitor(0)->uiWho - 1)));
	iWrong = 0;
	for (ui = 0; ui < pcVisitors->NumVisitors(); ui++)
	{
		psVisitor = pcVisitors->GetVisitor(ui);
		uiWho = psVisitor->uiWho;
		iWrong += (pcVisitors->Find(uiWho) == psVisitor) ? 0 : 1;
		iWrong += (pcPeople->HasHome(uiWho) || (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)) ? 1 : 0;
		iWrong += (pcPeople->GetHouseholdOf(uiWho)->uiPeople == 1) ? 0 : 1;
		iWrong += (psVisitor->uiFrom < psVisitor->uiUntil) ? 0 : 1;
		iWrong += pcPeople->GetHurt()->GoDown(uiWho, HB_Fall) ? 1 : 0;		//They've no home that what they had could be left in.
		iWrong += ((pcPeople->GetHouseholdOf(uiWho)->iMoney > 0) == (psVisitor->uiVisit != VS_Away)) ? 0 : 1;
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			iWrong += (pcPeople->GetTies()->Get(uiWho, uiTie)->uiWho == BEHAVIOUR_NONE) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(pcVisitors->NumHere() > 0);		//Some came before it began.
}


//////////////////////////////////////////////////////////////////////////
//
// How much of what they've bought is with them.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPresents(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	int32		iPresents;

	pcItems = pcPeople->GetItems();
	iPresents = (pcItems->FindCarried(uiWho, PIT_Valuable) != ITEM_NONE) ? 1 : 0;
	for (uiItem = pcItems->GetFirstHeld(pcPeople->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
	{
		iPresents += IsKeepsake(pcItems->GetState(uiItem)) ? 1 : 0;
	}
	return iPresents;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are on their way home have what they bought in their hand, once they've had a moment to pick it up.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtBags(CCityBehaviour* pcPeople, SCityVisitor* psVisitor, STestVisits* psVisits)
{
	int32	iPresents;

	iPresents = CountPresents(pcPeople, psVisitor->uiWho);
	psVisits->iNotGone += (psVisitor->uiVisit == VS_Away) ? iPresents : 0;
	if ((psVisitor->uiVisit == VS_Leaving) && (iPresents > 0) && (pcPeople->GetTaskOf(psVisitor->uiWho) == PTA_TakeTrain))
	{
		if (pcPeople->GetItems()->FindCarried(psVisitor->uiWho, PIT_Valuable) != ITEM_NONE)
		{
			psVisits->iBags++;
		}
		else
		{
			psVisits->iNoBags++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tick, and what changed in it.  pauiWas has where each of them was and paiHad what they'd on them.
//
//////////////////////////////////////////////////////////////////////////
static void TickVisits(CCitySimulation* pcSimulation, STestVisits* psVisits, CArrayTemplate<uint8>* pauiWas, CArrayTemplate<int32>* paiHad)
{
	CCityBehaviour*	pcPeople;
	CCityRailway*	pcRailway;
	SCityVisitor*	psVisitor;
	uint16			uiRide;
	size			uiTrain;
	int32			iMoney;
	int32			iLeaving;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcRailway = pcPeople->GetParts()->pcRoutes->GetRides()->GetRailway();
	pcSimulation->Tick();
	iLeaving = 0;
	for (ui = 0; ui < pauiWas->NumElements(); ui++)
	{
		psVisitor = pcPeople->GetVisitors()->GetVisitor(ui);
		iMoney = pcPeople->GetHouseholdOf(psVisitor->uiWho)->iMoney;
		uiRide = pcPeople->GetWalkers()->Get(psVisitor->uiWho)->uiRide;
		if ((psVisitor->uiVisit == VS_Coming) && (*pauiWas->Get(ui) == VS_Away))
		{
			psVisits->iCame++;
			uiTrain = (size)uiRide - pcPeople->GetParts()->pcTraffic->NumVehicles();
			psVisits->iByTrain += ((uiTrain < pcRailway->NumTrains()) && pcRailway->GetTrain(uiTrain)->bRunning && (pcRailway->GetTrain(uiTrain)->uiStation == 0)) ? 1 : 0;
		}
		else if ((psVisitor->uiVisit == VS_Away) && (*pauiWas->Get(ui) != VS_Away))
		{
			psVisits->iLeft++;
			psVisits->iOutOfCity += (*pauiWas->Get(ui) == VS_Leaving) ? 1 : 0;
			AssertInt(0, iMoney);
		}
		else if (iMoney < *paiHad->Get(ui))
		{
			psVisits->iSpent += *paiHad->Get(ui) - iMoney;
			if ((pcPeople->GetTaskOf(psVisitor->uiWho) == PTA_BuyThing) && (*paiHad->Get(ui) - iMoney >= TEST_VISITS_CHEAPEST))
			{
				psVisits->iPresents++;
				psVisits->iForPresents += *paiHad->Get(ui) - iMoney;
			}
		}
		if (pcPeople->GetTicks() % TICKS_IN_MINUTE == 0)
		{
			LookAtBags(pcPeople, psVisitor, psVisits);
		}
		psVisits->iSeenAway += ((psVisitor->uiVisit == VS_Away) && ((GetPlaceStorey(pcPeople->GetPlace(psVisitor->uiWho)) != CITY_PLACE_INSIDE) || pcPeople->GetWalkers()->IsWalking(psVisitor->uiWho))) ? 1 : 0;
		iLeaving += (psVisitor->uiVisit == VS_Leaving) ? 1 : 0;
		*pauiWas->Get(ui) = psVisitor->uiVisit;
		*paiHad->Get(ui) = iMoney;
	}
	psVisits->iWaiting = Greater(psVisits->iWaiting, iLeaving);
}


//////////////////////////////////////////////////////////////////////////
//
// They come in by train, spend some of what they brought, most of it on presents, and nearly all go home the same day with those in a bag.
// Whoever was too far from a station for the last train waits at one for the first in the morning.  What they bring and take with them's told,
// so the money adds up.
//
//////////////////////////////////////////////////////////////////////////
static void TestVisitorsDay(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityVisitors*			pcVisitors;
	CArrayTemplate<uint8>	auiWas;
	CArrayTemplate<int32>	aiHad;
	STestVisits				sVisits;
	CPersonCard				cCard;
	int64					iAll;
	int32					iFirst;
	int32					iLate;
	int32					i;
	size					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, TEST_VISITS_BEGIN);
	pcPeople = pSimulation->GetBehaviour();
	pcVisitors = pcPeople->GetVisitors();
	TestVisitorsMade(pcPeople);
	iFirst = (int32)pcVisitors->NumHere();
	iAll = CountMoney(pcPeople);

	memset(&sVisits, 0, sizeof(STestVisits));
	auiWas.Init();
	aiHad.Init();
	for (ui = 0; ui < pcVisitors->NumVisitors(); ui++)
	{
		auiWas.Add(&pcVisitors->GetVisitor(ui)->uiVisit);
		aiHad.Add(&pcPeople->GetHouseholdOf(pcVisitors->GetVisitor(ui)->uiWho)->iMoney);
	}
	for (i = 0; i < (TEST_VISITS_END - TEST_VISITS_BEGIN) * TICKS_IN_MINUTE; i++)
	{
		TickVisits(&pSimulation, &sVisits, &auiWas, &aiHad);
	}
	gcLogger.Info2("Of ", IntToString((int32)pcVisitors->NumVisitors()), " visitors ", IntToString(iFirst), " were here and ", IntToString(sVisits.iCame), " came, ", IntToString(sVisits.iLeft), " left and they spent ", IntToString(sVisits.iSpent), ", ", IntToString(sVisits.iForPresents), " of it on ", IntToString(sVisits.iPresents), " presents", NULL);
	AssertTrue(sVisits.iCame > 20);
	AssertInt(sVisits.iCame, sVisits.iByTrain);
	iLate = 0;
	for (ui = 0; ui < pcVisitors->NumVisitors(); ui++)
	{
		iLate += ((pcVisitors->GetVisitor(ui)->uiVisit == VS_Leaving) && (pcPeople->GetTaskOf(pcVisitors->GetVisitor(ui)->uiWho) == PTA_TakeTrain)) ? 1 : 0;
	}
	AssertInt(iFirst + sVisits.iCame, sVisits.iLeft + iLate);
	AssertTrue(iLate * 20 <= sVisits.iLeft);
	AssertInt(sVisits.iLeft, sVisits.iOutOfCity);
	AssertTrue(sVisits.iSpent > 20 * sVisits.iCame);
	AssertTrue(sVisits.iPresents * 3 > sVisits.iCame);
	AssertTrue(sVisits.iForPresents > 12 * sVisits.iPresents);
	AssertTrue(sVisits.iBags > 0);
	AssertTrue(sVisits.iNoBags * 20 <= sVisits.iBags);
	AssertInt(0, sVisits.iNotGone);
	AssertInt(0, sVisits.iSeenAway);
	AssertTrue(sVisits.iWaiting > 0);
	AssertInt(iLate, (int)pcVisitors->NumHere());
	AssertInt((int)iAll, (int)CountMoney(pcPeople));

	cCard.Init();
	cCard.Make(pcPeople, pcVisitors->GetVisitor(0)->uiWho);
	AssertString("Has gone home", cCard.cDoing.szText.Text());
	AssertString("Here for the day", cCard.cJob.szText.Text());
	AssertString("Lives outside the city", cCard.cHome.szText.Text());
	cCard.Kill();
	aiHad.Kill();
	auiWas.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// None for a handful of people, and whoever's given a home here is a visitor no longer.
//
//////////////////////////////////////////////////////////////////////////
static void TestVisitorsFew(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint16					uiWho;
	uint16					uiDwelling;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, (size)40);
	AssertSize(0, pSimulation->GetBehaviour()->GetVisitors()->NumVisitors());
	AssertPointer(NULL, pSimulation->GetBehaviour()->GetVisitors()->Find(0));
	TickMinutes(&pSimulation, 2);

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, (size)400);
	pcPeople = pSimulation->GetBehaviour();
	AssertTrue(pcPeople->GetVisitors()->NumVisitors() > 0);
	uiWho = pcPeople->GetVisitors()->GetVisitor(0)->uiWho;
	for (uiDwelling = 0; pcPeople->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold != BEHAVIOUR_NONE; uiDwelling++)
	{
	}
	pcPeople->GetHouseholds()->Move(pcPeople->GetPerson(uiWho)->uiHousehold, uiDwelling);
	AssertPointer(NULL, pcPeople->GetVisitors()->Find(uiWho));
	AssertFalse(pcPeople->GetVisitors()->IsOut(uiWho));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityVisitors(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2);		//Nearly all who leave it have been to its shops.
	TestVisitorsDay(&cCity);
	TestVisitorsFew(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

