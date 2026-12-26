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
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/StdRandom.h"
#include "BuildingCrossings.h"
#include "CityWalkers.h"


#define WALKER_WAYS_EACH_TICK	32		//Whoever is left over sets off on the next.
#define RUN_FASTER			2
#define RIDE_OFF_TICKS			8		//One in this many of those who get off does on each tick.
#define PACE_SLOWEST			17		//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST			24
#define KEEP_FIRST				2		//The fine cells of a game cell that people keep to, clear of walls and kerbs.
#define KEEP_LAST				5
#define NO_WAY_TICKS			600		//What a way that can't be found takes.
#define GOING_ON_FAR			2		//Fine cells.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Init(void)
{
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRoutes = NULL;
	mpcTraffic = NULL;
	masWalkers.Init();
	mauiWalking.Init();
	mauiWaiting.Init();
	msShown.Init(0, 0);
	miShownFar = -1;
	miTick = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masWalkers.NumElements(); ui++)
	{
		masWalkers.Get(ui)->asRoute.Kill();
		masWalkers.Get(ui)->asWay.Kill();
		masWalkers.Get(ui)->asIndoors.Kill();
	}
	mauiWaiting.Kill();
	mauiWalking.Kill();
	masWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's going anywhere.  The four outlive it, and pcTraffic may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed)
{
	SCityWalker*	psWalker;
	CRandom			cRandom;
	size			ui;

	Kill();
	Init();
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRoutes = pcRoutes;
	mpcTraffic = pcTraffic;
	cRandom.Init(uiSeed);
	for (ui = 0; ui < uiPeople; ui++)
	{
		psWalker = masWalkers.Add();
		psWalker->asRoute.Init();
		psWalker->asWay.Init();
		psWalker->asIndoors.Init();
		psWalker->sFrom.Init(0, 0);
		psWalker->sGoal.Init(0, 0);
		psWalker->sPlace.Init(0, 0, 0);
		psWalker->sNext.Init(0, 0, 0);
		psWalker->sKeep.x = cRandom.Next(KEEP_FIRST, KEEP_LAST);
		psWalker->sKeep.y = cRandom.Next(KEEP_FIRST, KEEP_LAST);
		psWalker->uiWalked = 0;
		psWalker->iHidden = 0;
		psWalker->uiRoute = 0;
		psWalker->uiRide = CITY_NONE;
		psWalker->uiStep = 0;
		psWalker->iStorey = 0;
		psWalker->uiLeg = WK_None;
		psWalker->uiPace = (uint8)cRandom.Next(PACE_SLOWEST, PACE_FASTEST);
		psWalker->uiFacing = CS_South;
		psWalker->bRunning = false;
		psWalker->bGoingOn = false;
		psWalker->iStopped = -1;
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SCityWalker* CCityWalkers::Get(uint16 uiWho) { return masWalkers.Get(uiWho); }
bool CCityWalkers::IsWalking(uint16 uiWho) { return Get(uiWho)->uiLeg != WK_None; }
size CCityWalkers::NumWalking(void) const { return mauiWalking.NumElements(); }
uint16 CCityWalkers::GetWalking(size ui) { return *mauiWalking.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// What's watched: every game cell that's no further than iFar from a middle, each way.  Nothing is if it's less than
// 0.  True if it's another place, and those who are on their way through its buildings can be seen from then on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::SetShown(SInt32Vec2 sMiddle, int32 iFar)
{
	bool	bMoved;

	bMoved = (sMiddle.x != msShown.x) || (sMiddle.y != msShown.y) || (iFar != miShownFar);
	msShown = sMiddle;
	miShownFar = iFar;
	if (bMoved)
	{
		FindHidden();
	}
	return bMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsShown(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return (abs(sCell.x - msShown.x) <= miShownFar) && (abs(sCell.y - msShown.y) <= miShownFar);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's on their way is somewhere they'd be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsSeen(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return IsOnFoot(psWalker) || ((psWalker->uiLeg == WK_Waiting) && psWalker->bGoingOn) || (IsOnRide(psWalker) && (psWalker->uiLeg != WK_Riding));
}


//////////////////////////////////////////////////////////////////////////
//
// On a road, or stepping onto one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsCrossing(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return (mpcTraffic != NULL) && (psWalker->uiLeg == WK_Street) &&
		(mpcTraffic->IsOnCrossing(SInt32Vec2(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL)) ||
		 mpcTraffic->IsOnCrossing(SInt32Vec2(psWalker->sNext.x / TRAFFIC_CELL, psWalker->sNext.y / TRAFFIC_CELL)));
}


//////////////////////////////////////////////////////////////////////////
//
// Getting on, or on their way from one stop to the next, as there's no way off until it stands at one.  Whoever has gone up to a
// platform doesn't think better of it either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAboard(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return (psWalker->uiLeg == WK_GettingOn) || IsOnPlatform(psWalker) || ((psWalker->uiLeg == WK_Riding) && !mpcRoutes->GetRides()->IsStanding(psWalker->uiRide));
}


//////////////////////////////////////////////////////////////////////////
//
// They set off when it's their turn to have a way found, in place of anywhere else they were going.  Whoever was walking until
// now does it from just where they are, and not from the middle of the fine cell or the game cell that's in.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Start(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sFine;

	Stop(uiWho);
	psWalker = Get(uiWho);
	sFine = GetPlaceFine(sFrom);
	psWalker->bGoingOn = (psWalker->iStopped == miTick) && (psWalker->iStorey == GetPlaceStorey(sFrom)) &&
		(abs(psWalker->sPlace.x / WALK_UNITS - sFine.x) <= GOING_ON_FAR) && (abs(psWalker->sPlace.y / WALK_UNITS - sFine.y) <= GOING_ON_FAR);
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sTo;
	psWalker->uiLeg = WK_Waiting;
	psWalker->iHidden = 0;
	psWalker->uiWalked = psWalker->bGoingOn ? psWalker->uiWalked : 0;
	mauiWalking.Add(&uiWho);
	mauiWaiting.Add(&uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// How far they go in a tick, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetPace(SCityWalker* psWalker) { return psWalker->bRunning ? psWalker->uiPace * RUN_FASTER : psWalker->uiPace; }
void CCityWalkers::SetRunning(uint16 uiWho, bool bRunning) { Get(uiWho)->bRunning = bRunning; }


//////////////////////////////////////////////////////////////////////////
//
// Where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Stop(uint16 uiWho)
{
	size	ui;

	if (!IsWalking(uiWho))
	{
		return;
	}
	if ((Get(uiWho)->uiLeg == WK_GettingOn) || (Get(uiWho)->uiLeg == WK_Riding))
	{
		mpcRoutes->GetRides()->GetOff(Get(uiWho)->uiRide);
	}
	if (IsOnFoot(Get(uiWho)))
	{
		Get(uiWho)->iStopped = miTick;
	}
	Get(uiWho)->uiLeg = WK_None;
	Get(uiWho)->asRoute.ReInit();
	Get(uiWho)->uiRoute = 0;
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		if (*mauiWalking.Get(ui) == uiWho)
		{
			mauiWalking.RemoveAt(ui, false);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsThere(SCityWalker* psWalker) { return psWalker->uiRoute >= psWalker->asRoute.NumElements(); }
bool CCityWalkers::IsOnFoot(SCityWalker* psWalker) { return ((psWalker->uiLeg == WK_Indoors) || (psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Over)) && (psWalker->iHidden == 0); }
bool CCityWalkers::IsOnRide(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_AtStop) || (psWalker->uiLeg == WK_GettingOn) || (psWalker->uiLeg == WK_Riding) || (psWalker->uiLeg == WK_GettingOff); }
bool CCityWalkers::IsOnPlatform(SCityWalker* psWalker) { return ((psWalker->uiLeg == WK_AtStop) || (psWalker->uiLeg == WK_GettingOff)) && mpcRoutes->GetRides()->IsTrain(GetLeg(psWalker)->uiLine); }
bool CCityWalkers::IsGoingOn(SCityWalker* psWalker) { return (psWalker->uiRoute > 0) ? IsOnFoot(psWalker) : psWalker->bGoingOn; }
uint16 CCityWalkers::GetWho(SCityWalker* psWalker) { return (uint16)(psWalker - masWalkers.Get(0)); }
SRouteLeg* CCityWalkers::GetLeg(SCityWalker* psWalker) { return psWalker->asRoute.Get(psWalker->uiRoute); }


//////////////////////////////////////////////////////////////////////////
//
// Finds the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Begin(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	mpcRoutes->Plan(&psWalker->asRoute, psWalker->sFrom, psWalker->sGoal);
	StartLeg(psWalker, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The next part of the trip, or its end.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartLeg(SCityWalker* psWalker, uint16 uiRoute)
{
	SRouteLeg*	psLeg;

	psWalker->uiRoute = uiRoute;
	psWalker->uiStep = 0;
	if (IsThere(psWalker))
	{
		psWalker->iHidden = 0;
		return;
	}
	psLeg = GetLeg(psWalker);
	switch (psLeg->uiKind)
	{
	case RL_Indoors:
		StartIndoors(psWalker, psLeg->sFrom, psLeg->sTo);
		return;
	case RL_Over:
		StartOver(psWalker);
		return;
	case RL_Ride:
		StartRide(psWalker);
		return;
	default:
		StartStreet(psWalker);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Through a building.  Someone who has been walking goes on to where it begins from where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo)
{
	SIndoorStep	sStep;
	SInt32Vec2	sFine;
	bool		bOnFoot;

	bOnFoot = IsGoingOn(psWalker);
	if ((!IsShown(sFrom) && !IsShown(sTo)) || !mpcWays->FindWay(&psWalker->asIndoors, sFrom, sTo))
	{
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = GetHiddenTicks(psWalker, sFrom, sTo);
		return;
	}
	sFine = GetPlaceFine(sFrom);
	if (bOnFoot)
	{
		sStep.sPlace = sFine;
		sStep.iStorey = (int16)GetPlaceStorey(sFrom);
		sStep.bLift = false;
		psWalker->asIndoors.InsertAt(&sStep, 0);
	}
	else
	{
		psWalker->sPlace.Init(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(sFrom)));
	}
	psWalker->uiLeg = WK_Indoors;
	psWalker->iStorey = (int16)GetPlaceStorey(sFrom);
	psWalker->iHidden = 0;
	if (psWalker->asIndoors.IsEmpty())
	{
		StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
		return;
	}
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// How long it takes through a building where nobody's looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo) { return mpcWays->GetFar(sFrom, sTo) * WALK_UNITS / GetPace(psWalker) + 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's out of sight in a building that has come to be watched is seen as far through it as they'd have got.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindHidden(void)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	uint16			uiWho;
	size			ui;
	int32			iTicks;

	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		psWalker = Get(uiWho);
		if ((psWalker->uiLeg != WK_Hidden) || (GetLeg(psWalker)->uiKind != RL_Indoors))
		{
			continue;
		}
		psLeg = GetLeg(psWalker);
		if (!IsShown(psLeg->sFrom) && !IsShown(psLeg->sTo))
		{
			continue;
		}
		iTicks = GetHiddenTicks(psWalker, psLeg->sFrom, psLeg->sTo) - psWalker->iHidden;
		StartIndoors(psWalker, psLeg->sFrom, psLeg->sTo);
		if (psWalker->uiLeg == WK_Hidden)
		{
			psWalker->iHidden = Greater(psWalker->iHidden - iTicks, 1);		//There's no way to be seen on.
		}
		else
		{
			Advance(uiWho, iTicks);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a walkway, in sight, or through a bridge that's closed in.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartOver(SCityWalker* psWalker)
{
	SRouteLeg*		psLeg;
	SRouteCrossing*	psCrossing;
	SInt32Vec2		sFine;

	psLeg = GetLeg(psWalker);
	psCrossing = mpcRoutes->GetCrossing(psLeg->uiCrossing);
	if ((psCrossing->sCrossing.uiProp != PR_Walkway) || (!IsShown(psLeg->sFrom) && !IsShown(psLeg->sTo)))
	{
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = GetCrossingWidth(&psCrossing->sCrossing) * TRAFFIC_CELL / GetPace(psWalker) + 1;
		return;
	}
	if (!IsOnFoot(psWalker))
	{
		sFine = GetPlaceFine(psLeg->sFrom);
		psWalker->sPlace.Init(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(psLeg->sFrom)));
	}
	psWalker->uiLeg = WK_Over;
	psWalker->iStorey = psCrossing->sCrossing.uiStorey;
	psWalker->iHidden = 0;
	TakeStepOver(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// To the walkway's game cell that uiStep is, 0 being the first they come to.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeStepOver(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iWide;

	psLeg = GetLeg(psWalker);
	iWide = GetCrossingWidth(&mpcRoutes->GetCrossing(psLeg->uiCrossing)->sCrossing);
	psWalker->sNext = mpcRoutes->GetSpotOver(psLeg->uiCrossing, psLeg->bBack ? iWide - 1 - psWalker->uiStep : psWalker->uiStep + 1);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone for whom there's no way gets there all the same, unseen.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartStreet(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	bool		bOnFoot;

	psLeg = GetLeg(psWalker);
	if (!mpcPaths->FindWay(&psWalker->asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo)))
	{
		psWalker->asWay.ReInit();
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = NO_WAY_TICKS;
		return;
	}
	bOnFoot = IsGoingOn(psWalker) || ((psWalker->uiRoute > 0) && (psWalker->uiLeg == WK_GettingOff));
	if ((psWalker->uiRoute == 0) && bOnFoot && (psWalker->asWay.NumElements() > 1) && ((mpcTraffic == NULL) || !mpcTraffic->IsOnCrossing(*psWalker->asWay.Get(1))))
	{
		psWalker->uiStep = 1;		//Not back to where the game cell they're in is walked through.
	}
	psWalker->sNext = mpcPaths->GetSpot(*psWalker->asWay.Get(psWalker->uiStep), psWalker->sKeep);
	if (!bOnFoot)
	{
		psWalker->sPlace = psWalker->sNext;
	}
	psWalker->uiLeg = WK_Street;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// The way they're walking.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Face(SCityWalker* psWalker)
{
	int32	iX;
	int32	iY;

	iX = psWalker->sNext.x - psWalker->sPlace.x;
	iY = psWalker->sNext.y - psWalker->sPlace.y;
	if ((iX == 0) && (iY == 0))
	{
		return;
	}
	psWalker->uiFacing = (uint8)((abs(iX) >= abs(iY)) ? ((iX >= 0) ? CS_East : CS_West) : ((iY >= 0) ? CS_South : CS_North));
}


//////////////////////////////////////////////////////////////////////////
//
// To the step that uiStep is.  In the lift they're out of sight.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeIndoorStep(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;

	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	psWalker->sNext.Init(psStep->sPlace.x * WALK_UNITS + WALK_UNITS / 2, psStep->sPlace.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(psStep->sPlace, psStep->iStorey));
	if (psStep->bLift)
	{
		psWalker->iHidden = INDOOR_LIFT_TICKS + INDOOR_LIFT_STOREY * abs(psStep->iStorey - psWalker->iStorey);
		psWalker->sPlace = psWalker->sNext;
	}
	psWalker->iStorey = psStep->iStorey;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// What comes after the place they've got to.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeStep(SCityWalker* psWalker)
{
	size	uiSteps;

	switch (psWalker->uiLeg)
	{
	case WK_Indoors:	uiSteps = psWalker->asIndoors.NumElements();																		break;
	case WK_Over:		uiSteps = (size)GetCrossingWidth(&mpcRoutes->GetCrossing(GetLeg(psWalker)->uiCrossing)->sCrossing) - 1;	break;
	default:			uiSteps = psWalker->asWay.NumElements();																			break;
	}
	psWalker->uiStep++;
	if (psWalker->uiStep >= uiSteps)
	{
		StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
	}
	else if (psWalker->uiLeg == WK_Indoors)
	{
		TakeIndoorStep(psWalker);
	}
	else if (psWalker->uiLeg == WK_Over)
	{
		TakeStepOver(psWalker);
	}
	else
	{
		psWalker->sNext = mpcPaths->GetSpot(*psWalker->asWay.Get(psWalker->uiStep), psWalker->sKeep);
		Face(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at a kerb and can't cross the road yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::MustWait(SCityWalker* psWalker)
{
	return (mpcTraffic != NULL) && (psWalker->uiLeg == WK_Street) && ((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements()) &&
		!mpcTraffic->CanCross(*psWalker->asWay.Get(psWalker->uiStep), *psWalker->asWay.Get(psWalker->uiStep + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Along the way by as much as iPace.  A step to one side is made with the step on, so a distance is the longer of the two
// ways.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Walk(SCityWalker* psWalker, int32 iPace)
{
	while ((iPace > 0) && !IsThere(psWalker) && IsOnFoot(psWalker))
	{
		iPace = Step(psWalker, iPace);
		if ((iPace < 0) || MustWait(psWalker))
		{
			return;
		}
		TakeStep(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Towards sNext.  Returns how much of iPace is left when they're there, or -1 if they aren't yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::Step(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec3	sLeft;
	int32		iFar;

	sLeft.Init(psWalker->sNext.x - psWalker->sPlace.x, psWalker->sNext.y - psWalker->sPlace.y, psWalker->sNext.z - psWalker->sPlace.z);
	iFar = Greater(abs(sLeft.x), abs(sLeft.y));
	if (iFar <= iPace)
	{
		psWalker->sPlace = psWalker->sNext;
		psWalker->uiWalked += (uint32)iFar;
		return iPace - iFar;
	}
	psWalker->sPlace.Init(psWalker->sPlace.x + sLeft.x * iPace / iFar, psWalker->sPlace.y + sLeft.y * iPace / iFar, psWalker->sPlace.z + sLeft.z * iPace / iFar);
	psWalker->uiWalked += (uint32)iPace;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// To somewhere near the stop, or up on the platform, to wait.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartRide(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SInt32Vec2	sFoot;

	pcRides = mpcRoutes->GetRides();
	sFoot = GetPlaceCell(GetLeg(psWalker)->sFrom);
	if (!IsOnFoot(psWalker))
	{
		psWalker->sPlace = mpcPaths->GetSpot(sFoot, psWalker->sKeep);
	}
	psWalker->uiStep = 0;
	psWalker->sNext = pcRides->GetTurn(pcRides->FindStop(GetLeg(psWalker)->uiLine, GetLeg(psWalker)->uiCall), sFoot, 0, GetWho(psWalker), psWalker->sKeep);
	psWalker->uiLeg = WK_AtStop;
	psWalker->uiRide = CITY_NONE;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of waiting, getting on, being carried along or getting off.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Ride(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;

	pcRides = mpcRoutes->GetRides();
	psLeg = GetLeg(psWalker);
	switch (psWalker->uiLeg)
	{
	case WK_AtStop:
		WaitForRide(psWalker);
		return;
	case WK_GettingOn:
		pcRides->Hold(psWalker->uiRide);
		if ((Step(psWalker, GetPace(psWalker)) >= 0) || (pcRides->FindStanding(psLeg->uiLine, psLeg->uiCall) != psWalker->uiRide))
		{
			psWalker->uiLeg = WK_Riding;
		}
		return;
	case WK_Riding:
		if ((pcRides->FindStanding(psLeg->uiLine, psLeg->uiCallTo) == psWalker->uiRide) && ((miTick + GetWho(psWalker)) % RIDE_OFF_TICKS == 0))
		{
			LeaveRide(psWalker);
		}
		return;
	default:
		GoDown(psWalker);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're where they wait, or go on up to it, and get on as soon as they can.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::WaitForRide(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	SInt32Vec2	sFoot;
	uint16		uiStop;
	uint16		uiRide;
	int32		iTurns;

	pcRides = mpcRoutes->GetRides();
	psLeg = GetLeg(psWalker);
	sFoot = GetPlaceCell(psLeg->sFrom);
	uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCall);
	iTurns = pcRides->NumTurns(uiStop);
	uiRide = (psWalker->uiStep == iTurns - 1) ? pcRides->FindStanding(psLeg->uiLine, psLeg->uiCall) : (uint16)CITY_NONE;
	if ((uiRide != CITY_NONE) && pcRides->GetOn(uiRide))
	{
		psWalker->uiRide = uiRide;
		psWalker->uiLeg = WK_GettingOn;
		psWalker->sNext = pcRides->GetDoors(uiStop, sFoot, GetWho(psWalker), psWalker->sKeep);
		Face(psWalker);
	}
	else if (Step(psWalker, GetPace(psWalker)) >= 0)
	{
		if (psWalker->uiStep == iTurns - 1)
		{
			psWalker->uiFacing = pcRides->GetStop(uiStop)->uiFacing;
			return;
		}
		psWalker->uiStep++;
		psWalker->sNext = pcRides->GetTurn(uiStop, sFoot, psWalker->uiStep, GetWho(psWalker), psWalker->sKeep);
		Face(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They get off a few at a time, on to the pavement or on to a platform.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LeaveRide(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	uint16		uiStop;

	pcRides = mpcRoutes->GetRides();
	psLeg = GetLeg(psWalker);
	pcRides->GetOff(psWalker->uiRide);
	uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCallTo);
	if (pcRides->NumTurns(uiStop) == 1)
	{
		StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
		return;
	}
	psWalker->uiLeg = WK_GettingOff;
	psWalker->uiStep = (uint16)pcRides->NumTurns(uiStop);
	psWalker->sPlace = pcRides->GetDoors(uiStop, GetPlaceCell(psLeg->sTo), GetWho(psWalker), psWalker->sKeep);
	psWalker->sNext = psWalker->sPlace;
	GoDown(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// By the same turns as they'd come up by, the last first.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GoDown(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;

	if (Step(psWalker, GetPace(psWalker)) < 0)
	{
		return;
	}
	if (psWalker->uiStep == 0)
	{
		StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
		return;
	}
	pcRides = mpcRoutes->GetRides();
	psLeg = GetLeg(psWalker);
	psWalker->uiStep--;
	psWalker->sNext = pcRides->GetTurn(pcRides->FindStop(psLeg->uiLine, psLeg->uiCallTo), GetPlaceCell(psLeg->sTo), psWalker->uiStep, GetWho(psWalker), psWalker->sKeep);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has been on their way for some time already: they've ridden it all, or are on something that's between the
// two stops now, or still wait.  Returns how many of the ticks that took.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::SkipRide(SCityWalker* psWalker, int32 iTicks)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	int32		iRide;

	pcRides = mpcRoutes->GetRides();
	psLeg = GetLeg(psWalker);
	iRide = pcRides->GetRideTicks(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo);
	if (iRide <= iTicks)
	{
		StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
		return iRide;
	}
	psWalker->uiRide = pcRides->FindBetween(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo);
	if ((psWalker->uiRide != CITY_NONE) && pcRides->GetOn(psWalker->uiRide))
	{
		psWalker->uiLeg = WK_Riding;
	}
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has just been started has been on their way for so long already.  True if they're there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Advance(uint16 uiWho, int32 iTicks)
{
	SCityWalker*	psWalker;
	int32			iSkip;

	psWalker = Get(uiWho);
	if (psWalker->uiLeg == WK_Waiting)
	{
		Begin(uiWho);
	}
	while ((iTicks > 0) && !IsThere(psWalker))
	{
		if (IsOnRide(psWalker) && (iTicks > 1))
		{
			iTicks -= SkipRide(psWalker, iTicks);
		}
		else if (IsOnRide(psWalker))
		{
			Ride(psWalker);
			iTicks--;
		}
		else if (psWalker->iHidden > 0)
		{
			iSkip = Lesser(psWalker->iHidden, iTicks);
			psWalker->iHidden -= iSkip;
			iTicks -= iSkip;
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Hidden))
			{
				StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
			}
		}
		else
		{
			Walk(psWalker, GetPace(psWalker));
			iTicks--;
		}
	}
	return IsThere(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second of walking.  Those who've got to where they were going are put in pauiArrived, and walk no
// more.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Tick(CArrayTemplate<uint16>* pauiArrived)
{
	uint16	uiWho;
	size	ui;
	int32	iWays;

	pauiArrived->ReInit();
	miTick++;
	iWays = 0;
	for (ui = 0; (ui < mauiWaiting.NumElements()) && (iWays < WALKER_WAYS_EACH_TICK); ui++)
	{
		uiWho = *mauiWaiting.Get(ui);
		if (Get(uiWho)->uiLeg == WK_Waiting)
		{
			Begin(uiWho);
			iWays++;
		}
	}
	mauiWaiting.RemoveRange(0, ui);

	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		uiWho = *mauiWalking.Get(ui - 1);
		if ((Get(uiWho)->uiLeg != WK_Waiting) && Advance(uiWho, 1))
		{
			Get(uiWho)->uiLeg = WK_None;
			mauiWalking.RemoveAt(ui - 1, false);
			pauiArrived->Add(&uiWho);
		}
	}
	TellTraffic();
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone who's on their way is as behaviour has it, somewhere they could set off from again.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityWalkers::GetPlace(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SPlace			sPlace;

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Indoors))
	{
		sPlace = MakeCityPlace(SInt32Vec2(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS), psWalker->iStorey);
		if ((psWalker->uiLeg == WK_Street) || (mpcWays->GetDoorOf(sPlace) != CITY_NONE))
		{
			return sPlace;
		}
	}
	if ((psWalker->uiLeg == WK_AtStop) && !IsOnPlatform(psWalker) && mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL))
	{
		return GetStreetPlace(SInt32Vec2(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL));
	}
	if (psWalker->uiLeg == WK_Riding)
	{
		return GetStreetPlace(mpcRoutes->GetRides()->GetLastStop(GetLeg(psWalker)->uiLine, psWalker->uiRide, GetLeg(psWalker)->uiCall));
	}
	if ((psWalker->uiLeg == WK_Waiting) || (psWalker->uiRoute == 0) || IsThere(psWalker))
	{
		return psWalker->sFrom;
	}
	return psWalker->asRoute.Get(psWalker->uiRoute - 1)->sTo;	//Where this part began.
}


//////////////////////////////////////////////////////////////////////////
//
// Who's on the crossings, and who has just been let onto one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TellTraffic(void)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sCell;
	SInt32Vec2		sGoing;
	size			ui;

	if (mpcTraffic == NULL)
	{
		return;
	}
	mpcTraffic->ClearPeople();
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		psWalker = Get(*mauiWalking.Get(ui));
		if (psWalker->uiLeg == WK_Street)
		{
			//The next they're in, which is after the one they're stepping into if they're already there.
			sCell.Init(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL);
			sGoing.Init(psWalker->sNext.x / TRAFFIC_CELL, psWalker->sNext.y / TRAFFIC_CELL);
			if ((sCell.x == sGoing.x) && (sCell.y == sGoing.y) && (mpcTraffic->IsOnCrossing(sCell)) && ((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements()))
			{
				sGoing = *psWalker->asWay.Get(psWalker->uiStep + 1);
			}
			mpcTraffic->AddPerson(sCell, sGoing);
		}
	}
}
