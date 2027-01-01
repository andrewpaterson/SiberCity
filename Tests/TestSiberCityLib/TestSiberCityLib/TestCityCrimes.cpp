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
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CRIME_TOWN		256
#define TEST_CRIME_PEOPLE	3000
#define TEST_CRIME_THREADS	4
#define TEST_MUGGINGS		28		//Seven in ten of them come off over many towns, but in some only half: whoever's followed gets home or away first.
#define TEST_MUG_TRIES		300		//Minutes in which somebody's found for one of them.
#define TEST_MUG_WAIT		60		//Minutes until it's over.
#define TEST_MUG_SEEN		12		//Game cells around that are watched.
#define TEST_MUG_MOVED		2		//Game cells that somebody could've gone since the minute before,
#define TEST_MUG_ASIDE		6		//and if nobody's watching, when they're stood on free ground near by at once.  It's STAND_FURTHEST, across and along.
#define TEST_THEFTS			12		//From shops, as many as there's time for in a day,
#define TEST_THEFTS_LEAST	8		//and at least so many,
#define TEST_THEFT_DAYS		3		//in each of so many: in one it may be that nobody keeps what they took.
#define TEST_THEFT_WAIT		150		//Minutes until one's over.
#define TEST_BURGLARIES		10
#define TEST_BURGLE_WAIT	240		//Minutes until one's over.


//What came of them.
struct STestMuggings
{
	int32	iBegun;
	int32	iRobbed;
	int32	iStopped;	//Who stood still for it,
	int32	iMoved;		//and were put down somewhere else.
	int32	iWrong;		//Whoever oughtn't to be robbed, or to rob.
};


//What came of what was taken from shops.
struct STestThefts
{
	int32	iBegun;
	int32	iTaken;
	int32	iChased;
	int32	iKept;		//At home, though it's still the shop's.
	int32	iWrong;		//Whoever oughtn't to do it, or a shop that's shut.
};


//What came of what was done in homes and shops with nobody in.
struct STestBurglaries
{
	int32	iBegun;
	int32	iWith;		//Somebody on the look-out,
	int32	iLooked;	//who was there for it.
	int32	iIn;
	int32	iTaken;
	int32	iKnocked;	//Though they'd got it open.
	int32	iWrong;
};


//////////////////////////////////////////////////////////////////////////
//
// Where somebody is, walking or not.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetCellOf(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCityWalkers*	pcWalkers;

	pcWalkers = pcPeople->GetWalkers();
	return GetPlaceCell(pcWalkers->IsWalking(uiWho) ? pcWalkers->GetPlace(uiWho) : pcPeople->GetPlace(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// One, from when the city finds the two of them until it's over.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static bool PassMugging(Ptr<CCitySimulation> pSimulation, bool bWatched, STestMuggings* psSeen)
{
	CCityBehaviour*	pcPeople;
	SCrime			sCrime;
	SInt32Vec2		sBefore;
	SInt32Vec2		sNow;
	int32			iMinute;
	bool			bStood;
	bool			bStands;

	pcPeople = pSimulation->GetBehaviour();
	sCrime.Init(CRM_Mugging);
	for (iMinute = 0; (iMinute < TEST_MUG_TRIES) && !pcPeople->GetCrimes()->Find(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	psSeen->iWrong += (pcPeople->GetCrimes()->MayBeRobbed(sCrime.uiAgainst) && (pcPeople->GetCreature(sCrime.uiAgainst)->uiAge >= CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += ((pcPeople->GetCrimes()->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += (pcPeople->GetPerson(sCrime.uiWho)->uiHousehold != pcPeople->GetPerson(sCrime.uiAgainst)->uiHousehold) ? 0 : 1;
	pcPeople->GetCrimes()->Begin(&sCrime);
	psSeen->iBegun++;
	bStood = false;
	sBefore = GetCellOf(pcPeople, sCrime.uiAgainst);
	for (iMinute = 0; (iMinute < TEST_MUG_WAIT) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL); iMinute++)
	{
		pcPeople->SetShown(bWatched ? sBefore : SInt32Vec2(0, 0), bWatched ? TEST_MUG_SEEN : 0);
		TickMinutes(&pSimulation, 1);
		sNow = GetCellOf(pcPeople, sCrime.uiAgainst);
		bStands = (pcPeople->GetTaskOf(sCrime.uiAgainst) == PTA_HandOver) && (pcPeople->GetSteps()->Get(sCrime.uiAgainst)->uiStep == 0);
		if (bStands && !bStood)
		{
			psSeen->iStopped++;
			psSeen->iMoved += (GetCellsApart(sBefore, sNow) > (bWatched ? TEST_MUG_MOVED : TEST_MUG_ASIDE)) ? 1 : 0;
		}
		bStood = bStands;
		sBefore = sNow;
	}
	psSeen->iRobbed += pcPeople->GetCrimes()->IsRobbedLately(sCrime.uiAgainst) ? 1 : 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Many of those that are begun come off, whether or not anybody's watching, and whoever stands still for one does it where they were stopped.
//
//////////////////////////////////////////////////////////////////////////
static void TestMuggings(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	STestMuggings			sSeen;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60, (size)TEST_CRIME_PEOPLE, (size)0, TEST_CRIME_THREADS);
	memset(&sSeen, 0, sizeof(STestMuggings));
	for (i = 0; i < TEST_MUGGINGS; i++)
	{
		AssertTrue(PassMugging(pSimulation, (i & 1) != 0, &sSeen));
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " muggings ", IntToString(sSeen.iRobbed), " came to something, and ", IntToString(sSeen.iStopped), " stood still for it, ", IntToString(sSeen.iMoved), " of them elsewhere", NULL);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iMoved);
	AssertTrue(sSeen.iStopped > 0);
	AssertTrue(sSeen.iRobbed * 3 > sSeen.iBegun);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody has of a shop's, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FindTakenFrom(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiShop)
{
	SStolenThing*	psStolen;
	size			ui;

	for (ui = 0; ui < pcPeople->GetStealing()->Num(); ui++)
	{
		psStolen = pcPeople->GetStealing()->Get(ui);
		if ((psStolen->uiBy == uiWho) && (psStolen->uiShop == uiShop))
		{
			return psStolen->uiItem;
		}
	}
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One, from when the city finds who and where until it's over.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static bool PassShopTheft(Ptr<CCitySimulation> pSimulation, bool bWatched, STestThefts* psSeen)
{
	CCityBehaviour*	pcPeople;
	SCrime			sCrime;
	uint32			uiItem;
	int32			iMinute;
	bool			bGuard;
	bool			bTook;
	bool			bChased;

	pcPeople = pSimulation->GetBehaviour();
	sCrime.Init(CRM_ShopTheft);
	for (iMinute = 0; (iMinute < TEST_MUG_TRIES) && !pcPeople->GetCrimes()->Find(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	psSeen->iWrong += ((pcPeople->GetCrimes()->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += (pcPeople->FindKeeper(&sCrime, &bGuard) != BEHAVIOUR_NONE) ? 0 : 1;
	pcPeople->GetCrimes()->Begin(&sCrime);
	psSeen->iBegun++;
	bTook = false;
	bChased = false;
	for (iMinute = 0; (iMinute < TEST_THEFT_WAIT) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL); iMinute++)
	{
		pcPeople->SetShown(bWatched ? GetCellOf(pcPeople, sCrime.uiWho) : SInt32Vec2(0, 0), bWatched ? TEST_MUG_SEEN : 0);
		TickMinutes(&pSimulation, 1);
		bChased = bChased || pcPeople->GetStealing()->IsRunAfter(sCrime.uiWho);
		bTook = bTook || bChased || (FindTakenFrom(pcPeople, sCrime.uiWho, sCrime.uiWhat) != ITEM_NONE) || (pcPeople->GetItems()->FindCarried(sCrime.uiWho, PIT_Bag) != ITEM_NONE);
	}
	psSeen->iTaken += bTook ? 1 : 0;
	psSeen->iChased += bChased ? 1 : 0;
	uiItem = FindTakenFrom(pcPeople, sCrime.uiWho, sCrime.uiWhat);
	if (uiItem != ITEM_NONE)
	{
		psSeen->iKept++;
		AssertInt(THD_Stolen, pcPeople->GetBelongings()->GetHeldHow(uiItem));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In a few towns that began at different times about half or more come away with something from a shop that's open, and some are run after.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopThefts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	STestThefts				sSeen;
	int32					iDay;
	int32					i;

	memset(&sSeen, 0, sizeof(STestThefts));
	for (iDay = 0; iDay < TEST_THEFT_DAYS; iDay++)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60 + iDay * 15), (size)TEST_CRIME_PEOPLE, (size)0, TEST_CRIME_THREADS);
		for (i = 0; (i < TEST_THEFTS) && PassShopTheft(pSimulation, (i & 1) != 0, &sSeen); i++)
		{
		}
		pSimulation = NULL;
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " in shops ", IntToString(sSeen.iTaken), " came away with something, ", IntToString(sSeen.iKept), " have it still, and ", IntToString(sSeen.iChased), " were run after", NULL);
	AssertTrue(sSeen.iBegun >= TEST_THEFTS_LEAST * TEST_THEFT_DAYS);
	AssertInt(0, sSeen.iWrong);
	AssertTrue(sSeen.iTaken * 5 > sSeen.iBegun * 2);
	AssertTrue(sSeen.iKept > 0);
	AssertTrue((sSeen.iChased > 0) && (sSeen.iChased < sSeen.iTaken));
}


//////////////////////////////////////////////////////////////////////////
//
// How much whoever it was has of what isn't theirs.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountStolenBy(CCityBehaviour* pcPeople, uint16 uiWho)
{
	size	ui;
	int32	iStolen;

	iStolen = 0;
	for (ui = 0; ui < pcPeople->GetStealing()->Num(); ui++)
	{
		iStolen += (pcPeople->GetStealing()->Get(ui)->uiBy == uiWho) ? 1 : 0;
	}
	return iStolen;
}


//////////////////////////////////////////////////////////////////////////
//
// One, from when the city finds the home and who until it's over.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static bool PassBurglary(Ptr<CCitySimulation> pSimulation, bool bWatched, STestBurglaries* psSeen)
{
	CCityBehaviour*	pcPeople;
	SCrime			sCrime;
	SCrime*			psCrime;
	uint16			uiUnit;
	int32			iMinute;
	int32			iBefore;
	bool			bIn;
	bool			bLooked;

	pcPeople = pSimulation->GetBehaviour();
	sCrime.Init(CRM_Burglary);
	for (iMinute = 0; (iMinute < TEST_MUG_TRIES) && !pcPeople->GetCrimes()->Find(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiUnit = pSimulation->GetHomes()->GetArea(sCrime.uiWhat)->uiHome;
	psSeen->iWrong += ((pcPeople->GetCrimes()->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += ((sCrime.uiWith != sCrime.uiWho) && (sCrime.uiAgainst != sCrime.uiWho)) ? 0 : 1;
	psSeen->iWrong += ((sCrime.uiAgainst == BEHAVIOUR_NONE) || pcPeople->GetBurglaries()->IsEverybodyOut(pcPeople->GetPerson(sCrime.uiAgainst)->uiHousehold)) ? 0 : 1;
	iBefore = CountStolenBy(pcPeople, sCrime.uiWho);
	pcPeople->GetCrimes()->Begin(&sCrime);
	psSeen->iBegun++;
	psSeen->iWith += (sCrime.uiWith != BEHAVIOUR_NONE) ? 1 : 0;
	bIn = false;
	bLooked = false;
	for (iMinute = 0; (iMinute < TEST_BURGLE_WAIT) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL); iMinute++)
	{
		pcPeople->SetShown(bWatched ? GetCellOf(pcPeople, sCrime.uiWho) : SInt32Vec2(0, 0), bWatched ? TEST_MUG_SEEN : 0);
		TickMinutes(&pSimulation, 1);
		psCrime = pcPeople->GetCrimes()->FindBy(sCrime.uiWho);
		if ((psCrime == NULL) || (psCrime->uiState != CRS_At))
		{
			continue;
		}
		bIn = true;
		bLooked = bLooked || pcPeople->GetBurglaries()->IsLookingOut(psCrime);
		psSeen->iWrong += pcPeople->GetDoors()->KnowsCode(sCrime.uiWho, uiUnit) ? 0 : 1;
		psSeen->iKnocked += (pcPeople->GetWalkers()->IsWalking(sCrime.uiWho) && (pcPeople->GetWalkers()->Get(sCrime.uiWho)->uiKnocked > 0)) ? 1 : 0;
	}
	psSeen->iIn += bIn ? 1 : 0;
	psSeen->iLooked += bLooked ? 1 : 0;
	psSeen->iTaken += (CountStolenBy(pcPeople, sCrime.uiWho) > iBefore) ? 1 : 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Most get in where nobody's at home and don't knock, some have somebody who's there on the look-out, and somebody finds out about it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBurglaries(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestBurglaries			sSeen;
	size					ui;
	int32					i;
	int32					iFound;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60 + 30, (size)TEST_CRIME_PEOPLE, (size)0, TEST_CRIME_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	memset(&sSeen, 0, sizeof(STestBurglaries));
	for (i = 0; (i < TEST_BURGLARIES) && PassBurglary(pSimulation, (i & 1) != 0, &sSeen); i++)
	{
	}
	TickMinutes(&pSimulation, 8 * 60);
	iFound = 0;
	for (ui = 0; ui < pcPeople->GetCrimes()->NumRobbed(); ui++)
	{
		iFound += ((pcPeople->GetCrimes()->GetRobbed(ui)->uiKind == CRM_Burglary) && (pcPeople->GetCrimes()->GetRobbed(ui)->uiHow == WI_None)) ? 1 : 0;
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " burglaries ", IntToString(sSeen.iIn), " got in and ", IntToString(sSeen.iTaken), " took something, ", IntToString(sSeen.iLooked), " of ", IntToString(sSeen.iWith), " had the look-out there, and ", IntToString(iFound), " people know they were burgled", NULL);
	AssertInt(TEST_BURGLARIES, sSeen.iBegun);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iKnocked);
	AssertTrue(sSeen.iIn * 3 > sSeen.iBegun);	//More than half do in a whole city, but this is only a few.
	AssertTrue(sSeen.iTaken > 0);
	AssertTrue(sSeen.iLooked > 0);
	AssertTrue(iFound > 0);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCrimes(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 17, TEST_CRIME_TOWN, TEST_CRIME_TOWN);
	TestMuggings(&cCity);
	TestShopThefts(&cCity);
	TestBurglaries(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
