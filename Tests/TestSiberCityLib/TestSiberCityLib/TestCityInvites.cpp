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
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define INVITES_PEOPLE		2000
#define INVITES_MINUTES		240
#define INVITES_YOUNGEST	5				//Years old, of whoever's taken out.
#define INVITES_VISIT_FROM	(10 * 60)
#define INVITES_VISIT_UNTIL	(21 * 60)
#define PICNIC_PEOPLE		5000
#define PICNIC_MINUTES		(7 * 60)		//From eleven in the morning.
#define PICNIC_SETTLED		20				//Minutes until whoever's coming has come.


//////////////////////////////////////////////////////////////////////////
//
// From four to eight in the evening some go along with others to eat or drink or watch the television, in the same place.  Friends
// visit each other for a good while and whoever's at home stays with them.  Children play, with each other or with a parent, and
// the youngest are put to bed.
//
//////////////////////////////////////////////////////////////////////////
static void TestAlong(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CStepQueue*				pcSteps;
	SDoing*					psDoing;
	SInvite*				psInvite;
	CArrayTemplate<uint16>	auiTask;	//By person, a minute ago.
	CArrayTemplate<uint16>	auiSince;	//The same: the minutes that they've been at it.
	uint16					uiWho;
	uint16					uiTask;
	uint16					uiThem;
	int32					iMinute;
	int32					iAlong;
	int32					iMeals;
	int32					iElsewhere;
	int32					iYoung;
	int32					iVisits;
	int32					iVisitLong;
	int32					iVisitOver;
	int32					iVisitWrong;
	int32					iHosts;
	int32					iPlaying;
	int32					iParents;
	int32					iPlayWrong;
	bool					bNew;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 16 * 60, INVITES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcSteps = pcPeople->GetSteps();
	InitFilled(&auiTask, pcPeople->NumWhos(), (uint16)BEHAVIOUR_NONE);
	InitFilled(&auiSince, pcPeople->NumWhos(), (uint16)0);
	iAlong = 0;
	iMeals = 0;
	iElsewhere = 0;
	iYoung = 0;
	iVisits = 0;
	iVisitLong = 0;
	iVisitOver = 0;
	iVisitWrong = 0;
	iHosts = 0;
	iPlaying = 0;
	iParents = 0;
	iPlayWrong = 0;
	for (iMinute = 0; iMinute < INVITES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcSteps->Get(uiWho);
			uiTask = psDoing->sWant.uiTask;
			uiThem = psDoing->sWant.sReason.uiWho;
			bNew = uiTask != *auiTask.Get(uiWho);
			if (bNew && (*auiTask.Get(uiWho) == PTA_Visit))
			{
				iVisitOver++;
				iVisitLong += *auiSince.Get(uiWho);
			}
			*auiSince.Get(uiWho) = (uint16)(bNew ? 0 : *auiSince.Get(uiWho) + 1);
			*auiTask.Get(uiWho) = uiTask;
			if (uiTask == BEHAVIOUR_NONE)
			{
				continue;
			}
			psInvite = pcPeople->GetInvites()->Get(uiWho);
			if (bNew && (psInvite->uiTask == uiTask) && (psDoing->sWant.sReason.uiLevel == BL_Tie))
			{
				iAlong++;
				iMeals += (uiTask == PTA_JoinMeal) ? 1 : 0;
				if (psInvite->uiShop != BEHAVIOUR_NONE)
				{
					iElsewhere += (pcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->uiArea == psInvite->uiShop) ? 0 : 1;
					iYoung += (pcPeople->GetYears(uiWho) < INVITES_YOUNGEST) ? 1 : 0;
				}
			}
			if (uiTask == PTA_Visit)
			{
				iVisits += bNew ? 1 : 0;
				iVisitWrong += (bNew && ((pcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || (pcPeople->GetPerson(uiWho)->uiHousehold == pcPeople->GetPerson(uiThem)->uiHousehold) || (pcPeople->GetMinuteOfDay() < INVITES_VISIT_FROM) ||
					(pcPeople->GetMinuteOfDay() > INVITES_VISIT_UNTIL + 1))) ? 1 : 0;
				iHosts += ((psDoing->uiStep == 3) && (pcSteps->Get(uiThem)->sWant.uiTask == PTA_KeepCompany)) ? 1 : 0;
			}
			else if (uiTask == PTA_PlayOnFloor)
			{
				iPlaying++;
				iPlayWrong += (pcPeople->GetCreature(uiWho)->uiAge == CAG_Child) ? 0 : 1;
			}
			else if (uiTask == PTA_PlayWith)
			{
				iPlaying += (psDoing->uiStep == 1) ? 1 : 0;
				iParents += ((psDoing->uiStep == 1) && (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown)) ? 1 : 0;
				iPlayWrong += (pcPeople->GetCreature(uiThem)->uiAge == CAG_Child) ? 0 : 1;
			}
			else if (uiTask == PTA_SeeToBed)
			{
				iPlayWrong += ((pcPeople->GetCreature(uiThem)->uiAge == CAG_Child) && (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown)) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(iAlong), " went along with somebody, ", IntToString(iMeals), " of them to a meal at home, ", IntToString(iElsewhere), " to another place and ", IntToString(iYoung), " too young.  ", IntToString(iVisits), " visits, of ",
		IntToString((iVisitOver == 0) ? 0 : iVisitLong / iVisitOver), " minutes, ", IntToString(iVisitWrong), " that shouldn't be, with ", NULL);
	gcLogger.Info2(IntToString(iHosts), " minutes of whoever's at home staying in for them.  ", IntToString(iPlaying / INVITES_MINUTES), " play at a time, ", IntToString(iParents), " minutes by parents, and ", IntToString(iPlayWrong), " by the wrong ones", NULL);
	AssertTrue(iAlong > 20);
	AssertTrue(iMeals > 5);
	AssertInt(0, iElsewhere);
	AssertInt(0, iYoung);
	AssertTrue(iVisits > 20);
	AssertInt(0, iVisitWrong);
	AssertTrue(iVisitLong > iVisitOver * 25);
	AssertTrue(iHosts > 20);		//It's from 140 to 690 in a day from one city to another.
	AssertTrue(iPlaying > INVITES_MINUTES * 5);
	AssertTrue(iParents > 5);		//It's from 0 to 500 from one city to another.
	AssertInt(0, iPlayWrong);
	auiSince.Kill();
	auiTask.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day some take something to eat to a table in a park and ask others along, who sit at the same one and nobody else does.  Few are left to
// eat by themselves.  Of those who only sit down somewhere some do at a table where somebody sits already.
//
//////////////////////////////////////////////////////////////////////////
static void TestPicnics(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityPicnics*			pcPicnics;
	CCityHomes*				pcHomes;
	SDoing*					psDoing;
	CArrayTemplate<uint16>	auiTask;		//By person, a minute ago.
	CArrayTemplate<uint16>	auiSince;		//The same: the minutes that they've sat there, of whoever has asked others along.
	CArrayTemplate<uint16>	auiGuests;		//The same: how many were there with them at once.
	SPersonShown			sShown;
	uint32					uiSpot;
	uint16					uiGuests;
	uint16					uiWho;
	uint16					uiOther;
	uint16					uiTask;
	int32					iMinute;
	int32					iPicnics;
	int32					aiOf[5];		//Picnics by how many were there.
	int32					iJoined;
	int32					iElsewhere;		//Guests at another table than whoever asked them.
	int32					iStrangers;
	int32					iShown;
	int32					iShownWrong;
	int32					iCompany;
	int32					iBags;
	bool					bNew;
	bool					bSits;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(11 * 60), PICNIC_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcPicnics = pcPeople->GetPicnics();
	pcHomes = pSimulation->GetHomes();
	InitFilled(&auiTask, pcPeople->NumWhos(), (uint16)BEHAVIOUR_NONE);
	InitFilled(&auiSince, pcPeople->NumWhos(), (uint16)0);
	InitFilled(&auiGuests, pcPeople->NumWhos(), (uint16)0);
	memset(aiOf, 0, sizeof(aiOf));
	iPicnics = 0;
	iJoined = 0;
	iElsewhere = 0;
	iStrangers = 0;
	iShown = 0;
	iShownWrong = 0;
	iCompany = 0;
	iBags = 0;
	for (iMinute = 0; iMinute < PICNIC_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			uiTask = psDoing->sWant.uiTask;
			bNew = uiTask != *auiTask.Get(uiWho);
			if (bNew && (*auiTask.Get(uiWho) == PTA_Picnic) && (*auiSince.Get(uiWho) >= PICNIC_SETTLED))
			{
				aiOf[Lesser(*auiGuests.Get(uiWho) + 1, 4)]++;
			}
			*auiTask.Get(uiWho) = uiTask;
			if (bNew)
			{
				*auiSince.Get(uiWho) = 0;
				*auiGuests.Get(uiWho) = 0;
				iPicnics += (uiTask == PTA_Picnic) ? 1 : 0;
				iJoined += (uiTask == PTA_JoinPicnic) ? 1 : 0;
			}
			if (((uiTask != PTA_Picnic) && (uiTask != PTA_JoinPicnic) && (uiTask != PTA_SitOutside)) || (psDoing->sWant.uiOffer == ITEM_NONE))
			{
				continue;
			}
			uiSpot = pcHomes->GetSpotOfOffer(psDoing->sWant.uiOffer);
			bSits = !pcPeople->GetWalkers()->IsWalking(uiWho) && (pcPeople->GetSteps()->GetStep(uiWho)->uiAct == TA_Do);
			if (bSits && pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) && sShown.bOn && !pcPeople->GetTalks()->IsTalking(uiWho))
			{
				iShown++;
				iShownWrong += ((sShown.sPlace.x == pcPeople->GetSpot(uiSpot)->sBody.x) && (sShown.sPlace.y == pcPeople->GetSpot(uiSpot)->sBody.y)) ? 0 : 1;
			}
			if (uiTask == PTA_JoinPicnic)
			{
				uiOther = psDoing->sWant.sReason.uiWho;
				iElsewhere += (!bNew || (pcPeople->GetTaskOf(uiOther) != PTA_Picnic) || pcPicnics->IsSameTable(uiSpot, pcHomes->GetSpotOfOffer(pcPeople->GetSteps()->Get(uiOther)->sWant.uiOffer))) ? 0 : 1;
				continue;
			}
			uiGuests = 0;
			for (uiOther = 0; (uiOther < pcPeople->NumWhos()) && pcPeople->GetSpot(uiSpot)->bAtTable; uiOther++)
			{
				if ((uiOther == uiWho) || ((pcPeople->GetTaskOf(uiOther) != PTA_JoinPicnic) && (pcPeople->GetTaskOf(uiOther) != PTA_SitOutside)) || (pcPeople->GetSteps()->Get(uiOther)->sWant.uiOffer == ITEM_NONE))
				{
					continue;
				}
				if (!pcPicnics->IsSameTable(uiSpot, pcHomes->GetSpotOfOffer(pcPeople->GetSteps()->Get(uiOther)->sWant.uiOffer)))
				{
					continue;
				}
				iStrangers += ((uiTask == PTA_Picnic) && (pcPeople->GetTaskOf(uiOther) == PTA_SitOutside)) ? 1 : 0;
				iCompany += ((uiTask == PTA_SitOutside) && (pcPeople->GetTaskOf(uiOther) == PTA_SitOutside) && bSits) ? 1 : 0;
				uiGuests = (uint16)(uiGuests + ((pcPeople->GetTaskOf(uiOther) == PTA_JoinPicnic) ? 1 : 0));
			}
			if ((uiTask == PTA_Picnic) && bSits)
			{
				*auiSince.Get(uiWho) = (uint16)(*auiSince.Get(uiWho) + 1);
				*auiGuests.Get(uiWho) = (uint16)Greater(*auiGuests.Get(uiWho), uiGuests);
				iBags += (pcPeople->GetItems()->FindCarried(uiWho, PIT_Bag) != ITEM_NONE) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iPicnics), " set out on a picnic and ", IntToString(iJoined), " joined one: ", IntToString(aiOf[1]), " were alone, ", IntToString(aiOf[2]), " were two, ", IntToString(aiOf[3]), " three and ", IntToString(aiOf[4]), " four.  ",
		IntToString(iStrangers), " minutes with a stranger, and ", IntToString(iCompany), " of sitting with somebody at a table otherwise", NULL);
	AssertTrue(aiOf[2] > 0);
	AssertTrue(aiOf[3] + aiOf[4] > 0);
	AssertTrue(aiOf[1] * 2 <= aiOf[2] + aiOf[3] + aiOf[4]);
	AssertInt(0, iElsewhere);
	AssertInt(0, iStrangers);
	AssertTrue(iShown > 300);
	AssertInt(0, iShownWrong);
	AssertInt(0, iBags);
	AssertTrue(iCompany > 20);
	auiGuests.Kill();
	auiSince.Kill();
	auiTask.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityInvites(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 3, 192, 160);
	TestAlong(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 12, 256, 256);
	TestPicnics(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

