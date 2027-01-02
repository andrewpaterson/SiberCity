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
#include "TestCityHelpers.h"


#define LOSING_PEOPLE	1500
#define LOSING_FROM		(10 * 60)
#define LOSING_THINGS	80
#define LOSING_DOUBLES	60		//Households that are given another of something.
#define LOSING_DAYS		6


//////////////////////////////////////////////////////////////////////////
//
// What somebody loses is still theirs, and their page says that it's lost.  At home nobody loses anything.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingLost(CCityBehaviour* pcPeople)
{
	CBelongingsCard	cCard;
	SLostThing*		psLost;
	SPlace			sPlace;
	uint32			uiItems;
	uint16			uiWho;
	int32			iHome;
	int32			iLost;

	uiItems = pcPeople->GetItems()->NumItems();
	iHome = 0;
	iLost = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iLost < LOSING_THINGS); uiWho++)
	{
		if (pcPeople->IsHome(uiWho))
		{
			iHome += pcPeople->GetLosing()->Lose(uiWho) ? 1 : 0;
			continue;
		}
		if (!pcPeople->GetLosing()->Lose(uiWho))
		{
			continue;
		}
		iLost++;
		psLost = pcPeople->GetLosing()->Get(pcPeople->GetLosing()->Num() - 1);
		sPlace = pcPeople->GetItems()->GetPlace(psLost->uiItem);
		AssertInt(uiWho, pcPeople->GetItems()->GetOwner(psLost->uiItem));
		AssertInt(THD_Lost, pcPeople->GetBelongings()->GetHeldHow(psLost->uiItem));
		AssertInt(BEHAVIOUR_NONE, psLost->uiFinder);
		AssertTrue(GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE);
		if (iLost == 1)
		{
			cCard.Init();
			cCard.Make(pcPeople, uiWho);
			AssertTrue(cCard.cLost.szText.Contains(" is lost"));
			cCard.Kill();
		}
	}
	AssertInt(0, iHome);
	AssertInt(LOSING_THINGS, iLost);
	AssertInt((int)uiItems, (int)pcPeople->GetItems()->NumItems());
}


//////////////////////////////////////////////////////////////////////////
//
// The honest hand in what's somebody's and the crooked don't.  Nobody hands in what's their own or nobody's.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoHandsIn(CCityBehaviour* pcPeople)
{
	SPerson*	psPerson;
	uint32		uiItem;
	uint16		uiOwner;
	uint16		uiWho;
	uint8		uiScales;

	AssertTrue(pcPeople->GetLosing()->Num() > 0);
	if (pcPeople->GetLosing()->Num() == 0)
	{
		return;
	}
	uiItem = pcPeople->GetLosing()->Get(0)->uiItem;
	uiOwner = pcPeople->GetItems()->GetOwner(uiItem);
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (pcPeople->GetPerson(uiWho)->uiHousehold == pcPeople->GetPerson(uiOwner)->uiHousehold); uiWho++)
	{
	}
	AssertTrue(uiWho < pcPeople->NumWhos());
	if (uiWho == pcPeople->NumWhos())
	{
		return;
	}
	psPerson = pcPeople->GetPerson(uiWho);
	uiScales = psPerson->uiScales;
	psPerson->uiScales = SetScaleSide(uiScales, PSC_Honest, SS_First);
	AssertTrue(pcPeople->GetLosing()->WouldHandIn(uiWho, uiItem));
	pcPeople->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
	AssertInt(THD_Nobodys, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	AssertFalse(pcPeople->GetLosing()->WouldHandIn(uiWho, uiItem));
	pcPeople->GetItems()->SetOwner(uiItem, uiOwner);
	psPerson->uiScales = SetScaleSide(uiScales, PSC_Honest, SS_Second);
	AssertFalse(pcPeople->GetLosing()->WouldHandIn(uiWho, uiItem));
	psPerson->uiScales = uiScales;
	AssertFalse(pcPeople->GetLosing()->WouldHandIn(uiOwner, uiItem));
}


//////////////////////////////////////////////////////////////////////////
//
// Two radios are one more than a home needs.
//
//////////////////////////////////////////////////////////////////////////
static int32 GiveDoubles(CCityBehaviour* pcPeople)
{
	uint16	ui;
	int32	iGiven;

	iGiven = 0;
	for (ui = 0; (ui < pcPeople->GetHouseholds()->NumHouseholds()) && (iGiven < LOSING_DOUBLES); ui++)
	{
		if (((pcPeople->GetBelongings()->Get(ui) & ((uint64)1 << VA_Radio)) != 0) && pcPeople->GetBelongings()->Add(ui, VA_Radio))
		{
			iGiven++;
		}
	}
	return iGiven;
}


//////////////////////////////////////////////////////////////////////////
//
// What they have at home that's somebody else's, counted once for each home.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOthersThings(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	int32		iThings;

	iThings = 0;
	if (pcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)		//They've died since.
	{
		return 0;
	}
	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if (psHousehold->uiFirst != uiWho)
	{
		return 0;
	}
	for (uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiThings); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
	{
		iThings += (pcPeople->GetBelongings()->GetHeldHow(uiItem) == THD_Anothers) ? 1 : 0;
	}
	return iThings;
}


//////////////////////////////////////////////////////////////////////////
//
// Over some days what lies about is found: some of it's handed in, and got back by whose it is, and some kept.  What there's too many of
// is thrown out, and others take that.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsFound(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SLostThing*		psLost;
	int32			aiSeen[THD_Num];
	int32			iKept;
	int32			iFetches;
	int32			iMinute;
	uint16			uiWho;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	AssertInt(LOSING_DOUBLES, GiveDoubles(pcPeople));
	memset(aiSeen, 0, sizeof(aiSeen));
	iFetches = 0;
	for (iMinute = 0; iMinute < LOSING_DAYS * MINUTES_IN_DAY; iMinute += 10)
	{
		TickMinutes(pcSimulation, 10);
		for (ui = 0; ui < pcPeople->GetLosing()->Num(); ui++)
		{
			psLost = pcPeople->GetLosing()->Get(ui);
			aiSeen[pcPeople->GetItems()->IsItem(psLost->uiItem) ? pcPeople->GetBelongings()->GetHeldHow(psLost->uiItem) : THD_Owned]++;
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			iFetches += (pcPeople->GetTaskOf(uiWho) == PTA_FetchLost) ? 1 : 0;
		}
	}
	iKept = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iKept += CountOthersThings(pcPeople, uiWho);
	}
	gcLogger.Info2("Lost ", IntToString(aiSeen[THD_Lost]), ", handed in ", IntToString(aiSeen[THD_HandedIn]), ", nobody's ", IntToString(aiSeen[THD_Nobodys]), " by tens of minutes, and ", IntToString(iKept), " kept", NULL);
	AssertTrue(aiSeen[THD_HandedIn] > 0);
	AssertTrue(aiSeen[THD_Nobodys] > 0);
	AssertTrue(iFetches > 0);
	AssertTrue(iKept > 0);
	AssertTrue(pcPeople->GetLosing()->Num() < LOSING_THINGS);
}


//////////////////////////////////////////////////////////////////////////
//
// A door opens to another code once whoever lived there has parted from whom they lived with, and not for anybody else who's gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestShutOut(CCityBehaviour* pcPeople)
{
	SHomeArea*	psArea;
	uint16		uiWho;
	uint16		uiOther;
	uint16		uiUnit;
	uint16		uiCode;

	uiWho = 0;
	while ((uiWho < pcPeople->NumWhos()) && (!pcPeople->HasHome(uiWho) || !pcPeople->GetCodes()->HasLock(pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome)->uiHome) || IsSleepersKind(pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome)->uiKind)))
	{
		uiWho++;
	}
	AssertTrue(uiWho < pcPeople->NumWhos());
	if (uiWho == pcPeople->NumWhos())
	{
		return;
	}
	psArea = pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome);
	for (uiOther = 0; (uiOther < pcPeople->NumWhos()) && ((pcPeople->GetPerson(uiOther)->uiHousehold == pcPeople->GetPerson(uiWho)->uiHousehold) || (pcPeople->GetTies()->Find(uiWho, uiOther) != NULL)); uiOther++)
	{
	}
	AssertTrue(uiOther < pcPeople->NumWhos());
	if (uiOther == pcPeople->NumWhos())
	{
		return;
	}
	uiUnit = psArea->uiHome;
	uiCode = pcPeople->GetCodes()->GetCode(uiUnit);
	pcPeople->GetCodes()->Tell(uiOther, uiUnit);
	pcPeople->ShutOut(uiOther, pcPeople->GetPerson(uiWho)->uiHousehold);
	AssertInt(uiCode, pcPeople->GetCodes()->GetCode(uiUnit));
	AssertTrue(pcPeople->GetTies()->Add(uiWho, uiOther, PTI_Parted, -100, CTR_Parting, pcPeople->GetDay()));
	pcPeople->ShutOut(uiWho, pcPeople->GetPerson(uiWho)->uiHousehold);
	AssertInt(uiCode, pcPeople->GetCodes()->GetCode(uiUnit));		//They live there themself.
	AssertTrue(pcPeople->GetDoors()->KnowsCode(uiOther, uiUnit));
	pcPeople->ShutOut(uiOther, pcPeople->GetPerson(uiWho)->uiHousehold);
	AssertTrue(pcPeople->GetCodes()->GetCode(uiUnit) != uiCode);
	AssertFalse(pcPeople->GetCodes()->IsTold(uiOther, uiUnit));
	AssertTrue(pcPeople->GetDoors()->KnowsCode(uiWho, uiUnit));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLosing(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, LOSING_FROM, LOSING_PEOPLE);
	TestShutOut(pSimulation->GetBehaviour());
	TestThingLost(pSimulation->GetBehaviour());
	TestWhoHandsIn(pSimulation->GetBehaviour());
	TestThingsFound(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}
