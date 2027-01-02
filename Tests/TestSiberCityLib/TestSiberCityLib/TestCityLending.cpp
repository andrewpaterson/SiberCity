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
#include <string.h>
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/SubjectCard.h"
#include "TestCityHelpers.h"


#define LENDING_PEOPLE	2500
#define LENDING_FROM	(9 * 60)
#define LENDING_DAYS	6
#define LENDING_DUE		1			//From this day on all that's lent is to be given back by the next one.
#define LENDING_LATE	7			//Days late, that it isn't coming back after.


//////////////////////////////////////////////////////////////////////////
//
// Something of somebody's at another's home is lent and not taken, and both their pages say so.  The honest give it back on the day, the
// crooked don't, and nobody does before.
//
//////////////////////////////////////////////////////////////////////////
static void TestLentThing(CCityBehaviour* pcPeople)
{
	CBelongingsCard	cCard;
	SLentThing*		psLent;
	uint32			uiItem;
	uint16			uiOwner;
	uint16			uiWho;
	uint8			uiScales;

	uiItem = ITEM_NONE;
	for (uiOwner = 0; (uiOwner < pcPeople->NumWhos()) && (uiItem == ITEM_NONE); uiOwner++)
	{
		uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholdOf(uiOwner)->uiThings);
	}
	AssertTrue(uiItem != ITEM_NONE);
	if (uiItem == ITEM_NONE)
	{
		return;
	}
	uiOwner--;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (pcPeople->GetPerson(uiWho)->uiHousehold == pcPeople->GetPerson(uiOwner)->uiHousehold); uiWho++)
	{
	}
	AssertTrue(uiWho < pcPeople->NumWhos());
	if (uiWho == pcPeople->NumWhos())
	{
		return;
	}
	AssertInt(THD_Owned, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	AssertTrue(pcPeople->GetItems()->PutIn(uiItem, pcPeople->GetHouseholdOf(uiWho)->uiThings));
	pcPeople->GetItems()->SetOwner(uiItem, uiOwner);
	AssertInt(THD_Anothers, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	pcPeople->GetLending()->Add(uiItem, uiWho, uiOwner, (uint16)(pcPeople->GetDay() + 1), LEN_Lent);
	AssertInt(THD_Lent, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	psLent = pcPeople->GetLending()->Find(uiItem);
	AssertInt(uiWho, psLent->uiFrom);

	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	AssertTrue(cCard.cLost.szText.Contains(" lent them"));
	cCard.Kill();
	cCard.Init();
	cCard.Make(pcPeople, uiOwner);
	AssertTrue(cCard.cLost.szText.Contains("Lent "));
	cCard.Kill();

	uiScales = pcPeople->GetPerson(uiWho)->uiScales;
	pcPeople->GetPerson(uiWho)->uiScales = SetScaleSide(uiScales, PSC_Honest, SS_First);
	AssertFalse(pcPeople->GetLending()->WouldGiveBack(psLent));
	psLent->uiDay = pcPeople->GetDay();
	AssertTrue(pcPeople->GetLending()->WouldGiveBack(psLent));
	pcPeople->GetPerson(uiWho)->uiScales = SetScaleSide(uiScales, PSC_Honest, SS_Second);
	AssertFalse(pcPeople->GetLending()->WouldGiveBack(psLent));
	pcPeople->GetPerson(uiWho)->uiScales = uiScales;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody crooked was lent by a friend isn't theirs after two weeks either, but the two aren't friends any more.
//
//////////////////////////////////////////////////////////////////////////
static void TestKeptThing(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SCreatureTie*	psTie;
	uint32			uiItem;
	uint16			uiOwner;
	uint16			uiWho;
	int32			iFeeling;

	pcPeople = pcSimulation->GetBehaviour();
	uiItem = ITEM_NONE;
	uiWho = BEHAVIOUR_NONE;
	for (uiOwner = 0; (uiOwner < pcPeople->NumWhos()) && (uiItem == ITEM_NONE); uiOwner++)
	{
		psTie = pcPeople->GetTies()->Get(uiOwner, 0);
		uiWho = psTie->uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling > 0) && (pcPeople->GetPerson(uiWho)->uiHousehold != pcPeople->GetPerson(uiOwner)->uiHousehold))
		{
			uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholdOf(uiOwner)->uiThings);
		}
	}
	AssertTrue(uiItem != ITEM_NONE);
	if (uiItem == ITEM_NONE)
	{
		return;
	}
	uiOwner--;
	iFeeling = pcPeople->GetTies()->GetFeeling(uiOwner, uiWho);
	AssertTrue(pcPeople->GetItems()->PutIn(uiItem, pcPeople->GetHouseholdOf(uiWho)->uiThings));
	pcPeople->GetPerson(uiWho)->uiScales = SetScaleSide(pcPeople->GetPerson(uiWho)->uiScales, PSC_Honest, SS_Second);
	pcPeople->GetLending()->Add(uiItem, uiWho, uiOwner, (uint16)(pcPeople->GetDay() - LENDING_LATE), LEN_Lent);
	TickMinutes(pcSimulation, 4 * 60);		//Past noon.
	AssertNull(pcPeople->GetLending()->Find(uiItem));
	AssertInt(THD_Anothers, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	AssertInt(uiOwner, pcPeople->GetItems()->GetOwner(uiItem));
	AssertTrue(pcPeople->GetTies()->GetFeeling(uiOwner, uiWho) <= iFeeling - 20);
}


//////////////////////////////////////////////////////////////////////////
//
// A car that's lent is still its owner's, and whoever has it drives it until it's given back.
//
//////////////////////////////////////////////////////////////////////////
static void TestLentCar(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	CSubjectCard	cCard;
	uint16			uiVehicle;
	uint16			uiOwner;
	uint16			uiOther;

	pcVehicles = pcPeople->GetVehicles();
	for (uiVehicle = 0; (uiVehicle < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiVehicle)->uiOwnerKind != VO_Household) || (pcVehicles->GetOf(pcVehicles->Get(uiVehicle)->uiOwner) != uiVehicle)); uiVehicle++)
	{
	}
	AssertTrue(uiVehicle < pcVehicles->NumVehicles());
	if (uiVehicle == pcVehicles->NumVehicles())
	{
		return;
	}
	uiOwner = pcVehicles->Get(uiVehicle)->uiOwner;
	for (uiOther = 0; (uiOther < pcPeople->GetHouseholds()->NumHouseholds()) && ((pcVehicles->GetOf(uiOther) != BEHAVIOUR_NONE) || (pcPeople->GetHouseholds()->Get(uiOther)->uiPeople == 0)); uiOther++)
	{
	}
	AssertTrue(uiOther < pcPeople->GetHouseholds()->NumHouseholds());
	if (uiOther == pcPeople->GetHouseholds()->NumHouseholds())
	{
		return;
	}
	AssertFalse(pcVehicles->IsLent(pcVehicles->Get(uiVehicle)));
	pcVehicles->Lend(uiVehicle, uiOther, 7);
	AssertTrue(pcVehicles->IsLent(pcVehicles->Get(uiVehicle)));
	AssertInt(uiVehicle, pcVehicles->GetOf(uiOther));
	AssertTrue(pcVehicles->GetOf(uiOwner) != uiVehicle);
	AssertInt(uiOwner, pcVehicles->Get(uiVehicle)->uiOwner);
	cCard.Init();
	cCard.MakeVehicle(pcPeople, uiVehicle);
	AssertTrue(cCard.cOwner.szText.Contains("is lent to "));
	cCard.Kill();
	pcVehicles->Lend(uiVehicle, BEHAVIOUR_NONE, 0);
	AssertInt(BEHAVIOUR_NONE, pcVehicles->GetOf(uiOther));
	AssertInt(uiVehicle, pcVehicles->GetOf(uiOwner));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDue(CCityBehaviour* pcPeople, CArrayTemplate<uint32>* pauiItems)
{
	SPerson*	psPerson;
	size		ui;

	for (ui = 0; ui < pcPeople->GetLending()->Num(); ui++)
	{
		if ((pcPeople->GetLending()->Get(ui)->uiKind == LEN_Lent) && (pauiItems->Find(&pcPeople->GetLending()->Get(ui)->uiItem) == ARRAY_ELEMENT_NOT_FOUND))
		{
			pcPeople->GetLending()->Get(ui)->uiDay = pcPeople->GetDay();
			psPerson = pcPeople->GetPerson(pcPeople->GetLending()->Get(ui)->uiFrom);
			psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Honest, SS_First);		//Some never give anything back.
			pauiItems->Add(&pcPeople->GetLending()->Get(ui)->uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 NumLentCars(CCityBehaviour* pcPeople)
{
	uint16	ui;
	int32	iNum;

	iNum = 0;
	for (ui = 0; ui < pcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		iNum += pcPeople->GetVehicles()->IsLent(pcPeople->GetVehicles()->Get(ui)) ? 1 : 0;
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
// Over some days there are birthdays, and presents are bought and given; things are borrowed, and some of them given back once it's time.
// Cars are lent as well.
//
//////////////////////////////////////////////////////////////////////////
static void TestLendingDays(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint32>	auiDue;		//Items.
	CArrayTemplate<uint8>	auiWas;		//By person: 1 if they were taking something to somebody, 2 if they were borrowing.
	SLentThing*				psLent;
	int32					aiMost[LEN_Lent + 1];
	int32					aiNow[LEN_Lent + 1];
	int32					aiTasks[3];
	int32					iMinute;
	int32					iCars;
	int32					iWrong;
	int32					iBack;
	uint8					uiNow;
	uint16					uiWho;
	size					ui;

	pcPeople = pcSimulation->GetBehaviour();
	auiDue.Init();
	InitFilled(&auiWas, pcPeople->NumWhos(), (uint8)0);
	memset(aiMost, 0, sizeof(aiMost));
	memset(aiTasks, 0, sizeof(aiTasks));
	iCars = 0;
	iWrong = 0;
	for (iMinute = 0; iMinute < LENDING_DAYS * MINUTES_IN_DAY; iMinute += 5)
	{
		TickMinutes(pcSimulation, 5);
		if ((iMinute >= LENDING_DUE * MINUTES_IN_DAY) && (iMinute % MINUTES_IN_DAY == 0))
		{
			MakeDue(pcPeople, &auiDue);
		}
		memset(aiNow, 0, sizeof(aiNow));
		for (ui = 0; ui < pcPeople->GetLending()->Num(); ui++)
		{
			psLent = pcPeople->GetLending()->Get(ui);
			aiNow[psLent->uiKind]++;
			iWrong += (pcPeople->GetItems()->IsItem(psLent->uiItem) && (psLent->uiKind != LEN_Given) && (pcPeople->GetItems()->GetOwner(psLent->uiItem) == psLent->uiFrom)) ? 1 : 0;
		}
		for (ui = 0; ui <= LEN_Lent; ui++)
		{
			aiMost[ui] = Greater(aiMost[ui], aiNow[ui]);
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiNow = (uint8)((pcPeople->GetTaskOf(uiWho) == PTA_TakeThing) ? 1 : ((pcPeople->GetTaskOf(uiWho) == PTA_BorrowThing) ? 2 : 0));
			aiTasks[uiNow] += (uiNow != *auiWas.Get(uiWho)) ? 1 : 0;
			*auiWas.Get(uiWho) = uiNow;
		}
		iCars = Greater(iCars, NumLentCars(pcPeople));
	}
	iBack = 0;
	for (ui = 0; ui < auiDue.NumElements(); ui++)
	{
		iBack += ((pcPeople->GetLending()->Find(*auiDue.Get(ui)) == NULL) && pcPeople->GetItems()->IsItem(*auiDue.Get(ui)) && (pcPeople->GetBelongings()->GetHeldHow(*auiDue.Get(ui)) == THD_Owned)) ? 1 : 0;
	}
	gcLogger.Info2("At most ", IntToString(aiMost[LEN_Gift]), " presents to give, ", IntToString(aiMost[LEN_Given]), " given, ", IntToString(aiMost[LEN_Lent]), " things lent and ", IntToString(iCars), " cars; ", IntToString(aiTasks[1]), " went to give something and ",
		IntToString(aiTasks[2]), " to borrow something.  Of ", IntToString((int)auiDue.NumElements()), " that were due ", IntToString(iBack), " came back", NULL);
	AssertTrue(aiMost[LEN_Gift] > 0);
	AssertTrue(aiMost[LEN_Given] > 0);
	AssertTrue(aiMost[LEN_Lent] > 0);
	AssertTrue(aiTasks[1] > 0);
	AssertTrue(aiTasks[2] > 0);
	AssertTrue(iCars > 0);
	AssertInt(0, iWrong);
	AssertTrue(iBack > 0);
	auiWas.Kill();
	auiDue.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLending(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 11, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, LENDING_FROM, LENDING_PEOPLE);
	TestLentThing(pSimulation->GetBehaviour());
	TestLentCar(pSimulation->GetBehaviour());
	TestKeptThing(&pSimulation);
	TestLendingDays(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}
