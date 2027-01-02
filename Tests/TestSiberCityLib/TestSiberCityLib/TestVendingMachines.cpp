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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/ChosenThing.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/SubjectCard.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define VENDING_SEED		4
#define VENDING_TOWN		256
#define VENDING_PEOPLE		4000
#define VENDING_MINUTES		(30 * 60)		//They're watched for, from six in the morning.
#define VENDING_SMALL_SEED	11				//A town without a warehouse.
#define VENDING_SMALL_WIDTH	128
#define VENDING_SMALL_DEPTH	96
#define VENDING_SMALL_PEOPLE	600


//////////////////////////////////////////////////////////////////////////
//
// Each has all that its design sells, somebody who stands at it finds it, and so does whoever looks at it.  There are some of every design.
//
//////////////////////////////////////////////////////////////////////////
static void TestEveryMachine(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CVendingMachines*	pcMachines;
	SVendingMachine*	psMachine;
	SVendingMachine*	psBy;
	SOffer*				psOffer;
	size				ui;
	int32				aiOf[VM_Max];
	int32				iLeft;
	uint8				uiVended;

	pcMachines = pcPeople->GetMachines();
	memset(aiOf, 0, sizeof(aiOf));
	for (ui = 0; ui < pcMachines->NumMachines(); ui++)
	{
		psMachine = pcMachines->Get(ui);
		aiOf[psMachine->uiMenu]++;
		psOffer = pcPeople->GetOffers()->Get(pcPeople->GetSpot(psMachine->uiSpot)->uiOffer);
		AssertPointer(psMachine, pcMachines->FindOfSpot(psMachine->uiSpot));
		AssertPointer(psMachine, pcMachines->FindOfOffer(pcPeople->GetSpot(psMachine->uiSpot)->uiOffer));
		AssertInt(PTA_EatFromMachine, psOffer->uiTask);
		AssertTrue(psOffer->uiAmount > 0);
		psBy = pcMachines->FindBy(pcPeople->GetSpot(psMachine->uiSpot)->sPlace);
		AssertTrue(psBy != NULL);
		AssertTrue(pcMachines->CountMeals(psBy) <= pcMachines->CountMeals(psMachine));
		for (uiVended = 0; uiVended < VE_Max; uiVended++)
		{
			iLeft = pcMachines->CountLeft(psMachine, uiVended);
			AssertBool(GetVendedKind(uiVended)->uiMenu == psMachine->uiMenu, iLeft > 0);
			AssertTrue(iLeft <= GetVendedKind(uiVended)->uiRoom);
		}
		AssertFalse(pcMachines->IsSoldOut(psMachine->uiSpot));
	}
	gcLogger.Info2(IntToString(aiOf[VM_Cold]), " machines sell what's cold, ", IntToString(aiOf[VM_Hot]), " what's hot and ", IntToString(aiOf[VM_Sundries]), " sundries", NULL);
	AssertTrue(aiOf[VM_Cold] > 3);
	AssertTrue(aiOf[VM_Hot] > 3);
	AssertTrue(aiOf[VM_Sundries] > 3);
	AssertInt(0, (int)(pcMachines->FindOfSpot(HOME_SPOTS_NONE) != NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A machine is bought out.  Each meal is one of its own, for what it says it costs, and nobody can have one from then on: its window's dark, its card says
// so, until it's filled.
//
//////////////////////////////////////////////////////////////////////////
static void TestSellsOut(CCity* pcCity, CCityBehaviour* pcPeople, uint8 uiMenu)
{
	CVendingMachines*	pcMachines;
	SVendingMachine*	psMachine;
	SCityProp*			psProp;
	CSubjectCard		cCard;
	SChosenThing		sChosen;
	SInt32Vec2			sCell;
	size				uiProps;
	uint32				uiOffer;
	uint32				uiItem;
	uint32				uiNone;
	uint16				uiWho;
	uint8				uiNext;
	size				ui;
	int32				iMeals;
	int32				iServed;
	int32				iShown;
	int32				i;

	pcMachines = pcPeople->GetMachines();
	uiNone = ITEM_NONE;
	for (ui = 0; (ui < pcMachines->NumMachines()) && (pcMachines->Get(ui)->uiMenu != uiMenu); ui++)
	{
	}
	AssertTrue(ui < pcMachines->NumMachines());
	if (ui == pcMachines->NumMachines())
	{
		return;
	}
	psMachine = pcMachines->Get(ui);
	uiOffer = pcPeople->GetSpot(psMachine->uiSpot)->uiOffer;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (pcPeople->IsGoing(uiWho) || (pcPeople->GetItems()->GetFirstCarried(uiWho) != ITEM_NONE) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown)); uiWho++)
	{
	}
	AssertTrue(uiWho < pcPeople->NumWhos());
	if (uiWho == pcPeople->NumWhos())
	{
		return;
	}

	iMeals = pcMachines->CountMeals(psMachine);
	AssertTrue(iMeals > 0);
	iServed = 0;
	for (i = 0; i < iMeals; i++)
	{
		AssertTrue(pcPeople->GetOffers()->IsOn(uiOffer, pcPeople->GetItems()));
		uiNext = pcMachines->GetNext(psMachine);
		AssertInt(uiMenu, GetVendedKind(uiNext)->uiMenu);
		AssertTrue(GetVendedKind(uiNext)->bMeal);
		AssertInt(GetVendedKind(uiNext)->uiPrice, pcPeople->GetPrice(uiOffer));
		iServed += pcMachines->Serve(uiWho, uiOffer) ? 1 : 0;
		uiItem = pcPeople->GetItems()->FindCarried(uiWho, PIT_Food);
		AssertTrue(uiItem != uiNone);
		AssertInt(FOOD_VENDED + uiNext, pcPeople->GetItems()->GetState(uiItem));
		AssertTrue(IsVended(pcPeople->GetItems()->GetState(uiItem)));
		pcPeople->GetItems()->Remove(uiItem);
	}
	AssertInt(iMeals, iServed);
	AssertTrue(pcMachines->IsSoldOut(psMachine->uiSpot));
	AssertTrue(pcMachines->IsShort(psMachine));
	AssertFalse(pcPeople->GetOffers()->IsOn(uiOffer, pcPeople->GetItems()));
	AssertFalse(pcMachines->Serve(uiWho, uiOffer));
	AssertTrue(pcPeople->GetItems()->FindCarried(uiWho, PIT_Food) == uiNone);

	iShown = 0;
	sCell = GetPlaceCell(pcPeople->GetSpot(psMachine->uiSpot)->sPlace);
	for (i = 0; i < 9; i++)
	{
		for (uiProps = pcCity->GetGrid()->GetProps(sCell.x + i % 3 - 1, sCell.y + i / 3 - 1, &psProp); uiProps > 0; uiProps--, psProp++)
		{
			if ((GetPlainProp(psProp->uiProp) != PR_VendingMachine) || (pcMachines->FindOfProp(SInt32Vec2(sCell.x + i % 3 - 1, sCell.y + i / 3 - 1), psProp) != psMachine))
			{
				continue;
			}
			AssertInt(uiMenu, GetVendingMenu(psProp->uiProp));
			cCard.Init();
			sChosen.Init();
			sChosen.bAny = true;
			sChosen.sCell.Init(sCell.x + i % 3 - 1, sCell.y + i / 3 - 1);
			sChosen.sProp = *psProp;
			cCard.MakeThing(pcPeople, &sChosen);
			iShown++;
			AssertTrue(cCard.cDoing.szText.Contains(", sold out"));
			cCard.Kill();
		}
	}

	AssertInt(1, iShown);

	pcMachines->Fill(psMachine);
	AssertFalse(pcMachines->IsSoldOut(psMachine->uiSpot));
	AssertFalse(pcMachines->IsShort(psMachine));
	AssertTrue(pcMachines->CountMeals(psMachine) >= iMeals);
	AssertTrue(pcPeople->GetOffers()->IsOn(uiOffer, pcPeople->GetItems()));
	AssertTrue(pcMachines->FindHolders());
	AssertTrue(pcMachines->CountMeals(pcMachines->Get(ui)) >= iMeals);
}


//////////////////////////////////////////////////////////////////////////
//
// In a day and a bit people buy from them, and those that run low are filled again.
//
//////////////////////////////////////////////////////////////////////////
static void TestSoldAndFilled(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CVendingMachines*		pcMachines;
	CArrayTemplate<int32>	aiWas;
	int32					iMinute;
	int32					iNow;
	int32					iSold;
	int32					iFilled;
	size					ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcMachines = pcPeople->GetMachines();
	InitFilled(&aiWas, pcMachines->NumMachines(), 0);
	for (ui = 0; ui < pcMachines->NumMachines(); ui++)
	{
		while ((ui % 2 == 0) && (pcMachines->GetNext(pcMachines->Get(ui)) != VE_Max) && !pcMachines->IsShort(pcMachines->Get(ui)))
		{
			pcMachines->Serve(0, pcPeople->GetSpot(pcMachines->Get(ui)->uiSpot)->uiOffer);
			pcPeople->GetItems()->Remove(pcPeople->GetItems()->FindCarried(0, PIT_Food));
		}
		*aiWas.Get(ui) = pcMachines->CountMeals(pcMachines->Get(ui));
	}
	iSold = 0;
	iFilled = 0;
	for (iMinute = 0; iMinute < VENDING_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (ui = 0; ui < pcMachines->NumMachines(); ui++)
		{
			iNow = pcMachines->CountMeals(pcMachines->Get(ui));
			iSold += Greater(*aiWas.Get(ui) - iNow, 0);
			iFilled += (iNow > *aiWas.Get(ui)) ? 1 : 0;
			*aiWas.Get(ui) = iNow;
		}
	}
	gcLogger.Info2("Of ", IntToString((int32)pcMachines->NumMachines()), " machines, half of them nearly sold out, people had ", IntToString(iSold), " meals, and ", IntToString(iFilled), " times one was filled", NULL);
	AssertTrue(iSold > 50);
	AssertTrue(iFilled > 2);
	aiWas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A town without a warehouse has no vans to fill them, so that they're filled from outside it, but only some hours after they've run low.
//
//////////////////////////////////////////////////////////////////////////
static void TestFilledFromOutside(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;
	CCityBehaviour*			pcPeople;
	CVendingMachines*		pcMachines;
	SVendingMachine*		psMachine;
	size					ui;
	int32					iOut;

	cCity.Init();
	MakeCity(&cCity, VENDING_SMALL_SEED, VENDING_SMALL_WIDTH, VENDING_SMALL_DEPTH);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 6 * 60, (size)VENDING_SMALL_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcMachines = pcPeople->GetMachines();
	for (ui = 0; ui < pcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		AssertTrue(pcPeople->GetArea(ui)->uiKind != HK_Warehouse);
	}
	AssertTrue(pcMachines->NumMachines() > 3);
	for (ui = 0; ui < pcMachines->NumMachines(); ui++)
	{
		psMachine = pcMachines->Get(ui);
		while (pcMachines->Serve(0, pcPeople->GetSpot(psMachine->uiSpot)->uiOffer))
		{
			pcPeople->GetItems()->Remove(pcPeople->GetItems()->FindCarried(0, PIT_Food));
		}
	}
	TickMinutes(&pSimulation, 230);
	iOut = 0;
	for (ui = 0; ui < pcMachines->NumMachines(); ui++)
	{
		iOut += pcMachines->IsSoldOut(pcMachines->Get(ui)->uiSpot) ? 1 : 0;
	}
	AssertInt((int32)pcMachines->NumMachines(), iOut);
	TickMinutes(&pSimulation, 30);
	for (ui = 0; ui < pcMachines->NumMachines(); ui++)
	{
		AssertFalse(pcMachines->IsSoldOut(pcMachines->Get(ui)->uiSpot));
	}
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestVendingMachines(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;
	uint8					uiMenu;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, VENDING_SEED, VENDING_TOWN, VENDING_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 6 * 60, (size)VENDING_PEOPLE);
	TestEveryMachine(&cCity, pSimulation->GetBehaviour());
	for (uiMenu = 0; uiMenu < VM_Max; uiMenu++)
	{
		TestSellsOut(&cCity, pSimulation->GetBehaviour(), uiMenu);
	}
	TestSoldAndFilled(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();
	TestFilledFromOutside();

	ObjectsKill(false);
	TestStatistics();
}

