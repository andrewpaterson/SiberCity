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
#include "CityGangs.h"
#include "CityTogether.h"
#include "CityUnits.h"


#define JOINERS_EACH	64					//How many a thread sees to at a time.
#define TOGETHER_GOALS	4					//Game cells between where two are going who may go there together.
#define TOGETHER_NEAR	(6 * TRAFFIC_CELL)	//How far from each other they are at most for one to wait for the other,
#define TOGETHER_WAIT	200					//and for how many ticks of a trip.
#define TOGETHER_CLEAR	5					//Game cells out from the door that they came by, so that nobody behind them is held up in it.


//////////////////////////////////////////////////////////////////////////
//
// They walk with nobody.
//
//////////////////////////////////////////////////////////////////////////
void SCompany::Init(void)
{
	sGoal.Init(0, 0);
	uiLed = 0;
	uiWaits = 0;
	uiWaited = 0;
	uiSpare = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiMay.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::Kill(void)
{
	mauiMay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There's room for all of them.
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::Make(void)
{
	mauiMay.ReInit();
	mauiMay.AddNum(mpcPeople->NumWhos());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two are on their way to the same place: the same building, or as good as the same spot out of doors.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTogether::IsSameWay(uint16 uiWho, uint16 uiOther)
{
	SPlace		sOne;
	SPlace		sOther;
	SInt32Vec2	sCell;
	SInt32Vec2	sNear;
	bool		bIn;

	sOne = mpcPeople->GetWalkers()->Get(uiWho)->sGoal;
	sOther = mpcPeople->GetWalkers()->Get(uiOther)->sGoal;
	bIn = mpcPeople->GetRoomAt(sOne) != CITY_NONE;
	if (bIn != (mpcPeople->GetRoomAt(sOther) != CITY_NONE))
	{
		return false;
	}
	sCell = GetPlaceCell(sOne);
	sNear = GetPlaceCell(sOther);
	return bIn ? mpcPeople->GetParts()->pcWays->IsSamePart(sOne, sOther) : (GetCellsApart(sCell, sNear) <= TOGETHER_GOALS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd walk with somebody now, or with somebody else too: they're out of doors and clear of the door, on foot and nobody leads
// them, and they aren't late, in a chase or a fight, or at odds with anybody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTogether::IsFreeToJoin(uint16 uiWho)
{
	SCityWalker*	psWalker;
	uint16			uiTask;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	uiTask = mpcPeople->GetTaskOf(uiWho);
	return mpcPeople->GetWalkers()->IsOnFoot(psWalker) && (psWalker->uiLeg == WK_Street) && ((psWalker->uiStep >= TOGETHER_CLEAR) || (mpcPeople->GetRoomAt(psWalker->sFrom) == CITY_NONE)) && !psWalker->bRunning && (psWalker->uiHaste == HA_None) && !mpcPeople->GetGaits()->IsHurried(uiWho) && mpcPeople->IsGoing(uiWho) && (psWalker->sPassing.uiState == PS_None) && !IsArrestTask(uiTask) && (uiTask != PTA_BeHeld);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room with somebody for one more: they're by themselves, or they lead others of the same crew and there aren't too many.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTogether::IsFreeToFollow(uint16 uiWho, uint16 uiOther)
{
	CCityGangs*	pcGangs;
	int32		iWith;

	pcGangs = mpcPeople->GetGangs();
	if (Get(uiOther)->uiLed != mpcPeople->GetTicks())
	{
		return IsFreeToJoin(uiOther);
	}
	if ((pcGangs->GetCrewOf(uiWho) == NULL) || (pcGangs->GetCrewOf(uiWho) != pcGangs->GetCrewOf(uiOther)))
	{
		return false;
	}
	iWith = mpcPeople->GetWalkers()->GetCompany()->CountBeside(uiOther);
	return (iWith > 0) && (iWith < BESIDE_MOST) && IsFreeToJoin(uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Has the nearer of two be whom they'd go with, if they would and they're near enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::Consider(uint16 uiWho, uint16 uiOther, uint16* puiNearest, int32* piNearest)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;
	int32			iFar;

	if ((uiOther == uiWho) || !mpcPeople->GetWalkers()->IsWalking(uiOther) || !IsFreeToFollow(uiWho, uiOther) || !IsSameWay(uiWho, uiOther))
	{
		return;
	}
	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	psOther = mpcPeople->GetWalkers()->Get(uiOther);
	iFar = GetWalkFar(psWalker->sPlace, psOther->sPlace);
	if ((psWalker->iStorey == psOther->iStorey) && (iFar < *piNearest))
	{
		*piNearest = iFar;
		*puiNearest = uiOther;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those who go out with them in their gang.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTogether::FindOfCrew(uint16 uiWho)
{
	SGangCrew*	psCrew;
	uint16		uiNearest;
	int32		iNearest;
	int32		i;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = TOGETHER_NEAR;
	psCrew = mpcPeople->GetGangs()->GetCrewOf(uiWho);
	for (i = 0; (psCrew != NULL) && (i < psCrew->uiNum); i++)
	{
		Consider(uiWho, psCrew->auiWhos[i], &uiNearest, &iNearest);
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of their crew, those they live with, or those they like, who's going to the same place.  BEHAVIOUR_NONE if nobody is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTogether::Find(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint16		uiNearest;
	uint16		uiOther;
	int32		iNearest;
	uint8		ui;

	uiNearest = FindOfCrew(uiWho);
	if (uiNearest != BEHAVIOUR_NONE)
	{
		return uiNearest;
	}
	iNearest = TOGETHER_NEAR;
	psHousehold = mpcPeople->HasHome(uiWho) ? mpcPeople->GetHouseholdOf(uiWho) : NULL;		//Whoever's leaving has none.
	for (uiOther = (psHousehold != NULL) ? psHousehold->uiFirst : (uint16)BEHAVIOUR_NONE; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		Consider(uiWho, uiOther, &uiNearest, &iNearest);
	}
	for (ui = 0; (ui < TIES_EACH) && (uiNearest == BEHAVIOUR_NONE); ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, 0);
		if (uiOther != BEHAVIOUR_NONE)
		{
			Consider(uiWho, uiOther, &uiNearest, &iNearest);
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of two leads the way and the other's at their side: whoever leads somebody already, and whoever's grown, of a grown-up and a child.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTogether::IsLeader(uint16 uiWho, uint16 uiOther)
{
	bool	bGrown;

	if (Get(uiOther)->uiLed == mpcPeople->GetTicks())
	{
		return false;
	}
	bGrown = mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown;
	return (bGrown != (mpcPeople->GetCreature(uiOther)->uiAge >= CAG_Grown)) ? bGrown : (uiWho < uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The one who's ahead goes slowly until the other's caught up, but not for long, and not where they'd be in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::WaitFor(uint16 uiWho, uint16 uiOther)
{
	SCompany*	psOne;
	SCompany*	psOther;

	psOne = Get(uiWho);
	psOther = Get(uiOther);
	if ((mpcPeople->GetWalkers()->Get(uiWho)->uiLeg != WK_Street) || (mpcPeople->GetWalkers()->Get(uiOther)->uiLeg != WK_Street) || mpcPeople->GetWalkers()->IsCrossing(uiWho) || mpcPeople->GetWalkers()->IsCrossing(uiOther) ||
		(psOne->uiWaited >= TOGETHER_WAIT) || (psOther->uiWaited >= TOGETHER_WAIT))
	{
		return;
	}
	mpcPeople->GetWalkers()->GetCompany()->WaitForOther(uiWho, uiOther);
	psOne->uiWaited += TOGETHER_TICKS;
	psOther->uiWaited += TOGETHER_TICKS;
	psOne->uiWaits = mpcPeople->GetTicks();
	psOther->uiWaits = mpcPeople->GetTicks();
}


//Those who are walking, as they're shared out.
struct SShareWalking
{
	CCityTogether*			pcTogether;
	CArrayTemplate<uint16>*	pauiWalking;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityTogether::MayJoin(uint16 uiWho) { return mpcPeople->GetWalkers()->IsWalking(uiWho) && (Get(uiWho)->uiWaits != mpcPeople->GetTicks()) && (Get(uiWho)->uiLed != mpcPeople->GetTicks()) && IsFreeToJoin(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anybody for them to walk with, as things are.  It only reads.
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::ShareMayJoin(void* pvWalking, size uiFrom, size uiEnd)
{
	SShareWalking*	psWalking;
	CCityTogether*	pcTogether;
	uint16			uiWho;
	size			ui;

	psWalking = (SShareWalking*)pvWalking;
	pcTogether = psWalking->pcTogether;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		uiWho = *psWalking->pauiWalking->Get(ui);
		*pcTogether->mauiMay.Get(uiWho) = (pcTogether->MayJoin(uiWho) && (pcTogether->Find(uiWho) != BEHAVIOUR_NONE)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who live together or like each other, and are on their way to the same place, go there side by side.  They part when they go
// indoors, where there's less room, if one of them thinks better of it, or if a car has no seat for them all.
//
//////////////////////////////////////////////////////////////////////////
void CCityTogether::Pass(void)
{
	CArrayTemplate<uint16>	auiWalking;
	SShareWalking			sWalking;
	SCompany*				psCompany;
	uint16					uiWho;
	uint16					uiOther;
	size					ui;

	auiWalking.Init();		//Their own order changes as some of them go to each other's sides or leave them.
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		auiWalking.Add(&uiWho);
	}
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = Get(uiWho);
		if (!psCompany->sGoal.Is(mpcPeople->GetWalkers()->Get(uiWho)->sGoal))
		{
			psCompany->sGoal = mpcPeople->GetWalkers()->Get(uiWho)->sGoal;
			psCompany->uiWaited = 0;
		}
		if (mpcPeople->GetWalkers()->GetCompany()->IsBeside(uiWho))
		{
			uiOther = mpcPeople->GetWalkers()->Get(uiWho)->uiBeside;
			if (!IsArrestTask(mpcPeople->GetTaskOf(uiWho)) && (!mpcPeople->GetWalkers()->IsWalking(uiOther) || mpcPeople->GetWalkers()->Get(uiWho)->bRunning || mpcPeople->GetWalkers()->Get(uiOther)->bRunning || (mpcPeople->GetWalkers()->Get(uiOther)->uiLeg == WK_Indoors) || !IsSameWay(uiWho, uiOther) || mpcPeople->GetDrives()->IsLeftOut(uiWho)))
			{
				mpcPeople->GetWalkers()->GetCompany()->LeaveSide(uiWho);
				continue;
			}
			Get(uiOther)->uiLed = mpcPeople->GetTicks();
		}
	}
	sWalking.pcTogether = this;
	sWalking.pauiWalking = &auiWalking;
	ShareAmong(mpcPeople->GetParts()->pcThreads, ShareMayJoin, &sWalking, auiWalking.NumElements(), JOINERS_EACH);
	for (ui = 0; ui < auiWalking.NumElements(); ui++)
	{
		uiWho = *auiWalking.Get(ui);
		psCompany = Get(uiWho);
		uiOther = ((*mauiMay.Get(uiWho) != 0) && MayJoin(uiWho)) ? Find(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiOther != BEHAVIOUR_NONE)
		{
			if (IsLeader(uiWho, uiOther) ? mpcPeople->GetWalkers()->GetCompany()->WalkBeside(uiOther, uiWho) : mpcPeople->GetWalkers()->GetCompany()->WalkBeside(uiWho, uiOther))
			{
				Get(uiWho)->uiLed = mpcPeople->GetTicks();
				Get(uiOther)->uiLed = mpcPeople->GetTicks();
				Get(uiWho)->uiWaits = 0;
				Get(uiOther)->uiWaits = 0;
				continue;
			}
			WaitFor(uiWho, uiOther);
		}
		if ((psCompany->uiWaits != 0) && (psCompany->uiWaits != mpcPeople->GetTicks()))
		{
			psCompany->uiWaits = 0;
			mpcPeople->GetWalkers()->GetCompany()->SetPaceMost(uiWho, (psCompany->uiLed != mpcPeople->GetTicks()) ? (uint8)0 : mpcPeople->GetWalkers()->Get(uiWho)->uiPace);
		}
	}
	auiWalking.Kill();
}
SCompany* CCityTogether::Get(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sCompany; }

