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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/HomeTables.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_FOOD_PEOPLE	4000
#define TEST_FOOD_FROM		(6 * 60)
#define TEST_FOOD_DAYS		2


//What became of what was sent for.
struct STestFood
{
	int32	iSentFor;
	int32	iBrought;
	int32	iEaten;
	int32	iCold;		//Paid for, and not eaten.
	int32	iUnpaid;	//Brought by a courier whose household has no more than before.
	int32	iTwice;		//Orders by somebody who has another.
	int32	iPoor;		//By a household that can't pay.
	int32	iYoung;		//By a child.
	int32	iIdle;		//Kept by a courier who isn't at work, a minute after they stopped.
	uint16	uiIdle;		//Who wasn't at the last look.
	int32	iRan;		//Looks at a courier on foot in the street with somebody's food, who ran,
	int32	iWalked;	//and who had to get their breath back.
};


//////////////////////////////////////////////////////////////////////////
//
// Each order is by somebody who may, and there's one of them for each.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtOrders(CCityBehaviour* pcPeople, STestFood* psSeen)
{
	SFoodOrder*	psOrder;
	size		ui;
	uint16		uiIdle;

	uiIdle = BEHAVIOUR_NONE;
	for (ui = 0; ui < pcPeople->GetFoodOrders()->NumOrders(); ui++)
	{
		psOrder = pcPeople->GetFoodOrders()->GetOrder(ui);
		psSeen->iTwice += (pcPeople->GetFoodOrders()->FindOrder(psOrder->uiWho) != psOrder) ? 1 : 0;
		psSeen->iYoung += (pcPeople->GetCreature(psOrder->uiWho)->uiAge < CAG_Teen) ? 1 : 0;
		if ((psOrder->uiCourier != BEHAVIOUR_NONE) && !psOrder->bBrought && (pcPeople->GetTaskOf(psOrder->uiCourier) != PTA_Deliver))
		{
			psSeen->iIdle += (psOrder->uiCourier == psSeen->uiIdle) ? 1 : 0;
			uiIdle = psOrder->uiCourier;
		}
		if ((psOrder->uiCourier != BEHAVIOUR_NONE) && !psOrder->bBrought && pcPeople->GetWalkers()->IsWalking(psOrder->uiCourier) && !pcPeople->GetWalkers()->IsAboard(psOrder->uiCourier) && (pcPeople->GetWalkers()->Get(psOrder->uiCourier)->uiLeg == WK_Street))
		{
			psSeen->iRan += pcPeople->GetWalkers()->GetRoadside()->IsRunning(psOrder->uiCourier) ? 1 : 0;
			psSeen->iWalked += pcPeople->GetWalkers()->GetRoadside()->IsRunning(psOrder->uiCourier) ? 0 : 1;
		}
	}
	psSeen->uiIdle = uiIdle;
}


//////////////////////////////////////////////////////////////////////////
//
// Over two days people send for something to eat, and pay for it as it comes: the courier has their fee, and whoever eats it is less hungry.
//
//////////////////////////////////////////////////////////////////////////
static void TestDaysOfFood(CCitySimulation* pcSimulation)
{
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SFoodOrder>	asBefore;
	CArrayTemplate<uint8>		auiHunger;		//By who they are, a moment before.
	CArrayTemplate<int32>		aiMoney;		//By household, the same.
	STestFood					sSeen;
	SFoodOrder*					psWas;
	SFoodOrder*					psNow;
	uint16						uiHousehold;
	uint16						uiWho;
	size						ui;
	size						uiWas;
	int32						iTick;
	bool						bFilled;

	pcPeople = pcSimulation->GetBehaviour();
	memset(&sSeen, 0, sizeof(STestFood));
	sSeen.uiIdle = BEHAVIOUR_NONE;
	asBefore.Init();
	InitFilled(&auiHunger, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&aiMoney, pcPeople->GetHouseholds()->NumHouseholds(), (int32)0);
	for (iTick = 0; iTick < TEST_FOOD_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		asBefore.ReInit();
		for (ui = 0; ui < pcPeople->GetFoodOrders()->NumOrders(); ui++)
		{
			psNow = pcPeople->GetFoodOrders()->GetOrder(ui);
			asBefore.Add(psNow);
			*auiHunger.Get(psNow->uiWho) = pcPeople->GetCreature(psNow->uiWho)->auiLevels[CN_Hunger];
			if (psNow->uiCourier != BEHAVIOUR_NONE)
			{
				uiHousehold = pcPeople->GetPerson(psNow->uiCourier)->uiHousehold;
				*aiMoney.Get(uiHousehold) = pcPeople->GetHouseholds()->Get(uiHousehold)->iMoney;
			}
		}
		pcSimulation->Tick();
		for (ui = 0; ui < pcPeople->GetFoodOrders()->NumOrders(); ui++)
		{
			uiWho = pcPeople->GetFoodOrders()->GetOrder(ui)->uiWho;
			psWas = NULL;
			for (uiWas = 0; (uiWas < asBefore.NumElements()) && (psWas == NULL); uiWas++)
			{
				psWas = (asBefore.Get(uiWas)->uiWho == uiWho) ? asBefore.Get(uiWas) : NULL;
			}
			if (psWas == NULL)
			{
				sSeen.iSentFor += (pcPeople->GetFoodOrders()->GetOrder(ui)->uiCourier == BEHAVIOUR_NONE) ? 1 : 0;
				sSeen.iPoor += (pcPeople->GetHouseholds()->Get(pcPeople->GetPerson(uiWho)->uiHousehold)->iMoney < pcPeople->GetFoodOrders()->GetFoodPrice(pcPeople->GetFoodOrders()->GetOrder(ui)->uiShop) + COURIER_FEE) ? 1 : 0;
			}
			else if (!psWas->bBrought && pcPeople->GetFoodOrders()->GetOrder(ui)->bBrought)
			{
				uiHousehold = pcPeople->GetPerson(psWas->uiCourier)->uiHousehold;
				sSeen.iBrought++;
				sSeen.iUnpaid += (pcPeople->GetHouseholds()->Get(uiHousehold)->iMoney <= *aiMoney.Get(uiHousehold)) ? 1 : 0;
			}
		}
		for (ui = 0; ui < asBefore.NumElements(); ui++)
		{
			psWas = asBefore.Get(ui);
			if (psWas->bBrought && (pcPeople->GetFoodOrders()->FindOrder(psWas->uiWho) == NULL))
			{
				bFilled = pcPeople->GetCreature(psWas->uiWho)->auiLevels[CN_Hunger] > *auiHunger.Get(psWas->uiWho);
				sSeen.iEaten += bFilled ? 1 : 0;
				sSeen.iCold += bFilled ? 0 : 1;
			}
		}
		if (iTick % TICKS_IN_MINUTE == 0)
		{
			LookAtOrders(pcPeople, &sSeen);
		}
	}
	gcLogger.Info2("People sent for something to eat ", IntToString(sSeen.iSentFor), " times; it was brought to a home ", IntToString(sSeen.iBrought), " times, and ", IntToString(sSeen.iEaten), " were eaten and ", IntToString(sSeen.iCold), " not.  Couriers with it ran at ", IntToString(sSeen.iRan), " looks and walked at ", IntToString(sSeen.iWalked), NULL);
	AssertTrue(sSeen.iSentFor > 0);
	AssertTrue(sSeen.iBrought > 0);
	AssertTrue(sSeen.iEaten > 0);
	AssertTrue(sSeen.iEaten > sSeen.iCold);
	AssertTrue(sSeen.iUnpaid * 10 <= sSeen.iBrought);		//Somebody else of theirs may pay for something in the same tick.
	AssertInt(0, sSeen.iTwice);
	AssertInt(0, sSeen.iPoor);
	AssertInt(0, sSeen.iYoung);
	AssertInt(0, sSeen.iIdle);
	AssertTrue(sSeen.iRan > sSeen.iWalked);
	aiMoney.Kill();
	auiHunger.Kill();
	asBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A courier with something for several people brings it to whoever's nearest first, whoever sent for it first.
//
//////////////////////////////////////////////////////////////////////////
static void TestNearestNext(CCityBehaviour* pcPeople)
{
	CCityFoodOrders*	pcOrders;
	uint16				uiCourier;
	uint16				uiWho;
	uint16				uiNearest;
	int32				iFar;
	int32				iNearest;
	int32				iOrders;

	pcOrders = pcPeople->GetFoodOrders();
	uiCourier = 0;
	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	iOrders = 0;
	AssertTrue(pcOrders->FindFoodWith(uiCourier) == NULL);
	for (uiWho = 1; (uiWho < (uint16)pcPeople->NumWhos()) && (iOrders < 6); uiWho += 7)
	{
		if ((pcOrders->FindOrder(uiWho) != NULL) || !pcPeople->HasHome(uiWho))
		{
			continue;
		}
		pcOrders->AddOrder(uiWho, 0, uiCourier, true);
		iOrders++;
		iFar = GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiCourier)), GetPlaceCell(pcOrders->GetFoodPlace(uiWho)));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiNearest = uiWho;
		}
		AssertInt(uiNearest, pcOrders->FindFoodWith(uiCourier)->uiWho);
	}
	AssertInt(6, iOrders);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFoodOrders(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 3, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_FOOD_FROM, (size)TEST_FOOD_PEOPLE);
	TestDaysOfFood(&pSimulation);
	TestNearestNext(pSimulation->GetBehaviour());
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

