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
#include <stdlib.h>
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/WorkMovements.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define TEST_PLACES			25		//Of the first people, how many are looked at.
#define TEST_LEAST_ROUND	30		//Ticks.
#define TEST_MOST_ROUND		200
#define TEST_WORK_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_UNDER_HEAD		11		//Pixels that the hands of whoever tends somebody are under the middle of their head, at least.
#define TEST_LIT			60		//Pixels of a welder that their arc lights, at least.


//////////////////////////////////////////////////////////////////////////
//
// They're on their feet all through it or on a seat all through it, or they'd jump from the one to the other.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSittingPose(EPersonPose ePose)
{
	return ((ePose >= PO_Sitting) && (ePose <= PO_SittingReaching)) || (ePose == PO_SittingTypingRight) || (ePose == PO_SittingTypingLeft);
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
	AssertString("eating", GetWorkMovementName(WV_Eating));
	AssertString("playing", GetWorkMovementName(WV_Playing));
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
// From behind, whoever bends over somebody has no hand beside their head, and whoever wipes goes round and not only to and fro.
//
//////////////////////////////////////////////////////////////////////////
void TestHandsAtWork(void)
{
	static const EPersonPose	aeTending[] = {PO_BendingTending, PO_BendingTendingOut, PO_BendingTendingUp};
	static const EPersonPose	aeWiping[] = {PO_StoopingWipingNear, PO_StoopingWipingOut, PO_StoopingWipingFar, PO_StoopingWipingIn};
	const SPersonJoint*			psHands;
	const SPersonJoint*			psAcross;
	uint8						uiBuild;
	uint8						uiFace;
	size						ui;

	for (uiBuild = PB_Man; uiBuild <= PB_Woman; uiBuild++)
	{
		for (uiFace = 0; uiFace < PERSON_FACES; uiFace++)
		{
			for (ui = 0; ui < NUM_ROWS(aeTending); ui++)
			{
				AssertTrue(gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[aeTending[ui]].uiArms].iY >= gaaasPersonHeads[uiBuild][uiFace][gasPersonPoses[aeTending[ui]].uiArms].iY + TEST_UNDER_HEAD);
			}
			for (ui = 0; ui < NUM_ROWS(aeWiping); ui++)
			{
				psHands = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[aeWiping[ui]].uiArms];
				psAcross = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[aeWiping[(ui + 1) % NUM_ROWS(aeWiping)]].uiArms];
				AssertTrue((psHands->iX != psAcross->iX) || (psHands->iY != psAcross->iY));
				psAcross = &gaaasPersonHands[uiBuild][uiFace][gasPersonPoses[aeWiping[(ui + 2) % NUM_ROWS(aeWiping)]].uiArms];
				AssertTrue(abs(psHands->iX - psAcross->iX) + abs(psHands->iY - psAcross->iY) >= 4);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of two pictures aren't the same, in some of their rows.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CColourPicture* pcOne, CColourPicture* pcOther, int32 iFrom, int32 iTo)
{
	int32	iUnlike;
	int32	x;
	int32	y;

	iUnlike = 0;
	for (y = iFrom; y < iTo; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iUnlike += (pcOne->Get(x, y) != pcOther->Get(x, y)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// A plate's where it is on the table all through a mouthful.
//
//////////////////////////////////////////////////////////////////////////
void TestPlateOnTable(CPeoplePictures* pcPeople)
{
	static const EPersonPose	aePoses[] = {PO_SittingReaching, PO_SittingToHead};
	SPersonWear					sWear;
	SPersonJoint				sPlate;
	SPersonJoint				sHands;
	uint32						uiPerson;
	uint8						uiFacing;

	pcPeople->Restart();
	for (uiPerson = 0; uiPerson < 8; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, (uiPerson < 6) ? AG_Grown : AG_Child, (uiPerson & 1) != 0);
		DressPerson(&sWear, uiPerson, (uiPerson < 6) ? AG_Grown : AG_Child, PDR_Street);
		for (uiFacing = 0; uiFacing < CS_Max; uiFacing++)
		{
			sPlate = pcPeople->Draw(&sWear, PO_SittingForward, uiFacing, 0, TH_Meal)->sHands;
			for (EPersonPose ePose : aePoses)
			{
				sHands = pcPeople->Draw(&sWear, ePose, uiFacing, 0, TH_Meal)->sHands;
				AssertInt(sPlate.iX, sHands.iX);
				AssertInt(sPlate.iY, sHands.iY);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A welder's mask is over their face before the torch is lit, and its arc lights them.
//
//////////////////////////////////////////////////////////////////////////
void TestWelding(CPeoplePictures* pcPictures)
{
	SPersonWear		sWear;
	SPersonPicture*	psUp;
	SPersonPicture*	psDown;
	SPersonPicture*	psLit;
	SPersonPicture*	psNone;
	SWorkMoment		sMoment;
	SWorkMoment		sBefore;
	uint32			uiTick;
	uint8			uiFacing;
	int32			iWrong;

	pcPictures->Restart();
	AssertString("", pcPictures->GetThingProblems());
	MakePersonWear(&sWear, 5, AG_Grown, false);
	for (uiFacing = 0; uiFacing < CS_Max; uiFacing++)
	{
		pcPictures->Restart();
		psNone = pcPictures->Draw(&sWear, PO_StoopingWelding, uiFacing, 0);
		psUp = pcPictures->Draw(&sWear, PO_StoopingWelding, uiFacing, 0, TH_Torch);
		psDown = pcPictures->Draw(&sWear, PO_StoopingWelding, uiFacing, 0, TH_TorchReady);
		psLit = pcPictures->Draw(&sWear, PO_StoopingWelding, uiFacing, 0, TH_TorchBright);
		AssertTrue(CountUnlike(&psNone->cColours, &psDown->cColours, 0, PERSON_FEET_Y - 32) > 0);
		AssertTrue(CountUnlike(&psUp->cColours, &psDown->cColours, 0, PERSON_FEET_Y - 32) > 20);
		AssertTrue(CountUnlike(&psDown->cColours, &psLit->cColours, 0, PERSON_PICTURE_HEIGHT) > TEST_LIT);
	}

	//It's never lit with the mask still up.
	iWrong = 0;
	sBefore = GetWorkMoment(WV_Welding, 0, GetWorkRound(WV_Welding) - 1);
	for (uiTick = 0; uiTick < GetWorkRound(WV_Welding); uiTick++)
	{
		sMoment = GetWorkMoment(WV_Welding, 0, uiTick);
		iWrong += ((sBefore.eThing == TH_Torch) && (sMoment.eThing != TH_Torch) && (sMoment.eThing != TH_TorchReady)) ? 1 : 0;
		sBefore = sMoment;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkMovements(void)
{
	CPeoplePictures	cPictures;

	BeginTests();
	ObjectsInit();

	TestEveryMovement();
	TestOutOfStep();
	TestThingsInHands();
	TestHandsAtWork();
	cPictures.Init(TEST_WORK_PICTURES);		//Once for both: it reads every painting.
	TestWelding(&cPictures);
	TestPlateOnTable(&cPictures);
	cPictures.Kill();

	ObjectsKill(false);
	TestStatistics();
}

