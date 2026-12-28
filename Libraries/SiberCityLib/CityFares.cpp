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


#define FARE_BUS		1
#define FARE_TRAIN		2		//Less than any taxi asks (CityLifts.cpp).
#define FARE_IN_HAND	(2 * (FARE_BUS + FARE_TRAIN))	//Whoever sets out has enough to come back again as well.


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
// Whoever can't walks instead.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanPayToRide(uint16 uiWho)
{
	uint16	uiHousehold;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	return (GetFare(uiWho, true) == 0) || ((uiHousehold != BEHAVIOUR_NONE) && (GetHouseholds()->Get(uiHousehold)->iMoney >= FARE_IN_HAND));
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
		if ((uiFare > 0) && (PayFare(psTaken->uiWho, uiFare) || PayFare(psTaken->uiWith, uiFare)))
		{
			mcMoney.CountFare(uiFare);
		}
	}
}
bool CCityBehaviour::PayFare(uint16 uiWho, uint16 uiFare) { return (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && PayFor(uiWho, uiFare, MW_City); }

