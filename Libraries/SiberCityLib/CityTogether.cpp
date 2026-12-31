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
//////////////////////////////////////////////////////////////////////////
//
// Those who are on their way to the same place and go there together.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityUnits.h"


#define JOINERS_EACH			64		//How many a thread sees to at a time.
#define TOGETHER_GOALS		4						//Game cells between where two are going who may go there together.
#define TOGETHER_NEAR		(6 * TRAFFIC_CELL)		//How far from each other they are at most for one to wait for the other,
#define TOGETHER_WAIT		200						//and for how many ticks of a trip.
#define TOGETHER_CLEAR		5						//Game cells out from the door that they came by, so that nobody behind them is held up in it.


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
	bIn = GetRoomAt(sOne) != CITY_NONE;
	if (bIn != (GetRoomAt(sOther) != CITY_NONE))
	{
		return false;
	}
	sCell = GetPlaceCell(sOne);
	sNear = GetPlaceCell(sOther);
	return bIn ? msParts.pcWays->IsSamePart(sOne, sOther) : (GetCellsApart(sCell, sNear) <= TOGETHER_GOALS);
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
	uiTask = GetTaskOf(uiWho);
	return mcWalkers.IsOnFoot(psWalker) && (psWalker->uiLeg == WK_Street) && (psWalker->uiStep >= TOGETHER_CLEAR) && !psWalker->bRunning && (psWalker->uiHaste == HA_None) && !mcGaits.IsHurried(uiWho) && IsGoing(uiWho) && (GetCompany(uiWho)->uiLed != muiTicks) && (psWalker->sPassing.uiState == PS_None) && !IsArrestTask(uiTask) && (uiTask != PTA_BeHeld);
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
	iFar = GetWalkFar(psWalker->sPlace, psOther->sPlace);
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
	SHousehold*	psHousehold;
	uint16		uiNearest;
	uint16		uiOther;
	int32		iNearest;
	uint8		ui;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = TOGETHER_NEAR;
	psHousehold = HasHome(uiWho) ? GetHouseholdOf(uiWho) : NULL;		//Whoever's leaving has none.
	for (uiOther = (psHousehold != NULL) ? psHousehold->uiFirst : (uint16)BEHAVIOUR_NONE; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		ConsiderCompany(uiWho, uiOther, &uiNearest, &iNearest);
	}
	for (ui = 0; (ui < TIES_EACH) && (uiNearest == BEHAVIOUR_NONE); ui++)
	{
		uiOther = GetLiked(uiWho, ui, 0);
		if (uiOther != BEHAVIOUR_NONE)
		{
			ConsiderCompany(uiWho, uiOther, &uiNearest, &iNearest);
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
void CCityBehaviour::WaitForCompany(uint16 uiWho, uint16 uiOther)
{
	SCompany*	psOne;
	SCompany*	psOther;

	psOne = GetCompany(uiWho);
	psOther = GetCompany(uiOther);
	if ((mcWalkers.Get(uiWho)->uiLeg != WK_Street) || (mcWalkers.Get(uiOther)->uiLeg != WK_Street) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsCrossing(uiOther) ||
		(psOne->uiWaited >= TOGETHER_WAIT) || (psOther->uiWaited >= TOGETHER_WAIT))
	{
		return;
	}
	mcWalkers.WaitForOther(uiWho, uiOther);
	psOne->uiWaited += TOGETHER_TICKS;
	psOther->uiWaited += TOGETHER_TICKS;
	psOne->uiWaits = muiTicks;
	psOther->uiWaits = muiTicks;
}


//Those who are walking, as they're shared out.
struct SShareWalking
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint16>*	pauiWalking;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayJoin(uint16 uiWho) { return mcWalkers.IsWalking(uiWho) && (GetCompany(uiWho)->uiWaits != muiTicks) && IsFreeToJoin(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anybody for them to walk with, as things are.  It only reads.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShareMayJoin(void* pvWalking, size uiFrom, size uiEnd)
{
	SShareWalking*	psWalking;
	CCityBehaviour*	pcPeople;
	uint16			uiWho;
	size			ui;

	psWalking = (SShareWalking*)pvWalking;
	pcPeople = psWalking->pcPeople;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		uiWho = *psWalking->pauiWalking->Get(ui);
		*pcPeople->mauiMay.Get(uiWho) = (pcPeople->MayJoin(uiWho) && (pcPeople->FindCompany(uiWho) != BEHAVIOUR_NONE)) ? 1 : 0;
	}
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
	SShareWalking			sWalking;
	SCompany*				psCompany;
	uint16					uiWho;
	uint16					uiOther;
	size					ui;

	auiWalking.Init();		//Their own order changes as some of them go to each other's sides or leave them.
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		auiWalking.Add(&uiWho);
	}
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = GetCompany(uiWho);
		if (!psCompany->sGoal.Is(mcWalkers.Get(uiWho)->sGoal))
		{
			psCompany->sGoal = mcWalkers.Get(uiWho)->sGoal;
			psCompany->uiWaited = 0;
		}
		if (mcWalkers.IsBeside(uiWho))
		{
			uiOther = mcWalkers.Get(uiWho)->uiBeside;
			if (!IsArrestTask(GetTaskOf(uiWho)) && (!mcWalkers.IsWalking(uiOther) || mcWalkers.Get(uiWho)->bRunning || mcWalkers.Get(uiOther)->bRunning || (mcWalkers.Get(uiOther)->uiLeg == WK_Indoors) || !IsSameWay(uiWho, uiOther)))
			{
				mcWalkers.LeaveSide(uiWho);
				continue;
			}
			GetCompany(uiOther)->uiLed = muiTicks;
		}
	}
	sWalking.pcPeople = this;
	sWalking.pauiWalking = &auiWalking;
	ShareAmong(msParts.pcThreads, ShareMayJoin, &sWalking, auiWalking.NumElements(), JOINERS_EACH);
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = GetCompany(uiWho);
		uiOther = ((*mauiMay.Get(uiWho) != 0) && MayJoin(uiWho)) ? FindCompany(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiOther != BEHAVIOUR_NONE)
		{
			if (IsLeader(uiWho, uiOther) ? mcWalkers.WalkBeside(uiOther, uiWho) : mcWalkers.WalkBeside(uiWho, uiOther))
			{
				GetCompany(uiWho)->uiLed = muiTicks;
				GetCompany(uiOther)->uiLed = muiTicks;
				GetCompany(uiWho)->uiWaits = 0;
				GetCompany(uiOther)->uiWaits = 0;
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
