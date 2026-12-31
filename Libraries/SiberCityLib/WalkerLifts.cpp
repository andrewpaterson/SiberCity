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
#include "CityUnits.h"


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
#define LIFT_WALK_PACE		24					//WALK_UNITS a tick, into one of its cars and out of it.
#define LIFT_PATIENCE		160					//Ticks that they wait for one before they'd sooner go by the stair,
#define LIFT_WALK_STOREYS	5					//if it's no more storeys than this.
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
// Who's getting out of a lift, or is about to, who waits for one, and who's on a stair.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TellDoors(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;

	if ((psWalker->uiLeg != WK_Indoors) || (psWalker->uiStep >= psWalker->asIndoors.NumElements()))
	{
		return;
	}
	psStep = (psWalker->iHidden == 0) ? FindLift(psWalker) : NULL;
	if (psStep != NULL)
	{
		mpcWays->AddAtLift(psStep->uiCore);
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
	if (IsInCar(GetWho(psWalker)))
	{
		if (mcLifts.CanGetOut(psWalker->sLift.uiCar, psStep->iStorey))
		{
			mcTurns.LetOut(GetLiftDoor(psStep->uiCore, psStep->iStorey), miTick, PASS_LOOK_TICKS + 1);
		}
	}
	else if (psStep->bLift && (psWalker->iHidden <= LIFT_OUT_SOON) && ((psWalker->iHidden > 0) || (psWalker->uiStood < LIFT_STUCK)))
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
// Whether they stand aside for those who get out of a lift that they're going to, or wait there for it to come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldAtLift(SCityWalker* psWalker)
{
	SIndoorStep*	psLift;

	psLift = FindLift(psWalker);
	if ((psLift == NULL) || (GetPassFar(psWalker->sPlace, GetFineMiddle(psLift->sPlace, psWalker->sPlace.z)) > LIFT_WAIT_FAR))
	{
		return false;
	}
	return mcTurns.IsLettingOut(GetLiftDoor(psLift->uiCore, psWalker->iStorey), miTick) || (IsLiftWatched(psLift->uiCore) && (psWalker->sLift.uiState != LR_Coming));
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
	return (psLift != NULL) && (uiBy != PASS_NONE) && mcPassing.IsWalker(uiBy) && (FindLift(Get(uiBy)) != NULL) &&
		(mcTurns.IsLettingOut(GetLiftDoor(psLift->uiCore, psWalker->iStorey), miTick) || (IsLiftWatched(psLift->uiCore) && (psWalker->sLift.uiState != LR_Coming)));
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
		bRoom = ((psWalker->sLift.uiState == LR_GettingOut) || !mcTurns.IsLettingIn(GetLiftDoor(psStep->uiCore, psStep->iStorey), miTick)) && TakeRoomOut(psWalker);		//Nobody gets into its car first.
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
	if (IsInCar(IsBeside(uiWho) ? psWalker->uiBeside : uiWho))
	{
		return ShowInCar(uiWho, psDest);
	}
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
	psDest->bStands = false;
	psDest->bGlass = false;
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


//////////////////////////////////////////////////////////////////////////
//
// Somebody sees it, so it has cars that go up and down and those who'd ride wait for one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsLiftWatched(uint16 uiCore) { return (miShownFar >= 0) && IsCellShown(mpcWays->GetCore(uiCore)->sLift) && (mpcWays->GetCore(uiCore)->iStoreys <= LIFT_STOREYS_MOST); }
bool CCityWalkers::IsInCar(uint16 uiWho) { return IsWalking(uiWho) && (Get(uiWho)->uiLeg == WK_Indoors) && (Get(uiWho)->iHidden > 0) && (Get(uiWho)->sLift.uiState >= LR_GettingIn); }
CLiftCars* CCityWalkers::GetLifts(void) { return &mcLifts; }


//////////////////////////////////////////////////////////////////////////
//
// They and whoever's at their side still have their places in a car.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::HoldPlaces(SCityWalker* psWalker, int32 iTo)
{
	SCityWalker*	psWith;
	uint16			uiWho;
	size			ui;

	uiWho = GetWho(psWalker);
	mcLifts.Hold(psWalker->sLift.uiCar, psWalker->sLift.uiPlace, iTo, psWalker->sLift.uiState);
	for (ui = 0; ui < mauiAtSides.NumElements(); ui++)
	{
		psWith = Get(*mauiAtSides.Get(ui));
		if (IsBeside(*mauiAtSides.Get(ui)) && (psWith->uiBeside == uiWho) && (psWith->sLift.uiCar == psWalker->sLift.uiCar) && (psWith->sLift.uiPlace != LIFT_PLACE_NONE))
		{
			mcLifts.Hold(psWalker->sLift.uiCar, psWith->sLift.uiPlace, iTo, psWalker->sLift.uiState);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's waited long enough for a lift goes by the stair after all, if it isn't far and they've no goods to take up in it.  They only think
// of it once each time.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoByStair(SCityWalker* psWalker, SIndoorStep* psLift)
{
	SPlace	sFrom;

	if ((psWalker->sLift.uiTicks > LIFT_PATIENCE) || (abs(psLift->iStorey - psWalker->iStorey) > LIFT_WALK_STOREYS) || (psWalker->bGoods && mpcWays->GetCore(psLift->uiCore)->bGoods))
	{
		return false;
	}
	sFrom = GetPlace(GetWho(psWalker));
	if (!mpcWays->CanStand(sFrom) || !mpcWays->FindWayByStair(&masRound, sFrom, psWalker->GetLeg()->sTo))
	{
		return false;
	}
	TakeRound(psWalker, sFrom);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's nearly at a lift that's watched calls it, and once there's room for them in a car that goes their way, they have a place in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::CallLift(SCityWalker* psWalker)
{
	SIndoorStep*	psLift;
	SCityWalker*	psWith;
	uint16			uiWho;
	size			ui;

	psLift = FindLift(psWalker);
	if ((psLift == NULL) || !IsLiftWatched(psLift->uiCore))
	{
		psWalker->sLift.uiState = LR_None;
		psWalker->sLift.uiTicks = 0;
		return;
	}
	if ((psWalker->sLift.uiState == LR_Coming) && mcLifts.CanStillGetIn(psWalker->sLift.uiCar, psLift->uiCore, psWalker->iStorey))
	{
		HoldPlaces(psWalker, psLift->iStorey);
		return;
	}
	uiWho = GetWho(psWalker);
	psWalker->sLift.uiState = LR_None;
	psWalker->sLift.uiCar = mcLifts.FindOpen(psLift->uiCore, psWalker->iStorey, psLift->iStorey, CountParty(psWalker));
	if (psWalker->sLift.uiCar == LIFT_CAR_NONE)
	{
		psWalker->sLift.uiTicks++;
		if ((psWalker->sLift.uiTicks < LIFT_PATIENCE) || !GoByStair(psWalker, psLift))
		{
			mcLifts.Call(psLift->uiCore, mpcWays->GetCore(psLift->uiCore), psWalker->iStorey, psLift->iStorey, miTick);
		}
		return;
	}
	psWalker->sLift.uiState = LR_Coming;
	psWalker->sLift.uiPlace = mcLifts.TakePlace(psWalker->sLift.uiCar, psLift->iStorey);
	for (ui = 0; ui < mauiAtSides.NumElements(); ui++)
	{
		psWith = Get(*mauiAtSides.Get(ui));
		if (IsBeside(*mauiAtSides.Get(ui)) && (psWith->uiBeside == uiWho))
		{
			psWith->sLift.uiCar = psWalker->sLift.uiCar;
			psWith->sLift.uiPlace = mcLifts.TakePlace(psWalker->sLift.uiCar, psLift->iStorey);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is from its doors to where they stand in a car.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetLiftWalkFar(SCityWalker* psWalker, SIndoorStep* psStep)
{
	SInt32Vec2	sTo;

	sTo = GetLiftPlace(mpcWays->GetCore(psStep->uiCore), psWalker->sLift.uiPlace);
	return Greater(GetPassFar(GetFineMiddle(psStep->sPlace, 0), SInt32Vec3(sTo.x, sTo.y, 0)), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick in one of its cars: walking in, going up or down, or walking out again.  If it isn't watched any more then they only take as long as
// it's still far.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::RideLift(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;
	SLiftRide*		psRide;
	bool			bThrough;	//They've walked all of the way in or out.

	psRide = &psWalker->sLift;
	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	if (!IsLiftWatched(psStep->uiCore))
	{
		psWalker->iHidden = LIFT_WALK_TICKS + INDOOR_LIFT_STOREY * abs(psStep->iStorey - mcLifts.GetCar(psRide->uiCar)->iStorey);
		psRide->uiState = LR_None;
		return;
	}
	HoldPlaces(psWalker, psStep->iStorey);
	psRide->uiTicks++;
	bThrough = (int32)psRide->uiTicks * LIFT_WALK_PACE >= GetLiftWalkFar(psWalker, psStep);
	if ((psRide->uiState == LR_GettingIn) && bThrough)
	{
		psRide->uiState = LR_In;
	}
	else if ((psRide->uiState == LR_In) && mcLifts.CanGetOut(psRide->uiCar, psStep->iStorey))
	{
		psRide->uiState = LR_GettingOut;
		psRide->uiTicks = 0;
	}
	else if ((psRide->uiState == LR_GettingOut) && bThrough && StepOut(psWalker))
	{
		psRide->uiState = LR_None;
		psWalker->iHidden = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody in a car is, if its doors are open so that they can be seen, or if it's a glass one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::ShowInCar(uint16 uiWho, SLiftWalk* psDest)
{
	SCityWalker*	psRider;	//Who says where they go: they themselves, or whom they're beside.
	SIndoorStep*	psStep;
	SLiftCar*		psCar;
	SInt32Vec3		sSpot;
	SInt32Vec2		sTo;
	int32			iFar;
	int32			iGone;

	psRider = Get(IsBeside(uiWho) ? Get(uiWho)->uiBeside : uiWho);
	psStep = psRider->asIndoors.Get(psRider->uiStep);
	psCar = mcLifts.GetCar(psRider->sLift.uiCar);
	if (((psCar->uiState == LC_Shut) && !psCar->bGlass) || (Get(uiWho)->sLift.uiCar != psRider->sLift.uiCar) || (Get(uiWho)->sLift.uiPlace == LIFT_PLACE_NONE))
	{
		return false;
	}
	psDest->uiCore = psStep->uiCore;
	psDest->iStorey = psCar->iStorey;
	psDest->bOut = psRider->sLift.uiState != LR_GettingIn;
	psDest->bStands = psRider->sLift.uiState == LR_In;
	psDest->bGlass = psCar->bGlass;
	sSpot = GetFineMiddle(psStep->sPlace, mpcWays->GetFloorHeight(psStep->sPlace, psCar->iStorey));
	sTo = GetLiftPlace(mpcWays->GetCore(psStep->uiCore), Get(uiWho)->sLift.uiPlace);
	iFar = GetLiftWalkFar(psRider, psStep);
	iGone = Lesser((int32)psRider->sLift.uiTicks * LIFT_WALK_PACE, iFar);
	iGone = psDest->bStands ? iFar : (psDest->bOut ? iFar - iGone : iGone);
	psDest->sPlace.Init(sSpot.x + (sTo.x - sSpot.x) * iGone / iFar, sSpot.y + (sTo.y - sSpot.y) * iGone / iFar, sSpot.z + (psCar->bGlass ? psCar->GetHeight() - psCar->iStorey * LIFT_STOREY_HIGH : 0));
	return true;
}

