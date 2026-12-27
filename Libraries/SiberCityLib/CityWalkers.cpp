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
#define RIDE_OFF_TICKS			8		//One in this many of those who get off does on each tick.
#define PACE_WAITS				1		//As good as standing.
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
#define LANE_ROOM_LOOK			10		//How many places ahead people see that there'll be less room.
#define SIDEWAYS_AFTER			6		//Ticks of being held up until someone turns sideways to get by,
#define SIDEWAYS_TICKS			40		//and how long they go like that.
#define BLOCKED_AFTER			20		//Ticks until two who are in each other's way have it out,
#define BLOCKED_TICKS			60		//and how long that takes if nobody says who gives way.
#define HELD_UP_TICKS			10
#define ROUND_WORTH				2		//How many times as far another way may be,
#define ROUND_ANYWAY			32		//and so many fine cells on top.
#define BESIDE_FAR				88		//Between the middles of two who walk side by side.
#define BESIDE_TIGHT			24		//How much nearer to a wall than somebody by themselves they'd go for it.
#define BESIDE_BEHIND			48		//As far from where they'd be as this, and the other goes a little slower.
#define BESIDE_SLOWER			3		//By so much.
#define BESIDE_CATCH			(3 * WALK_UNITS)	//And as far as this, at half their pace.
#define BESIDE_FROM				(3 * TRAFFIC_CELL)
#define BESIDE_FROM_HIGH		TRAFFIC_CELL
#define BESIDE_LOST				(4 * TRAFFIC_CELL)
#define WAIT_ARRIVED			8			//Game cells from where they're going that someone who stands still is there.
#define STEP_OUT_MOST			240		//Ticks that they'd stay in a lift for others to get out of the way.
#define LIFT_OUT_SOON			12		//Ticks before someone steps out of a lift that those outside stand aside for them,
#define LIFT_CLEAR				160		//how far from it they are when they're clear of it,
#define LIFT_WAIT_FAR			288		//and as far from it as the others wait.
#define LIFT_QUEUE_FAR			(8 * WALK_UNITS)
#define LIFT_SEEN				4		//As many steps ahead as they look for one.
#define LIFT_STUCK				12		//Ticks until someone who's got out but can't get on doesn't keep the others waiting.
#define LIFT_DOORS				160		//How near a lift's door they go in from,
#define LIFT_BESIDE				80		//and how far to each side of its middle others get out.
#define PLACE_WAIT_FAR			(3 * WALK_UNITS)	//As far as this from where they're going they wait for whoever stands there to be done,
#define PLACE_WAIT_TICKS		160		//for so long.
#define RIDE_CLEAR_TICKS		12		//From when someone's got off until others get on.
#define MEET_FAR				160		//They aren't face to face if they're further off.
#define SQUEEZE_STANDER			30		//Ticks until they push by someone who only stands there,
#define SQUEEZE_WALKER			300		//and by anybody.
#define SQUEEZE_CROWD			20		//The same in a crowd, where those behind them would all be held up as long.
#define SQUEEZE_QUARREL			140		//And by two who have it out, or whoever waits behind them.
#define QUEUE_LOOK				8		//As many of those before them as they see past.
#define REFUGE_FAR				60		//How many places back they'd go,
#define REFUGE_SEEN				80		//and how much of the other's way they keep clear of.
#define REFUGE_CLEAR			144
#define STOOD_TICKS				2		//Until they don't look as if they walk.
#define STOOD_MOST				10000
#define ASIDE_TICKS				300		//The longest that they'd wait there.
#define KERB_NEAR				50		//Ticks from a kerb that someone who's running looks how to get across the road,
#define KERB_SLOWER				30		//and from which they go at half the pace if it isn't clear.
#define ROAD_WIDE				(7 * TRAFFIC_CELL)	//Wide enough to stand in the middle of, between those who go one way and the other.
#define CUT_WAIT				160		//Ticks that someone waits for a gap, before they go round by a crossing.


//////////////////////////////////////////////////////////////////////////
//
// What a door's known by where people take turns: a lift's on a storey, or a bus's or train's at a stop.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetLiftDoor(uint16 uiCore, int32 iStorey) { return ((uint32)uiCore << 8) | (uint32)iStorey; }
static uint32 GetRideDoor(uint16 uiRide, uint16 uiCall) { return (1u << 24) | ((uint32)uiRide << 8) | (uiCall & 0xffu); }
static SInt32Vec3 GetFinePlace(SInt32Vec2 sFine, int32 iHigh) { return SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, iHigh); }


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
	masOthersInRoad.Init();
	masRound.Init();
	masOther.Init();
	mbTicking = false;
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
		masWalkers.Get(ui)->asRoom.Kill();
	}
	masRound.Kill();
	masOther.Kill();
	masOthersInRoad.Kill();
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
		psWalker->asRoom.Init();
		psWalker->sFrom.Init(0, 0);
		psWalker->sGoal.Init(0, 0);
		psWalker->sPlace.Init(0, 0, 0);
		psWalker->sNext.Init(0, 0, 0);
		psWalker->sLineFrom.Init(0, 0, 0);
		psWalker->sLineTo.Init(0, 0, 0);
		psWalker->sKeep.x = cRandom.Next(KEEP_FIRST, KEEP_LAST);
		psWalker->sKeep.y = cRandom.Next(KEEP_FIRST, KEEP_LAST);
		psWalker->uiWalked = 0;
		psWalker->iHidden = 0;
		psWalker->uiRoute = 0;
		psWalker->uiRide = CITY_NONE;
		psWalker->uiStep = 0;
		psWalker->iStorey = 0;
		psWalker->uiLeg = WK_None;
		psWalker->uiBeside = PASS_NONE;
		psWalker->uiPaceMost = 0;
		psWalker->uiShuns = 0;
		psWalker->bStill = false;
		psWalker->uiPace = (uint8)cRandom.Next(PACE_SLOWEST, PACE_FASTEST);
		psWalker->uiFacing = CS_South;
		psWalker->bRunning = false;
		psWalker->uiRoadFrom = 0;
		psWalker->uiCutsFrom = 0;
		psWalker->bGoingOn = false;
		psWalker->iStopped = -1;
		psWalker->uiStood = 0;
		psWalker->uiWaited = 0;
		psWalker->uiRoom = 0;
		psWalker->sPassing.Init();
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
	return IsOnFoot(psWalker) || (IsBeside(uiWho) && (psWalker->iHidden == 0)) || ((psWalker->uiLeg == WK_Waiting) && psWalker->bGoingOn) || (IsOnRide(psWalker) && (psWalker->uiLeg != WK_Riding));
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
	return (psWalker->uiLeg == WK_Street) && (IsInTraffic(SInt32Vec2(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL)) ||
		IsInTraffic(SInt32Vec2(psWalker->sNext.x / TRAFFIC_CELL, psWalker->sNext.y / TRAFFIC_CELL)));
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
// Whoever hasn't been on their way this tick is there, and sets off from just there if it's before the next.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StandAt(uint16 uiWho, SInt32Vec3 sFeet, int32 iStorey)
{
	if (IsWalking(uiWho) || (Get(uiWho)->iStopped == miTick))
	{
		return;
	}
	Put(Get(uiWho), sFeet);
	Get(uiWho)->iStorey = (int16)iStorey;
	Get(uiWho)->iStopped = miTick;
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
		(((abs(GetLine(psWalker).x / WALK_UNITS - sFine.x) <= GOING_ON_FAR) && (abs(GetLine(psWalker).y / WALK_UNITS - sFine.y) <= GOING_ON_FAR)) || mpcPaths->IsRoad(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL));
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sTo;
	psWalker->uiLeg = WK_Waiting;
	psWalker->iHidden = 0;
	psWalker->uiWalked = psWalker->bGoingOn ? psWalker->uiWalked : 0;
	psWalker->uiStood = psWalker->bGoingOn ? psWalker->uiStood : (uint16)0;
	psWalker->uiWaited = 0;
	psWalker->sPassing.uiState = PS_None;
	EndRoadside(psWalker);		//Their new way takes them up from it.
	psWalker->sPassing.uiHeld = 0;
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
	if ((psWalker->uiPaceMost != 0) && !psWalker->bRunning && !psWalker->sPassing.bRoadRuns)
	{
		return Lesser(psWalker->uiPaceMost, psWalker->uiPace);
	}
	return GetPaceAlone(psWalker);
}
int32 CCityWalkers::GetPaceAlone(SCityWalker* psWalker) { return (psWalker->bRunning || psWalker->sPassing.bRoadRuns) ? psWalker->uiPace * RUN_FASTER : psWalker->uiPace; }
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
	size	ui;

	if (!IsWalking(uiWho))
	{
		return;
	}
	if ((Get(uiWho)->uiLeg == WK_GettingOn) || (Get(uiWho)->uiLeg == WK_Riding))
	{
		mpcRoutes->GetRides()->GetOff(Get(uiWho)->uiRide);
	}
	if (IsOnFoot(Get(uiWho)) || (IsBeside(uiWho) && (Get(uiWho)->iHidden == 0)))
	{
		Get(uiWho)->iStopped = miTick;
	}
	if (IsBeside(uiWho))
	{
		Get(Get(uiWho)->uiBeside)->uiPaceMost = 0;
		Get(uiWho)->uiBeside = PASS_NONE;
		Get(uiWho)->iHidden = 0;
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
		sStep.uiCore = CITY_NONE;
		psWalker->asIndoors.InsertAt(&sStep, 0);
	}
	else
	{
		Put(psWalker, SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(sFrom))));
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
		Put(psWalker, SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(psLeg->sFrom))));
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
	if (!mpcPaths->FindWay(&psWalker->asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo), psWalker->uiShuns))
	{
		psWalker->asWay.ReInit();
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = NO_WAY_TICKS;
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
	if (bSkipFirst && (psWalker->asWay.NumElements() > 1) && !IsInTraffic(*psWalker->asWay.Get(1)) && !mpcPaths->IsRoad(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL))
	{
		psWalker->asWay.RemoveAt(0);	//Not back to where the game cell they're in is walked through.
	}
	CutAcross(psWalker);
	Straighten(&psWalker->asWay, GetMiddle(psWalker));
	psWalker->sNext = GetStreetSpot(psWalker, 0);
	psWalker->sPassing.bRoadRuns = mpcPaths->IsRoad(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL);		//They get off the road first, if that's where they thought better of it.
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

	sAt.Init(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL);
	iFar = 0;
	for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
	{
		sTo = *psWalker->asWay.Get(ui);
		iFar += abs(sTo.x - sAt.x) + abs(sTo.y - sAt.y);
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
	sCell.Init(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL);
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
	size	ui;

	GetLeg(psWalker)->sFrom = GetStreetPlace(sCell);
	psWalker->asWay.ReInit();
	for (ui = 0; ui < masOther.NumElements(); ui++)
	{
		psWalker->asWay.Add(masOther.Get(ui));
	}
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
	size			uiNum;
	int32			iSteps;
	int32			i;

	psWalker = Get(uiWho);
	if (!IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Over))
	{
		return false;
	}
	sAt = psWalker->sPlace;
	uiNum = (psWalker->uiLeg == WK_Street) ? psWalker->asWay.NumElements() : psWalker->asIndoors.NumElements();
	for (ui = psWalker->uiStep; ui < uiNum; ui++)
	{
		if (psWalker->uiLeg == WK_Street)
		{
			sCell = *psWalker->asWay.Get(ui);
			sTo.Init(sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2, sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2, 0);
		}
		else if (psWalker->asIndoors.Get(ui)->iStorey == psWalker->iStorey)
		{
			sTo = GetFinePlace(psWalker->asIndoors.Get(ui)->sPlace, psWalker->sPlace.z);
		}
		else
		{
			return false;
		}
		iSteps = Greater(abs(sTo.x - sAt.x), abs(sTo.y - sAt.y)) / (TRAFFIC_CELL / 2) + 1;
		for (i = 1; i <= iSteps; i++)
		{
			if (Greater(abs(sAt.x + (sTo.x - sAt.x) * i / iSteps - sPlace.x), abs(sAt.y + (sTo.y - sAt.y) * i / iSteps - sPlace.y)) <= iFar)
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
	if ((psWalker->uiFacing == CS_East) || (psWalker->uiFacing == CS_West))
	{
		bAlongX = abs(iX) * FACE_KEPT >= abs(iY) * (FACE_KEPT - 1);
	}
	else
	{
		bAlongX = abs(iX) * (FACE_KEPT - 1) > abs(iY) * FACE_KEPT;
	}
	psWalker->uiFacing = (uint8)(bAlongX ? ((iX >= 0) ? CS_East : CS_West) : ((iY >= 0) ? CS_South : CS_North));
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
	size	uiSteps;

	switch (psWalker->uiLeg)
	{
	case WK_Indoors:	uiSteps = psWalker->asIndoors.NumElements();																		break;
	case WK_Over:		uiSteps = (size)GetCrossingWidth(&mpcRoutes->GetCrossing(GetLeg(psWalker)->uiCrossing)->sCrossing) - 1;	break;
	default:			uiSteps = psWalker->asWay.NumElements();																			break;
	}
	psWalker->uiStep++;
	psWalker->uiRoom = GetRoomOf(psWalker, psWalker->uiStep);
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
		psWalker->sNext = GetStreetSpot(psWalker, psWalker->uiStep);
		if (psWalker->sPassing.uiRoadside == RO_None)
		{
			//Whoever crosses where there's no crossing runs, until they're over.
			psWalker->sPassing.bRoadRuns = mpcPaths->IsRoad(psWalker->asWay.Get(psWalker->uiStep)->x, psWalker->asWay.Get(psWalker->uiStep)->y) || mpcPaths->IsRoad(psWalker->asWay.Get(psWalker->uiStep - 1)->x, psWalker->asWay.Get(psWalker->uiStep - 1)->y);
		}
		Face(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at a kerb and can't cross the road yet.  Whoever's running doesn't mind the lights, but only what's coming.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::MustWait(SCityWalker* psWalker)
{
	if ((mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()))
	{
		return false;
	}
	return (psWalker->bRunning || IsAtCut(psWalker)) ? !CanDash(psWalker, 0) : !mpcTraffic->CanCross(*psWalker->asWay.Get(psWalker->uiStep), *psWalker->asWay.Get(psWalker->uiStep + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// The places on both sides of the crossing that they're on, or that their way's next step is onto.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		uiFrom;
	size		uiTo;

	uiFrom = psWalker->uiStep;
	while ((uiFrom > 0) && IsInTraffic(*psWalker->asWay.Get(uiFrom)))
	{
		uiFrom--;
	}
	uiTo = uiFrom + 1;
	while ((uiTo + 1 < psWalker->asWay.NumElements()) && IsInTraffic(*psWalker->asWay.Get(uiTo)))
	{
		uiTo++;
	}
	sFrom = GetStreetSpot(psWalker, uiFrom);
	sTo = GetStreetSpot(psWalker, uiTo);
	psFrom->Init(sFrom.x + psWalker->sPassing.sAside.x, sFrom.y + psWalker->sPassing.sAside.y);
	psTo->Init(sTo.x + psWalker->sPassing.sAside.x, sTo.y + psWalker->sPassing.sAside.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's at a kerb in iAfter ticks can run across the road there, or as far as the middle of a wide one.  True if it isn't
// a kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::CanDash(SCityWalker* psWalker, int32 iAfter)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iPace;
	bool		bCut;

	if (IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)) || !IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep + 1)))
	{
		return true;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	iPace = psWalker->uiPace * RUN_FASTER;
	bCut = IsAtCut(psWalker);
	return mpcTraffic->IsClear(sFrom, sTo, iPace, iAfter, bCut) || ((Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) >= ROAD_WIDE) &&
		mpcTraffic->IsClear(sFrom, SInt32Vec2((sFrom.x + sTo.x) / 2, (sFrom.y + sTo.y) / 2), iPace, iAfter, bCut));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running would come to the middle of a wide road this tick, and has to let something by there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldInMiddle(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SInt32Vec3	sPlace;
	int32		iWide;
	int32		iFar;

	if ((!psWalker->bRunning && !psWalker->sPassing.bRoadRuns) || (mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || (psWalker->uiStep == 0) || !IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)))
	{
		return false;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	sPlace = psWalker->sPlace;
	iWide = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
	iFar = Greater(abs(sPlace.x - sFrom.x), abs(sPlace.y - sFrom.y));
	return (iWide >= ROAD_WIDE) && (iFar <= iWide / 2) && (iFar + iPace > iWide / 2) && !mpcTraffic->IsClear(SInt32Vec2(sPlace.x, sPlace.y), sTo, iPace, 0, mpcPaths->IsRoad(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running is about to cross a road.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsNearKerb(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;

	if ((mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()) || (!psWalker->bRunning && !IsAtCut(psWalker)))
	{
		return false;
	}
	sLine = GetLine(psWalker);
	return (Greater(abs(psWalker->sNext.x - sLine.x), abs(psWalker->sNext.y - sLine.y)) <= KERB_NEAR * GetPace(psWalker)) && !IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)) && IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep + 1));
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
int32 CCityWalkers::GetPart(int32 iLength, int32 iFar, int32 iWhole) { return (int32)((int64)iLength * iFar / iWhole); }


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
	iFar = Greater(abs(psWalker->sNext.x - sLine.x), abs(psWalker->sNext.y - sLine.y));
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
	Settle(psWalker);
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
		if (pcRides->FindStanding(psLeg->uiLine, psLeg->uiCallTo) == psWalker->uiRide)
		{
			mcTurns.LetOut(GetRideDoor(psWalker->uiRide, psLeg->uiCallTo), miTick, RIDE_CLEAR_TICKS);
			if ((miTick + GetWho(psWalker)) % RIDE_OFF_TICKS == 0)
			{
				LeaveRide(psWalker);
			}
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
	if (uiRide != CITY_NONE)
	{
		mcTurns.Open(GetRideDoor(uiRide, psLeg->uiCall), miTick, RIDE_CLEAR_TICKS);
	}
	if ((uiRide != CITY_NONE) && !mcTurns.IsLettingOut(GetRideDoor(uiRide, psLeg->uiCall), miTick) && pcRides->GetOn(uiRide))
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
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Indoors) && mbTicking && !CanStepOut(psWalker))
			{
				psWalker->iHidden = 1;
			}
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Hidden))
			{
				StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));
			}
		}
		else
		{
			if (!mbTicking || !IsWatched(psWalker) || mcPassing.IsWalker(uiWho))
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
	uint32	uiWalked;
	uint16	uiWho;
	size	ui;
	int32	iWays;
	bool	bThere;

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
	mbTicking = true;
	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		uiWho = *mauiWalking.Get(ui - 1);
		uiWalked = Get(uiWho)->uiWalked;
		bThere = (Get(uiWho)->uiLeg != WK_Waiting) && Advance(uiWho, 1);
		Get(uiWho)->uiStood = (uint16)((Get(uiWho)->uiWalked != uiWalked) ? 0 : Lesser(Get(uiWho)->uiStood + 1, STOOD_MOST));
		if ((Get(uiWho)->uiStood == CUT_WAIT) && (Get(uiWho)->uiLeg == WK_Street) && IsAtCut(Get(uiWho)))
		{
			GoByCrossing(Get(uiWho));
		}
		if (bThere)
		{
			Settle(Get(uiWho));
			Get(uiWho)->uiLeg = WK_None;
			mauiWalking.RemoveAt(ui - 1, false);
			pauiArrived->Add(&uiWho);
		}
	}
	mbTicking = false;
	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		uiWho = *mauiWalking.Get(ui - 1);
		if (IsBeside(uiWho))
		{
			uiWalked = Get(uiWho)->uiWalked;
			KeepBeside(uiWho);
			Get(uiWho)->uiStood = (uint16)((Get(uiWho)->uiWalked != uiWalked) ? 0 : Get(uiWho)->uiStood);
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
		sPlace = MakeCityPlace(SInt32Vec2(GetLine(psWalker).x / WALK_UNITS, GetLine(psWalker).y / WALK_UNITS), psWalker->iStorey);
		if ((psWalker->iHidden == 0) && (GetPassFar(GetLine(psWalker), GetLine(Get(psWalker->uiBeside))) > BESIDE_CATCH) && (mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL) || mpcWays->CanStand(sPlace)))
		{
			return sPlace;		//They haven't caught up yet.
		}
		return GetPlace(psWalker->uiBeside);
	}
	if ((psWalker->uiLeg == WK_Street) && mpcPaths->IsRoad(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL))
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
		sPlace = MakeCityPlace(SInt32Vec2(GetLine(psWalker).x / WALK_UNITS, GetLine(psWalker).y / WALK_UNITS), psWalker->iStorey);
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
			sCell.Init(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL);
			sGoing.Init(psWalker->sNext.x / TRAFFIC_CELL, psWalker->sNext.y / TRAFFIC_CELL);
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
				mpcTraffic->AddInRoad(SInt32Vec2(psWalker->sPlace.x, psWalker->sPlace.y));
			}
		}
	}
	for (ui = 0; ui < masOthersInRoad.NumElements(); ui++)
	{
		mpcTraffic->AddInRoad(*masOthersInRoad.Get(ui));
	}
	masOthersInRoad.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Two who are to walk together have set off apart.  Whoever's nearer to where the first of them is going all but stops, until the
// other's there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::WaitForOther(uint16 uiWho, uint16 uiWith)
{
	SInt32Vec2	sGoal;
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	bool		bFirst;

	sGoal = GetPlaceCell(Get(uiWho)->sGoal);
	sOne = GetPlaceCell(GetPlace(uiWho));
	sOther = GetPlaceCell(GetPlace(uiWith));
	bFirst = IsWalking(uiWith) ? (abs(sOne.x - sGoal.x) + abs(sOne.y - sGoal.y) <= abs(sOther.x - sGoal.x) + abs(sOther.y - sGoal.y)) : (Greater(abs(sOther.x - sGoal.x), abs(sOther.y - sGoal.y)) > WAIT_ARRIVED);
	Get(uiWho)->uiPaceMost = (bFirst && !IsCrossing(uiWho)) ? PACE_WAITS : 0;		//Not in the traffic's way.
	Get(uiWith)->uiPaceMost = (!bFirst && !IsCrossing(uiWith)) ? PACE_WAITS : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// From now on they go where somebody else does, at their side, until that one's there.  False, and they go on by themselves, if
// they aren't near them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::WalkBeside(uint16 uiWho, uint16 uiWith)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;

	psWalker = Get(uiWho);
	psWith = Get(uiWith);
	if (!IsOnFoot(psWalker) || !IsOnFoot(psWith) || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_FROM) || (abs(psWalker->sPlace.z - psWith->sPlace.z) > BESIDE_FROM_HIGH))
	{
		return false;
	}
	psWalker->uiLeg = WK_Beside;
	psWalker->uiBeside = uiWith;
	psWalker->sPassing.uiState = PS_None;
	psWith->uiPaceMost = (uint8)Lesser(psWalker->uiPace, psWith->uiPace);
	return true;
}


bool CCityWalkers::IsBeside(uint16 uiWho) { return Get(uiWho)->uiLeg == WK_Beside; }
void CCityWalkers::SetPaceMost(uint16 uiWho, uint8 uiPaceMost) { Get(uiWho)->uiPaceMost = uiPaceMost; }


//////////////////////////////////////////////////////////////////////////
//
// Right beside somebody who isn't on their way anywhere for the moment, such as at a stop.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetAside(SCityWalker* psWith)
{
	SInt32Vec2	sAside;

	sAside = GetSideStep((ECitySide)((psWith->uiFacing + 1) & (CS_Max - 1)));
	return SInt32Vec2(psWith->sPlace.x + sAside.x * BESIDE_FAR, psWith->sPlace.y + sAside.y * BESIDE_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// To the right of whoever they're beside, or to the left or behind if there isn't the room.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetBeside(SCityWalker* psWith)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	int32		iLane;

	if (!IsOnFoot(psWith) || psWith->asRoom.IsEmpty())
	{
		return GetAside(psWith);
	}
	psRoom = psWith->asRoom.Get(GetRoomNow(psWith));
	sLeft = GetLeftAt(psWith, GetRoomNow(psWith));
	iLane = GetPassLane(psWith->sPassing.sAside, sLeft);
	if (iLane - BESIDE_FAR >= -psRoom->iRight - BESIDE_TIGHT)
	{
		return SInt32Vec2(psWith->sPlace.x - sLeft.x * BESIDE_FAR / 256, psWith->sPlace.y - sLeft.y * BESIDE_FAR / 256);
	}
	if (iLane + BESIDE_FAR <= psRoom->iLeft + BESIDE_TIGHT)
	{
		return SInt32Vec2(psWith->sPlace.x + sLeft.x * BESIDE_FAR / 256, psWith->sPlace.y + sLeft.y * BESIDE_FAR / 256);
	}
	return SInt32Vec2(psWith->sPlace.x + sLeft.y * BESIDE_FAR / 256, psWith->sPlace.y - sLeft.x * BESIDE_FAR / 256);		//Behind.
}


//////////////////////////////////////////////////////////////////////////
//
// They walk to the side of whoever they're beside, who goes slower until they've caught up.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::KeepBeside(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;
	SInt32Vec2		sTo;
	int32			iPace;
	int32			iFar;

	psWalker = Get(uiWho);
	psWith = Get(psWalker->uiBeside);
	if (!IsWalking(psWalker->uiBeside))
	{
		LeaveSide(uiWho);
		return;
	}
	psWalker->iHidden = IsSeen(psWalker->uiBeside) ? 0 : 1;
	psWalker->iStorey = psWith->iStorey;
	if ((psWalker->iHidden > 0) || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_LOST))
	{
		psWalker->sPlace = psWith->sPlace;
		psWalker->sPassing.sAside = psWith->sPassing.sAside;
		return;
	}

	sTo = GetBeside(psWith);
	iPace = psWalker->uiPace;
	iFar = Greater(abs(sTo.x - psWalker->sPlace.x), abs(sTo.y - psWalker->sPlace.y));
	psWith->uiPaceMost = (uint8)Lesser(iPace, psWith->uiPace);
	if (iFar > BESIDE_BEHIND)
	{
		psWith->uiPaceMost = (uint8)((iFar > BESIDE_CATCH) ? psWith->uiPaceMost / 2 : (psWith->uiPaceMost - BESIDE_SLOWER));
	}
	if (iFar > iPace)
	{
		sTo.Init(psWalker->sPlace.x + (sTo.x - psWalker->sPlace.x) * iPace / iFar, psWalker->sPlace.y + (sTo.y - psWalker->sPlace.y) * iPace / iFar);
	}
	psWalker->uiWalked += (uint32)Lesser(iFar, iPace);
	psWalker->uiFacing = psWith->uiFacing;
	psWalker->sPlace.Init(sTo.x, sTo.y, psWith->sPlace.z);
	psWalker->sPassing.sAside.Init(0, 0);		//They're on a line of their own until they've caught up.
	if (iFar <= BESIDE_CATCH)
	{
		psWalker->sPassing.sAside.Init(sTo.x - GetLine(psWith).x, sTo.y - GetLine(psWith).y);
	}
	mcPassing.Move(uiWho, psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they were beside has got there, and they go the rest of the way by themselves.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LeaveSide(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sLine;
	SPlace			sGoal;

	psWalker = Get(uiWho);
	sGoal = psWalker->sGoal;
	sLine = GetLine(psWalker);
	Start(uiWho, MakeCityPlace(SInt32Vec2(sLine.x / WALK_UNITS, sLine.y / WALK_UNITS), psWalker->iStorey), sGoal);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the line that they follow has them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityWalkers::GetLine(SCityWalker* psWalker) { return SInt32Vec3(psWalker->sPlace.x - psWalker->sPassing.sAside.x, psWalker->sPlace.y - psWalker->sPassing.sAside.y, psWalker->sPlace.z); }
void CCityWalkers::SetKeep(uint16 uiWho, int32 iKeep) { Get(uiWho)->sPassing.iKeep = (int16)iKeep; }
void CCityWalkers::ClearStanders(void) { masStanders.ReInit(); }
void CCityWalkers::AddInRoad(SInt32Vec2 sPlace) { masOthersInRoad.Add(&sPlace); }
CCityPassing* CCityWalkers::GetPassing(void) { return &mcPassing; }
size CCityWalkers::NumBlocked(void) const { return masBlocked.NumElements(); }
SBlocked* CCityWalkers::GetBlocked(size uiBlocked) { return masBlocked.Get(uiBlocked); }


//////////////////////////////////////////////////////////////////////////
//
// They're on their way and aren't getting anywhere.  Whoever's beside somebody goes as that one does, whatever they were
// waiting for or looking at before.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsStood(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (IsBeside(uiWho))
	{
		return psWalker->uiStood >= STOOD_TICKS;
	}
	return (psWalker->uiStood >= STOOD_TICKS) || (psWalker->uiPaceMost == PACE_WAITS) || psWalker->bStill || ((psWalker->sPlace.x == psWalker->sNext.x) && (psWalker->sPlace.y == psWalker->sNext.y));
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
		sFrom.Init(sSpot.x / WALK_UNITS, sSpot.y / WALK_UNITS);
		while ((uiFar + 1 < uiNum) && (uiFar - uiAt < STRAIGHT_FAR))
		{
			sSpot = mpcPaths->GetSpot(*pasWay->Get(uiFar + 1), sKeep);
			sTo.Init(sSpot.x / WALK_UNITS, sSpot.y / WALK_UNITS);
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
	SIndoorStep*	psStep;
	SRouteLeg*		psLeg;
	SInt32Vec3		sFrom;
	SInt32Vec3		sTo;
	size			ui;
	int32			iWide;
	int32			iStorey;

	psWalker->asRoom.ReInit();
	sFrom = GetLine(psWalker);
	if (psWalker->uiLeg == WK_Street)
	{
		for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
		{
			sTo = GetStreetSpot(psWalker, ui);
			AddRoom(psWalker, sFrom, sTo, (uint16)ui, 0, mpcPaths->IsRoad(psWalker->asWay.Get(ui)->x, psWalker->asWay.Get(ui)->y) ? LANE_ON_WALKWAY : -1);
			sFrom = sTo;
		}
	}
	else if (psWalker->uiLeg == WK_Over)
	{
		psLeg = GetLeg(psWalker);
		iWide = GetCrossingWidth(&mpcRoutes->GetCrossing(psLeg->uiCrossing)->sCrossing);
		for (ui = psWalker->uiStep; ui + 1 < (size)iWide; ui++)
		{
			sTo = mpcRoutes->GetSpotOver(psLeg->uiCrossing, psLeg->bBack ? iWide - 1 - (int32)ui : (int32)ui + 1);
			AddRoom(psWalker, sFrom, sTo, (uint16)ui, 0, LANE_ON_WALKWAY);
			sFrom = sTo;
		}
	}
	else
	{
		iStorey = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get(psWalker->uiStep - 1)->iStorey : psWalker->iStorey;
		for (ui = psWalker->uiStep; ui < psWalker->asIndoors.NumElements(); ui++)
		{
			psStep = psWalker->asIndoors.Get(ui);
			sTo.Init(psStep->sPlace.x * WALK_UNITS + WALK_UNITS / 2, psStep->sPlace.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(psStep->sPlace, psStep->iStorey));
			AddRoom(psWalker, psStep->bLift ? sTo : sFrom, sTo, (uint16)ui, psStep->iStorey, psStep->bLift ? 0 : ((psStep->iStorey != iStorey) ? LANE_ON_STAIR : -1));
			iStorey = psStep->iStorey;
			sFrom = sTo;
		}
	}
	psWalker->uiRoom = GetRoomOf(psWalker, psWalker->uiStep);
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
	int32		iLong;
	int32		iBack;

	iFar = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
	iLong = Greater(GetPassFar(SInt32Vec3(sFrom.x, sFrom.y, 0), SInt32Vec3(sTo.x, sTo.y, 0)), 1);
	sLeft.Init((sTo.y - sFrom.y) * 256 / iLong, (sFrom.x - sTo.x) * 256 / iLong);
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
		sFine.Init((sPlace.x + sLeft.x * iFar * iSide / 256) / WALK_UNITS, (sPlace.y + sLeft.y * iFar * iSide / 256) / WALK_UNITS);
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
	iFar = Greater(abs(psWalker->sNext.x - sLine.x), abs(psWalker->sNext.y - sLine.y));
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
	SInt32Vec3	sTo;
	int32		iLong;

	sTo = psWalker->asRoom.Get(uiRoom)->sPlace;
	sFrom = (uiRoom > 0) ? psWalker->asRoom.Get(uiRoom - 1)->sPlace : GetLine(psWalker);
	iLong = Greater(GetPassFar(SInt32Vec3(sFrom.x, sFrom.y, 0), SInt32Vec3(sTo.x, sTo.y, 0)), 1);
	return SInt32Vec2((sTo.y - sFrom.y) * 256 / iLong, (sFrom.x - sTo.x) * 256 / iLong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsWatched(SCityWalker* psWalker)
{
	return IsOnFoot(psWalker) && (abs(psWalker->sPlace.x / TRAFFIC_CELL - msShown.x) <= miShownFar) && (abs(psWalker->sPlace.y / TRAFFIC_CELL - msShown.y) <= miShownFar);
}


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
		if (GetPassFar(psWalker->sPlace, GetFinePlace(psStep->sPlace, psWalker->sPlace.z)) >= LIFT_CLEAR)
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
			return (GetPassFar(psWalker->sPlace, GetFinePlace(psStep->sPlace, psWalker->sPlace.z)) <= LIFT_QUEUE_FAR) ? psStep : NULL;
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
	return (psLift != NULL) && (GetPassFar(psWalker->sPlace, GetFinePlace(psLift->sPlace, psWalker->sPlace.z)) <= LIFT_WAIT_FAR) && mcTurns.IsLettingOut(GetLiftDoor(psLift->uiCore, psWalker->iStorey), miTick);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they wait, close by, for somebody who's at the very place that they're going to.  They don't wait for ever,
// and out of doors they'd be in the way of whoever goes in or out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldAtPlace(SCityWalker* psWalker)
{
	SInt32Vec3	sGoal;

	if ((psWalker->uiLeg != WK_Indoors) || ((size)psWalker->uiRoute + 1 < psWalker->asRoute.NumElements()) || psWalker->bRunning || (psWalker->uiWaited >= PLACE_WAIT_TICKS))
	{
		return false;
	}
	sGoal = GetFinePlace(GetPlaceFine(psWalker->sGoal), psWalker->sPlace.z);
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
// Where somebody gets out of a lift: before the middle of its doors, or to either side if there's somebody there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindRoomOut(SCityWalker* psWalker)
{
	SInt32Vec2	sAside;
	SInt32Vec3	sPlace;
	int32		i;

	for (i = 0; i < 5; i++)
	{
		sAside.Init(((i == 1) ? LIFT_BESIDE : 0) - ((i == 2) ? LIFT_BESIDE : 0), ((i == 3) ? LIFT_BESIDE : 0) - ((i == 4) ? LIFT_BESIDE : 0));
		sPlace.Init(psWalker->sNext.x + sAside.x, psWalker->sNext.y + sAside.y, psWalker->sNext.z);
		if (mcPassing.IsRoomAt(sPlace) && ((i == 0) || mpcWays->CanStand(MakeCityPlace(SInt32Vec2(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS), psWalker->iStorey))))
		{
			psWalker->sPlace = sPlace;
			psWalker->sPassing.sAside = sAside;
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
// Among those who mind each other, with where they're going.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::AddPassed(SCityWalker* psWalker)
{
	SPassed*	psPassed;
	SInt32Vec3	sLine;

	if (psWalker->asRoom.IsEmpty())
	{
		FindRoom(psWalker);
	}
	sLine = GetLine(psWalker);
	psPassed = mcPassing.Add(GetWho(psWalker), &psWalker->sPassing, psWalker->sPlace, GetPace(psWalker));
	mcPassing.FindAhead(psPassed, sLine, &psWalker->asRoom, GetRoomNow(psWalker));
	psPassed->bRunning = psWalker->bRunning;
	psPassed->bWaits = (sLine.x == psWalker->sNext.x) && (sLine.y == psWalker->sNext.y) && MustWait(psWalker);
	psPassed->bWaits = psPassed->bWaits || IsHeldAtLift(psWalker);
	psPassed->bEnds = ((size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements()) && !psWalker->asRoom.IsEmpty() &&
		(GetPassFar(psPassed->sGoal, psWalker->asRoom.Tail()->sPlace) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a lift.  They stay in it until there's room, for a while, and nobody else steps out in the same place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::CanStepOut(SCityWalker* psWalker)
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
		bRoom = !mcTurns.IsLettingIn(GetLiftDoor(psStep->uiCore, psStep->iStorey), miTick) && FindRoomOut(psWalker);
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
// Everybody who's seen on foot sees who else is there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LookAhead(void)
{
	SCityWalker*	psWalker;
	size			ui;
	uint16			uiWho;

	mcPassing.Begin();
	if (miShownFar < 0)
	{
		return;
	}
	mpcWays->ClearStairs();
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		TellDoors(Get(*mauiWalking.Get(ui)));
	}
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		psWalker = Get(uiWho);
		if (IsWatched(psWalker))
		{
			AddPassed(psWalker);
		}
	}
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		if (IsBeside(uiWho) && IsSeen(uiWho))
		{
			mcPassing.Add(uiWho, NULL, Get(uiWho)->sPlace, 0)->uiBeside = Get(uiWho)->uiBeside;
		}
	}
	for (ui = 0; ui < masStanders.NumElements(); ui++)
	{
		if (mcPassing.Get(masStanders.Get(ui)->uiWho) == NULL)
		{
			mcPassing.Add(masStanders.Get(ui)->uiWho, NULL, masStanders.Get(ui)->sPlace, 0);
		}
	}
	for (ui = 0; (mpcTraffic != NULL) && (ui < mauiWalking.NumElements()); ui++)
	{
		LookAtRoad(Get(*mauiWalking.Get(ui)));
	}
	mcPassing.Look();
}


//////////////////////////////////////////////////////////////////////////
//
// Where to the side of their line they'll be next: a little nearer to the lane they mean to be in, or to as much of it as there
// is room for.  They're back on the line by the end of their way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::Glide(SCityWalker* psWalker, int32 iPace)
{
	SPassing*	psPassing;
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	SInt32Vec2	sTo;
	size		uiNow;
	size		uiNum;
	size		ui;
	int32		iAside;
	int32		iNow;
	int32		iMost;
	int32		iBy;
	int32		iFar;
	bool		bLast;
	bool		bRoad;

	psPassing = &psWalker->sPassing;
	uiNum = psWalker->asRoom.NumElements();
	iBy = GetPassOver(iPace, false);
	sTo.Init(0, 0);
	if ((uiNum > 0) && mcPassing.IsWalker(GetWho(psWalker)))
	{
		uiNow = GetRoomNow(psWalker);
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = GetLeftAt(psWalker, uiNow);
		iAside = GetPassTo(psPassing, psPassing->iLane, psRoom->iLeft, psRoom->iRight, psRoom->iRoad);
		bRoad = psPassing->uiRoadside == RO_Out;
		bLast = (size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements();
		for (ui = uiNow; (ui < uiNum) && (ui < uiNow + LANE_ROOM_LOOK); ui++)
		{
			psRoom = psWalker->asRoom.Get(ui);
			iMost = (iAside > 0) ? psRoom->iLeft : psRoom->iRight;
			iMost = (bRoad && ((psRoom->iRoad > 0) == (iAside > 0)) && (psRoom->iRoad != PASS_ROAD_UNKNOWN)) ? Greater(iMost, abs(psRoom->iRoad)) : iMost;
			iMost += (int32)(ui - uiNow) * PASS_ROOM_FAR / (bRoad ? 2 : 4);
			iMost = bLast ? Lesser(iMost, (int32)(uiNum - 1 - uiNow) * PASS_ROOM_FAR / 2) : iMost;
			iAside = (iAside > 0) ? Lesser(iAside, iMost) : Greater(iAside, -iMost);
		}
		sTo.Init(sLeft.x * iAside / 256, sLeft.y * iAside / 256);
		iNow = GetPassLane(psPassing->sAside, sLeft);
		psRoom = psWalker->asRoom.Get(uiNow);
		iBy = GetPassOver(iPace, (psPassing->uiEaseTo == 0) || (psPassing->uiHeld > 0) || (iNow > psRoom->iLeft) || (iNow < -psRoom->iRight) || (psPassing->uiRoadside != RO_None));
	}
	sTo.Init(sTo.x - psPassing->sAside.x, sTo.y - psPassing->sAside.y);
	iFar = Greater(abs(sTo.x), abs(sTo.y));
	if (iFar > iBy)
	{
		sTo.Init(sTo.x * iBy / iFar, sTo.y * iBy / iFar);
	}
	return SInt32Vec2(psPassing->sAside.x + sTo.x, psPassing->sAside.y + sTo.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Round a corner, what's left of a step along the way and the one to its side may come to more than a step.  They're that much
// further from their line instead.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LimitStep(SCityWalker* psWalker, SInt32Vec3 sWas)
{
	SInt32Vec3	sLine;
	int32		iPace;

	if (!IsOnFoot(psWalker))
	{
		return;
	}
	iPace = GetPace(psWalker);
	sLine = GetLine(psWalker);
	psWalker->sPlace.x = Lesser(Greater(psWalker->sPlace.x, sWas.x - iPace), sWas.x + iPace);
	psWalker->sPlace.y = Lesser(Greater(psWalker->sPlace.y, sWas.y - iPace), sWas.y + iPace);
	psWalker->sPassing.sAside.Init(psWalker->sPlace.x - sLine.x, psWalker->sPlace.y - sLine.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of walking, by or round whoever else is there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::WalkAmong(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec3	sGo;
	SInt32Vec3	sWas;
	SInt32Vec2	sWasAside;
	SInt32Vec2	sAside;
	uint16		uiWho;
	uint16		uiBy;
	int32		iPace;
	int32		iFar;
	bool		bWaits;

	uiWho = GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	iPace = GetPace(psWalker);
	if (!mcPassing.IsWalker(uiWho))
	{
		psPassing->uiState = PS_None;
		psPassing->uiEase = PASS_EASE_WHOLE;
		psPassing->uiHeld = 0;
		if ((psPassing->sAside.x == 0) && (psPassing->sAside.y == 0))
		{
			if (!IsHeldInMiddle(psWalker, iPace))
			{
				Walk(psWalker, iPace);
			}
			return;
		}
	}
	if (psPassing->uiState != PS_None)
	{
		Meet(psWalker);
		return;
	}
	Stumble(psWalker);

	psPassing->uiSideways = psWalker->bRunning ? (uint8)Greater((int32)psPassing->uiSideways, 2) : psPassing->uiSideways;		//They brush past.
	psPassing->uiEase = (uint8)((psPassing->uiEase < psPassing->uiEaseTo) ? psPassing->uiEase + 1 : Greater((int32)psPassing->uiEaseTo, psPassing->uiEase - 2));
	iPace = iPace * psPassing->uiEase / PASS_EASE_WHOLE;
	if (psPassing->uiSqueeze > 0)
	{
		psPassing->uiSqueeze--;
		iPace = psPassing->bCrowd ? GetPace(psWalker) : GetPace(psWalker) / 2;
	}

	sLine = GetLine(psWalker);
	iFar = Greater(abs(psWalker->sNext.x - sLine.x), abs(psWalker->sNext.y - sLine.y));
	bWaits = (iFar == 0) && MustWait(psWalker);
	if (psWalker->bStill)
	{
		bWaits = true;
		iPace = 0;
	}
	else if ((iFar > 0) && (iFar <= KERB_SLOWER * iPace) && IsNearKerb(psWalker) && !CanDash(psWalker, iFar / iPace))
	{
		iPace = (iPace + 1) / 2;		//So as not to have to stop.
	}
	else if (IsHeldInMiddle(psWalker, iPace) || IsHeldAtLift(psWalker) || IsHeldAtPlace(psWalker))
	{
		bWaits = true;
		iPace = 0;
	}
	else if (IsAtLift(psWalker))
	{
		TakeStep(psWalker);
		return;
	}
	sGo.Init(0, 0, 0);
	if (iFar > 0)
	{
		sGo.Init((psWalker->sNext.x - sLine.x) * Lesser(iPace, iFar) / iFar, (psWalker->sNext.y - sLine.y) * Lesser(iPace, iFar) / iFar, 0);
	}
	sAside = Glide(psWalker, GetPace(psWalker));
	if (Greater(abs(sGo.x + sAside.x - psPassing->sAside.x), abs(sGo.y + sAside.y - psPassing->sAside.y)) > GetPace(psWalker))
	{
		sAside = psPassing->sAside;
	}
	if (!mcPassing.CanMove(uiWho, SInt32Vec3(sLine.x + sGo.x + sAside.x, sLine.y + sGo.y + sAside.y, sLine.z), &uiBy))
	{
		if (mcPassing.CanMove(uiWho, SInt32Vec3(psWalker->sPlace.x + sGo.x, psWalker->sPlace.y + sGo.y, sLine.z), &uiBy))
		{
			sAside = psPassing->sAside;
		}
		else
		{
			iPace = 0;
			psPassing->uiHeldBy = uiBy;
			bWaits = bWaits || IsBehindLift(psWalker, uiBy);
			sAside = mcPassing.CanMove(uiWho, SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy) ? sAside : psPassing->sAside;
		}
	}

	sWasAside = psPassing->sAside;
	psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
	psPassing->sAside = sAside;
	if (iPace > 0)
	{
		sWas = SInt32Vec3(sLine.x + sWasAside.x, sLine.y + sWasAside.y, sLine.z);
		Walk(psWalker, iPace);
		LimitStep(psWalker, sWas);
		psPassing->uiHeld = (iPace * PASS_EASE_WHOLE < GetPace(psWalker)) ? psPassing->uiHeld : (uint16)0;
	}
	else if (!bWaits)
	{
		psPassing->uiHeld++;
	}
	SetDown(psWalker);
	mcPassing.Move(uiWho, psWalker->sPlace);
	psPassing->uiSideways = (uint8)Greater((int32)psPassing->uiSideways - 1, 0);
	if (psPassing->uiRoadside == RO_Back)
	{
		ComeUp(psWalker);
		return;
	}
	if (psPassing->uiHeld < SIDEWAYS_AFTER)
	{
		return;
	}
	if (psPassing->uiHeld < BLOCKED_AFTER)
	{
		psPassing->uiSideways = SIDEWAYS_TICKS;
		return;
	}

	uiBy = mcPassing.FindBlocker(uiWho);
	if (psPassing->bCrowd && (psPassing->uiHeld < SQUEEZE_QUARREL) && IsBehindBlocked(uiWho))
	{
		return;			//They look on, for a while.
	}
	if ((uiBy != PASS_NONE) && psPassing->bCrowd)
	{
		mcPassing.Squeeze(psPassing);
	}
	else if ((uiBy != PASS_NONE) && (IsOffKerb(psWalker) || IsOffKerb(Get(uiBy))))
	{
		mcPassing.Squeeze(psPassing);		//It's no place to stand and have it out.
	}
	else if ((uiBy != PASS_NONE) && (Get(uiBy)->sPassing.uiState == PS_None) && (GetPassFar(psWalker->sPlace, Get(uiBy)->sPlace) > MEET_FAR))
	{
		GiveWay(uiWho, uiBy);			//They've both stopped for one another, and needn't have.
	}
	else if ((uiBy != PASS_NONE) && (Get(uiBy)->sPassing.uiState == PS_None))
	{
		Block(uiWho, uiBy);
	}
	else if ((psPassing->uiHeld >= (psPassing->bCrowd ? SQUEEZE_CROWD : SQUEEZE_WALKER)) || ((psPassing->uiHeld >= SQUEEZE_STANDER) && (psPassing->uiHeldBy != PASS_NONE) &&
		(!mcPassing.IsWalker(psPassing->uiHeldBy) || Get(psPassing->uiHeldBy)->bStill)))
	{
		mcPassing.Squeeze(psPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's two who stand before one another that hold them up, or hold up whoever does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBehindBlocked(uint16 uiWho)
{
	uint16	uiBy;
	int32	i;

	uiBy = Get(uiWho)->sPassing.uiHeldBy;
	for (i = 0; (i < QUEUE_LOOK) && (uiBy != PASS_NONE) && mcPassing.IsWalker(uiBy); i++)
	{
		if (Get(uiBy)->sPassing.uiState == PS_Blocked)
		{
			return true;
		}
		uiBy = Get(uiBy)->sPassing.uiHeldBy;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who can't get by stop, until somebody says who gives way or a while's gone by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Block(uint16 uiWho, uint16 uiOther)
{
	SBlocked*	psBlocked;
	SPassing*	psPassing;
	int32		i;

	for (i = 0; i < 2; i++)
	{
		psPassing = &Get((i == 0) ? uiWho : uiOther)->sPassing;
		psPassing->uiState = PS_Blocked;
		psPassing->uiFor = (i == 0) ? uiOther : uiWho;
		psPassing->uiLeft = (uint16)(BLOCKED_TICKS + i);
		psPassing->uiHeld = 0;
		FaceTo(Get((i == 0) ? uiWho : uiOther), Get((i == 0) ? uiOther : uiWho)->sPlace);
	}
	psBlocked = masBlocked.Add();
	psBlocked->uiWho = uiWho;
	psBlocked->uiOther = uiOther;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone goes back to where they can be passed, and the other goes on.  If there's nowhere for them to then the other does, and
// if there isn't for either they push by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GiveWay(uint16 uiWho, uint16 uiTo)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = Get(uiWho);
	psOther = Get(uiTo);
	psWalker->sPassing.uiState = PS_None;
	psWalker->sPassing.uiHeld = 0;
	if (psOther->sPassing.uiState == PS_Blocked)
	{
		psOther->sPassing.uiState = PS_None;
		psOther->sPassing.uiHeld = 0;
	}
	if (!mcPassing.IsWalker(uiWho) || !mcPassing.IsWalker(uiTo) || !IsOnFoot(psWalker) || !IsOnFoot(psOther) || TakeRefuge(psWalker, psOther))
	{
		return;
	}
	if ((psOther->sPassing.uiState != PS_None) || !TakeRefuge(psOther, psWalker))
	{
		mcPassing.Squeeze(&psWalker->sPassing);
		mcPassing.Squeeze(&psOther->sPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place that the other can get by, there or behind them.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindRefuge(SCityWalker* psWalker, SCityWalker* psOther, SRefuge* psDest)
{
	SWayRoom*	psRoom;
	SInt32Vec3	sLine;
	SInt32Vec2	sLeft;
	size		uiNow;
	size		ui;
	int32		iSide;
	int32		iLane;

	uiNow = psWalker->asRoom.IsEmpty() ? 0 : GetRoomNow(psWalker);
	if (!psWalker->asRoom.IsEmpty())
	{
		//They may only have to stand where they are.
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = GetLeftAt(psWalker, uiNow);
		sLine = GetLine(psWalker);
		for (iSide = 1; iSide >= -1; iSide -= 2)
		{
			iLane = (iSide > 0) ? psRoom->iLeft : -psRoom->iRight;
			if (IsRefuge(SInt32Vec3(sLine.x + sLeft.x * iLane / 256, sLine.y + sLeft.y * iLane / 256, sLine.z), psOther))
			{
				psDest->bHere = true;
				psDest->uiRoom = (uint16)uiNow;
				psDest->iLane = (int16)iLane;
				psDest->iFar = 0;
				return true;
			}
		}
	}
	for (ui = uiNow; (ui > 0) && (uiNow - ui < REFUGE_FAR); ui--)
	{
		psRoom = psWalker->asRoom.Get(ui - 1);
		if ((psWalker->uiLeg == WK_Indoors) && psWalker->asIndoors.Get(psRoom->uiStep)->bLift)
		{
			return false;
		}
		if ((psWalker->uiLeg == WK_Street) && IsInTraffic(SInt32Vec2(psRoom->sPlace.x / TRAFFIC_CELL, psRoom->sPlace.y / TRAFFIC_CELL)))
		{
			return false;
		}
		sLeft = GetLeftAt(psWalker, ((ui == 1) && (psWalker->asRoom.NumElements() > 1)) ? 1 : ui - 1);
		for (iSide = 1; iSide >= -1; iSide -= 2)
		{
			iLane = (iSide > 0) ? psRoom->iLeft : -psRoom->iRight;
			if (IsRefuge(SInt32Vec3(psRoom->sPlace.x + sLeft.x * iLane / 256, psRoom->sPlace.y + sLeft.y * iLane / 256, psRoom->sPlace.z), psOther))
			{
				psDest->bHere = false;
				psDest->uiRoom = (uint16)(ui - 1);
				psDest->iLane = (int16)iLane;
				psDest->iFar = (int32)(uiNow - ui) + 1;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They go there.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::TakeRefuge(SCityWalker* psWalker, SCityWalker* psOther)
{
	SRefuge	sRefuge;

	if (psWalker->sPassing.bCrowd || !FindRefuge(psWalker, psOther, &sRefuge))		//Everybody behind them would have to go back too.
	{
		return false;
	}
	if (!sRefuge.bHere)
	{
		psWalker->uiRoom = (uint16)(GetRoomNow(psWalker) - 1);
	}
	psWalker->sPassing.uiState = (uint16)(sRefuge.bHere ? PS_Aside : PS_Back);
	psWalker->sPassing.uiBackTo = sRefuge.uiRoom;
	psWalker->sPassing.iLane = sRefuge.iLane;
	psWalker->sPassing.uiFor = GetWho(psOther);
	psWalker->sPassing.uiLeft = ASIDE_TICKS;
	psWalker->sPassing.uiHeld = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places back along their way they'd have to go to let another by, or INT32_MAX if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetFarBack(uint16 uiWho, uint16 uiTo)
{
	SRefuge	sRefuge;

	return FindRefuge(Get(uiWho), Get(uiTo), &sRefuge) ? sRefuge.iFar : INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who are blocked stand there for so long, if nobody says which gives way before.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks)
{
	Get(uiWho)->sPassing.uiLeft = (uint16)iTicks;
	Get(uiOther)->sPassing.uiLeft = (uint16)(iTicks + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be walking if it weren't for others.  Not those who wait at a kerb, or have it out with somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldUp(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (!mcPassing.IsWalker(uiWho) || !IsOnFoot(psWalker) || (psWalker->uiStood < HELD_UP_TICKS) || (psWalker->sPassing.uiState == PS_Blocked))
	{
		return false;
	}
	return (psWalker->sPassing.uiHeldBy != PASS_NONE) && !((psWalker->uiLeg == WK_Street) && (GetLine(psWalker).x == psWalker->sNext.x) && (GetLine(psWalker).y == psWalker->sNext.y));
}


//////////////////////////////////////////////////////////////////////////
//
// What they wait at, if they've stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAtStop(uint16 uiWho) { return IsWalking(uiWho) && (Get(uiWho)->uiLeg == WK_AtStop); }
bool CCityWalkers::IsAtPlatform(uint16 uiWho) { return IsWalking(uiWho) && IsOnPlatform(Get(uiWho)); }
bool CCityWalkers::IsByLift(uint16 uiWho) { return IsWalking(uiWho) && (FindLift(Get(uiWho)) != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// The side that what they wait for comes from, or CS_Max if they don't wait for anything.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWalkers::FindLook(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SIndoorStep*	psLift;
	SInt32Vec3		sLift;

	psWalker = Get(uiWho);
	if (IsAtStop(uiWho))
	{
		return (uint8)((psWalker->uiFacing + 1) & (CS_Max - 1));		//They look at the road, and what drives there keeps left.
	}
	psLift = FindLift(psWalker);
	if (psLift == NULL)
	{
		return CS_Max;
	}
	sLift = GetFinePlace(psLift->sPlace, psWalker->sPlace.z);
	if (abs(sLift.x - psWalker->sPlace.x) >= abs(sLift.y - psWalker->sPlace.y))
	{
		return (uint8)((sLift.x >= psWalker->sPlace.x) ? CS_East : CS_West);
	}
	return (uint8)((sLift.y >= psWalker->sPlace.y) ? CS_South : CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsOnStair(uint16 uiWho)
{
	SCityWalker*	psWalker;
	int32			iFrom;

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg != WK_Indoors) || ((size)psWalker->uiStep >= psWalker->asIndoors.NumElements()))
	{
		return false;
	}
	iFrom = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get(psWalker->uiStep - 1)->iStorey : GetPlaceStorey(GetLeg(psWalker)->sFrom);
	return (iFrom != psWalker->asIndoors.Get(psWalker->uiStep)->iStorey) && !psWalker->asIndoors.Get(psWalker->uiStep)->bLift;
}


//////////////////////////////////////////////////////////////////////////
//
// Another way through a building to where they're going, past whoever's in the way or by the lift if that's on the stairs.
// False if there's none, or it's much longer.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoRound(uint16 uiWho, uint16 uiBy)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	SIndoorStep		sStep;
	SPlace			sFrom;
	SInt32Vec2		sAt;
	SInt32Vec2		sTo;
	size			ui;
	int32			iFar;
	bool			bStair;

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg != WK_Indoors) || IsOnStair(uiWho) || !mcPassing.IsWalker(uiBy) || (Get(uiBy)->uiLeg != WK_Indoors))
	{
		return false;
	}
	psLeg = GetLeg(psWalker);
	sFrom = GetPlace(uiWho);
	bStair = IsOnStair(uiBy);
	if (!mpcWays->CanStand(sFrom) || !mpcWays->FindWayRound(&masRound, sFrom, psLeg->sTo, GetPlace(uiBy), bStair))
	{
		return false;
	}
	sAt = GetPlaceFine(sFrom);
	iFar = 0;
	for (ui = 0; ui < masRound.NumElements(); ui++)
	{
		sTo = masRound.Get(ui)->sPlace;
		iFar += Greater(abs(sTo.x - sAt.x), abs(sTo.y - sAt.y));
		sAt = sTo;
	}
	if (iFar > mpcWays->GetFar(sFrom, psLeg->sTo) * ROUND_WORTH + ROUND_ANYWAY)
	{
		return false;
	}
	sStep.sPlace = GetPlaceFine(sFrom);
	sStep.iStorey = (int16)GetPlaceStorey(sFrom);
	sStep.bLift = false;
	sStep.uiCore = CITY_NONE;
	psWalker->asIndoors.ReInit();
	psWalker->asIndoors.Add(&sStep);
	for (ui = 0; ui < masRound.NumElements(); ui++)
	{
		psWalker->asIndoors.Add(masRound.Get(ui));
	}
	psLeg->sFrom = sFrom;
	psWalker->iStorey = sStep.iStorey;
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->sPassing.uiState = PS_None;
	psWalker->sPassing.uiHeld = 0;
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	TakeIndoorStep(psWalker);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone there is clear of the rest of another's way, or of the way back that they're on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsRefuge(SInt32Vec3 sPlace, SCityWalker* psOther)
{
	size	uiFrom;
	size	uiTo;
	size	ui;

	if (psOther->asRoom.IsEmpty())
	{
		return true;
	}
	if (psOther->sPassing.uiState == PS_Back)
	{
		uiFrom = psOther->sPassing.uiBackTo;
		uiTo = (size)psOther->uiRoom + 1;
	}
	else
	{
		uiFrom = GetRoomNow(psOther);
		uiTo = (uiFrom + REFUGE_SEEN < psOther->asRoom.NumElements()) ? uiFrom + REFUGE_SEEN : psOther->asRoom.NumElements();
	}
	for (ui = uiFrom; ui < uiTo; ui++)
	{
		if (GetPassFar(sPlace, psOther->asRoom.Get(ui)->sPlace) < REFUGE_CLEAR)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of having it out with somebody, going back for them or letting them by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Meet(SCityWalker* psWalker)
{
	SPassing*	psPassing;

	psPassing = &psWalker->sPassing;
	psPassing->uiLeft = (uint16)Greater((int32)psPassing->uiLeft - 1, 0);
	if (psPassing->bCrowd && (psPassing->uiState == PS_Aside))
	{
		EndAside(psWalker);		//Nobody waits for a whole crowd to get by.
	}
	else if (psPassing->uiState == PS_Back)
	{
		psPassing->uiBackTo = psPassing->bCrowd ? psWalker->uiRoom : psPassing->uiBackTo;
		GoBack(psWalker);
	}
	else if (psPassing->uiState == PS_Aside)
	{
		StandAside(psWalker);
	}
	else if (psPassing->uiLeft == 0)
	{
		GiveWay(GetWho(psWalker), psPassing->uiFor);
	}
	mcPassing.Move(GetWho(psWalker), psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Along their way the other way round.  uiRoom is the place that they're going back to first.  Whoever comes after them has to go
// back as well.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GoBack(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec3	sTo;
	uint16		uiWho;
	uint16		uiBy;
	int32		iPace;
	int32		iFar;

	uiWho = GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	sLine = GetLine(psWalker);
	sTo = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	iPace = GetPace(psWalker);
	iFar = Greater(abs(sTo.x - sLine.x), abs(sTo.y - sLine.y));
	if (iFar > iPace)
	{
		sTo.Init(sLine.x + (sTo.x - sLine.x) * iPace / iFar, sLine.y + (sTo.y - sLine.y) * iPace / iFar, sLine.z + (sTo.z - sLine.z) * iPace / iFar);
	}
	if (!mcPassing.CanMove(uiWho, SInt32Vec3(sTo.x + psPassing->sAside.x, sTo.y + psPassing->sAside.y, sTo.z), &uiBy) && (psPassing->uiLeft > 0))
	{
		psPassing->uiHeldBy = uiBy;
		psPassing->uiHeld++;
		if ((psPassing->uiHeld >= BLOCKED_AFTER) && (!mcPassing.IsWalker(uiBy) || (Get(uiBy)->sPassing.uiState != PS_Back)))
		{
			psPassing->uiHeld = 0;
			if (!mcPassing.IsWalker(uiBy) || (Get(uiBy)->sPassing.uiState != PS_None) || !TakeRefuge(Get(uiBy), psWalker))
			{
				mcPassing.Squeeze(psPassing);
			}
		}
		return;
	}
	psPassing->uiHeld = 0;
	psPassing->uiSqueeze = (uint8)Greater((int32)psPassing->uiSqueeze - 1, 0);
	psWalker->uiWalked += (uint32)Lesser(iPace, iFar);
	FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.x - sLine.x, psWalker->sPlace.y + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.y - sLine.y, 0));
	psWalker->sPlace.Init(sTo.x + psPassing->sAside.x, sTo.y + psPassing->sAside.y, sTo.z);
	if (iFar > iPace)
	{
		return;
	}
	psWalker->uiStep = psWalker->asRoom.Get(psWalker->uiRoom)->uiStep;
	if (psWalker->uiLeg == WK_Indoors)
	{
		psWalker->iStorey = psWalker->asIndoors.Get(psWalker->uiStep)->iStorey;
	}
	if ((psWalker->uiRoom > psPassing->uiBackTo) && (psPassing->uiLeft > 0))
	{
		psWalker->uiRoom--;
		return;
	}
	psWalker->uiRoom = GetRoomOf(psWalker, psWalker->uiStep);
	psWalker->sNext = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	psPassing->uiState = PS_Aside;
	psPassing->uiLeft = ASIDE_TICKS;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside their way, facing whoever they let by, until they have.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StandAside(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec2	sAside;
	SInt32Vec2	sLeft;
	SInt32Vec2	sTo;
	uint16		uiBy;
	int32		iBy;
	int32		iFar;

	psPassing = &psWalker->sPassing;
	sLine = GetLine(psWalker);
	sLeft = GetLeftAt(psWalker, GetRoomNow(psWalker));
	iBy = Greater(GetPace(psWalker) / 2, 1);
	sTo.Init(sLeft.x * psPassing->iLane / 256 - psPassing->sAside.x, sLeft.y * psPassing->iLane / 256 - psPassing->sAside.y);
	iFar = Greater(abs(sTo.x), abs(sTo.y));
	if (iFar > 0)
	{
		sAside.Init(psPassing->sAside.x + sTo.x * Lesser(iBy, iFar) / iFar, psPassing->sAside.y + sTo.y * Lesser(iBy, iFar) / iFar);
		if (mcPassing.CanMove(GetWho(psWalker), SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy))
		{
			psPassing->sAside = sAside;
			psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
			psWalker->uiWalked += (uint32)Lesser(iBy, iFar);
		}
	}
	FaceTo(psWalker, Get(psPassing->uiFor)->sPlace);
	if ((psPassing->uiLeft == 0) || !mcPassing.IsWalker(psPassing->uiFor) || (Get(psPassing->uiFor)->sPassing.uiState == PS_Aside) ||
		(mcPassing.IsClearOf(psWalker->sPlace, psPassing->uiFor) && mcPassing.IsClearOf(sLine, psPassing->uiFor) && (Get(psPassing->uiFor)->sPassing.uiHeld == 0)))
	{
		EndAside(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on along their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::EndAside(SCityWalker* psWalker)
{
	psWalker->sPassing.uiState = PS_None;
	psWalker->sPassing.uiHeld = 0;
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	Face(psWalker);
}

