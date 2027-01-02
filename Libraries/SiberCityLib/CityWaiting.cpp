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
// What somebody does while they wait or stand at work: who has customers, who smokes, and who's nearly had enough.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityWaiting.h"
#include "ShopTables.h"


#define WAITED_LONG			3	//Thirds of their patience: with 2 of them gone they're nearly out of it.
#define SMOKE_LASTS			700	//Until it counts as the smoke they'd have had.
#define PATIENCE_AHEAD		2	//How many times as long somebody waits who has others behind them.
#define PATIENCE_LEAST		3	//Seconds that the hot-tempered wait,
#define PATIENCE_LIVELY		5	//that the lively and those in a hurry do,
#define PATIENCE_MOST_HAVE	9
#define PATIENCE_CALM		40
#define PATIENCE_DUTY		3	//How many times as long they do for a duty.
#define IN_THE_WAY			50	//Ticks that somebody's held up for.
#define JAM_NEAR			(3 * TRAFFIC_CELL)
#define JAM_CLEAR_UNDER		3	//which it is with fewer than this held up so near it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityJam::Init(void)
{
	sTurned.Init(0, 0);
	sBlocked.Init(0, 0);
	sGoal.Init(0, 0);
	bOnStair = false;
	uiSpare = 0;
	uiUntil = 0;
	bAvoided = false;
	bDoor = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've had nearly enough of waiting: for others who are in the way, or in a queue for something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWaiting::IsNearlyFedUp(uint16 uiWho)
{
	const STaskStep*	psStep;

	if (mpcPeople->GetWalkers()->IsWalking(uiWho))
	{
		return (uint32)mpcPeople->GetMoods()->Get(uiWho)->uiWaited * WAITED_LONG >= (uint32)GetPatience(uiWho) * (WAITED_LONG - 1);
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Wait))
	{
		return false;
	}
	return (int32)mpcPeople->GetMinutesAt(uiWho) * TICKS_IN_MINUTE * WAITED_LONG >= GetStepTicks(psStep) * (WAITED_LONG - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has got through one while they waited needn't go for one later.
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::PassSmokes(void)
{
	uint32	uiStood;
	uint16	uiWho;
	size	ui;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		if (!mpcPeople->GetWalkers()->GetRiding()->IsAtStop(uiWho) || !mpcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		uiStood = mpcPeople->GetWalkers()->Get(uiWho)->uiStood;
		if ((uiStood >= SMOKE_LASTS) && mpcPeople->GetPeopleShown()->IsSmokingNow(uiWho, uiStood - SMOKE_LASTS))
		{
			mpcPeople->GetPerson(uiWho)->uiSmoked = mpcPeople->GetNow();
			mpcPeople->Meet(uiWho, CN_Fun, CREATURE_FUN);
		}
	}
}
SCityJam* CCityWaiting::GetJam(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sJam; }


//////////////////////////////////////////////////////////////////////////
//
// Once a second: those who've been behind others for longer than they've patience for do something about it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::Pass(void)
{
	SCityMood*	psMood;
	uint16		uiWho;
	uint16		uiPatience;
	size		ui;

	for (ui = mpcPeople->GetWalkers()->NumWalking(); ui > 0; ui--)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui - 1);
		if (!mpcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		psMood = mpcPeople->GetMoods()->Get(uiWho);
		if (!mpcPeople->GetWalkers()->GetMeetings()->IsHeldUp(uiWho))
		{
			psMood->uiWaited = (uint16)((psMood->uiWaited > 0) ? psMood->uiWaited - 1 : 0);
			continue;
		}
		psMood->uiWaited = (uint16)(psMood->uiWaited + (mpcPeople->GetWalkers()->GetMeetings()->IsBehindBlocked(uiWho) ? 2 : 1));		//Two who argue are twice the nuisance.
		uiPatience = GetPatience(uiWho);
		if ((psMood->uiWaited >= uiPatience) && ((psMood->uiWaited >= uiPatience * PATIENCE_AHEAD) || IsLastInLine(uiWho)))
		{
			GiveUp(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In seconds.  Nobody gives up on what they were told to do or are running from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWaiting::GetPatience(uint16 uiWho)
{
	uint16	uiPatience;
	uint8	uiLevel;

	uiLevel = mpcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel;
	if (mpcPeople->GetSteps()->IsFree(uiWho) || (uiLevel == BL_Reaction))
	{
		return UINT16_MAX / PATIENCE_AHEAD;
	}
	if (GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second)
	{
		uiPatience = PATIENCE_LEAST;
	}
	else if (GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Calm) == SS_First)
	{
		uiPatience = PATIENCE_CALM;
	}
	else
	{
		uiPatience = ((GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Lively) == SS_First) || mpcPeople->GetGaits()->IsHurried(uiWho)) ? (uint16)PATIENCE_LIVELY : (uint16)PATIENCE_MOST_HAVE;
	}
	return (uint16)((uiLevel == BL_Duty) ? uiPatience * PATIENCE_DUTY : uiPatience);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody's waiting for them, so that there's room to turn round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWaiting::IsLastInLine(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiOther = mpcPeople->GetWalkers()->GetWalking(ui);
		if ((mpcPeople->GetWalkers()->Get(uiOther)->sPassing.uiHeldBy == uiWho) && (uiOther != uiWho) && mpcPeople->GetWalkers()->GetMeetings()->IsHeldUp(uiOther))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's been held up by them for longer than it takes to get by whoever only stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWaiting::IsInTheWay(uint16 uiWho)
{
	SPassing*	psPassing;
	size		ui;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		psPassing = &mpcPeople->GetWalkers()->Get(mpcPeople->GetWalkers()->GetWalking(ui))->sPassing;
		if ((psPassing->uiHeldBy == uiWho) && (psPassing->uiHeld >= IN_THE_WAY))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They go round if there's another way.  If there isn't they do something that isn't past there, unless it's a duty, and don't
// go back until it's been clear for a while.
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::GiveUp(uint16 uiWho)
{
	SCityJam*	psJam;
	SCityJam	sBefore;
	uint16		uiBy;

	mpcPeople->GetMoods()->Get(uiWho)->uiWaited = 0;
	uiBy = mpcPeople->GetWalkers()->Get(uiWho)->sPassing.uiHeldBy;
	if (!mpcPeople->GetWalkers()->IsWalking(uiBy))
	{
		return;
	}
	psJam = GetJam(uiWho);
	sBefore = *psJam;
	psJam->bOnStair = mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiBy) || mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiWho);
	psJam->sTurned = mpcPeople->GetWalkers()->GetPlace(uiWho);
	psJam->sBlocked = mpcPeople->GetWalkers()->GetPlace(uiBy);
	psJam->sGoal = mpcPeople->GetWalkers()->Get(uiWho)->sGoal;
	if (mpcPeople->GetWalkers()->GetMeetings()->GoRound(uiWho, uiBy))
	{
		psJam->bAvoided = false;
		mpcPeople->GetMoods()->Set(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
		return;
	}
	if (mpcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel == BL_Duty)
	{
		*psJam = sBefore;		//They wait, and what they gave up on before that is as it was.
		return;
	}
	psJam->bAvoided = true;
	psJam->bDoor = false;
	mpcPeople->GetStanding()->Leave(uiWho);		//Where they were going isn't theirs any more.
	psJam->uiUntil = (uint16)(mpcPeople->GetNow() + JAM_MINUTES);
	mpcPeople->SetPlace(uiWho, psJam->sTurned);
	if (!mpcPeople->Reconsider(uiWho))
	{
		*psJam = sBefore;		//There's nothing else that they'd rather do.
		return;
	}
	mpcPeople->GetMoods()->Set(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
	mpcPeople->Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute, for someone who's given up on a way: whether there are still people held up there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::PassJam(uint16 uiWho)
{
	SCityJam*	psJam;
	SInt32Vec2	sFine;
	uint16		uiOther;
	size		ui;
	int32		iHeld;

	psJam = GetJam(uiWho);
	if (!psJam->bAvoided)
	{
		return;
	}
	sFine = GetPlaceFine(psJam->sBlocked);
	iHeld = 0;
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiOther = mpcPeople->GetWalkers()->GetWalking(ui);
		if (mpcPeople->GetWalkers()->GetMeetings()->IsHeldUp(uiOther) && (abs(mpcPeople->GetWalkers()->Get(uiOther)->iStorey - GetPlaceStorey(psJam->sBlocked)) <= 1) &&
			(abs(mpcPeople->GetWalkers()->Get(uiOther)->sPlace.x - sFine.x * WALK_UNITS) < JAM_NEAR) && (abs(mpcPeople->GetWalkers()->Get(uiOther)->sPlace.y - sFine.y * WALK_UNITS) < JAM_NEAR))
		{
			iHeld++;
		}
	}
	if (iHeld >= JAM_CLEAR_UNDER)
	{
		psJam->uiUntil = (uint16)(mpcPeople->GetNow() + JAM_MINUTES);
	}
	psJam->bAvoided = !IsMinutePast(mpcPeople->GetNow(), psJam->uiUntil);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd have to go by where they gave up waiting to get there, as near as can be told without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWaiting::IsPastJam(uint16 uiWho, SPlace sPlace)
{
	SCityJam*		psJam;
	CIndoorWays*	pcWays;
	SInt32Vec2		sTurned;
	SInt32Vec2		sJam;
	SInt32Vec2		sTo;
	int32			iUp;

	psJam = GetJam(uiWho);
	if (!psJam->bAvoided)
	{
		return false;
	}
	pcWays = mpcPeople->GetParts()->pcWays;
	if (sPlace.Is(psJam->sGoal))
	{
		return true;
	}
	if (psJam->bDoor)
	{
		return (mpcPeople->GetDoors()->GetUnitAt(sPlace) != CITY_NONE) && (mpcPeople->GetDoors()->GetUnitAt(sPlace) == mpcPeople->GetDoors()->GetUnitAt(psJam->sGoal));
	}
	if (pcWays->GetLotOf(psJam->sTurned) != CITY_NONE)
	{
		if (!pcWays->IsSameLot(psJam->sTurned, sPlace))
		{
			return !pcWays->IsSameLot(psJam->sTurned, psJam->sGoal);
		}
		iUp = GetPlaceStorey(psJam->sGoal) - GetPlaceStorey(psJam->sTurned);
		if (psJam->bOnStair || (iUp != 0))
		{
			return (GetPlaceStorey(sPlace) - GetPlaceStorey(psJam->sTurned)) * iUp > 0;
		}
	}
	sTurned = GetPlaceFine(psJam->sTurned);
	sJam = GetPlaceFine(psJam->sBlocked);
	sTo = GetPlaceFine(sPlace);
	return (sJam.x - sTurned.x) * (sTo.x - sJam.x) + (sJam.y - sTurned.y) * (sTo.y - sJam.y) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// They don't turn round for what's past where they've just been waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWaiting::IsPutOff(uint16 uiWho, const SWant* psWant)
{
	if (!GetJam(uiWho)->bAvoided)
	{
		return false;
	}
	if (psWant->uiOffer != ITEM_NONE)
	{
		return IsPastJam(uiWho, mpcPeople->GetOffers()->Get(psWant->uiOffer)->sPlace);
	}
	if ((psWant->sReason.uiWho != BEHAVIOUR_NONE) && !IsDressTask(psWant->uiTask))		//They dress before they go to them.
	{
		return IsPastJam(uiWho, mpcPeople->GetPlace(psWant->sReason.uiWho));
	}
	return !IsTaskIdle(psWant->uiTask) && IsPastJam(uiWho, GetTaskPlace(uiWho, psWant->uiTask));
}


//////////////////////////////////////////////////////////////////////////
//
// Where they go for a task that's about neither an offer nor anybody, as near as can be told: their wardrobe if it's to dress,
// outside to smoke, where their gang's about, or else home.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityWaiting::GetTaskPlace(uint16 uiWho, uint16 uiTask)
{
	SPlace	sPlace;
	uint32	uiWardrobe;

	if (uiTask == PTA_Smoke)
	{
		return mpcPeople->GetStanding()->FindFree(uiWho, mpcPeople->GetSpots()->GetOutside(uiWho), &sPlace) ? sPlace : mpcPeople->GetSpots()->GetOutside(uiWho);
	}
	if ((uiTask == PTA_KeepStreets) && mpcPeople->GetGangs()->FindCorner(uiWho, &sPlace))
	{
		return sPlace;
	}
	uiWardrobe = mpcPeople->GetPerson(uiWho)->uiWardrobe;
	return (IsDressTask(uiTask) && (uiWardrobe != ITEM_NONE)) ? mpcPeople->GetItems()->GetHolder(uiWardrobe)->sPlace : mpcPeople->GetCreature(uiWho)->sHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's going home, to dress, out to smoke or for a walk that ends at home, past a way that they gave up on waits where they are until it's clear, unless
// it's for a duty.  Offers, seats and friends that are past it aren't chosen to begin with.  Before all that they may have somebody
// drive them.
//
//////////////////////////////////////////////////////////////////////////
void CCityWaiting::PutOff(uint16 uiWho, SWant* psWant)
{
	bool	bWaits;

	mpcPeople->GetGivenLifts()->CallLift(uiWho, psWant);
	bWaits = (psWant->uiTask == CTA_GoHome) || (psWant->uiTask == PTA_Smoke) || (psWant->uiTask == PTA_Stroll) || IsDressTask(psWant->uiTask);
	if (bWaits && (psWant->sReason.uiLevel != BL_Duty) && IsPutOff(uiWho, psWant))
	{
		psWant->Init(CTA_Linger, STRENGTH_IDLE, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	}
}

