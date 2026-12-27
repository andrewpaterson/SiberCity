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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPeopleRecords.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define DECIDING_SIZE		160		//Game cells.
#define DECIDING_MINUTES	45


//////////////////////////////////////////////////////////////////////////
//
// How many pairs who live together have begun the same chore in the same minute, which only takes one of them.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountSharedChores(CCityBehaviour* pcPeople)
{
	SDoing*	psDoing;
	SDoing*	psOther;
	int32	iShared;
	uint16	uiHousehold;
	uint16	uiWho;
	uint16	uiOther;

	iShared = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
		psDoing = pcPeople->GetSteps()->Get(uiWho);
		if ((uiHousehold == BEHAVIOUR_NONE) || pcPeople->GetSteps()->IsFree(uiWho) || (psDoing->sWant.sReason.uiLevel != BL_Duty) || (psDoing->sWant.sReason.uiWhat < PDU_Chore))
		{
			continue;
		}
		for (uiOther = (uint16)(uiWho + 1); uiOther < pcPeople->NumWhos(); uiOther++)
		{
			psOther = pcPeople->GetSteps()->Get(uiOther);
			iShared += ((pcPeople->GetPerson(uiOther)->uiHousehold == uiHousehold) && !pcPeople->GetSteps()->IsFree(uiOther) && (psOther->uiBegan == psDoing->uiBegan) && (psOther->uiStep == 0) && (psDoing->uiStep == 0) && psOther->sWant.sReason.Is(&psDoing->sWant.sReason)) ? 1 : 0;
		}
	}
	return iShared;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertSamePeople(CCityPeopleRecords* pcExpected, CCityPeopleRecords* pcActual)
{
	AssertTrue(pcExpected->masPeople.Equals(&pcActual->masPeople));
	AssertTrue(pcExpected->masTies.Equals(&pcActual->masTies));
	AssertTrue(pcExpected->masHouseholds.Equals(&pcActual->masHouseholds));
	AssertTrue(pcExpected->masPosts.Equals(&pcActual->masPosts));
	AssertTrue(pcExpected->masHolders.Equals(&pcActual->masHolders));
	AssertTrue(pcExpected->masItems.Equals(&pcActual->masItems));
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody decides twice, the second time the other way about.  It comes to the same, and nobody's any different for it.
//
//////////////////////////////////////////////////////////////////////////
static void CheckDecidingReads(CCityMaker* pcMaker, CCityBehaviour* pcPeople, CCityPeopleRecords* pcNow)
{
	CArrayTemplate<SWant>	asWants;
	CCityPeopleRecords		cAfter;
	SWant					sWant;
	int32					iOther;
	uint16					uiWho;

	asWants.Init();
	asWants.AddNum(pcPeople->NumWhos());
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		pcPeople->FindWantOf(uiWho, asWants.Get(uiWho));
	}
	iOther = 0;
	for (uiWho = pcPeople->NumWhos(); uiWho > 0; uiWho--)
	{
		pcPeople->FindWantOf((uint16)(uiWho - 1), &sWant);
		iOther += (memcmp(asWants.Get(uiWho - 1), &sWant, sizeof(SWant)) == 0) ? 0 : 1;
	}
	AssertInt(0, iOther);
	asWants.Kill();

	cAfter.Init();
	cAfter.Make(pcMaker, pcPeople);
	AssertSamePeople(pcNow, &cAfter);
	cAfter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// People who take their turns together do the same whether they decide one after another or on several threads.
//
//////////////////////////////////////////////////////////////////////////
static void TestDecidedTogether(CCityMaker* pcMaker, int32 iMinute)
{
	static const int32		aiThreads[3] = {1, 2, CITY_THREADS_MOST};
	Ptr<CCitySimulation>	pSimulation;
	CCityPeopleRecords		acRecords[3];
	int32					iShared;
	int32					i;
	int32					iTick;

	for (i = 0; i < 3; i++)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcMaker, iMinute, SIMULATION_PEOPLE_MOST, TRAFFIC_VEHICLES_MOST, aiThreads[i]);
		iShared = 0;
		for (iTick = 0; iTick < DECIDING_MINUTES * TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
			iShared += (iTick % TICKS_IN_MINUTE == 0) ? CountSharedChores(pSimulation->GetBehaviour()) : 0;
		}
		AssertInt(0, iShared);
		acRecords[i].Init();
		acRecords[i].Make(pcMaker, pSimulation->GetBehaviour());
		AssertTrue(acRecords[i].masPeople.NumElements() > 1000);
		AssertSamePeople(&acRecords[0], &acRecords[i]);
		CheckDecidingReads(pcMaker, pSimulation->GetBehaviour(), &acRecords[i]);
		pSimulation = NULL;
	}
	for (i = 0; i < 3; i++)
	{
		acRecords[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDeciding(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, DECIDING_SIZE, DECIDING_SIZE);
	TestDecidedTogether(&cMaker, 7 * 60 + 30);
	TestDecidedTogether(&cMaker, 18 * 60);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}

