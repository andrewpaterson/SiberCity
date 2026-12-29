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
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CRIME_TOWN		256
#define TEST_CRIME_PEOPLE	3000
#define TEST_CRIME_THREADS	4
#define TEST_MUGGINGS		14
#define TEST_MUG_TRIES		300		//Minutes in which somebody's found for one of them.
#define TEST_MUG_WAIT		60		//Minutes until it's over.
#define TEST_MUG_SEEN		12		//Game cells around that are watched.
#define TEST_MUG_MOVED		2		//Game cells that somebody could've gone since the minute before.


//What came of them.
struct STestMuggings
{
	int32	iBegun;
	int32	iRobbed;
	int32	iStopped;	//Who stood still for it,
	int32	iMoved;		//and were put down somewhere else.
	int32	iWrong;		//Whoever oughtn't to be robbed, or to rob.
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
	for (iMinute = 0; (iMinute < TEST_MUG_TRIES) && !pcPeople->FindCrime(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	psSeen->iWrong += (pcPeople->MayBeRobbed(sCrime.uiAgainst) && (pcPeople->GetCreature(sCrime.uiAgainst)->uiAge >= CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += ((pcPeople->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	psSeen->iWrong += (pcPeople->GetPerson(sCrime.uiWho)->uiHousehold != pcPeople->GetPerson(sCrime.uiAgainst)->uiHousehold) ? 0 : 1;
	pcPeople->BeginCrime(&sCrime);
	psSeen->iBegun++;
	bStood = false;
	sBefore = GetCellOf(pcPeople, sCrime.uiAgainst);
	for (iMinute = 0; (iMinute < TEST_MUG_WAIT) && (pcPeople->FindCrimeBy(sCrime.uiWho) != NULL); iMinute++)
	{
		pcPeople->SetShown(bWatched ? sBefore : SInt32Vec2(0, 0), bWatched ? TEST_MUG_SEEN : 0);
		TickMinutes(&pSimulation, 1);
		sNow = GetCellOf(pcPeople, sCrime.uiAgainst);
		bStands = (pcPeople->GetTaskOf(sCrime.uiAgainst) == PTA_HandOver) && (pcPeople->GetSteps()->Get(sCrime.uiAgainst)->uiStep == 0);
		if (bStands && !bStood)
		{
			psSeen->iStopped++;
			psSeen->iMoved += (GetCellsApart(sBefore, sNow) > TEST_MUG_MOVED) ? 1 : 0;
		}
		bStood = bStands;
		sBefore = sNow;
	}
	psSeen->iRobbed += pcPeople->IsRobbedLately(sCrime.uiAgainst) ? 1 : 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Most of those that are begun come off, whether or not anybody's watching, and whoever stands still for one does it where they were stopped.
//
//////////////////////////////////////////////////////////////////////////
static void TestMuggings(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	STestMuggings			sSeen;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 19 * 60, (size)TEST_CRIME_PEOPLE, (size)0, TEST_CRIME_THREADS);
	memset(&sSeen, 0, sizeof(STestMuggings));
	for (i = 0; i < TEST_MUGGINGS; i++)
	{
		AssertTrue(PassMugging(pSimulation, (i & 1) != 0, &sSeen));
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " muggings ", IntToString(sSeen.iRobbed), " came to something, and ", IntToString(sSeen.iStopped), " stood still for it, ", IntToString(sSeen.iMoved), " of them elsewhere", NULL);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iMoved);
	AssertTrue(sSeen.iStopped > 0);
	AssertTrue(sSeen.iRobbed * 2 > sSeen.iBegun);
	pSimulation = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCrimes(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cMaker.Init();
	cMaker.Make(4, TEST_CRIME_TOWN, TEST_CRIME_TOWN);
	TestMuggings(&cMaker);
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
