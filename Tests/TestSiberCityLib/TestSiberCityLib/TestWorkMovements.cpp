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
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/WorkMovements.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define TEST_PLACES			25		//Of the first people, how many are looked at.
#define TEST_LEAST_ROUND	30		//Ticks.
#define TEST_MOST_ROUND		200


//////////////////////////////////////////////////////////////////////////
//
// They're on their feet all through it or on a seat all through it, or they'd jump from the one to the other.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSittingPose(EPersonPose ePose)
{
	return (ePose == PO_SittingForward) || (ePose == PO_SittingTypingRight) || (ePose == PO_SittingTypingLeft);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestEveryMovement(void)
{
	EWorkMovement	eMovement;
	SWorkMoment		sMoment;
	SWorkMoment		sBefore;
	uint32			uiRound;
	uint32			uiTick;
	int32			iMovement;
	int32			iChanges;
	int32			iWrong;

	for (iMovement = WV_None + 1; iMovement < WV_Max; iMovement++)
	{
		eMovement = (EWorkMovement)iMovement;
		uiRound = GetWorkRound(eMovement);
		AssertTrue((uiRound >= TEST_LEAST_ROUND) && (uiRound <= TEST_MOST_ROUND));
		iChanges = 0;
		iWrong = 0;
		sBefore = GetWorkMoment(eMovement, 0, uiRound - 1);
		for (uiTick = 0; uiTick < uiRound; uiTick++)
		{
			sMoment = GetWorkMoment(eMovement, 0, uiTick);
			iChanges += ((sMoment.ePose != sBefore.ePose) || (sMoment.eThing != sBefore.eThing)) ? 1 : 0;
			iWrong += (IsSittingPose(sMoment.ePose) != IsWorkSitting(eMovement)) ? 1 : 0;
			iWrong += ((sMoment.ePose >= PO_Max) || (sMoment.eThing > TH_None)) ? 1 : 0;
			sBefore = sMoment;
		}
		AssertTrue(iChanges >= 4);
		AssertInt(0, iWrong);
	}
	AssertString("none", GetWorkMovementName(WV_None));
	AssertString("typing", GetWorkMovementName(WV_Typing));
	AssertString("tending", GetWorkMovementName(WV_Tending));
}


//////////////////////////////////////////////////////////////////////////
//
// It goes round, and one behind another isn't in step with them.
//
//////////////////////////////////////////////////////////////////////////
void TestOutOfStep(void)
{
	SWorkMoment	sMoment;
	SWorkMoment	sOther;
	uint32		uiRound;
	uint32		uiTick;
	uint16		uiWho;
	int32		iApart;
	int32		iWrong;

	uiRound = GetWorkRound(WV_Hammering);
	iApart = 0;
	iWrong = 0;
	for (uiWho = 1; uiWho <= TEST_PLACES; uiWho++)
	{
		for (uiTick = 0; uiTick < uiRound; uiTick++)
		{
			sMoment = GetWorkMoment(WV_Hammering, uiWho, uiTick);
			sOther = GetWorkMoment(WV_Hammering, uiWho, uiTick + uiRound * 7);
			iWrong += ((sMoment.ePose != sOther.ePose) || (sMoment.eThing != sOther.eThing)) ? 1 : 0;
			sOther = GetWorkMoment(WV_Hammering, (uint16)(uiWho + 1), uiTick);
			iApart += (sMoment.ePose != sOther.ePose) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iApart > (int32)(TEST_PLACES * uiRound / 4));
	sMoment = GetWorkMoment(WV_Hammering, 9, 0xffffffff);		//However long it's been going.
	AssertTrue(sMoment.ePose < PO_Max);
}


//////////////////////////////////////////////////////////////////////////
//
// What's in a hand goes where the hand does: a hammer that's up is higher than one that's down.
//
//////////////////////////////////////////////////////////////////////////
void TestThingsInHands(void)
{
	const SPersonJoint*	psUp;
	const SPersonJoint*	psDown;
	const SPersonJoint*	psForward;
	uint8				uiBuild;
	uint8				uiFace;

	for (uiBuild = 0; uiBuild < PB_Max; uiBuild++)
	{
		for (uiFace = 0; uiFace < PERSON_FACES; uiFace++)
		{
			psUp = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[PO_StandingHammerHigh].uiArms];
			psDown = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[PO_StandingHammerLow].uiArms];
			AssertTrue(psUp->iY < psDown->iY - 4);

			//Whatever they walk with is where it is when they stand with it.
			psForward = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[PO_StandingForward].uiArms];
			psDown = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[PO_WalkingForward].uiArms];
			AssertInt(psForward->iX, psDown->iX);
			AssertInt(psForward->iY, psDown->iY);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkMovements(void)
{
	BeginTests();
	ObjectsInit();

	TestEveryMovement();
	TestOutOfStep();
	TestThingsInHands();

	ObjectsKill(false);
	TestStatistics();
}

