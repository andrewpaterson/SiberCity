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


#define PODS_PEOPLE			2000
#define PODS_MINUTES		90
#define PODS_LOOKS			5		//Minutes between one look at them all and the next.


//////////////////////////////////////////////////////////////////////////
//
// In the evening those who sleep in pods and have nothing to do are in them, out of sight, and not in a heap in the aisles, and whoever
// dresses or gets in has the floor there to themselves.  They come out when there's something that they want.
//
//////////////////////////////////////////////////////////////////////////
static void TestPodsInTheEvening(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SInt32Vec3>	asStood;
	CArrayTemplate<bool>		abBusy;
	bool						bBusy;
	CArrayTemplate<bool>		abRested;
	SPersonShown				sShown;
	SPersonShown				sOther;
	bool						bNo;
	uint16						uiWho;
	uint16						uiRoom;
	size						ui;
	int32						iMinute;
	int32						iTick;
	int32						iLooks;
	int32						iResting;
	int32						iInside;
	int32						iShared;
	int32						iAtThings;
	int32						iCameOut;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 20 * 60 + 30, PODS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcPeople->SetShown(SInt32Vec2(pcMaker->mcLayout.GetWidth() / 2, pcMaker->mcLayout.GetDepth() / 2), pcMaker->mcLayout.GetWidth());
	asStood.Init();
	abBusy.Init();
	abRested.Init();
	bNo = false;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		abRested.Add(&bNo);
	}
	iLooks = 0;
	iResting = 0;
	iInside = 0;
	iShared = 0;
	iAtThings = 0;
	iCameOut = 0;
	for (iMinute = 0; iMinute < PODS_MINUTES; iMinute++)
	{
		for (iTick = 0; iTick < SIMULATION_TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			iCameOut += (*abRested.Get(uiWho) && (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask != PTA_RestInBed)) ? 1 : 0;
			*abRested.Get(uiWho) = (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_RestInBed) && (pcPeople->GetSteps()->Get(uiWho)->uiStep == 1);
		}
		if (iMinute % PODS_LOOKS != 0)
		{
			continue;
		}
		iLooks++;
		asStood.ReInit();
		abBusy.ReInit();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (*abRested.Get(uiWho))
			{
				iResting++;
				iInside += (pcPeople->GetShown(uiWho, &sShown) && sShown.bInside) ? 1 : 0;
			}
			else if (pcPeople->GetShown(uiWho, &sOther) && !sOther.bInside && !pcPeople->GetWalkers()->IsWalking(uiWho))
			{
				uiRoom = pSimulation->GetWays()->GetRoomAt(pcPeople->GetPlace(uiWho));
				if ((uiRoom != CITY_NONE) && (pcMaker->mcRooms.GetRoom(uiRoom)->uiKind == RK_Pods))
				{
					bBusy = (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_GoToBed) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_DressForHome) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_DressForStreet);
					for (ui = 0; ui < asStood.NumElements(); ui++)
					{
						if ((asStood.Get(ui)->x == sOther.sPlace.x) && (asStood.Get(ui)->y == sOther.sPlace.y) && (asStood.Get(ui)->z == sOther.sPlace.z))
						{
							iShared++;
							iAtThings += (bBusy && *abBusy.Get(ui)) ? 1 : 0;
						}
					}
					asStood.Add(&sOther.sPlace);
					abBusy.Add(&bBusy);
				}
			}
		}
	}
	gcLogger.Info2("Resting in their pods: ", IntToString(iResting / iLooks), " at a time, and ", IntToString(iShared), " times in ", IntToString(iLooks), " looks two were in one place in the aisles, ", IntToString(iAtThings), " times both at their things.  They came out ", IntToString(iCameOut), " times", NULL);
	AssertTrue(iResting > iLooks * 50);
	AssertInt(iResting, iInside);
	AssertTrue(iShared < iLooks * 5);
	AssertTrue(iAtThings <= 2);
	AssertTrue(iCameOut > 100);
	abRested.Kill();
	abBusy.Kill();
	asStood.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPods(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 160, 160);
	TestPodsInTheEvening(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}

