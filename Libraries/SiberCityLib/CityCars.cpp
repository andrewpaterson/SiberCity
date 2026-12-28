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
#include "CityMaker.h"
#include "CityPlaces.h"
#include "ShopTables.h"


#define CAR_COSTS			15		//A week,
#define SALOON_COSTS		30
#define CAR_MONEY_LEAST		50		//Whoever has less than this can't keep one,
#define CAR_MONEY_KEPT		100		//and with less than this over some weeks' rent they'd sooner have the money, if they don't need it.
#define CAR_RENTS_KEPT		2
#define CAR_RENTS_SPARE		4		//Weeks' rent that whoever buys one still has.
#define CAR_SELL_DAYS		10		//They think about it one day in so many.
#define CAR_FAR_TO_WORK		60		//Game cells that it's needed for.
#define CAR_PARK_HOME		70		//Game cells from their home that there has to be room for it.


//////////////////////////////////////////////////////////////////////////
//
// A taxi pays for itself.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetCarCost(uint16 uiHousehold)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mcVehicles.FindOf(uiHousehold);
	if ((psVehicle == NULL) || mcVehicles.IsTaxi(psVehicle))
	{
		return 0;
	}
	return (uint16)((psVehicle->uiKind == VK_Saloon) ? SALOON_COSTS : CAR_COSTS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of them works too far away to walk there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFarToWork(uint16 uiHousehold)
{
	uint16	uiWho;
	uint16	uiPost;

	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		uiPost = GetPerson(uiWho)->uiPost;
		if ((uiPost != BEHAVIOUR_NONE) && (GetCreature(uiWho)->uiAge >= CAG_Grown) && (GetCellsApart(GetHomeCell(uiWho), GetPlaceCell(GetPost(uiPost)->sPlace)) >= CAR_FAR_TO_WORK))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They owe rent or have nothing left, or they've one that they don't need: another besides it, or nowhere far to go in it and little money.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarToSell(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	if ((mcVehicles.GetOf(uiHousehold) == BEHAVIOUR_NONE) || mcVehicles.IsTaxi(mcVehicles.FindOf(uiHousehold)))
	{
		return false;
	}
	psHousehold = mpHouseholds->Get(uiHousehold);
	if ((psHousehold->uiWeeksOwed != 0) || (psHousehold->iMoney < CAR_MONEY_LEAST))
	{
		return true;
	}
	if ((muiDay + uiHousehold) % CAR_SELL_DAYS != 0)
	{
		return false;
	}
	if ((psHousehold->iMoney < (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent * CAR_RENTS_KEPT + CAR_MONEY_KEPT) && !IsFarToWork(uiHousehold))
	{
		return true;
	}
	return mcVehicles.NumOwnedBy(VO_Household, uiHousehold) > 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd give for a car at most.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetCarBudget(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	psHousehold = mpHouseholds->Get(uiHousehold);
	return psHousehold->iMoney - (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent * CAR_RENTS_SPARE - CAR_MONEY_KEPT;
}


//////////////////////////////////////////////////////////////////////////
//
// They've none, owe nobody anything, and somebody has far to go to work.  Whether there's one that they can pay for is for IsCarDealtWith.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsTimeToBuyCar(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	psHousehold = mpHouseholds->Get(uiHousehold);
	if ((mcVehicles.GetOf(uiHousehold) != BEHAVIOUR_NONE) || (psHousehold->uiDebt != 0) || (psHousehold->uiWeeksOwed != 0))
	{
		return false;
	}
	return (GetCarBudget(uiHousehold) > 0) && IsFarToWork(uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// The best that a dealer has which costs no more than iMost, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCarAt(uint16 uiDealer, int32 iMost)
{
	SSalePlace*	psSale;
	uint16		uiBest;
	uint16		uiVehicle;
	uint16		uiAsked;
	uint16		uiMost;
	size		ui;

	uiBest = BEHAVIOUR_NONE;
	uiMost = 0;
	for (ui = 0; ui < mcVehicles.NumSales(); ui++)
	{
		psSale = mcVehicles.GetSale(ui);
		uiVehicle = mcVehicles.GetParked(psSale->uiPlace);
		if ((psSale->uiDealer != uiDealer) || (uiVehicle == BEHAVIOUR_NONE) || (mcVehicles.Get(uiVehicle)->uiOwnerKind != VO_Dealer))
		{
			continue;
		}
		uiAsked = mcVehicles.GetAsked(mcVehicles.Get(uiVehicle)->uiKind, psSale->uiPlace);
		if (((int32)uiAsked <= iMost) && (uiAsked > uiMost))
		{
			uiMost = uiAsked;
			uiBest = uiVehicle;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a dealer has room for theirs, or has one for them that they'd have somewhere to keep.  Theirs has to be standing somewhere, with nobody
// about to go in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarDealtWith(uint16 uiWho, uint16 uiTask, uint16 uiDealer)
{
	uint16	uiHousehold;
	uint16	uiVehicle;
	uint16	uiPlace;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if (mcDrives.GetWays() == NULL)
	{
		return false;
	}
	if (uiTask == PTA_BuyCar)
	{
		return (FindCarAt(uiDealer, GetCarBudget(uiHousehold)) != BEHAVIOUR_NONE) && (mcVehicles.FindPlace(GetHomeCell(uiWho), CAR_PARK_HOME) != BEHAVIOUR_NONE);
	}
	uiVehicle = mcVehicles.GetOf(uiHousehold);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mcDrives.GetState(uiVehicle) != DR_None))
	{
		return false;
	}
	uiPlace = mcVehicles.Get(uiVehicle)->uiPlace;
	return (mcVehicles.GetDealerAt(uiPlace) == uiDealer) || (mcDrives.GetWays()->IsReached(uiPlace) && (mcVehicles.FindPlaceToSell(uiDealer) != BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're on their way to, or are at.  BEHAVIOUR_NONE for whoever isn't selling or buying one.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetDealerFor(uint16 uiWho)
{
	SWant*	psWant;

	psWant = &mpSteps->Get(uiWho)->sWant;
	return (IsCarTask(psWant->uiTask) && (psWant->uiOffer != ITEM_NONE)) ? mpOffers->Get(psWant->uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A dealer gives half of what they'll ask for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::SellCar(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiHousehold;
	uint16			uiVehicle;
	uint16			uiDealer;
	uint16			uiPrice;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiVehicle = mcVehicles.GetOf(uiHousehold);
	uiDealer = GetDealerFor(uiWho);
	if ((uiVehicle == BEHAVIOUR_NONE) || (uiDealer == BEHAVIOUR_NONE))
	{
		return false;
	}
	psVehicle = mcVehicles.Get(uiVehicle);
	if ((mcDrives.GetState(uiVehicle) != DR_None) || (mcVehicles.GetDealerAt(psVehicle->uiPlace) != uiDealer))
	{
		return false;
	}
	uiPrice = (uint16)(mcVehicles.GetAsked(psVehicle->uiKind, psVehicle->uiPlace) >> 1);
	mpHouseholds->Earn(uiHousehold, uiPrice);
	mcMoney.PayPlace(this, uiDealer, -(int32)uiPrice);
	mcVehicles.SetOwner(uiVehicle, VO_Dealer, uiDealer);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It stands where it is until they drive it home.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::BuyCar(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiHousehold;
	uint16			uiVehicle;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiVehicle = FindCarAt(GetDealerFor(uiWho), GetCarBudget(uiHousehold));
	if ((uiVehicle == BEHAVIOUR_NONE) || (mcVehicles.GetOf(uiHousehold) != BEHAVIOUR_NONE))
	{
		return false;
	}
	psVehicle = mcVehicles.Get(uiVehicle);
	if (!PayFor(uiWho, mcVehicles.GetAsked(psVehicle->uiKind, psVehicle->uiPlace)))
	{
		return false;
	}
	mcVehicles.SetOwner(uiVehicle, VO_Household, uiHousehold);
	return true;
}
