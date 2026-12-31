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
#include "StandardLib/Objects.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/HomeTables.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/SubjectCard.h"
#include "TestCityHelpers.h"


#define BREAKING_PEOPLE	1500
#define BREAKING_FROM	(9 * 60)
#define BREAKING_DAYS	5


//////////////////////////////////////////////////////////////////////////
//
// A home with a television that's seen in it, whose people pay for the mending of it themselves or don't.  Its item's in puiItem.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindWithTelevision(CCityBehaviour* pcPeople, bool bOwn, uint32* puiItem)
{
	SBrokenThing	sBroken;
	uint16			uiDwelling;
	uint16			ui;
	size			uiThing;

	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		uiDwelling = pcPeople->GetHouseholds()->Get(ui)->uiDwelling;
		if ((pcPeople->GetHouseholds()->Get(ui)->uiPeople == 0) || (uiDwelling == BEHAVIOUR_NONE))
		{
			continue;
		}
		sBroken.uiHousehold = ui;
		for (*puiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholds()->Get(ui)->uiThings); *puiItem != ITEM_NONE; *puiItem = pcPeople->GetItems()->GetNext(*puiItem))
		{
			sBroken.uiItem = *puiItem;
			for (uiThing = 0; uiThing < pcPeople->GetHomeThings()->NumThings(uiDwelling); uiThing++)
			{
				if ((pcPeople->GetItems()->GetState(*puiItem) == VA_Television) && (pcPeople->GetHomeThings()->GetThing(uiDwelling, uiThing)->uiThing == VA_Television) && !pcPeople->GetBelongings()->IsBroken(*puiItem) &&
					((pcPeople->GetBrokenThings()->GetPayerOfMending(&sBroken).uiKind == OW_Household) == bOwn))
				{
					return ui;
				}
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Every design of a thing has a broken one of its own, that's as big and stands the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestBrokenProps(CCity* pcCity)
{
	static const uint16	auiProps[] = {PR_Television, PR_Television2, PR_Television3, PR_TelevisionCrate, PR_BigTelevision, PR_StampingPress, PR_Lathe};
	CPropTable*			pcProps;
	uint16				uiBroken;
	size				ui;

	pcProps = pcCity->GetGrid()->GetPropTable();
	for (ui = 0; ui < sizeof(auiProps) / sizeof(auiProps[0]); ui++)
	{
		uiBroken = GetBrokenProp(auiProps[ui]);
		AssertTrue(uiBroken != auiProps[ui]);
		AssertInt(uiBroken, GetBrokenProp(uiBroken));
		AssertInt(pcProps->Get(auiProps[ui])->iHeight, pcProps->Get(uiBroken)->iHeight);
		AssertInt(pcProps->Get(auiProps[ui])->asSizes[0].x, pcProps->Get(uiBroken)->asSizes[0].x);
		AssertInt(pcProps->Get(auiProps[ui])->asSizes[0].y, pcProps->Get(uiBroken)->asSizes[0].y);
	}
	AssertInt(PR_Sofa, GetBrokenProp(PR_Sofa));
	AssertInt(PR_TillCounter, GetBrokenProp(PR_TillCounter));		//It doesn't break by itself.
	uiBroken = GetSmashedProp(PR_TillCounter);
	AssertInt(PR_SmashedTillCounter, uiBroken);
	AssertInt(PR_Sofa, GetSmashedProp(PR_Sofa));
	AssertInt(pcProps->Get(PR_TillCounter)->iHeight, pcProps->Get(uiBroken)->iHeight);
	AssertInt(pcProps->Get(PR_TillCounter)->asSizes[0].x, pcProps->Get(uiBroken)->asSizes[0].x);
	AssertInt(pcProps->Get(PR_TillCounter)->asSizes[0].y, pcProps->Get(uiBroken)->asSizes[0].y);
	AssertInt(PR_BrokenTelevision2, GetBrokenProp(PR_Television2));
}


//////////////////////////////////////////////////////////////////////////
//
// The thing that was pressed is broken, and both its card and that of somebody whose it is say so.
//
//////////////////////////////////////////////////////////////////////////
static void TestBrokenCards(CCityBehaviour* pcPeople, SHomeThing* psThing, uint16 uiWho)
{
	CBelongingsCard	cBelongings;
	CSubjectCard	cCard;
	SChosenThing	sChosen;

	sChosen.Init();
	sChosen.bAny = true;
	sChosen.sCell = psThing->sCell;
	sChosen.sProp = *psThing->psProp;
	cCard.Init();
	cCard.MakeThing(pcPeople, &sChosen);
	AssertTrue(cCard.szName.Contains("Broken television"));
	AssertTrue(cCard.cDoing.szText.Contains("It broke today, and "));
	cCard.Kill();
	cBelongings.Init();
	cBelongings.Make(pcPeople, uiWho);
	AssertTrue(cBelongings.cLost.szText.Contains("Has a television that's broken"));
	cBelongings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A television that breaks is seen to be broken, isn't watched and says so.  It's their own and no landlord's, so they've to pay for it, and
// it's thrown out if they never can.
//
//////////////////////////////////////////////////////////////////////////
static void TestBrokenTelevision(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SBrokenThing*	psBroken;
	SHomeThing*		psThing;
	uint64			uiBit;
	uint32			uiItem;
	uint16			uiHousehold;
	uint16			uiDwelling;

	pcPeople = pcSimulation->GetBehaviour();
	uiBit = (uint64)1 << VA_Television;
	uiHousehold = FindWithTelevision(pcPeople, true, &uiItem);
	uiDwelling = pcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling;
	AssertTrue((pcPeople->GetHomeThings()->GetWorking(uiDwelling) & uiBit) != 0);
	AssertFalse(pcPeople->GetBelongings()->IsBroken(uiItem));

	AssertTrue(pcPeople->GetBrokenThings()->BreakItem(uiHousehold, uiItem));
	AssertFalse(pcPeople->GetBrokenThings()->BreakItem(uiHousehold, uiItem));
	AssertTrue(pcPeople->GetBelongings()->IsBroken(uiItem));
	AssertTrue((pcPeople->GetHomeThings()->GetWorking(uiDwelling) & uiBit) == 0);
	psBroken = pcPeople->GetBrokenThings()->FindBrokenItem(uiItem);
	psThing = pcPeople->GetBrokenThings()->FindBrokenThing(psBroken);
	AssertInt(PROP_BROKEN, psThing->psProp->uiState);
	AssertTrue(pcPeople->GetBrokenThings()->FindBrokenAt(psThing->sCell, psThing->psProp) == psBroken);
	AssertInt(pcPeople->GetDay(), psBroken->uiAsk);
	AssertInt(43, pcPeople->GetBrokenThings()->GetMendingPrice(psBroken));
	TestBrokenCards(pcPeople, psThing, pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst);

	pcPeople->GetHouseholds()->Get(uiHousehold)->iMoney = -10000;	//More than anybody is paid at once.
	AssertInt(BW_Money, pcPeople->GetBrokenThings()->GetBrokenWait(psBroken));
	psBroken->uiSince = (uint16)(pcPeople->GetDay() - 30);
	TickMinutes(pcSimulation, 2);
	AssertFalse(pcPeople->GetBelongings()->IsBroken(uiItem));
	AssertTrue((pcPeople->GetBelongings()->Get(uiHousehold) & uiBit) == 0);
	AssertInt(PROP_GONE, psThing->psProp->uiState);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a home's let its landlord pays, sooner or later.  Nobody comes before they've sent for somebody, and then it works again.
//
//////////////////////////////////////////////////////////////////////////
static void TestLandlord(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SBrokenThing*	psBroken;
	SHomeThing*		psThing;
	uint32			uiItem;
	uint16			uiHousehold;
	uint16			uiAsk;
	int32			iMinutes;

	pcPeople = pcSimulation->GetBehaviour();
	uiHousehold = FindWithTelevision(pcPeople, false, &uiItem);
	AssertTrue(pcPeople->GetBrokenThings()->BreakItem(uiHousehold, uiItem));
	psBroken = pcPeople->GetBrokenThings()->FindBrokenItem(uiItem);
	psThing = pcPeople->GetBrokenThings()->FindBrokenThing(psBroken);
	uiAsk = (uint16)(psBroken->uiAsk - pcPeople->GetDay());
	AssertTrue((uiAsk == 0) || (uiAsk == 2) || (uiAsk == 9));
	psBroken->uiAsk = (uint16)(pcPeople->GetDay() + 1);
	AssertInt(BW_Landlord, pcPeople->GetBrokenThings()->GetBrokenWait(psBroken));
	TickMinutes(pcSimulation, 10);
	psBroken = pcPeople->GetBrokenThings()->FindBrokenItem(uiItem);
	AssertInt(BEHAVIOUR_NONE, psBroken->uiMender);

	psBroken->uiAsk = pcPeople->GetDay();
	for (iMinutes = 0; (iMinutes < 4 * MINUTES_IN_DAY) && pcPeople->GetBelongings()->IsBroken(uiItem); iMinutes++)
	{
		TickMinutes(pcSimulation, 1);
	}
	AssertFalse(pcPeople->GetBelongings()->IsBroken(uiItem));
	AssertTrue(pcPeople->GetItems()->IsItem(uiItem));
	AssertInt(0, psThing->psProp->uiState);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's at a machine that's broken, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindWaiting(CCityBehaviour* pcPeople)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetWork()->IsAtPost(uiWho) && (pcPeople->GetTaskOf(uiWho) == PTA_Work) && pcPeople->GetBrokenThings()->IsWorkBroken(uiWho))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's at work at a machine that could break.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAnyoneAtMachine(CCityBehaviour* pcPeople)
{
	SHomeThing*	psThing;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiWho;
	size		ui;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiSpot = (pcPeople->GetWork()->IsAtPost(uiWho) && (pcPeople->GetTaskOf(uiWho) == PTA_Work)) ? pcPeople->GetWork()->GetSpotOf(pcPeople->GetPerson(uiWho)->uiPost) : HOME_SPOTS_NONE;
		for (ui = 0; (uiSpot != HOME_SPOTS_NONE) && (ui < pcPeople->GetHomeThings()->NumMachines()); ui++)
		{
			psThing = pcPeople->GetHomeThings()->GetMachine(ui);
			psSpot = pcPeople->GetParts()->pcHomes->GetSpot(uiSpot);
			if ((psThing->psProp->uiProp == psSpot->uiProp) && (GetCellsApart(psThing->sCell, GetPlaceCell(psSpot->sPlace)) <= 1))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Once somebody's at a machine, they're broken one after another until it's theirs.  They wait by it, and it's mended in the end.
//
//////////////////////////////////////////////////////////////////////////
static void TestBrokenMachine(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SBrokenThing*	psBroken;
	SHomeThing*		psThing;
	uint16			uiWaiting;
	size			ui;
	int32			iMinutes;

	pcPeople = pcSimulation->GetBehaviour();
	AssertTrue(pcPeople->GetHomeThings()->NumMachines() > 0);
	for (iMinutes = 0; (iMinutes < MINUTES_IN_DAY) && !IsAnyoneAtMachine(pcPeople); iMinutes++)
	{
		TickMinutes(pcSimulation, 1);
	}
	uiWaiting = FindWaiting(pcPeople);
	psThing = NULL;
	for (ui = 0; (uiWaiting == BEHAVIOUR_NONE) && (ui < pcPeople->GetHomeThings()->NumMachines()); ui++)
	{
		psThing = pcPeople->GetHomeThings()->GetMachine(ui);
		if ((psThing->psProp->uiState & PROP_BROKEN) == 0)
		{
			pcPeople->GetBrokenThings()->BreakMachine(ui);
			uiWaiting = FindWaiting(pcPeople);
		}
	}
	AssertTrue(uiWaiting != BEHAVIOUR_NONE);
	AssertTrue(pcPeople->IsWithoutCustomers(uiWaiting));
	psThing = pcPeople->GetHomeThings()->GetMachine((ui > 0) ? ui - 1 : 0);
	psBroken = pcPeople->GetBrokenThings()->FindBrokenAt(psThing->sCell, psThing->psProp);
	AssertTrue(psBroken->uiItem == ITEM_NONE);
	AssertInt(PROP_BROKEN, psThing->psProp->uiState);
	for (iMinutes = 0; (iMinutes < 4 * MINUTES_IN_DAY) && (pcPeople->GetBrokenThings()->FindBrokenAt(psThing->sCell, psThing->psProp) != NULL); iMinutes++)
	{
		TickMinutes(pcSimulation, 1);
	}
	AssertInt(0, psThing->psProp->uiState);
}


//////////////////////////////////////////////////////////////////////////
//
// Over some days things break by themselves and are mended, by somebody who goes there.  In some towns little does in the first of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestBreakingDays(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	size			uiWas;
	size			ui;
	uint16			uiMender;
	int32			iBroke;
	int32			iMended;
	int32			iMinutes;
	int32			iAtIt;

	pcPeople = pcSimulation->GetBehaviour();
	uiWas = pcPeople->GetBrokenThings()->NumBroken();
	iBroke = 0;
	iMended = 0;
	iAtIt = 0;
	for (iMinutes = 0; (iMinutes < BREAKING_DAYS * MINUTES_IN_DAY) || ((iMinutes < 3 * BREAKING_DAYS * MINUTES_IN_DAY) && ((iBroke < 5) || (iMended < 5) || (iAtIt < 60))); iMinutes++)
	{
		TickMinutes(pcSimulation, 1);
		iBroke += Greater((int32)pcPeople->GetBrokenThings()->NumBroken() - (int32)uiWas, 0);
		iMended += Greater((int32)uiWas - (int32)pcPeople->GetBrokenThings()->NumBroken(), 0);
		uiWas = pcPeople->GetBrokenThings()->NumBroken();
		for (ui = 0; ui < uiWas; ui++)
		{
			uiMender = pcPeople->GetBrokenThings()->GetBroken(ui)->uiMender;
			iAtIt += ((uiMender != BEHAVIOUR_NONE) && (pcPeople->GetTaskOf(uiMender) == PTA_Mend) && !pcPeople->IsGoing(uiMender)) ? 1 : 0;
		}
	}
	gcLogger.Info2("In ", IntToString(iMinutes / MINUTES_IN_DAY), " days ", IntToString(iBroke), " things broke and ", IntToString(iMended), " were mended, by people who were at it for ", IntToString(iAtIt), " minutes", NULL);
	AssertTrue(iBroke >= 5);
	AssertTrue(iMended >= 5);
	AssertTrue(iAtIt >= 60);
	AssertTrue(uiWas < 30);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityBreaking(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 3, 256, 256);
	TestBrokenProps(&cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, BREAKING_FROM, BREAKING_PEOPLE);
	TestBrokenTelevision(&pSimulation);
	TestLandlord(&pSimulation);
	TestBrokenMachine(&pSimulation);
	TestBreakingDays(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}
