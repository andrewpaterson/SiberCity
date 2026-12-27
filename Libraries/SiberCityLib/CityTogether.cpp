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
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"


#define TOGETHER_GOALS		4						//Game cells between where two are going who may go there together.
#define TOGETHER_NEAR		(6 * TRAFFIC_CELL)		//How far from each other they are at most for one to wait for the other,
#define TOGETHER_WAIT		200						//and for how many ticks of a trip.
#define TOGETHER_CLEAR		5						//Game cells out from the door that they came by, so that nobody behind them is held up in it.
#define HELD_YOUNGER		9						//Years: a child who's younger holds the hand of whoever they walk beside,
#define HELD_FAR			112						//unless they're further off than this.


//////////////////////////////////////////////////////////////////////////
//
// Whether two are on their way to the same place: the same building, or as good as the same spot out of doors.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSameWay(uint16 uiWho, uint16 uiOther)
{
	SPlace		sOne;
	SPlace		sOther;
	SInt32Vec2	sCell;
	SInt32Vec2	sNear;
	bool		bIn;

	sOne = mcWalkers.Get(uiWho)->sGoal;
	sOther = mcWalkers.Get(uiOther)->sGoal;
	bIn = msParts.pcWays->GetRoomAt(sOne) != CITY_NONE;
	if (bIn != (msParts.pcWays->GetRoomAt(sOther) != CITY_NONE))
	{
		return false;
	}
	sCell = GetPlaceCell(sOne);
	sNear = GetPlaceCell(sOther);
	return bIn ? msParts.pcWays->IsSamePart(sOne, sOther) : (abs(sCell.x - sNear.x) + abs(sCell.y - sNear.y) <= TOGETHER_GOALS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd walk with somebody now: they're out of doors and clear of the door, on foot by themselves,
// and they aren't late, in a chase or a fight, or at odds with anybody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFreeToJoin(uint16 uiWho)
{
	SCityWalker*	psWalker;
	uint16			uiTask;

	psWalker = mcWalkers.Get(uiWho);
	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	return mcWalkers.IsOnFoot(psWalker) && (psWalker->uiLeg == WK_Street) && (psWalker->uiStep >= TOGETHER_CLEAR) && !psWalker->bRunning && !IsHurried(uiWho) && IsGoing(uiWho) && (masCompany.Get(uiWho)->uiLed != muiTicks) && (psWalker->sPassing.uiState == PS_None) && !IsArrestTask(uiTask) && (uiTask != PTA_BeHeld);
}


//////////////////////////////////////////////////////////////////////////
//
// Has the nearer of two be whom they'd go with, if they would and they're near enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ConsiderCompany(uint16 uiWho, uint16 uiOther, uint16* puiNearest, int32* piNearest)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;
	int32			iFar;

	if ((uiOther == uiWho) || !mcWalkers.IsWalking(uiOther) || !IsFreeToJoin(uiOther) || !IsSameWay(uiWho, uiOther))
	{
		return;
	}
	psWalker = mcWalkers.Get(uiWho);
	psOther = mcWalkers.Get(uiOther);
	iFar = Greater(abs(psWalker->sPlace.x - psOther->sPlace.x), abs(psWalker->sPlace.y - psOther->sPlace.y));
	if ((psWalker->iStorey == psOther->iStorey) && (iFar < *piNearest))
	{
		*piNearest = iFar;
		*puiNearest = uiOther;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those they live with, or like, who's going to the same place.  BEHAVIOUR_NONE if nobody is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCompany(uint16 uiWho)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiOther;
	uint16			uiNearest;
	int32			iNearest;
	uint8			ui;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = TOGETHER_NEAR;
	if (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		psHousehold = GetHouseholdOf(uiWho);
		for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
		{
			ConsiderCompany(uiWho, uiOther, &uiNearest, &iNearest);
		}
	}
	for (ui = 0; (ui < TIES_EACH) && (uiNearest == BEHAVIOUR_NONE); ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TIE_LIKED) && (mpTies->GetFeeling(psTie->uiWho, uiWho) >= 0))
		{
			ConsiderCompany(uiWho, psTie->uiWho, &uiNearest, &iNearest);
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of two leads the way and the other's at their side: whoever's grown, of a grown-up and a child.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLeader(uint16 uiWho, uint16 uiOther)
{
	bool	bGrown;

	bGrown = GetCreature(uiWho)->uiAge >= CAG_Grown;
	return (bGrown != (GetCreature(uiOther)->uiAge >= CAG_Grown)) ? bGrown : (uiWho < uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The one who's ahead goes slowly until the other's caught up, but not for long, and not where they'd be in the way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::WaitForCompany(uint16 uiWho, uint16 uiOther)
{
	SCompany*	psOne;
	SCompany*	psOther;

	psOne = masCompany.Get(uiWho);
	psOther = masCompany.Get(uiOther);
	if ((mcWalkers.Get(uiWho)->uiLeg != WK_Street) || (mcWalkers.Get(uiOther)->uiLeg != WK_Street) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsCrossing(uiOther) ||
		(psOne->uiWaited >= TOGETHER_WAIT) || (psOther->uiWaited >= TOGETHER_WAIT))
	{
		return false;
	}
	mcWalkers.WaitForOther(uiWho, uiOther);
	psOne->uiWaited += TOGETHER_TICKS;
	psOther->uiWaited += TOGETHER_TICKS;
	psOne->uiWaits = muiTicks;
	psOther->uiWaits = muiTicks;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who live together or like each other, and are on their way to the same place, go there side by side.  They part when they go
// indoors, where there's less room, or if one of them thinks better of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassTogether(void)
{
	CArrayTemplate<uint16>	auiWalking;
	SCompany*				psCompany;
	uint16					uiWho;
	uint16					uiOther;
	size					ui;

	auiWalking.Init();
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		auiWalking.Add(&uiWho);
	}
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = masCompany.Get(uiWho);
		if (!psCompany->sGoal.Is(mcWalkers.Get(uiWho)->sGoal))
		{
			psCompany->sGoal = mcWalkers.Get(uiWho)->sGoal;
			psCompany->uiWaited = 0;
		}
		if (mcWalkers.IsBeside(uiWho))
		{
			uiOther = mcWalkers.Get(uiWho)->uiBeside;
			if (!IsArrestTask(mpSteps->Get(uiWho)->sWant.uiTask) && (!mcWalkers.IsWalking(uiOther) || mcWalkers.Get(uiWho)->bRunning || mcWalkers.Get(uiOther)->bRunning || (mcWalkers.Get(uiOther)->uiLeg == WK_Indoors) || !IsSameWay(uiWho, uiOther)))
			{
				mcWalkers.LeaveSide(uiWho);
				continue;
			}
			masCompany.Get(uiOther)->uiLed = muiTicks;
		}
	}
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = masCompany.Get(uiWho);
		uiOther = (mcWalkers.IsWalking(uiWho) && (psCompany->uiWaits != muiTicks) && IsFreeToJoin(uiWho)) ? FindCompany(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiOther != BEHAVIOUR_NONE)
		{
			if (IsLeader(uiWho, uiOther) ? mcWalkers.WalkBeside(uiOther, uiWho) : mcWalkers.WalkBeside(uiWho, uiOther))
			{
				masCompany.Get(uiWho)->uiLed = muiTicks;
				masCompany.Get(uiOther)->uiLed = muiTicks;
				masCompany.Get(uiWho)->uiWaits = 0;
				masCompany.Get(uiOther)->uiWaits = 0;
				continue;
			}
			WaitForCompany(uiWho, uiOther);
		}
		if ((psCompany->uiWaits != 0) && (psCompany->uiWaits != muiTicks))
		{
			psCompany->uiWaits = 0;
			if (psCompany->uiLed != muiTicks)
			{
				mcWalkers.SetPaceMost(uiWho, 0);
			}
		}
	}
	auiWalking.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a young child has their hand held by the one they walk beside, and where that one is from them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHandHeld(uint16 uiWho, SInt32Vec3* psFrom)
{
	SCityWalker*	psChild;
	SCityWalker*	psWith;
	uint16			uiWith;

	if (!mcWalkers.IsBeside(uiWho) || (GetCreature(uiWho)->uiAge != CAG_Child) || (GetCreature(uiWho)->uiBorn >= HELD_YOUNGER * 365))
	{
		return false;
	}
	psChild = mcWalkers.Get(uiWho);
	uiWith = psChild->uiBeside;
	psWith = mcWalkers.Get(uiWith);
	if ((GetCreature(uiWith)->uiAge == CAG_Child) || !mcWalkers.IsSeen(uiWith) || (mpItems->GetFirstCarried(uiWith) != ITEM_NONE) || (GetTended(uiWith) != BEHAVIOUR_NONE) || (GetPassFar(psChild->sPlace, psWith->sPlace) > HELD_FAR))
	{
		return false;
	}
	psFrom->Init(psWith->sPlace.x - psChild->sPlace.x, psWith->sPlace.y - psChild->sPlace.y, psWith->sPlace.z - psChild->sPlace.z);
	return true;
}

