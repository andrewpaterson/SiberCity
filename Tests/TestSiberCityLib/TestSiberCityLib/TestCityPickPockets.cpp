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
#include "SiberCityLib/CityRides.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_PICK_TOWN		256
#define TEST_PICK_PEOPLE	3000
#define TEST_PICK_THREADS	4
#define TEST_PICK_TRIES		300		//Minutes in which somebody's found for one of them.
#define TEST_PICK_WAIT		60		//Minutes until it's over.
#define TEST_PICK_SEEN		12		//Game cells around that are watched.
#define TEST_PICKS			24
#define TEST_PICK_ANOTHER	10		//Minutes from one until the next is looked for.
#define TEST_PICK_FAR		5		//Game cells that anybody walks in the minutes that are near enough (TIE_NEARBY).
#define TEST_SLIPS			12
#define TEST_SLIP_TRIES		240		//Minutes in which so many are found aboard or on a platform.
#define TEST_SLIP_MOST		45		//Minutes until they're off and down from the platform, however far apart the stops are.


//Somebody who was seen at it.
struct STestSlip
{
	uint16	uiWho;
	int32	iMinutes;	//Since then.
	bool	bPlatform;
	bool	bOff;
};


//What came of pockets that were picked.
struct STestPicks
{
	int32	iBegun;
	int32	iThere;		//By somebody who was beside them already,
	int32	iTaken;		//and those that lost something.
	int32	iNoticed;	//At once.
	int32	iWeapons;	//Taken.
	int32	iWrong;		//Whoever oughtn't to be robbed, or to rob,
	int32	iFar;		//or the two too far apart for it, by where the city has them.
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
// How many weapons somebody has stolen.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWeaponsStolen(CCityBehaviour* pcPeople, uint16 uiBy)
{
	SStolenThing*	psStolen;
	SThingTerms		sTerms;
	size			ui;
	int32			iWeapons;

	iWeapons = 0;
	for (ui = 0; ui < pcPeople->GetStealing()->Num(); ui++)
	{
		psStolen = pcPeople->GetStealing()->Get(ui);
		iWeapons += ((psStolen->uiBy == uiBy) && pcPeople->GetBelongings()->GetTerms(pcPeople->GetItems()->GetState(psStolen->uiItem), &sTerms) && (sTerms.uiWeapon != WE_None)) ? 1 : 0;
	}
	return iWeapons;
}


//////////////////////////////////////////////////////////////////////////
//
// One, from when the city finds the two of them until it's over.  The two who are beside each other already are left at that, as it's for
// CPersonWorld to do.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static bool PassPickPocket(Ptr<CCitySimulation> pSimulation, bool bWatched, STestPicks* psSeen)
{
	CCityBehaviour*	pcPeople;
	SCrime			sCrime;
	int32			iMinute;
	int32			iTick;
	int32			iWeapons;
	bool			bRobbed;

	pcPeople = pSimulation->GetBehaviour();
	sCrime.Init(CRM_PickPocket);
	for (iMinute = 0; (iMinute < TEST_PICK_TRIES) && !pcPeople->GetCrimes()->Find(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	psSeen->iBegun++;
	psSeen->iWrong += (pcPeople->GetCrimes()->MayBeRobbed(sCrime.uiAgainst) && (pcPeople->GetCreature(sCrime.uiAgainst)->uiAge >= CAG_Grown) && !pcPeople->GetChildren()->HasAlong(sCrime.uiAgainst)) ? 0 : 1;
	psSeen->iWrong += ((pcPeople->GetCrimes()->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += (pcPeople->GetPerson(sCrime.uiWho)->uiHousehold != pcPeople->GetPerson(sCrime.uiAgainst)->uiHousehold) ? 0 : 1;
	if (sCrime.uiState == CRS_At)
	{
		psSeen->iThere++;
		psSeen->iWrong += (pcPeople->GetWalkers()->GetRiding()->IsOnRide(pcPeople->GetWalkers()->Get(sCrime.uiWho)) && pcPeople->GetWalkers()->GetRiding()->IsOnRide(pcPeople->GetWalkers()->Get(sCrime.uiAgainst))) ? 0 : 1;
		return true;
	}
	psSeen->iWrong += (pcPeople->GetCrimes()->GetPickPlace(sCrime.uiAgainst) < PK_Aboard) ? 0 : 1;
	iWeapons = CountWeaponsStolen(pcPeople, sCrime.uiWho);
	pcPeople->GetCrimes()->Begin(&sCrime);
	bRobbed = false;
	for (iTick = 0; (iTick < TEST_PICK_WAIT * TICKS_IN_MINUTE) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL); iTick++)
	{
		pcPeople->SetShown(bWatched ? GetCellOf(pcPeople, sCrime.uiAgainst) : SInt32Vec2(0, 0), bWatched ? TEST_PICK_SEEN : 0);
		pSimulation->Tick();
		if (!bRobbed && pcPeople->GetCrimes()->IsRobbedLately(sCrime.uiAgainst))
		{
			bRobbed = true;
			psSeen->iNoticed += pcPeople->GetCrimes()->FeelsUnsafe(sCrime.uiAgainst) ? 1 : 0;
			psSeen->iFar += (GetCellsApart(GetPlaceCell(pcPeople->GetPlace(sCrime.uiWho)), GetPlaceCell(pcPeople->GetPlace(sCrime.uiAgainst))) <= TEST_PICK_FAR) ? 0 : 1;
		}
	}
	psSeen->iTaken += bRobbed ? 1 : 0;
	psSeen->iWeapons += CountWeaponsStolen(pcPeople, sCrime.uiWho) - iWeapons;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Most of those that are begun come off, whether or not anybody's watching.  It's where there are others about, and nobody with a child along
// is robbed.
//
//////////////////////////////////////////////////////////////////////////
static void TestPickPockets(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	STestPicks				sSeen;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60, (size)TEST_PICK_PEOPLE, (size)0, TEST_PICK_THREADS);
	memset(&sSeen, 0, sizeof(STestPicks));
	for (i = 0; i < TEST_PICKS; i++)
	{
		AssertTrue(PassPickPocket(pSimulation, (i & 1) != 0, &sSeen));
		TickMinutes(&pSimulation, TEST_PICK_ANOTHER);
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " pickpockets ", IntToString(sSeen.iThere), " were there already and ", IntToString(sSeen.iTaken), " others had something, ", IntToString(sSeen.iNoticed), " of them noticed", NULL);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iFar);
	AssertInt(0, sSeen.iWeapons);
	AssertTrue(sSeen.iTaken * 2 > sSeen.iBegun - sSeen.iThere);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody by themselves who's waiting on a platform or riding and hasn't slipped away yet, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindRider(CCityBehaviour* pcPeople, bool bPlatform, CArrayTemplate<STestSlip>* pasSlips)
{
	CCityWalkers*	pcWalkers;
	uint16			uiWho;
	size			ui;
	size			uiSlip;
	bool			bSlipped;

	pcWalkers = pcPeople->GetWalkers();
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		uiWho = pcWalkers->GetWalking(ui);
		bSlipped = false;
		for (uiSlip = 0; uiSlip < pasSlips->NumElements(); uiSlip++)
		{
			bSlipped = bSlipped || (pasSlips->Get(uiSlip)->uiWho == uiWho);
		}
		if (!bSlipped && (bPlatform ? pcWalkers->GetRiding()->IsWaitingUp(uiWho) : pcWalkers->GetRiding()->IsRiding(uiWho)) && !pcWalkers->GetCompany()->IsBeside(uiWho) && !pcPeople->GetChildren()->HasAlong(uiWho))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's seen at it aboard is off at the next stop, or down from a platform, and rides no further.  Whoever saw them was there with them, and nobody's near a
// rider but those who ride with them.
//
//////////////////////////////////////////////////////////////////////////
static void TestSlippingAway(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCityWalkers*				pcWalkers;
	CArrayTemplate<STestSlip>	asSlips;
	STestSlip					sSlip;
	STestSlip*					psSlip;
	uint16						uiSaw;
	size						ui;
	int32						iMinute;
	int32						iLeft;
	int32						iPlatforms;
	int32						iSeen;
	int32						iWrong;
	int32						iRodeOn;
	uint16						uiOther;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	asSlips.Init();
	iPlatforms = 0;
	iLeft = 0;
	iSeen = 0;
	iWrong = 0;
	iRodeOn = 0;
	for (iMinute = 0; (iMinute < TEST_SLIP_TRIES) && ((asSlips.NumElements() < TEST_SLIPS) || (iLeft > 0)); iMinute++)
	{
		sSlip.bPlatform = iPlatforms < TEST_SLIPS / 2;
		sSlip.uiWho = (asSlips.NumElements() < TEST_SLIPS) ? FindRider(pcPeople, sSlip.bPlatform, &asSlips) : (uint16)BEHAVIOUR_NONE;
		if (sSlip.uiWho != BEHAVIOUR_NONE)
		{
			sSlip.iMinutes = 0;
			sSlip.bOff = false;
			asSlips.Add(&sSlip);
			iPlatforms += sSlip.bPlatform ? 1 : 0;
			uiSaw = pcPeople->GetCases()->FindWitness(sSlip.uiWho, BEHAVIOUR_NONE);
			iSeen += (uiSaw != BEHAVIOUR_NONE) ? 1 : 0;
			iWrong += ((uiSaw == sSlip.uiWho) || ((uiSaw != BEHAVIOUR_NONE) && !pcWalkers->GetRiding()->IsOnRide(pcWalkers->Get(uiSaw)))) ? 1 : 0;
			for (uiOther = 0; uiOther < pcPeople->NumWhos(); uiOther++)
			{
				iWrong += ((pcWalkers->GetRiding()->IsRiding(sSlip.uiWho) || pcWalkers->GetRiding()->IsRiding(uiOther)) && pcPeople->IsNearby(sSlip.uiWho, uiOther) && !pcWalkers->GetRiding()->IsRidingWith(sSlip.uiWho, uiOther)) ? 1 : 0;
			}
			pcPeople->GetCrimes()->SlipAway(sSlip.uiWho, BEHAVIOUR_NONE);
		}
		TickMinutes(&pSimulation, 1);
		iLeft = 0;
		for (ui = 0; ui < asSlips.NumElements(); ui++)
		{
			psSlip = asSlips.Get(ui);
			if (psSlip->bOff)
			{
				continue;
			}
			psSlip->iMinutes++;
			psSlip->bOff = !pcWalkers->IsWalking(psSlip->uiWho) || !pcWalkers->GetRiding()->IsOnRide(pcWalkers->Get(psSlip->uiWho)) || (psSlip->iMinutes >= TEST_SLIP_MOST);
			iRodeOn += ((psSlip->iMinutes >= TEST_SLIP_MOST) || (psSlip->bPlatform && pcWalkers->GetRiding()->IsRiding(psSlip->uiWho))) ? 1 : 0;
			iLeft += psSlip->bOff ? 0 : 1;
		}
	}
	gcLogger.Info2(IntToString((int32)asSlips.NumElements()), " slipped away, ", IntToString(iPlatforms), " of them from a platform, somebody was there with ", IntToString(iSeen), " and ", IntToString(iRodeOn), " rode on", NULL);
	AssertInt(0, iWrong);
	AssertInt(0, iRodeOn);
	AssertInt(TEST_SLIPS, (int32)asSlips.NumElements());
	AssertInt(TEST_SLIPS / 2, iPlatforms);
	AssertTrue(iSeen > 0);
	asSlips.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPickPockets(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 17, TEST_PICK_TOWN, TEST_PICK_TOWN);
	TestPickPockets(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 1);		//Nothing goes on rails in a small one.
	TestSlippingAway(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
