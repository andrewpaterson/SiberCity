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
#include "CityWalkers.h"


#define WALKER_WAYS_EACH_TICK	32		//Whoever is left over sets off on the next.
#define RUN_FASTER			2
#define PACE_SLOWEST			17		//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST			24
#define KEEP_FIRST				2		//The fine cells of a game cell that people keep to, clear of walls and kerbs.
#define KEEP_LAST				5
#define NO_WAY_TICKS			600		//What a way that can't be found takes.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Init(void)
{
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcTraffic = NULL;
	masWalkers.Init();
	mauiWalking.Init();
	mauiWaiting.Init();
	msShown.Init(0, 0);
	miShownFar = -1;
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
		masWalkers.Get(ui)->asWay.Kill();
		masWalkers.Get(ui)->asIndoors.Kill();
	}
	mauiWaiting.Kill();
	mauiWalking.Kill();
	masWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's going anywhere.  The three outlive it, and pcTraffic may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed)
{
	SCityWalker*	psWalker;
	CRandom			cRandom;
	size			ui;

	Kill();
	Init();
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcTraffic = pcTraffic;
	cRandom.Init(uiSeed);
	for (ui = 0; ui < uiPeople; ui++)
	{
		psWalker = masWalkers.Add();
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
		psWalker->uiDoorOut = CITY_NONE;
		psWalker->uiDoorIn = CITY_NONE;
		psWalker->uiStep = 0;
		psWalker->iStorey = 0;
		psWalker->uiLeg = WK_None;
		psWalker->uiPart = WKP_Done;
		psWalker->uiPace = (uint8)cRandom.Next(PACE_SLOWEST, PACE_FASTEST);
		psWalker->uiFacing = CS_South;
		psWalker->bRunning = false;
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
// 0.  True if it's another place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::SetShown(SInt32Vec2 sMiddle, int32 iFar)
{
	bool	bMoved;

	bMoved = (sMiddle.x != msShown.x) || (sMiddle.y != msShown.y) || (iFar != miShownFar);
	msShown = sMiddle;
	miShownFar = iFar;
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
	return ((psWalker->uiLeg == WK_Indoors) || (psWalker->uiLeg == WK_Street)) && (psWalker->iHidden == 0);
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
// They set off when it's their turn to have a way found, in place of anywhere else they were going.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Start(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	SCityWalker*	psWalker;

	Stop(uiWho);
	psWalker = Get(uiWho);
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sTo;
	psWalker->uiLeg = WK_Waiting;
	psWalker->iHidden = 0;
	psWalker->uiWalked = 0;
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
	Get(uiWho)->uiLeg = WK_None;
	Get(uiWho)->uiPart = WKP_Done;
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
// The game cell of a street that a place is reached by.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetStreetCell(SPlace sPlace, uint16 uiDoor)
{
	return (uiDoor != CITY_NONE) ? mpcWays->GetDoor(uiDoor)->sOutside : GetPlaceCell(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBetweenLots(SCityWalker* psWalker)
{
	return !mpcWays->IsSameLot(psWalker->sFrom, psWalker->sGoal) || (psWalker->uiDoorOut == CITY_NONE) || (psWalker->uiDoorIn == CITY_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Finds the way.  Someone for whom there's none gets there all the same, unseen.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Begin(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	psWalker->uiDoorOut = mpcWays->GetDoorOf(psWalker->sFrom);
	psWalker->uiDoorIn = mpcWays->GetDoorOf(psWalker->sGoal);
	psWalker->asWay.ReInit();
	if (!IsBetweenLots(psWalker))
	{
		StartPart(psWalker, WKP_In);
		return;
	}
	if (!mpcPaths->FindWay(&psWalker->asWay, GetStreetCell(psWalker->sFrom, psWalker->uiDoorOut), GetStreetCell(psWalker->sGoal, psWalker->uiDoorIn)))
	{
		psWalker->asWay.ReInit();
	}
	StartPart(psWalker, WKP_Out);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartPart(SCityWalker* psWalker, EWalkPart ePart)
{
	psWalker->uiPart = (uint8)ePart;
	psWalker->uiStep = 0;
	switch (ePart)
	{
	case WKP_Out:
		if (psWalker->uiDoorOut == CITY_NONE)
		{
			psWalker->uiLeg = WK_Hidden;	//They come out onto the street.
			StartPart(psWalker, WKP_Street);
			return;
		}
		StartIndoors(psWalker, psWalker->sFrom, MakeCityPlace(mpcWays->GetDoor(psWalker->uiDoorOut)->sInside, 0), false);
		return;
	case WKP_Street:
		StartStreet(psWalker);
		return;
	case WKP_In:
		if (psWalker->uiDoorIn == CITY_NONE)
		{
			StartPart(psWalker, WKP_Done);
			return;
		}
		if (!IsBetweenLots(psWalker))
		{
			StartIndoors(psWalker, psWalker->sFrom, psWalker->sGoal, false);
			return;
		}
		StartIndoors(psWalker, MakeCityPlace(mpcWays->GetDoor(psWalker->uiDoorIn)->sInside, 0), psWalker->sGoal, true);
		return;
	default:
		psWalker->iHidden = 0;
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Through a building, from its door if bFromDoor.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo, bool bFromDoor)
{
	SIndoorStep	sStep;
	SInt32Vec2	sFine;

	if ((!IsShown(sFrom) && !IsShown(sTo)) || !mpcWays->FindWay(&psWalker->asIndoors, sFrom, sTo))
	{
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = mpcWays->GetFar(sFrom, sTo) * WALK_UNITS / GetPace(psWalker) + 1;
		return;
	}
	sFine = GetPlaceFine(sFrom);
	if (bFromDoor && (psWalker->uiLeg == WK_Street))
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
		StartPart(psWalker, (EWalkPart)(psWalker->uiPart + 1));
		return;
	}
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartStreet(SCityWalker* psWalker)
{
	if (psWalker->asWay.IsEmpty())
	{
		psWalker->uiLeg = WK_Hidden;
		psWalker->iHidden = NO_WAY_TICKS;
		return;
	}
	psWalker->sNext = mpcPaths->GetSpot(*psWalker->asWay.Get(0), psWalker->sKeep);
	if (psWalker->uiLeg != WK_Indoors)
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
	bool	bIndoors;

	bIndoors = psWalker->uiLeg == WK_Indoors;
	psWalker->uiStep++;
	if (psWalker->uiStep >= (bIndoors ? psWalker->asIndoors.NumElements() : psWalker->asWay.NumElements()))
	{
		StartPart(psWalker, (EWalkPart)(psWalker->uiPart + 1));
	}
	else if (bIndoors)
	{
		TakeIndoorStep(psWalker);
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
	SInt32Vec3	sLeft;
	int32		iFar;

	while ((iPace > 0) && (psWalker->uiPart != WKP_Done) && (psWalker->iHidden == 0))
	{
		sLeft.Init(psWalker->sNext.x - psWalker->sPlace.x, psWalker->sNext.y - psWalker->sPlace.y, psWalker->sNext.z - psWalker->sPlace.z);
		iFar = Greater(abs(sLeft.x), abs(sLeft.y));
		if (iFar <= iPace)
		{
			psWalker->sPlace = psWalker->sNext;
			psWalker->uiWalked += (uint32)iFar;
			iPace -= iFar;
			if (MustWait(psWalker))
			{
				return;
			}
			TakeStep(psWalker);
		}
		else
		{
			psWalker->sPlace.Init(psWalker->sPlace.x + sLeft.x * iPace / iFar, psWalker->sPlace.y + sLeft.y * iPace / iFar, psWalker->sPlace.z + sLeft.z * iPace / iFar);
			psWalker->uiWalked += (uint32)iPace;
			iPace = 0;
		}
	}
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
	while ((iTicks > 0) && (psWalker->uiPart != WKP_Done))
	{
		if (psWalker->iHidden > 0)
		{
			iSkip = Lesser(psWalker->iHidden, iTicks);
			psWalker->iHidden -= iSkip;
			iTicks -= iSkip;
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Hidden))
			{
				StartPart(psWalker, (EWalkPart)(psWalker->uiPart + 1));
			}
		}
		else
		{
			Walk(psWalker, GetPace(psWalker));
			iTicks--;
		}
	}
	return psWalker->uiPart == WKP_Done;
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
	SInt32Vec2		sCell;

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Indoors))
	{
		sPlace = MakeCityPlace(SInt32Vec2(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS), psWalker->iStorey);
		if ((psWalker->uiLeg == WK_Street) || (mpcWays->GetDoorOf(sPlace) != CITY_NONE))
		{
			return sPlace;
		}
	}
	if ((psWalker->uiPart == WKP_In) && (psWalker->uiLeg != WK_Waiting) && IsBetweenLots(psWalker))
	{
		sCell = GetStreetCell(psWalker->sGoal, psWalker->uiDoorIn);
		return MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0);
	}
	return psWalker->sFrom;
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
