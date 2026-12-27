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
#define PACE_SLOWEST			17		//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST			24
#define SHUNS_MARKED			255		//Only where there's trouble now.
#define OTHER_WAY_MOST			16		//Game cells that a way round trouble is longer by.
#define KEEP_FIRST				2		//The fine cells of a game cell that people keep to, clear of walls and kerbs.
#define KEEP_LAST				5
#define NO_WAY_TICKS			600		//What a way that can't be found takes.
#define GOING_ON_FAR			2		//Fine cells.
#define STRAIGHT_FAR			24		//Game cells: the longest line that a way along the streets is straightened to.
#define FACE_KEPT				5		//They face as they did for as long as that way's at least 4 of so many parts of the other.
#define LANE_ON_STAIR			64		//How far to each side there's room on a flight,
#define LANE_ON_WALKWAY			96		//and on a walkway.
#define STOOD_TICKS				2		//Until they don't look as if they walk.
#define STOOD_MOST				10000
#define CUT_WAIT				160		//Ticks that someone waits for a gap, before they go round by a crossing.


static_assert((WALK_CELL_TICKS * PACE_SLOWEST <= TRAFFIC_CELL) && (WALK_CELL_TICKS * PACE_FASTEST >= TRAFFIC_CELL), "How long a game cell takes is reckoned for somebody who's neither the slowest nor the fastest.");


//////////////////////////////////////////////////////////////////////////
//
// Going nowhere yet.  Where they keep to on a pavement and how fast they walk are theirs for good.
//
//////////////////////////////////////////////////////////////////////////
void SCityWalker::Init(CRandom* pcRandom)
{
	asRoute.Init();
	asWay.Init();
	asIndoors.Init();
	asRoom.Init();
	sFrom.Init(0, 0);
	sGoal.Init(0, 0);
	sPlace.Init(0, 0, 0);
	sNext.Init(0, 0, 0);
	sLineFrom.Init(0, 0, 0);
	sLineTo.Init(0, 0, 0);
	sKeep.x = pcRandom->Next(KEEP_FIRST, KEEP_LAST);
	sKeep.y = pcRandom->Next(KEEP_FIRST, KEEP_LAST);
	uiWalked = 0;
	iHidden = 0;
	bUnseen = false;
	uiRoute = 0;
	uiRide = CITY_NONE;
	uiStep = 0;
	iStorey = 0;
	uiLeg = WK_None;
	uiBeside = PASS_NONE;
	uiPaceMost = 0;
	uiShuns = 0;
	bStill = false;
	uiPace = (uint8)pcRandom->Next(PACE_SLOWEST, PACE_FASTEST);
	uiFacing = CS_South;
	bRunning = false;
	uiRoadFrom = 0;
	uiCutsFrom = 0;
	bGoingOn = false;
	iStopped = -1;
	uiStood = 0;
	uiWaited = 0;
	uiRoom = 0;
	sPassing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityWalker::Kill(void)
{
	asRoom.Kill();
	asIndoors.Kill();
	asWay.Kill();
	asRoute.Kill();
}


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
	mcPassing.Init();
	mcTurns.Init();
	masStanders.Init();
	masBlocked.Init();
	masShoves.Init();
	masRound.Init();
	masOther.Init();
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
		masWalkers.Get(ui)->Kill();
	}
	masRound.Kill();
	masOther.Kill();
	masShoves.Kill();
	masBlocked.Kill();
	masStanders.Kill();
	mcTurns.Kill();
	mcPassing.Kill();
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
	CRandom	cRandom;
	size	ui;

	Kill();
	Init();
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRoutes = pcRoutes;
	mpcTraffic = pcTraffic;
	cRandom.Init(uiSeed);
	for (ui = 0; ui < uiPeople; ui++)
	{
		masWalkers.Add()->Init(&cRandom);
	}
	cRandom.Kill();
	mcPassing.Make(uiPeople);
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
bool CCityWalkers::IsShown(SPlace sPlace) { return IsCellShown(GetPlaceCell(sPlace)); }
bool CCityWalkers::IsCellShown(SInt32Vec2 sCell) { return GetLongerWay(sCell, msShown) <= miShownFar; }


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's on their way is somewhere they'd be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsSeen(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return IsOnFoot(psWalker) || (IsBeside(uiWho) && !psWalker->bUnseen) || ((psWalker->uiLeg == WK_Waiting) && psWalker->bGoingOn) || (IsOnRide(psWalker) && (psWalker->uiLeg != WK_Riding));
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
	if (IsBeside(uiWho))
	{
		return IsCrossing(psWalker->uiBeside);
	}
	return (psWalker->uiLeg == WK_Street) && (IsInTraffic(GetWalkCell(GetLine(psWalker))) || IsInTraffic(GetWalkCell(psWalker->sNext)));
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
	if (IsBeside(uiWho))
	{
		return IsAboard(psWalker->uiBeside);
	}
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
		(((abs(GetLine(psWalker).x / WALK_UNITS - sFine.x) <= GOING_ON_FAR) && (abs(GetLine(psWalker).y / WALK_UNITS - sFine.y) <= GOING_ON_FAR)) || IsLineInRoad(psWalker));
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sTo;
	psWalker->uiLeg = WK_Waiting;
	psWalker->iHidden = 0;
	psWalker->uiWalked = psWalker->bGoingOn ? psWalker->uiWalked : 0;
	psWalker->uiStood = psWalker->bGoingOn ? psWalker->uiStood : (uint16)0;
	psWalker->uiWaited = 0;
	psWalker->sPassing.EndMeeting();
	EndRoadside(psWalker);		//Their new way takes them up from it.
	psWalker->uiPaceMost = 0;
	psWalker->bStill = false;
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	mauiWalking.Add(&uiWho);
	mauiWaiting.Add(&uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// How far they go in a tick, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetPace(SCityWalker* psWalker)
{
	if ((psWalker->uiPaceMost != 0) && !DoesRun(psWalker))
	{
		return Lesser(psWalker->uiPaceMost, psWalker->uiPace);
	}
	return GetPaceAlone(psWalker);
}
int32 CCityWalkers::GetPaceAlone(SCityWalker* psWalker) { return DoesRun(psWalker) ? psWalker->uiPace * RUN_FASTER : psWalker->uiPace; }
void CCityWalkers::SetRunning(uint16 uiWho, bool bRunning) { Get(uiWho)->bRunning = bRunning; }
void CCityWalkers::SetShuns(uint16 uiWho, uint8 uiShuns) { Get(uiWho)->uiShuns = uiShuns; }
bool CCityWalkers::IsStill(uint16 uiWho) { return IsWalking(uiWho) && Get(uiWho)->bStill; }
void CCityWalkers::FaceWhat(uint16 uiWho, SInt32Vec3 sPlace) { FaceTo(Get(uiWho), sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// They stand where they are until they're told otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetStill(uint16 uiWho, bool bStill)
{
	if (Get(uiWho)->bStill && !bStill)
	{
		Face(Get(uiWho));
	}
	Get(uiWho)->bStill = bStill;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Stop(uint16 uiWho)
{
	SCityWalker*	psWalker;
	size			ui;

	if (!IsWalking(uiWho))
	{
		return;
	}
	psWalker = Get(uiWho);
	if ((psWalker->uiLeg == WK_GettingOn) || (psWalker->uiLeg == WK_Riding))
	{
		mpcRoutes->GetRides()->GetOff(psWalker->uiRide);
	}
	if (IsOnFoot(psWalker) || (IsBeside(uiWho) && !psWalker->bUnseen))
	{
		psWalker->iStopped = miTick;
	}
	if (IsBeside(uiWho))
	{
		Get(psWalker->uiBeside)->uiPaceMost = 0;
		psWalker->uiBeside = PASS_NONE;
		psWalker->bUnseen = false;
	}
	psWalker->uiLeg = WK_None;
	psWalker->asRoute.ReInit();
	psWalker->uiRoute = 0;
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
	psWalker->asRoom.ReInit();
	psWalker->sPassing.uiState = PS_None;
	EndRoadside(psWalker);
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
// They're at the end of the leg that they're on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::NextLeg(SCityWalker* psWalker) { StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1)); }


//////////////////////////////////////////////////////////////////////////
//
// They're out of sight for the whole of the leg, which has to take a tick at least: it's when the last one's over that they go on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Hide(SCityWalker* psWalker, int32 iTicks)
{
	psWalker->uiLeg = WK_Hidden;
	psWalker->iHidden = Greater(iTicks, 1);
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
		Hide(psWalker, GetHiddenTicks(psWalker, sFrom, sTo));
		return;
	}
	if (bOnFoot)
	{
		sStep = MakeFootStep(sFrom);
		psWalker->asIndoors.InsertAt(&sStep, 0);
	}
	else
	{
		sFine = GetPlaceFine(sFrom);
		Put(psWalker, GetFineMiddle(sFine, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(sFrom))));
	}
	psWalker->uiLeg = WK_Indoors;
	psWalker->iStorey = (int16)GetPlaceStorey(sFrom);
	psWalker->iHidden = 0;
	if (psWalker->asIndoors.IsEmpty())
	{
		NextLeg(psWalker);
		return;
	}
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// How long it takes through a building where nobody's looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo) { return mpcWays->GetFar(sFrom, sTo) * WALK_UNITS / GetPaceAlone(psWalker) + 1; }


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
		if ((psWalker->uiLeg != WK_Hidden) || IsThere(psWalker) || (GetLeg(psWalker)->uiKind != RL_Indoors))	//Whoever's there has no leg any more.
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
			Hide(psWalker, psWalker->iHidden - iTicks);		//There's no way to be seen on.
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
		Hide(psWalker, GetCrossingWidth(&psCrossing->sCrossing) * TRAFFIC_CELL / GetPace(psWalker) + 1);
		return;
	}
	if (!IsOnFoot(psWalker))
	{
		sFine = GetPlaceFine(psLeg->sFrom);
		Put(psWalker, GetFineMiddle(sFine, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(psLeg->sFrom))));
	}
	psWalker->uiLeg = WK_Over;
	psWalker->iStorey = psCrossing->sCrossing.uiStorey;
	psWalker->iHidden = 0;
	psWalker->sNext = GetStepSpot(psWalker, psWalker->uiStep);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps the leg that they're on has, and where one of them is.  Of a walkway it's each game cell that they come to in turn.
//
//////////////////////////////////////////////////////////////////////////
size CCityWalkers::NumSteps(SCityWalker* psWalker)
{
	switch (psWalker->uiLeg)
	{
	case WK_Indoors:
		return psWalker->asIndoors.NumElements();
	case WK_Over:
		return (size)GetCrossingWidth(&mpcRoutes->GetCrossing(GetLeg(psWalker)->uiCrossing)->sCrossing) - 1;
	default:
		return psWalker->asWay.NumElements();
	}
}
SInt32Vec3 CCityWalkers::GetStepSpot(SCityWalker* psWalker, size uiStep)
{
	SIndoorStep*	psStep;

	switch (psWalker->uiLeg)
	{
	case WK_Indoors:
		psStep = psWalker->asIndoors.Get(uiStep);
		return GetFineMiddle(psStep->sPlace, mpcWays->GetFloorHeight(psStep->sPlace, psStep->iStorey));
	case WK_Over:
		return mpcRoutes->GetSpotOver(GetLeg(psWalker)->uiCrossing, GetLeg(psWalker)->bBack ? (int32)(NumSteps(psWalker) - uiStep) : (int32)uiStep + 1);
	default:
		return GetStreetSpot(psWalker, uiStep);
	}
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
	if (!mpcPaths->FindWay(&psWalker->asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo), psWalker->uiShuns))
	{
		psWalker->asWay.ReInit();
		Hide(psWalker, NO_WAY_TICKS);
		return;
	}
	bOnFoot = IsGoingOn(psWalker) || ((psWalker->uiRoute > 0) && (psWalker->uiLeg == WK_GettingOff));
	LayWay(psWalker, (psWalker->uiRoute == 0) && bOnFoot);
	if (!bOnFoot)
	{
		Put(psWalker, psWalker->sNext);
	}
	psWalker->uiLeg = WK_Street;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Its game cells are found: which of them they walk to in straight lines, and the first.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LayWay(SCityWalker* psWalker, bool bSkipFirst)
{
	if (bSkipFirst && (psWalker->asWay.NumElements() > 1) && !IsInTraffic(*psWalker->asWay.Get(1)) && !IsLineInRoad(psWalker))
	{
		psWalker->asWay.RemoveAt(0);	//Not back to where the game cell they're in is walked through.
	}
	CutAcross(psWalker);
	Straighten(&psWalker->asWay, GetMiddle(psWalker));
	psWalker->sNext = GetStreetSpot(psWalker, 0);
	psWalker->sPassing.bRoadRuns = IsLineInRoad(psWalker);		//They get off the road first, if that's where they thought better of it.
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells along the streets to the end of this part of the trip.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetWayLeft(SCityWalker* psWalker)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sTo;
	size		ui;
	int32		iFar;

	sAt = GetWalkCell(psWalker->sPlace);
	iFar = 0;
	for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
	{
		sTo = *psWalker->asWay.Get(ui);
		iFar += GetCellsApart(sTo, sAt);
		sAt = sTo;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Turns off along the streets so as not to go by trouble that's marked.  False if there's no such way, or it's a lot longer, and they
// go on as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoAnotherWay(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	SInt32Vec2		sCell;
	size			ui;

	psWalker = Get(uiWho);
	sCell = GetWalkCell(psWalker->sPlace);
	if (!IsOnFoot(psWalker) || (psWalker->uiLeg != WK_Street) || !mpcPaths->IsWalkable(sCell.x, sCell.y) || ((mpcTraffic != NULL) && mpcTraffic->IsOnCrossing(sCell)))
	{
		return false;
	}
	psLeg = GetLeg(psWalker);
	if (!mpcPaths->FindWay(&masOther, sCell, GetPlaceCell(psLeg->sTo), (psWalker->uiShuns != 0) ? psWalker->uiShuns : (uint8)SHUNS_MARKED) || ((int32)masOther.NumElements() > GetWayLeft(psWalker) + OTHER_WAY_MOST))
	{
		return false;
	}
	for (ui = 1; ui < masOther.NumElements(); ui++)
	{
		if (mpcPaths->IsMarked(*masOther.Get(ui)))
		{
			return false;
		}
	}
	TakeWay(psWalker, sCell);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On along masOther from where they are, in sCell.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeWay(SCityWalker* psWalker, SInt32Vec2 sCell)
{
	GetLeg(psWalker)->sFrom = GetStreetPlace(sCell);
	psWalker->asWay.ReInit();
	psWalker->asWay.InsertArrayAfterEnd(&masOther);
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->uiRoom = 0;
	psWalker->sPassing.uiState = PS_None;
	LayWay(psWalker, true);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's left of the street or the building they're in takes them within so many WALK_UNITS of a place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsWayNear(uint16 uiWho, SInt32Vec3 sPlace, int32 iFar)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sAt;
	SInt32Vec3		sTo;
	SInt32Vec2		sCell;
	size			ui;
	int32			iSteps;
	int32			i;

	psWalker = Get(uiWho);
	if (!IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Over))
	{
		return false;
	}
	sAt = psWalker->sPlace;
	for (ui = psWalker->uiStep; ui < NumSteps(psWalker); ui++)
	{
		if (psWalker->uiLeg == WK_Street)
		{
			sCell = *psWalker->asWay.Get(ui);
			sTo.Init(sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2, sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2, 0);
		}
		else if (psWalker->asIndoors.Get(ui)->iStorey == psWalker->iStorey)
		{
			sTo = GetFineMiddle(psWalker->asIndoors.Get(ui)->sPlace, psWalker->sPlace.z);
		}
		else
		{
			return false;
		}
		iSteps = GetWalkFar(sTo, sAt) / (TRAFFIC_CELL / 2) + 1;
		for (i = 1; i <= iSteps; i++)
		{
			if (GetWalkFar(SInt32Vec3(sAt.x + (sTo.x - sAt.x) * i / iSteps, sAt.y + (sTo.y - sAt.y) * i / iSteps, sAt.z), sPlace) <= iFar)
			{
				return true;
			}
		}
		sAt = sTo;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The way they're walking, and not the way they step aside.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Face(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;

	sLine = GetLine(psWalker);
	FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + psWalker->sNext.x - sLine.x, psWalker->sPlace.y + psWalker->sNext.y - sLine.y, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Towards somewhere.  They turn as seldom as they can: a way that's nearly as much along as across doesn't turn them.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FaceTo(SCityWalker* psWalker, SInt32Vec3 sPlace)
{
	int32	iX;
	int32	iY;
	bool	bAlongX;

	iX = sPlace.x - psWalker->sPlace.x;
	iY = sPlace.y - psWalker->sPlace.y;
	if ((iX == 0) && (iY == 0))
	{
		return;
	}
	if (IsAlongX(psWalker->uiFacing))
	{
		bAlongX = abs(iX) * FACE_KEPT >= abs(iY) * (FACE_KEPT - 1);
	}
	else
	{
		bAlongX = abs(iX) * (FACE_KEPT - 1) > abs(iY) * FACE_KEPT;
	}
	psWalker->uiFacing = (uint8)GetSideOn(bAlongX, (bAlongX ? iX : iY) < 0);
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
	psWalker->sNext = GetStepSpot(psWalker, psWalker->uiStep);
	if (psStep->bLift)
	{
		psWalker->iHidden = INDOOR_LIFT_TICKS + INDOOR_LIFT_STOREY * abs(psStep->iStorey - psWalker->iStorey);
		Put(psWalker, psWalker->sNext);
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
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	psWalker->uiStep++;
	psWalker->uiRoom = GetRoomOf(psWalker, psWalker->uiStep);
	if (psWalker->uiStep >= NumSteps(psWalker))
	{
		NextLeg(psWalker);
	}
	else if (psWalker->uiLeg == WK_Indoors)
	{
		TakeIndoorStep(psWalker);
	}
	else
	{
		psWalker->sNext = GetStepSpot(psWalker, psWalker->uiStep);
		if ((psWalker->uiLeg == WK_Street) && (psWalker->sPassing.uiRoadside == RO_None))
		{
			//Whoever crosses where there's no crossing runs, until they're over.
			sFrom = *psWalker->asWay.Get(psWalker->uiStep - 1);
			sTo = *psWalker->asWay.Get(psWalker->uiStep);
			psWalker->sPassing.bRoadRuns = mpcPaths->IsRoad(sTo.x, sTo.y) || mpcPaths->IsRoad(sFrom.x, sFrom.y);
		}
		Face(psWalker);
	}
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
// So much of a length as iFar is of iWhole.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPart(int32 iLength, int32 iFar, int32 iWhole) { return (int32)((int64)iLength * iFar / iWhole); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're still on the straight line that they set out along to sNext.  Each step's worked out from where it began, as
// little bits lost at every step would have them bow away from it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsOnLine(SCityWalker* psWalker, SInt32Vec3 sLine)
{
	SInt32Vec3	sWhole;
	int32		iFar;
	int32		iWhole;

	sWhole.Init(psWalker->sNext.x - psWalker->sLineFrom.x, psWalker->sNext.y - psWalker->sLineFrom.y, psWalker->sNext.z - psWalker->sLineFrom.z);
	iWhole = Greater(abs(sWhole.x), abs(sWhole.y));
	iFar = GetWalkFar(psWalker->sNext, sLine);
	return (psWalker->sLineTo.x == psWalker->sNext.x) && (psWalker->sLineTo.y == psWalker->sNext.y) && (psWalker->sLineTo.z == psWalker->sNext.z) && (iWhole >= iFar) && (iFar > 0) &&
		(abs(psWalker->sNext.x - GetPart(sWhole.x, iFar, iWhole) - sLine.x) <= 1) && (abs(psWalker->sNext.y - GetPart(sWhole.y, iFar, iWhole) - sLine.y) <= 1) && (abs(psWalker->sNext.z - GetPart(sWhole.z, iFar, iWhole) - sLine.z) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Towards sNext.  Returns how much of iPace is left when they're there, or -1 if they aren't yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::Step(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec3	sLine;
	SInt32Vec3	sLeft;
	SInt32Vec2	sAside;
	int32		iFar;
	int32		iWhole;

	sLine = GetLine(psWalker);
	sAside = psWalker->sPassing.sAside;
	sLeft.Init(psWalker->sNext.x - sLine.x, psWalker->sNext.y - sLine.y, psWalker->sNext.z - sLine.z);
	iFar = Greater(abs(sLeft.x), abs(sLeft.y));
	if (iFar <= iPace)
	{
		psWalker->sPlace.Init(psWalker->sNext.x + sAside.x, psWalker->sNext.y + sAside.y, psWalker->sNext.z);
		psWalker->uiWalked += (uint32)iFar;
		return iPace - iFar;
	}
	if (!IsOnLine(psWalker, sLine))
	{
		psWalker->sLineFrom = sLine;
		psWalker->sLineTo = psWalker->sNext;
	}
	sLeft.Init(psWalker->sNext.x - psWalker->sLineFrom.x, psWalker->sNext.y - psWalker->sLineFrom.y, psWalker->sNext.z - psWalker->sLineFrom.z);
	iWhole = Greater(abs(sLeft.x), abs(sLeft.y));
	iFar -= iPace;
	psWalker->sPlace.Init(psWalker->sNext.x - GetPart(sLeft.x, iFar, iWhole) + sAside.x, psWalker->sNext.y - GetPart(sLeft.y, iFar, iWhole) + sAside.y, psWalker->sNext.z - GetPart(sLeft.z, iFar, iWhole));
	psWalker->uiWalked += (uint32)iPace;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has just been started has been on their way for so long already.  True if they're there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Advance(uint16 uiWho, int32 iTicks) { return AdvanceBy(Get(uiWho), iTicks, false); }


//////////////////////////////////////////////////////////////////////////
//
// So many ticks of their way.  Among others, those who are seen look before they walk: whoever nobody has found those near them
// for yet stays where they are, and nobody steps out of a lift into somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers)
{
	uint16	uiWho;
	int32	iSkip;

	uiWho = GetWho(psWalker);
	if (IsBeside(uiWho))
	{
		return false;
	}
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
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Indoors) && bAmongOthers && !StepOut(psWalker))
			{
				psWalker->iHidden = 1;
			}
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Hidden))
			{
				NextLeg(psWalker);
			}
		}
		else
		{
			if (!bAmongOthers || !IsWatched(psWalker) || mcPassing.IsWalker(uiWho))
			{
				WalkAmong(psWalker);
			}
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
	SCityWalker*	psWalker;
	uint32			uiWalked;
	uint16			uiWho;
	size			ui;
	int32			iWays;
	bool			bThere;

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

	masBlocked.ReInit();
	masShoves.ReInit();
	if (miTick % PASS_LOOK_TICKS == 0)
	{
		LookAhead();
	}
	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		uiWho = *mauiWalking.Get(ui - 1);
		psWalker = Get(uiWho);
		uiWalked = psWalker->uiWalked;
		bThere = (psWalker->uiLeg != WK_Waiting) && AdvanceBy(psWalker, 1, true);
		psWalker->uiStood = (uint16)((psWalker->uiWalked != uiWalked) ? 0 : Lesser(psWalker->uiStood + 1, STOOD_MOST));
		if ((psWalker->uiStood == CUT_WAIT) && (psWalker->uiLeg == WK_Street) && IsAtCut(psWalker))
		{
			GoByCrossing(psWalker);
		}
		if (bThere)
		{
			Settle(psWalker);
			psWalker->uiLeg = WK_None;
			mauiWalking.RemoveAt(ui - 1, false);
			pauiArrived->Add(&uiWho);
		}
	}
	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		if (IsBeside(*mauiWalking.Get(ui - 1)))
		{
			KeepBeside(*mauiWalking.Get(ui - 1));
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
	size			ui;

	psWalker = Get(uiWho);
	if (IsBeside(uiWho) && IsWalking(psWalker->uiBeside))
	{
		sPlace = GetLinePlace(psWalker);
		if (!psWalker->bUnseen && (GetPassFar(GetLine(psWalker), GetLine(Get(psWalker->uiBeside))) > BESIDE_CATCH) && (mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL) || mpcWays->CanStand(sPlace)))
		{
			return sPlace;		//They haven't caught up yet.
		}
		return GetPlace(psWalker->uiBeside);
	}
	if ((psWalker->uiLeg == WK_Street) && IsLineInRoad(psWalker))
	{
		for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
		{
			if (!IsInTraffic(*psWalker->asWay.Get(ui)))
			{
				return GetStreetPlace(*psWalker->asWay.Get(ui));		//As good as over the road.
			}
		}
	}
	if ((psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Indoors))
	{
		sPlace = GetLinePlace(psWalker);
		if ((psWalker->uiLeg == WK_Street) || (mpcWays->GetDoorOf(sPlace) != CITY_NONE))
		{
			return sPlace;
		}
	}
	if ((psWalker->uiLeg == WK_AtStop) && !IsOnPlatform(psWalker) && mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL))
	{
		return GetStreetPlace(GetWalkCell(psWalker->sPlace));
	}
	if (psWalker->uiLeg == WK_Riding)
	{
		return GetStreetPlace(mpcRoutes->GetRides()->GetLastStop(GetLeg(psWalker)->uiLine, psWalker->uiRide, GetLeg(psWalker)->uiCall));
	}
	if ((psWalker->uiLeg == WK_Waiting) || (psWalker->uiRoute == 0))
	{
		return psWalker->sFrom;
	}
	return IsThere(psWalker) ? psWalker->sGoal : psWalker->asRoute.Get(psWalker->uiRoute - 1)->sTo;	//Where this part began.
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
			sCell = GetWalkCell(GetLine(psWalker));
			sGoing = GetWalkCell(psWalker->sNext);
			if ((sCell.x == sGoing.x) && (sCell.y == sGoing.y) && (mpcTraffic->IsOnCrossing(sCell)) && ((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements()))
			{
				sGoing = *psWalker->asWay.Get(psWalker->uiStep + 1);
			}
			if (IsNearKerb(psWalker))
			{
				sGoing = *psWalker->asWay.Get(psWalker->uiStep + 1);		//Nothing more sets out across the way they're coming.
			}
			mpcTraffic->AddPerson(sCell, sGoing);
			if ((psWalker->bRunning && mpcTraffic->IsOnCrossing(sCell)) || IsOffKerb(psWalker))
			{
				mpcTraffic->AddInRoad(GetFlat(psWalker->sPlace));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the line that they follow has them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityWalkers::GetLine(SCityWalker* psWalker) { return SInt32Vec3(psWalker->sPlace.x - psWalker->sPassing.sAside.x, psWalker->sPlace.y - psWalker->sPassing.sAside.y, psWalker->sPlace.z); }
SPlace CCityWalkers::GetLinePlace(SCityWalker* psWalker) { return MakeCityPlace(GetWalkFine(GetLine(psWalker)), psWalker->iStorey); }
bool CCityWalkers::IsStood(uint16 uiWho) { return (Get(uiWho)->uiStood >= STOOD_TICKS) || (Get(uiWho)->uiPaceMost == PACE_WAITS) || Get(uiWho)->bStill || (!IsBeside(uiWho) && (Get(uiWho)->sPlace.x == Get(uiWho)->sNext.x) && (Get(uiWho)->sPlace.y == Get(uiWho)->sNext.y)); }
void CCityWalkers::SetKeep(uint16 uiWho, int32 iKeep) { Get(uiWho)->sPassing.iKeep = (int16)iKeep; }
void CCityWalkers::ClearStanders(void) { masStanders.ReInit(); }
CCityPassing* CCityWalkers::GetPassing(void) { return &mcPassing; }
size CCityWalkers::NumBlocked(void) const { return masBlocked.NumElements(); }
SBlocked* CCityWalkers::GetBlocked(size uiBlocked) { return masBlocked.Get(uiBlocked); }


//////////////////////////////////////////////////////////////////////////
//
// Whether that's where vehicles drive, which it may be with their feet on the pavement.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsLineInRoad(SCityWalker* psWalker)
{
	SInt32Vec2	sCell;

	sCell = GetWalkCell(GetLine(psWalker));
	return mpcPaths->IsRoad(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who isn't on their way stands there, until ClearStanders.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::AddStander(uint16 uiWho, SInt32Vec3 sPlace)
{
	SStander*	psStander;

	psStander = masStanders.Add();
	psStander->uiWho = uiWho;
	psStander->sPlace = sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// They're on the line there, not beside it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Put(SCityWalker* psWalker, SInt32Vec3 sPlace)
{
	psWalker->sPlace = sPlace;
	Settle(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever line they follow from now on begins just where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Settle(SCityWalker* psWalker)
{
	psWalker->sPassing.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell of a game cell that their line goes by.  It's near the middle, as they keep to one side of it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetMiddle(SCityWalker* psWalker)
{
	return SInt32Vec2(PATTERN_SIZE / 2 - (psWalker->sKeep.x & 1), PATTERN_SIZE / 2 - (psWalker->sKeep.y & 1));
}
SInt32Vec3 CCityWalkers::GetStreetSpot(SCityWalker* psWalker, size uiStep) { return mpcPaths->GetSpot(*psWalker->asWay.Get(uiStep), GetMiddle(psWalker)); }


//////////////////////////////////////////////////////////////////////////
//
// Takes out the game cells of a way that it can go straight by.  Those of a crossing, and the ones before and after it, are
// stopped at and told to the traffic, so they stay.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Straighten(CArrayTemplate<SInt32Vec2>* pasWay, SInt32Vec2 sKeep)
{
	SInt32Vec3	sSpot;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	size		uiAt;
	size		uiFar;
	size		uiKept;
	size		uiNum;

	uiNum = pasWay->NumElements();
	uiKept = 0;
	for (uiAt = 0; uiAt < uiNum; uiAt = uiFar)
	{
		*pasWay->Get(uiKept) = *pasWay->Get(uiAt);
		uiKept++;
		uiFar = uiAt + 1;
		if (IsInTraffic(*pasWay->Get(uiAt)))
		{
			continue;
		}
		sSpot = mpcPaths->GetSpot(*pasWay->Get(uiAt), sKeep);
		sFrom = GetWalkFine(sSpot);
		while ((uiFar + 1 < uiNum) && (uiFar - uiAt < STRAIGHT_FAR))
		{
			sSpot = mpcPaths->GetSpot(*pasWay->Get(uiFar + 1), sKeep);
			sTo = GetWalkFine(sSpot);
			if (IsInTraffic(*pasWay->Get(uiFar + 1)) || !mpcPaths->IsStraight(sFrom, sTo))
			{
				break;
			}
			uiFar++;
		}
	}
	pasWay->RemoveRange(uiKept, uiNum);
}


//////////////////////////////////////////////////////////////////////////
//
// How much room there is all along the leg that they're on, from where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindRoom(SCityWalker* psWalker)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		uiSteps;
	size		ui;
	bool		bIndoors;

	psWalker->asRoom.ReInit();
	bIndoors = psWalker->uiLeg == WK_Indoors;
	uiSteps = NumSteps(psWalker);
	sFrom = GetLine(psWalker);
	for (ui = psWalker->uiStep; ui < uiSteps; ui++)
	{
		sTo = GetStepSpot(psWalker, ui);
		sFrom = (bIndoors && psWalker->asIndoors.Get(ui)->bLift) ? sTo : sFrom;
		AddRoom(psWalker, sFrom, sTo, (uint16)ui, bIndoors ? psWalker->asIndoors.Get(ui)->iStorey : 0, GetKnownRoom(psWalker, ui));
		sFrom = sTo;
	}
	psWalker->uiRoom = GetRoomOf(psWalker, psWalker->uiStep);
}


//////////////////////////////////////////////////////////////////////////
//
// How much there is to each side on the way to a step, or -1 if it's to be looked for.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetKnownRoom(SCityWalker* psWalker, size uiStep)
{
	SIndoorStep*	psStep;
	int32			iFrom;

	if (psWalker->uiLeg == WK_Over)
	{
		return LANE_ON_WALKWAY;
	}
	if (psWalker->uiLeg == WK_Street)
	{
		return mpcPaths->IsRoad(psWalker->asWay.Get(uiStep)->x, psWalker->asWay.Get(uiStep)->y) ? LANE_ON_WALKWAY : -1;
	}
	psStep = psWalker->asIndoors.Get(uiStep);
	if (psStep->bLift)
	{
		return 0;
	}
	iFrom = (uiStep > 0) ? psWalker->asIndoors.Get(uiStep - 1)->iStorey : psWalker->iStorey;
	return (psStep->iStorey != iFrom) ? LANE_ON_STAIR : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Along one line, its end the last.  iKnown is how much there is to each side, if it isn't to be looked for.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::AddRoom(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, uint16 uiStep, int32 iStorey, int32 iKnown)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	int32		iFar;
	int32		iBack;

	iFar = GetWalkFar(sTo, sFrom);
	sLeft = GetPassLeft(sFrom, sTo);
	iBack = (iFar > 0) ? (iFar - 1) / PASS_ROOM_FAR * PASS_ROOM_FAR : 0;
	for (; iBack >= 0; iBack -= PASS_ROOM_FAR)
	{
		psRoom = psWalker->asRoom.Add();
		psRoom->sPlace = sTo;
		if (iBack > 0)
		{
			psRoom->sPlace.Init(sTo.x + (sFrom.x - sTo.x) * iBack / iFar, sTo.y + (sFrom.y - sTo.y) * iBack / iFar, sTo.z + (sFrom.z - sTo.z) * iBack / iFar);
		}
		psRoom->uiStep = uiStep;
		psRoom->iRoad = PASS_ROAD_UNKNOWN;
		psRoom->iLeft = (int16)((iKnown >= 0) ? iKnown : GetRoomBeside(psWalker, psRoom->sPlace, sLeft, iStorey, 1));
		psRoom->iRight = (int16)((iKnown >= 0) ? iKnown : GetRoomBeside(psWalker, psRoom->sPlace, sLeft, iStorey, -1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To the left if iSide is 1, or the right if it's -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetRoomBeside(SCityWalker* psWalker, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey, int32 iSide)
{
	SInt32Vec2	sFine;
	int32		iFar;
	bool		bRoom;

	for (iFar = PASS_LANE_STEP; iFar <= PASS_ROOM_MOST; iFar += PASS_LANE_STEP)
	{
		sFine = GetWalkFine(GetPassBeside(sPlace, sLeft, iFar * iSide));
		bRoom = (iStorey == 0) && mpcPaths->CanStand(sFine);
		if (!bRoom && (psWalker->uiLeg == WK_Indoors))
		{
			bRoom = mpcWays->CanStand(MakeCityPlace(sFine, iStorey));
		}
		if (!bRoom)
		{
			break;
		}
	}
	return iFar - PASS_LANE_STEP;
}


//////////////////////////////////////////////////////////////////////////
//
// The last of the places that are on a step.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWalkers::GetRoomOf(SCityWalker* psWalker, uint16 uiStep)
{
	size	ui;

	ui = (psWalker->uiRoom < psWalker->asRoom.NumElements()) ? psWalker->uiRoom : psWalker->asRoom.NumElements();
	while ((ui > 0) && (psWalker->asRoom.Get(ui - 1)->uiStep > uiStep))
	{
		ui--;
	}
	while ((ui < psWalker->asRoom.NumElements()) && (psWalker->asRoom.Get(ui)->uiStep <= uiStep))
	{
		ui++;
	}
	return (uint16)((ui > 0) ? ui - 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the places that's ahead of them.
//
//////////////////////////////////////////////////////////////////////////
size CCityWalkers::GetRoomNow(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	int32		iFar;

	sLine = GetLine(psWalker);
	iFar = GetWalkFar(psWalker->sNext, sLine);
	return (size)Greater((int32)psWalker->uiRoom - ((iFar > 0) ? (iFar - 1) / PASS_ROOM_FAR : 0), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// To the left of the way at a place along it, 256 long.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetLeftAt(SCityWalker* psWalker, size uiRoom)
{
	SInt32Vec3	sFrom;

	sFrom = (uiRoom > 0) ? psWalker->asRoom.Get(uiRoom - 1)->sPlace : GetLine(psWalker);
	return GetPassLeft(sFrom, psWalker->asRoom.Get(uiRoom)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsWatched(SCityWalker* psWalker) { return IsOnFoot(psWalker) && IsCellShown(GetWalkCell(psWalker->sPlace)); }


//////////////////////////////////////////////////////////////////////////
//
// What they wait at, if they've stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAtStop(uint16 uiWho) { return IsWalking(uiWho) && (Get(uiWho)->uiLeg == WK_AtStop); }
bool CCityWalkers::IsAtPlatform(uint16 uiWho) { return IsWalking(uiWho) && IsOnPlatform(Get(uiWho)); }
bool CCityWalkers::IsByLift(uint16 uiWho) { return IsWalking(uiWho) && (FindLift(Get(uiWho)) != NULL); }
