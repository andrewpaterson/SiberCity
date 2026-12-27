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


#define INVITES_PEOPLE		2000
#define INVITES_MINUTES		240
#define INVITES_YOUNGEST	(5 * 365)	//Days old, of whoever's taken out.
#define INVITES_VISIT_FROM	(10 * 60)
#define INVITES_VISIT_UNTIL	(21 * 60)


//////////////////////////////////////////////////////////////////////////
//
// From four to eight in the evening some go along with others to eat or drink or watch the television, in the same place.  Friends
// visit each other for a good while and whoever's at home stays with them.  Children play, with each other or with a parent, and
// the youngest are put to bed.
//
//////////////////////////////////////////////////////////////////////////
static void TestAlong(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CStepQueue*				pcSteps;
	SDoing*					psDoing;
	SInvite*				psInvite;
	CArrayTemplate<uint16>	auiTask;	//By person, a minute ago.
	CArrayTemplate<uint16>	auiSince;	//The same: the minutes that they've been at it.
	uint16					uiNone;
	uint16					uiNo;
	uint16					uiWho;
	uint16					uiTask;
	uint16					uiThem;
	int32					iMinute;
	int32					iTick;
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

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 16 * 60, INVITES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcSteps = pcPeople->GetSteps();
	auiTask.Init();
	auiSince.Init();
	uiNone = BEHAVIOUR_NONE;
	uiNo = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiTask.Add(&uiNone);
		auiSince.Add(&uiNo);
	}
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
		for (iTick = 0; iTick < SIMULATION_TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcSteps->Get(uiWho);
			uiTask = pcSteps->IsFree(uiWho) ? (uint16)BEHAVIOUR_NONE : psDoing->sWant.uiTask;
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
			psInvite = pcPeople->GetInvite(uiWho);
			if (bNew && (psInvite->uiTask == uiTask) && (psDoing->sWant.sReason.uiLevel == BL_Tie))
			{
				iAlong++;
				iMeals += (uiTask == PTA_JoinMeal) ? 1 : 0;
				if (psInvite->uiShop != BEHAVIOUR_NONE)
				{
					iElsewhere += (pcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->uiArea == psInvite->uiShop) ? 0 : 1;
					iYoung += (pcPeople->GetCreature(uiWho)->uiBorn < INVITES_YOUNGEST) ? 1 : 0;
				}
			}
			if (uiTask == PTA_Visit)
			{
				iVisits += bNew ? 1 : 0;
				iVisitWrong += (bNew && ((pcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || (pcPeople->GetPerson(uiWho)->uiHousehold == pcPeople->GetPerson(uiThem)->uiHousehold) || (pcPeople->GetMinuteOfDay() < INVITES_VISIT_FROM) ||
					(pcPeople->GetMinuteOfDay() > INVITES_VISIT_UNTIL + 1))) ? 1 : 0;
				iHosts += ((psDoing->uiStep == 3) && !pcSteps->IsFree(uiThem) && (pcSteps->Get(uiThem)->sWant.uiTask == PTA_KeepCompany)) ? 1 : 0;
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
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityInvites(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	TestAlong(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}

