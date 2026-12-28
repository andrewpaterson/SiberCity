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
#include "PersonClothes.h"
#include "ShopTables.h"


#define WAITED_LONG			3			//Thirds of their patience: with 2 of them gone they're nearly out of it.
#define SMOKE_LASTS			700			//Until it counts as the smoke they'd have had.
#define SERVED_TICKS		40			//Since somebody last stood at a counter.


//////////////////////////////////////////////////////////////////////////
//
// That there's a customer in a room, for whoever stands behind the counter.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassCustomers(void)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint16				uiWho;
	uint16				uiRoom;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psDoing = mpSteps->Get(uiWho);
		if (mpSteps->IsFree(uiWho) || (psDoing->sWant.uiOffer == ITEM_NONE))
		{
			continue;
		}
		psStep = mpSteps->GetStep(this, uiWho);
		if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psStep->uiAct != TA_Go))
		{
			uiRoom = GetRoomAt(mpOffers->Get(psDoing->sWant.uiOffer)->sPlace);
			if (uiRoom != CITY_NONE)
			{
				*mauiCustomers.Get(uiRoom) = muiTicks;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they work as while they're at it, NULL if they aren't or it's somewhere that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* CCityBehaviour::GetWorkAtHand(uint16 uiWho) { return IsAtPost(uiWho) ? GetWorkOf(GetPerson(uiWho)->uiPost) : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're behind a counter with nobody there to serve, or by a machine that's broken.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithoutCustomers(uint16 uiWho)
{
	const SWorkKind*	psKind;
	uint16				uiRoom;

	psKind = GetWorkAtHand(uiWho);
	if ((psKind != NULL) && IsWorkBroken(uiWho))
	{
		return true;
	}
	if ((psKind == NULL) || (psKind->uiOpens == SV_None) || (GetTaskOf(uiWho) != PTA_Work))
	{
		return false;
	}
	uiRoom = GetRoomAt(GetPlace(uiWho));
	return (uiRoom != CITY_NONE) && (muiTicks >= *mauiCustomers.Get(uiRoom) + SERVED_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who guard something or are out on the beat.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnGuard(uint16 uiWho)
{
	const SWorkKind*	psKind;

	psKind = GetWorkAtHand(uiWho);
	return (psKind != NULL) && ((psKind->uiDress == PDR_Police) || (psKind->uiRoom == RK_Reception));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've had nearly enough of waiting: for others who are in the way, or in a queue for something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNearlyFedUp(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint16				uiGone;

	if (mcWalkers.IsWalking(uiWho))
	{
		return (uint32)GetMood(uiWho)->uiWaited * WAITED_LONG >= (uint32)GetPatience(uiWho) * (WAITED_LONG - 1);
	}
	psStep = mpSteps->GetStep(this, uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Wait))
	{
		return false;
	}
	uiGone = GetMinutesAt(uiWho);
	return (uint32)uiGone * WAITED_LONG >= (uint32)psStep->uiMinutes * (WAITED_LONG - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've been at the step that they're at.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetMinutesAt(uint16 uiWho)
{
	return (uint16)(muiNow - mpSteps->Get(uiWho)->uiBegan);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has got through one while they waited needn't go for one later.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassSmokes(void)
{
	uint32	uiStood;
	uint16	uiWho;
	size	ui;

	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		if (!mcWalkers.IsAtStop(uiWho) || !mcWalkers.IsSeen(uiWho))
		{
			continue;
		}
		uiStood = mcWalkers.Get(uiWho)->uiStood;
		if ((uiStood >= SMOKE_LASTS) && mcShown.IsSmokingNow(uiWho, uiStood - SMOKE_LASTS))
		{
			GetPerson(uiWho)->uiSmoked = muiNow;
			Meet(uiWho, CN_Fun, CREATURE_FUN);
		}
	}
}
