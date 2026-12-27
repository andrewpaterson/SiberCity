/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CityWalkers.h"
#include "TableRows.h"


#define STEP_OUT_MOST		240					//Ticks that they'd stay in a lift for others to get out of the way.
#define LIFT_OUT_SOON		12					//Ticks before someone steps out of a lift that those outside stand aside for them,
#define LIFT_CLEAR			160					//how far from it they are when they're clear of it,
#define LIFT_WAIT_FAR		288					//and as far from it as the others wait.
#define LIFT_QUEUE_FAR		(8 * WALK_UNITS)
#define LIFT_SEEN			4					//As many steps ahead as they look for one.
#define LIFT_STUCK			12					//Ticks until someone who's got out but can't get on doesn't keep the others waiting.
#define LIFT_DOORS			160					//How near a lift's door they go in from,
#define LIFT_BESIDE			80					//and how far to each side of its middle others get out.
#define LIFT_WALK_TICKS		14					//Of being in one that they're seen for, going in, and again coming out,
#define LIFT_WALK_FAR		(5 * WALK_UNITS)	//and as far as they go in.
#define PLACE_WAIT_FAR		(3 * WALK_UNITS)	//As far as this from where they're going they wait for whoever stands there to be done,
#define PLACE_WAIT_TICKS	160					//for so long.


//////////////////////////////////////////////////////////////////////////
//
// What a lift's door on a storey is known by where people take turns.  No other door's is under 1 << 24.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetLiftDoor(uint16 uiCore, int32 iStorey) { return ((uint32)uiCore << 8) | (uint32)iStorey; }


//////////////////////////////////////////////////////////////////////////
//
// Who's getting out of a lift, or is about to, and who's on a stair.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TellDoors(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;

	if ((psWalker->uiLeg != WK_Indoors) || (psWalker->uiStep >= psWalker->asIndoors.NumElements()))
	{
		return;
	}
	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	if ((psStep->uiCore != CITY_NONE) && !psStep->bLift)
	{
		mpcWays->AddOnStair(psStep->uiCore);
	}
	if (!psStep->bLift && (psWalker->uiStep > 0))
	{
		psStep = psWalker->asIndoors.Get(psWalker->uiStep - 1);
		if (GetPassFar(psWalker->sPlace, GetFineMiddle(psStep->sPlace, psWalker->sPlace.z)) >= LIFT_CLEAR)
		{
			return;
		}
	}
	if (psStep->bLift && (psWalker->iHidden <= LIFT_OUT_SOON) && ((psWalker->iHidden > 0) || (psWalker->uiStood < LIFT_STUCK)))
	{
		mcTurns.LetOut(GetLiftDoor(psStep->uiCore, psStep->iStorey), miTick, PASS_LOOK_TICKS + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lift that they come to next, if they're nearly there, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SIndoorStep* CCityWalkers::FindLift(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;
	size			ui;

	if (psWalker->uiLeg != WK_Indoors)
	{
		return NULL;
	}
	for (ui = (size)psWalker->uiStep + 1; (ui < psWalker->asIndoors.NumElements()) && (ui <= (size)psWalker->uiStep + LIFT_SEEN); ui++)
	{
		psStep = psWalker->asIndoors.Get(ui);
		if (psStep->bLift)
		{
			return (GetPassFar(psWalker->sPlace, GetFineMiddle(psStep->sPlace, psWalker->sPlace.z)) <= LIFT_QUEUE_FAR) ? psStep : NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they stand aside for those who get out of a lift that they're going to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldAtLift(SCityWalker* psWalker)
{
	SIndoorStep*	psLift;

	psLift = FindLift(psWalker);
	return (psLift != NULL) && (GetPassFar(psWalker->sPlace, GetFineMiddle(psLift->sPlace, psWalker->sPlace.z)) <= LIFT_WAIT_FAR) && mcTurns.IsLettingOut(GetLiftDoor(psLift->uiCore, psWalker->iStorey), miTick);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick more of waiting, close by, for somebody who's at the very place that they're going to, if they do.  They don't wait for
// ever, and out of doors they'd be in the way of whoever goes in or out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::WaitAtPlace(SCityWalker* psWalker)
{
	SInt32Vec3	sGoal;

	if ((psWalker->uiLeg != WK_Indoors) || ((size)psWalker->uiRoute + 1 < psWalker->asRoute.NumElements()) || psWalker->bRunning || (psWalker->uiWaited >= PLACE_WAIT_TICKS))
	{
		return false;
	}
	sGoal = GetFineMiddle(GetPlaceFine(psWalker->sGoal), psWalker->sPlace.z);
	if ((GetPassFar(psWalker->sPlace, sGoal) > PLACE_WAIT_FAR) || (mcPassing.FindStander(sGoal) == PASS_NONE))
	{
		return false;
	}
	psWalker->uiWaited++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a lift's doors are what they're before, so that two or three can go in side by side.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAtLift(SCityWalker* psWalker)
{
	return ((size)psWalker->uiStep + 1 < psWalker->asIndoors.NumElements()) && (FindLift(psWalker) == psWalker->asIndoors.Get((size)psWalker->uiStep + 1)) && (GetPassFar(psWalker->sPlace, psWalker->sNext) <= LIFT_DOORS);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts them where they get out of a lift: before the middle of its doors, or to either side if there's somebody there.  False if
// there's no room for them anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::TakeRoomOut(SCityWalker* psWalker)
{
	static const SInt32Vec2	asAsides[] = {SInt32Vec2(0, 0), SInt32Vec2(LIFT_BESIDE, 0), SInt32Vec2(-LIFT_BESIDE, 0), SInt32Vec2(0, LIFT_BESIDE), SInt32Vec2(0, -LIFT_BESIDE)};
	SInt32Vec3				sPlace;
	size					ui;

	for (ui = 0; ui < NUM_ROWS(asAsides); ui++)
	{
		sPlace.Init(psWalker->sNext.x + asAsides[ui].x, psWalker->sNext.y + asAsides[ui].y, psWalker->sNext.z);
		if (mcPassing.IsRoomAt(sPlace) && ((ui == 0) || mpcWays->CanStand(MakeCityPlace(GetWalkFine(sPlace), psWalker->iStorey))))
		{
			psWalker->sPlace = sPlace;
			psWalker->sPassing.sAside = asAsides[ui];
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever they've come up behind waits for the same lift, so that they needn't push by.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBehindLift(SCityWalker* psWalker, uint16 uiBy)
{
	SIndoorStep*	psLift;

	psLift = FindLift(psWalker);
	return (psLift != NULL) && (uiBy != PASS_NONE) && mcPassing.IsWalker(uiBy) && (FindLift(Get(uiBy)) != NULL) && mcTurns.IsLettingOut(GetLiftDoor(psLift->uiCore, psWalker->iStorey), miTick);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a lift, if they can.  They stay in it until there's room, for a while, and nobody else steps out in the same place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::StepOut(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;
	bool			bRoom;

	if (!IsWatched(psWalker))
	{
		return true;
	}
	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	if (psStep->bLift)
	{
		bRoom = !mcTurns.IsLettingIn(GetLiftDoor(psStep->uiCore, psStep->iStorey), miTick) && TakeRoomOut(psWalker);
	}
	else
	{
		bRoom = mcPassing.IsRoomAt(psWalker->sPlace);
	}
	if (!bRoom && (psWalker->sPassing.uiHeld < STEP_OUT_MOST))
	{
		psWalker->sPassing.uiHeld++;
		return false;
	}
	psWalker->sPassing.uiHeld = 0;
	psWalker->uiStood = 0;
	if (mcPassing.Get(GetWho(psWalker)) == NULL)
	{
		AddPassed(psWalker);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody in a lift can still be seen, or is seen again already: while they walk in, and while they walk out.  With
// iEarly it's true of who'll be on their way out in so many ticks as well.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindInLift(uint16 uiWho, int32 iEarly, SLiftWalk* psDest)
{
	SCityWalker*	psWalker;
	SIndoorStep*	psStep;
	SRoomCore*		psCore;
	SInt32Vec2		sIn;
	int32			iFrom;
	int32			iGone;		//Ticks since they set off into it.
	int32			iIn;		//Of LIFT_WALK_TICKS.

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg != WK_Indoors) || (psWalker->iHidden <= 0) || (psWalker->uiStep >= psWalker->asIndoors.NumElements()))
	{
		return false;
	}
	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	if (!psStep->bLift)
	{
		return false;
	}
	iFrom = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get((size)psWalker->uiStep - 1)->iStorey : GetPlaceStorey(psWalker->GetLeg()->sFrom);
	iGone = INDOOR_LIFT_TICKS + INDOOR_LIFT_STOREY * abs(psStep->iStorey - iFrom) - psWalker->iHidden;
	psDest->uiCore = psStep->uiCore;
	psDest->bOut = iGone >= LIFT_WALK_TICKS;
	if (psDest->bOut && (psWalker->iHidden > LIFT_WALK_TICKS + iEarly))
	{
		return false;
	}
	psDest->iStorey = psDest->bOut ? psStep->iStorey : iFrom;
	iIn = psDest->bOut ? Lesser(psWalker->iHidden, LIFT_WALK_TICKS) : Greater(iGone, 0);
	psCore = mpcWays->GetCore(psStep->uiCore);
	sIn = GetSideStep(GetOppositeSide(psCore->eLiftSide));
	psDest->sPlace = GetFineMiddle(psStep->sPlace, mpcWays->GetFloorHeight(psStep->sPlace, psDest->iStorey));
	psDest->sPlace.x += sIn.x * LIFT_WALK_FAR * iIn / LIFT_WALK_TICKS;
	psDest->sPlace.y += sIn.y * LIFT_WALK_FAR * iIn / LIFT_WALK_TICKS;
	return true;
}

