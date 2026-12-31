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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define POSTS_PEOPLE	1200
#define POSTS_FROM		(4 * 60)
#define POSTS_DAYS		6
#define POSTS_WAY_MEAN	160		//Minutes to work, for all of them together.
#define POSTS_WAY_MOST	240		//As far as this and it's soon lost.
#define POSTS_LOST_1_IN	25		//Of those with work.  Some lose theirs and are looking at any time, and at first there may be nobody who is.


struct SToWork
{
	uint16	uiWho;
	uint16	uiPost;
	uint16	uiWay;		//What they took it to be when they'd never been.
};


//////////////////////////////////////////////////////////////////////////
//
// By what they know of it now.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetWayToWork(CCityBehaviour* pcPeople, uint16 uiWho)
{
	return pcPeople->GetDistance(uiWho, pcPeople->GetCreature(uiWho)->sHome, pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasJob(CCityBehaviour* pcPeople, uint16 uiWho)
{
	uint16	uiPost;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	return (uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiWage != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWithout(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	int32	iWithout;

	iWithout = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWithout += ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) && !HasJob(pcPeople, uiWho)) ? 1 : 0;
	}
	return iWithout;
}


//////////////////////////////////////////////////////////////////////////
//
// Each post is had by whoever has it, however they've been shared out, and hardly anybody lives too far from theirs.
//
//////////////////////////////////////////////////////////////////////////
static void TestPostsShared(CCityBehaviour* pcPeople, CArrayTemplate<SToWork>* pasToWork)
{
	SToWork	sToWork;
	uint16	uiPost;
	uint16	uiWho;
	int32	iWrong;
	int32	iFar;
	int32	iMinutes;
	int32	iWorkers;

	iWrong = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		uiWho = pcPeople->GetWork()->Get(uiPost)->uiWho;
		iWrong += ((uiWho == BEHAVIOUR_NONE) || (pcPeople->GetPerson(uiWho)->uiPost == uiPost)) ? 0 : 1;
	}
	iFar = 0;
	iMinutes = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		iWrong += ((uiPost == BEHAVIOUR_NONE) || (pcPeople->GetWork()->Get(uiPost)->uiWho == uiWho)) ? 0 : 1;
		if (HasJob(pcPeople, uiWho))
		{
			sToWork.uiWho = uiWho;
			sToWork.uiPost = uiPost;
			sToWork.uiWay = GetWayToWork(pcPeople, uiWho);
			pasToWork->Add(&sToWork);
			iMinutes += sToWork.uiWay;
			iFar += (sToWork.uiWay > POSTS_WAY_MOST) ? 1 : 0;
		}
	}
	iWorkers = (int32)pasToWork->NumElements();
	AssertInt(0, iWrong);
	AssertTrue(iWorkers > 400);
	AssertTrue(iMinutes < iWorkers * POSTS_WAY_MEAN);
	AssertTrue(iFar * 12 < iWorkers);
}


//////////////////////////////////////////////////////////////////////////
//
// Some days later nearly everybody still has the work they had and hardly more are without any, and what they've learnt of the
// way there is about what they first took it to be.
//
//////////////////////////////////////////////////////////////////////////
static void TestPostsKept(CCitySimulation* pcSimulation, CArrayTemplate<SToWork>* pasToWork)
{
	CCityBehaviour*	pcPeople;
	SToWork*		psToWork;
	size			ui;
	int32			i;
	int32			iWithout;
	int32			iKept;
	int32			iFirst;
	int32			iNow;

	pcPeople = pcSimulation->GetBehaviour();
	iWithout = CountWithout(pcPeople);
	for (i = 0; i < POSTS_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; i++)
	{
		pcSimulation->Tick();
	}
	AssertTrue((CountWithout(pcPeople) - iWithout) * POSTS_LOST_1_IN < (int32)pasToWork->NumElements());

	iKept = 0;
	iFirst = 0;
	iNow = 0;
	for (ui = 0; ui < pasToWork->NumElements(); ui++)
	{
		psToWork = pasToWork->Get(ui);
		if (pcPeople->GetPerson(psToWork->uiWho)->uiPost == psToWork->uiPost)
		{
			iKept++;
			iFirst += psToWork->uiWay;
			iNow += GetWayToWork(pcPeople, psToWork->uiWho);
		}
	}
	AssertTrue(iKept * 10 > (int32)pasToWork->NumElements() * 9);
	AssertTrue((iNow * 5 > iFirst * 4) && (iNow * 4 < iFirst * 5));
}


//////////////////////////////////////////////////////////////////////////
//
// Each city's a suite of its own, so that they can be run at the same time.
//
//////////////////////////////////////////////////////////////////////////
static void TestPostsInCity(int32 iSeed)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<SToWork>	asToWork;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, iSeed, 256, 256);
	asToWork.Init();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, POSTS_FROM, POSTS_PEOPLE);
	TestPostsShared(pSimulation->GetBehaviour(), &asToWork);
	TestPostsKept(&pSimulation, &asToWork);
	pSimulation = NULL;
	asToWork.Kill();
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// Where it's further to work than in most.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPostsFar(void) { TestPostsInCity(5); }


//////////////////////////////////////////////////////////////////////////
//
// Where everybody has work to begin with.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPostsFull(void) { TestPostsInCity(4); }


//////////////////////////////////////////////////////////////////////////
//
// Where there's nowhere to ask for work.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPostsNoOffice(void) { TestPostsInCity(6); }
