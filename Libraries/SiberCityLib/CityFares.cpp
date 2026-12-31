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
#include "CityBehaviour.h"
#include "CityMoney.h"
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"


#define FARE_BUS		2
#define FARE_TRAIN		4		//Less than any taxi asks (CityLifts.cpp).
#define FARE_IN_HAND	(2 * (FARE_BUS + FARE_TRAIN))	//Whoever sets out has enough to come back again as well.
#define FARE_FINE		15
#define DODGERS_IN_100	25		//Of the crooked, on any day.
#define SEEN_ON_BUS		20		//One in so many without a ticket is noticed by whoever drives,
#define SEEN_ON_TRAIN	4		//or by whoever minds the platform, if anybody does.


//////////////////////////////////////////////////////////////////////////
//
// Children and whoever's old ride free.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetFare(uint16 uiWho, bool bTrain)
{
	uint8	uiAge;

	uiAge = GetCreature(uiWho)->uiAge;
	if ((uiAge == CAG_Baby) || (uiAge == CAG_Child) || (uiAge == CAG_Old))
	{
		return 0;
	}
	return bTrain ? FARE_TRAIN : FARE_BUS;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't walks instead, or doesn't mean to pay.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanPayToRide(uint16 uiWho)
{
	uint16	uiHousehold;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	return (GetFare(uiWho, true) == 0) || IsDodger(uiWho) || ((uiHousehold != BEHAVIOUR_NONE) && (GetHouseholds()->Get(uiHousehold)->iMoney >= FARE_IN_HAND));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has just got on pays the city, or whoever they're with does for them.  Those who've spent it since they set out aren't put off.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PayFares(void)
{
	CArrayTemplate<SRideTaken>*	pasTaken;
	SRideTaken*					psTaken;
	uint16						uiFare;
	size						ui;

	pasTaken = mcWalkers.GetTaken();
	for (ui = 0; ui < pasTaken->NumElements(); ui++)
	{
		psTaken = pasTaken->Get(ui);
		uiFare = GetFare(psTaken->uiWho, psTaken->bTrain);
		if ((uiFare > 0) && IsDodger(psTaken->uiWho))
		{
			RideWithout(psTaken);
			continue;
		}
		if ((uiFare > 0) && (PayFare(psTaken->uiWho, uiFare) || PayFare(psTaken->uiWith, uiFare)))
		{
			mcMoney.CountFare(uiFare);
		}
	}
}
bool CCityBehaviour::PayFare(uint16 uiWho, uint16 uiFare) { return (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && PayFor(uiWho, uiFare, MW_City); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's one of the days that somebody crooked doesn't pay.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDodger(uint16 uiWho)
{
	return (GetScaleSide(GetCreature(uiWho)->uiScales, PSC_Honest) == SS_Second) && (GetCreature(uiWho)->uiAge >= CAG_Teen) && (HashMix32(muiSeed * 359 + uiWho * 7u + muiDay * 7919u) % 100 < DODGERS_IN_100);
}


//////////////////////////////////////////////////////////////////////////
//
// A fine's paid with what there is, and it's counted with the fares.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::RideWithout(SRideTaken* psTaken)
{
	uint16	uiFine;

	mcWalkers.Get(psTaken->uiWho)->uiTicket = TKT_None;
	if ((GetPerson(psTaken->uiWho)->uiHousehold == BEHAVIOUR_NONE) || !IsSeenWithout(psTaken))
	{
		return;
	}
	mcWalkers.Get(psTaken->uiWho)->uiTicket = TKT_Caught;
	uiFine = (uint16)Lesser(Greater(GetHouseholdOf(psTaken->uiWho)->iMoney, 0), FARE_FINE);
	if ((uiFine > 0) && PayFare(psTaken->uiWho, uiFine))
	{
		mcMoney.CountFare(uiFine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever drives the bus, or minds the platform that they got on at.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSeenWithout(SRideTaken* psTaken)
{
	SRouteLeg*	psLeg;

	if (!psTaken->bTrain)
	{
		return Random(1, SEEN_ON_BUS) == 1;
	}
	psLeg = mcWalkers.Get(psTaken->uiWith)->GetLeg();
	return mcStaff.IsMinded(msParts.pcRoutes->GetRides()->FindStop(psLeg->uiLine, psLeg->uiCall)) && (Random(1, SEEN_ON_TRAIN) == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's driven by a taxi or an ambulance, CGivenLifts sees to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::TakeFare(uint16 uiWho) { return mcGivenLifts.TakeFare(uiWho); }
void CCityBehaviour::PutDownFare(uint16 uiWho) { mcGivenLifts.PutDownFare(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CallHelp(uint16 uiWho)
{
	CPersonWorld::CallHelp(uiWho);
	mcGivenLifts.HasCalled(uiWho);
}

