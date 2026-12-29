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
#include "SiberCityLib/DoorTurns.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define LETTING_OUT_PEOPLE		2000
#define LETTING_OUT_TICKS		2400
#define LETTING_OUT_NEAR		112		//Someone this near a lift's door is still in the way of whoever gets in,
#define LETTING_OUT_STUCK		4		//unless it's so many ticks since they could go on.


struct SAtDoor
{
	uint8	uiLeg;
	bool	bInLift;
	bool	bOut;			//They've come out of a lift, and aren't clear of it.
	int16	iStorey;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorTurnsTaken(void)
{
	CDoorTurns	cTurns;
	int32		iTick;
	int32		iOut;
	int32		iIn;
	int32		iBoth;

	cTurns.Init();
	AssertFalse(cTurns.IsLettingOut(1, 1000));
	cTurns.LetOut(1, 1000, 5);
	AssertTrue(cTurns.IsLettingOut(1, 1000));
	AssertTrue(cTurns.IsLettingOut(1, 1004));
	AssertFalse(cTurns.IsLettingOut(1, 1005));
	AssertFalse(cTurns.IsLettingOut(2, 1000));

	//If they keep coming then those who wait get their turn.
	iOut = 0;
	iIn = 0;
	iBoth = 0;
	for (iTick = 2000; iTick < 2000 + 3 * (DOOR_OUT_TICKS + DOOR_IN_TICKS); iTick++)
	{
		cTurns.LetOut(1, iTick, 5);
		iOut += cTurns.IsLettingIn(1, iTick) ? 0 : 1;
		iIn += cTurns.IsLettingOut(1, iTick) ? 0 : 1;
		iBoth += (!cTurns.IsLettingIn(1, iTick) && !cTurns.IsLettingOut(1, iTick)) ? 1 : 0;
	}
	AssertInt(3 * DOOR_OUT_TICKS, iOut);
	AssertInt(3 * (DOOR_IN_TICKS - 2 * DOOR_CLEAR_TICKS), iIn);
	AssertInt(0, iBoth);

	//Those outside wait a moment when a door opens, but only the once.
	cTurns.Open(3, 3000, 12);
	AssertTrue(cTurns.IsLettingOut(3, 3011));
	cTurns.Open(3, 3012, 12);
	AssertFalse(cTurns.IsLettingOut(3, 3012));
	cTurns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On a busy morning hardly anybody gets into a lift while somebody who's got
// out of it is still on their way out of the door.
//
//////////////////////////////////////////////////////////////////////////
static void PassLettingOutMorning(CCityMaker* pcMaker, int32* piIntoLift, int32* piLiftInWay)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityWalkers*			pcWalkers;
	CArrayTemplate<SAtDoor>	asBefore;
	SAtDoor					sNowhere;
	SAtDoor*				psBefore;
	SCityWalker*			psWalker;
	SCityWalker*			psOther;
	SIndoorStep*			psStep;
	size					ui;
	size					uj;
	uint16					uiWho;
	int32					iTick;
	bool					bInWay;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 7 * 60 + 30, LETTING_OUT_PEOPLE);
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	ShowWholeCity(pSimulation->GetBehaviour(), pcMaker);
	asBefore.Init();
	sNowhere.uiLeg = WK_None;
	sNowhere.bInLift = false;
	sNowhere.bOut = false;
	sNowhere.iStorey = 0;
	for (ui = 0; ui < pSimulation->GetBehaviour()->NumWhos(); ui++)
	{
		asBefore.Add(&sNowhere);
	}
	for (iTick = 0; iTick < LETTING_OUT_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			uiWho = pcWalkers->GetWalking(ui);
			psWalker = pcWalkers->Get(uiWho);
			psBefore = asBefore.Get(uiWho);
			psStep = ((psWalker->uiLeg == WK_Indoors) && (psWalker->uiStep < psWalker->asIndoors.NumElements())) ? psWalker->asIndoors.Get(psWalker->uiStep) : NULL;
			if ((psStep != NULL) && psStep->bLift && (psWalker->iHidden > 0) && !psBefore->bInLift && (psBefore->uiLeg == WK_Indoors))
			{
				(*piIntoLift)++;
				bInWay = false;
				for (uj = 0; uj < pcWalkers->NumWalking(); uj++)
				{
					psOther = pcWalkers->Get(pcWalkers->GetWalking(uj));
					bInWay = bInWay || (asBefore.Get(pcWalkers->GetWalking(uj))->bOut && (psOther->iHidden == 0) && (psOther->uiStood < LETTING_OUT_STUCK) && (psOther->iStorey == psBefore->iStorey) &&
						(GetWalkFar(psOther->sPlace, psWalker->sPlace) < LETTING_OUT_NEAR));
				}
				*piLiftInWay += bInWay ? 1 : 0;
			}
		}
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			uiWho = pcWalkers->GetWalking(ui);
			psWalker = pcWalkers->Get(uiWho);
			psBefore = asBefore.Get(uiWho);
			psStep = ((psWalker->uiLeg == WK_Indoors) && (psWalker->uiStep < psWalker->asIndoors.NumElements())) ? psWalker->asIndoors.Get(psWalker->uiStep) : NULL;
			psBefore->bOut = false;
			if ((psStep != NULL) && (psWalker->iHidden == 0))
			{
				psStep = (!psStep->bLift && (psWalker->uiStep > 0)) ? psWalker->asIndoors.Get(psWalker->uiStep - 1) : psStep;
				psBefore->bOut = psStep->bLift;
			}
			psBefore->bInLift = (psWalker->uiLeg == WK_Indoors) && (psWalker->iHidden > 0);
			psBefore->uiLeg = psWalker->uiLeg;
			psBefore->iStorey = psWalker->iStorey;
		}
	}
	asBefore.Kill();
	pSimulation = NULL;
}




//////////////////////////////////////////////////////////////////////////
//
// Over seven cities, of those with the most lifts, as one lift with a crowd at it is much of what there is in one.
//
//////////////////////////////////////////////////////////////////////////
static void TestLettingOutMornings(void)
{
	static const uint32	auiSeeds[] = {1, 5, 10, 13, 14, 17, 18};
	CCityMaker			cMaker;
	int32				iIntoLift;
	int32				iLiftInWay;
	size				ui;

	iIntoLift = 0;
	iLiftInWay = 0;
	for (ui = 0; ui < sizeof(auiSeeds) / sizeof(auiSeeds[0]); ui++)
	{
		cMaker.Init();
		cMaker.Make(auiSeeds[ui], 128, 128);
		PassLettingOutMorning(&cMaker, &iIntoLift, &iLiftInWay);
		cMaker.Kill();
	}
	gcLogger.Info2(IntToString(iIntoLift), " got into lifts, ", IntToString(iLiftInWay), " of them past somebody who got out", NULL);
	AssertTrue(iIntoLift > 1000);		//Nearly as many go up in the glass ones, where they aren't hidden.
	AssertTrue(iLiftInWay * 25 < iIntoLift);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLettingOut(void)
{
	BeginTests();
	ObjectsInit();

	TestDoorTurnsTaken();
	TestLettingOutMornings();

	ObjectsKill(false);
	TestStatistics();
}

