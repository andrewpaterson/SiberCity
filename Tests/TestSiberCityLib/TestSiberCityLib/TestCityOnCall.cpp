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


#define ON_CALL_PEOPLE	1500
#define ON_CALL_MINUTES	(12 * 60)
#define ON_CALL_FAR		10		//Game cells from their post, at most, and more on the way.


//How those who wait to be sent for were, in minutes.
struct STestOnCall
{
	int32	iMinutes;
	int32	iSitting;
	int32	iStrolling;
	int32	iStanding;
	int32	iAway;		//Of them all, not where their post is,
	int32	iTooFar;	//or further from it than they should be,
	int32	iDeaf;		//or not to be had by whoever sends for them, though they've nothing to do.
};


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at work, waiting, once they've got there.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnCall(CCityBehaviour* pcPeople, uint16 uiWho)
{
	const STaskStep*	psStep;
	uint16				uiTask;

	uiTask = pcPeople->GetTaskOf(uiWho);
	if ((uiTask != PTA_StandReady) && (uiTask != PTA_DriveTaxi) && (uiTask != PTA_DriveAmbulance))
	{
		return false;
	}
	psStep = pcPeople->GetSteps()->GetStep(uiWho);
	return (psStep != NULL) && (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetSteps()->Get(uiWho)->uiStep > 1) && (psStep->uiState == 0) &&
		((psStep->uiAct == TA_Do) || (psStep->uiAt == PAT_NearPost) || (psStep->uiAt == AT_Found));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CountOnCall(CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<uint16>* pauiPosts, STestOnCall* psOnCall)
{
	const STaskStep*	psStep;
	SPlace				sPost;
	int32				iApart;

	psStep = pcPeople->GetSteps()->GetStep(uiWho);
	sPost = pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace;
	iApart = GetCellsApart(GetPlaceCell(sPost), GetPlaceCell(pcPeople->GetPlace(uiWho)));
	psOnCall->iMinutes++;
	psOnCall->iAway += (iApart > 0) ? 1 : 0;
	if (iApart <= ON_CALL_FAR)
	{
		*pauiPosts->Get(uiWho) = pcPeople->GetPerson(uiWho)->uiPost;
	}
	psOnCall->iTooFar += ((iApart > ON_CALL_FAR) && (*pauiPosts->Get(uiWho) == pcPeople->GetPerson(uiWho)->uiPost)) ? 1 : 0;		//Somebody may get another post, across the city, while they're at work.
	if (psStep->uiAct == TA_Go)
	{
		psOnCall->iStrolling++;
		return;
	}
	if ((psStep->uiPose & CREATURE_LEGS) == CPO_Sitting)
	{
		psOnCall->iSitting++;
	}
	else
	{
		psOnCall->iStanding++;
	}
	psOnCall->iDeaf += pcPeople->GetOnCall()->IsWaiting(uiWho) ? 0 : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever waits at work to be sent for does more than stand: they stroll near by, look about and sit, and can be sent for all the while.
//
//////////////////////////////////////////////////////////////////////////
static void TestWaiting(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestOnCall				sOnCall;
	uint16					uiWho;
	CArrayTemplate<uint16>	auiPosts;		//By who: the one they were last near.
	int32					iMinute;

	memset(&sOnCall, 0, sizeof(STestOnCall));
	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(8 * 60), (size)ON_CALL_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	InitFilled(&auiPosts, pcPeople->NumWhos(), (uint16)BEHAVIOUR_NONE);
	for (iMinute = 0; iMinute < ON_CALL_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (IsOnCall(pcPeople, uiWho))
			{
				CountOnCall(pcPeople, uiWho, &auiPosts, &sOnCall);
			}
		}
	}
	auiPosts.Kill();
	gcLogger.Info2("Of ", IntToString(sOnCall.iMinutes), " minutes waited to be sent for, sat ", IntToString(sOnCall.iSitting), ", strolled ", IntToString(sOnCall.iStrolling), ", stood ", IntToString(sOnCall.iStanding), NULL);
	gcLogger.Info2("Away from their post ", IntToString(sOnCall.iAway), ", too far ", IntToString(sOnCall.iTooFar), ", couldn't be sent for ", IntToString(sOnCall.iDeaf), NULL);
	AssertTrue(sOnCall.iMinutes > 500);
	AssertTrue(sOnCall.iSitting * 8 > sOnCall.iMinutes);
	AssertTrue(sOnCall.iStrolling * 40 > sOnCall.iMinutes);
	AssertTrue(sOnCall.iStanding * 5 > sOnCall.iMinutes);
	AssertTrue(sOnCall.iAway * 3 > sOnCall.iMinutes);
	AssertTrue(sOnCall.iTooFar * 100 <= sOnCall.iMinutes);
	AssertTrue(sOnCall.iDeaf * 100 <= sOnCall.iMinutes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityOnCall(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 7, 160);
	TestWaiting(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

