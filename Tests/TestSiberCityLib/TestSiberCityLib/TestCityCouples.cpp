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
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/PersonCard.h"
#include "TestLib/Assert.h"


#define COUPLES_PEOPLE		1200
#define COUPLES_FROM		(4 * 60)
#define COUPLES_DAYS		10
#define COUPLES_MADE		20		//Of each kind that's begun here.
#define COUPLES_WEEK		7
#define COUPLES_NEAR		120		//Minutes, from either's home to the other's and to the other's work.


struct SFollowed
{
	uint16	uiWho;
	uint16	uiOther;
	bool	bParts;
};


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown who lives alone in a home with so many beds, is single and owes nothing.  A visitor has none.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAlone(CCityBehaviour* pcPeople, uint16 uiWho, bool bForTwo)
{
	SHousehold*	psHousehold;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if ((psHousehold->uiDwelling == BEHAVIOUR_NONE) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (psHousehold->uiPeople != 1) || (psHousehold->uiWeeksOwed != 0) || (pcPeople->GetCouples()->GetPartner(uiWho) != BEHAVIOUR_NONE) || (pcPeople->GetCouples()->FindMove(uiWho) != NULL) || pcPeople->IsLetByBed(psHousehold->uiDwelling))
	{
		return false;
	}
	return (pcPeople->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiBeds >= 2) == bForTwo;
}


//////////////////////////////////////////////////////////////////////////
//
// Near enough to have met, and for the one who moves to go on working where they do.
//
//////////////////////////////////////////////////////////////////////////
static bool LivesNear(CCityBehaviour* pcPeople, uint16 uiHost, uint16 uiGuest)
{
	SPlace	sHome;
	uint16	uiPost;

	sHome = pcPeople->GetCreature(uiHost)->sHome;
	uiPost = pcPeople->GetPerson(uiGuest)->uiPost;
	return (pcPeople->GetDistance(uiGuest, pcPeople->GetCreature(uiGuest)->sHome, sHome) <= COUPLES_NEAR) && ((uiPost == BEHAVIOUR_NONE) || (pcPeople->GetDistance(uiGuest, sHome, pcPeople->GetWork()->Get(uiPost)->sPlace) <= COUPLES_NEAR));
}


//////////////////////////////////////////////////////////////////////////
//
// Two who live alone, one of them with room for the other, have gone out for a week.  Others who live together have had enough.
//
//////////////////////////////////////////////////////////////////////////
static void BeginCouples(CCityBehaviour* pcPeople, CArrayTemplate<SFollowed>* pasFollowed)
{
	SFollowed	sFollowed;
	SCouple*	psCouple;
	uint16		uiHost;
	uint16		uiGuest;
	size		ui;

	for (ui = 0; (ui < pcPeople->GetCouples()->Num()) && (pasFollowed->NumElements() < COUPLES_MADE); ui++)
	{
		psCouple = pcPeople->GetCouples()->Get(ui);
		if (pcPeople->GetHouseholdOf(psCouple->uiWho)->uiWeeksOwed != 0)
		{
			continue;
		}
		psCouple->uiLow = COUPLES_WEEK - 1;
		pcPeople->GetTies()->Change(psCouple->uiWho, psCouple->uiOther, -100, CTR_Quarrel, 0);
		pcPeople->GetTies()->Change(psCouple->uiOther, psCouple->uiWho, -60, CTR_Quarrel, 0);
		sFollowed.uiWho = psCouple->uiWho;
		sFollowed.uiOther = psCouple->uiOther;
		sFollowed.bParts = true;
		pasFollowed->Add(&sFollowed);
	}
	for (uiHost = 0; (uiHost < pcPeople->NumWhos()) && (pasFollowed->NumElements() < 2 * COUPLES_MADE); uiHost++)
	{
		if (!IsAlone(pcPeople, uiHost, true))
		{
			continue;
		}
		for (uiGuest = 0; (uiGuest < pcPeople->NumWhos()) && (!IsAlone(pcPeople, uiGuest, false) || !pcPeople->MayPair(uiHost, uiGuest) || !LivesNear(pcPeople, uiHost, uiGuest)); uiGuest++)
		{
		}
		if (uiGuest == pcPeople->NumWhos())
		{
			continue;
		}
		pcPeople->GetTies()->Add(uiHost, uiGuest, CTI_Partner, 95, CTR_TimeTogether, 0);
		pcPeople->GetTies()->Add(uiGuest, uiHost, CTI_Partner, 95, CTR_TimeTogether, 0);
		pcPeople->GetCouples()->Add(uiHost, uiGuest, CU_GoingOut);
		pcPeople->GetCouples()->Find(uiHost)->uiSince = (uint16)(pcPeople->GetDay() - COUPLES_WEEK);
		sFollowed.uiWho = uiHost;
		sFollowed.uiOther = uiGuest;
		sFollowed.bParts = false;
		pasFollowed->Add(&sFollowed);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who's alive is in one household, which has a home with room for them, and nobody has another's bed.  No child's without somebody grown.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CHouseholds*			pcHouseholds;
	SHousehold*				psHousehold;
	SHomeArea*				psArea;
	uint32					uiBed;
	uint16					ui;
	uint16					uiWho;
	uint16					uiOther;
	uint16					uiPeople;
	int32					iPeople;
	int32					iWrong;
	bool					bGrown;
	bool					bVisitor;

	pcPeople = pcSimulation->GetBehaviour();
	pcHouseholds = pcPeople->GetHouseholds();
	iWrong = 0;
	iPeople = 0;
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = pcHouseholds->Get(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			bVisitor = (psHousehold->uiPeople == 1) && (pcPeople->GetVisitors()->Find(psHousehold->uiFirst) != NULL);
			iWrong += (!bVisitor && ((psHousehold->uiPeople != 0) || (psHousehold->iMoney != 0))) ? 1 : 0;
			iPeople += bVisitor ? 1 : 0;
			continue;
		}
		psArea = pcSimulation->GetHomes()->GetArea(psHousehold->uiDwelling);
		uiPeople = 0;
		bGrown = false;
		for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcHouseholds->GetNext(uiWho))
		{
			uiPeople++;
			bGrown = bGrown || (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown);
			uiBed = pcPeople->GetBed(uiWho);
			iWrong += ((pcPeople->GetPerson(uiWho)->uiHousehold != ui) || (pcPeople->GetCreature(uiWho)->uiHome != psHousehold->uiDwelling)) ? 1 : 0;
			iWrong += ((uiBed == HOME_SPOTS_NONE) || (uiBed < psArea->uiFirstSpot) || (uiBed >= psArea->uiFirstSpot + psArea->uiSpots)) ? 1 : 0;
			for (uiOther = psHousehold->uiFirst; uiOther != uiWho; uiOther = pcHouseholds->GetNext(uiOther))
			{
				iWrong += (pcPeople->GetBed(uiOther) == uiBed) ? 1 : 0;
			}
		}
		iPeople += uiPeople;
		iWrong += (!bGrown || (uiPeople != psHousehold->uiPeople) || (uiPeople > psArea->uiBeds + psArea->uiCots) || (pcHouseholds->GetDwelling(psHousehold->uiDwelling)->uiHousehold != ui)) ? 1 : 0;
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iPeople += (pcPeople->IsDead(uiWho) || pcPeople->IsGone(uiWho) || (pcPeople->GetCreature(uiWho)->uiLife == CLF_Leaving)) ? 1 : 0;	//A child with nobody left leaves by train.
	}
	return iWrong + ((iPeople != (int32)pcPeople->NumWhos()) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether clicking on them says that they're moving.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSaidToMove(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CPersonCard	cCard;
	bool		bSaid;

	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	bSaid = cCard.cPartner.szText.StartsWith("Moving in with ") || cCard.cPartner.szText.Equals("Moving out");
	cCard.Kill();
	return bSaid;
}


//////////////////////////////////////////////////////////////////////////
//
// Over ten days those who've gone out move in together, and those who've had enough part and live in different homes.  They walk
// there with a bag, clicking on them says so, and everyone keeps their name.
//
//////////////////////////////////////////////////////////////////////////
static void TestCouplesMove(CCitySimulation* pcSimulation)
{
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SFollowed>	asFollowed;
	SFollowed*					psFollowed;
	SDoing*						psDoing;
	CChars						szName;
	CChars						aszNames[2 * COUPLES_MADE];
	uint32						auiGiven[2 * COUPLES_MADE];		//Whoever dies has their number taken by a newcomer, who has another.
	int32						iWrong;
	int32						iWalked;
	int32						iNoBag;
	int32						iSaid;
	int32						iTogether;
	int32						iApart;
	int32						iBedApart;
	int32						iRenamed;
	int32						iNew;
	int32						iMade;
	int32						iMinute;
	int32						i;
	uint16						uiWho;
	size						ui;

	pcPeople = pcSimulation->GetBehaviour();
	asFollowed.Init();
	BeginCouples(pcPeople, &asFollowed);
	iMade = 0;
	for (ui = 0; ui < asFollowed.NumElements(); ui++)
	{
		iMade += asFollowed.Get(ui)->bParts ? 0 : 1;
		aszNames[ui].Init();
		AppendPersonName(&aszNames[ui], pcPeople, asFollowed.Get(ui)->uiOther);
		auiGiven[ui] = pcPeople->GetEstate()->GetGiven(asFollowed.Get(ui)->uiOther);
	}
	AssertInt(COUPLES_MADE, (int32)asFollowed.NumElements() - iMade);
	AssertTrue(iMade > COUPLES_MADE / 2);

	iWrong = 0;
	iWalked = 0;
	iNoBag = 0;
	iSaid = 0;
	for (iMinute = 1; iMinute <= COUPLES_DAYS * MINUTES_IN_DAY; iMinute++)
	{
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pcSimulation->Tick();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			if (!pcPeople->GetSteps()->IsFree(uiWho) && (psDoing->sWant.uiTask == PTA_MoveHome) && (psDoing->uiStep == 3))
			{
				iWalked++;
				iNoBag += (pcPeople->GetItems()->FindCarried(uiWho, PIT_Bag) == ITEM_NONE) ? 1 : 0;
				iSaid += IsSaidToMove(pcPeople, uiWho) ? 1 : 0;
			}
		}
		iWrong += (iMinute % (MINUTES_IN_DAY / 4) == 0) ? CountWrong(pcSimulation) : 0;
	}

	iTogether = 0;
	iApart = 0;
	iBedApart = 0;
	iRenamed = 0;
	iNew = 0;
	for (ui = 0; ui < asFollowed.NumElements(); ui++)
	{
		psFollowed = asFollowed.Get(ui);
		szName.Init();
		AppendPersonName(&szName, pcPeople, psFollowed->uiOther);
		iRenamed += ((pcPeople->GetEstate()->GetGiven(psFollowed->uiOther) != auiGiven[ui]) || szName.Equals(aszNames[ui].Text())) ? 0 : 1;
		iNew += (pcPeople->GetEstate()->GetGiven(psFollowed->uiOther) != auiGiven[ui]) ? 1 : 0;
		szName.Kill();
		aszNames[ui].Kill();
		if (pcPeople->GetPerson(psFollowed->uiWho)->uiHousehold != pcPeople->GetPerson(psFollowed->uiOther)->uiHousehold)
		{
			iApart += psFollowed->bParts ? 1 : 0;
		}
		else if (!psFollowed->bParts && (pcPeople->GetBed(psFollowed->uiWho) != HOME_SPOTS_NONE) && (pcPeople->GetBed(psFollowed->uiOther) != HOME_SPOTS_NONE))		//Or they've left the city since.
		{
			iTogether++;
			iBedApart += (pcSimulation->GetHomes()->GetSpot(pcPeople->GetBed(psFollowed->uiWho))->uiProp != pcSimulation->GetHomes()->GetSpot(pcPeople->GetBed(psFollowed->uiOther))->uiProp) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iTogether), " of ", IntToString(iMade), " couples live together and ", IntToString(iApart), " of ", IntToString(COUPLES_MADE), " that parted don't.  They walked there for ",
		IntToString(iWalked), " minutes, ", IntToString(iNoBag), " of them without a bag", NULL);
	gcLogger.Info2(IntToString(iWrong), " times something was wrong with a home or a bed, ", IntToString(iBedApart), " couples sleep apart, and ", IntToString(iRenamed), " people have another name; ", IntToString(iNew), " died, and a newcomer has their number", NULL);
	AssertInt(0, iWrong);
	AssertInt(0, iNoBag);
	AssertInt(0, iRenamed);
	AssertInt(0, iBedApart);
	AssertInt(iWalked, iSaid);
	AssertTrue(iWalked > 100);
	AssertTrue(iTogether * 3 >= iMade * 2);		//Whoever owes rent waits until it's paid.
	AssertTrue(iApart * 4 > COUPLES_MADE * 3);
	asFollowed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHomesApart(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiOther) { return pcPeople->GetDistance(uiWho, pcPeople->GetCreature(uiWho)->sHome, pcPeople->GetCreature(uiOther)->sHome); }


//////////////////////////////////////////////////////////////////////////
//
// Most friends live near each other, and some don't: they're under two thirds as far apart as any two people are.
//
//////////////////////////////////////////////////////////////////////////
static void TestFriendsLiveNear(CCityBehaviour* pcPeople)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint16			uiAnybody;
	uint8			ui;
	int32			iFriends;
	int32			iApart;
	int32			iFar;
	int32			iAnyApart;

	iFriends = 0;
	iApart = 0;
	iFar = 0;
	iAnyApart = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		for (ui = 0; ui < TIES_EACH; ui++)
		{
			psTie = pcPeople->GetTies()->Get(uiWho, ui);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiKind != PTI_Friend))
			{
				continue;
			}
			uiAnybody = (uint16)((uiWho * 7 + ui * 331 + 97) % pcPeople->NumWhos());
			iFriends++;
			iApart += GetHomesApart(pcPeople, uiWho, psTie->uiWho);
			iFar += (GetHomesApart(pcPeople, uiWho, psTie->uiWho) > COUPLES_NEAR) ? 1 : 0;
			iAnyApart += GetHomesApart(pcPeople, uiWho, uiAnybody);
		}
	}
	AssertTrue(iFriends > 300);
	AssertTrue(iFar > 10);
	AssertTrue(iApart * 3 < iAnyApart * 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCouples(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 1, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, COUPLES_FROM, COUPLES_PEOPLE);
	TestFriendsLiveNear(pSimulation->GetBehaviour());
	TestCouplesMove(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}

