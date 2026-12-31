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
#define SCOOTER_COSTS		4
#define CAR_MONEY_LEAST		50		//Whoever has less than this can't keep one,
#define CAR_MONEY_KEPT		100		//and with less than this over some weeks' rent they'd sooner have the money, if they don't need it.
#define CAR_RENTS_KEPT		2
#define CAR_RENTS_SPARE		4		//Weeks' rent that whoever buys one still has.
#define CAR_SELL_DAYS		10		//They think about it one day in so many.
#define CAR_FAR_TO_WORK		60		//Game cells that it's needed for.
#define CAR_PARK_HOME		70		//Game cells from their home that there has to be room for it.
#define CAR_DEALER_NEAR		40		//Game cells from the middle of a dealer's to the street that they go in from.
#define CAR_STOCK_MINUTE	(5 * 60)		//When a scooter shop gets a new one.
#define CAR_LEND_MINUTE		(20 * 60)
#define CAR_LEND_DAYS		7
#define CAR_LEND_LIKED		45		//What one of those who need it has to be to one of those who have it.
#define CAR_LEND_FAR		70		//Game cells between their homes.
#define CAR_LEND_ONE_IN		10		//Days that they'd ask for it.
#define CAR_LEND_AT_LEAST	100		//What those who can't buy one have, for what it costs to drive.
#define CAR_LATE_COSTS		-25		//To whoever's car it is, when it's kept for longer.


//////////////////////////////////////////////////////////////////////////
//
// What the household pays each week for its car and its scooter.  A taxi pays for itself.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetCarCost(uint16 uiHousehold) { return GetCostOf(mcVehicles.GetCarOf(uiHousehold)) + GetCostOf(mcVehicles.GetScooterOf(uiHousehold)); }
uint16 CCityBehaviour::GetCostOf(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	if ((uiVehicle == BEHAVIOUR_NONE) || mcVehicles.IsTaxi(mcVehicles.Get(uiVehicle)))
	{
		return 0;
	}
	psVehicle = mcVehicles.Get(uiVehicle);
	return (uint16)((psVehicle->uiKind == VK_Saloon) ? SALOON_COSTS : ((psVehicle->uiKind == VK_Scooter) ? SCOOTER_COSTS : CAR_COSTS));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of them who are uiYoungest or older work or learn too far away to walk there, and whether any grown-up does.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::NumFarToGo(uint16 uiHousehold, uint8 uiYoungest)
{
	uint16	uiWho;
	uint16	uiPost;
	int32	iFar;

	iFar = 0;
	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		uiPost = GetPerson(uiWho)->uiPost;
		iFar += ((uiPost != BEHAVIOUR_NONE) && (GetCreature(uiWho)->uiAge >= uiYoungest) && (GetCellsApart(GetHomeCell(uiWho), GetPlaceCell(GetPost(uiPost)->sPlace)) >= CAR_FAR_TO_WORK)) ? 1 : 0;
	}
	return iFar;
}


bool CCityBehaviour::IsFarToWork(uint16 uiHousehold) { return NumFarToGo(uiHousehold, CAG_Grown) > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Which one they'd part with first, or BEHAVIOUR_NONE: another of the same kind that somebody brought with them, then their car, as a scooter costs so
// little to keep.  Not a taxi, nor what's lent or stolen.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetCarToSell(uint16 uiHousehold)
{
	uint16	uiFirst;
	uint16	uiVehicle;
	int32	i;

	uiFirst = BEHAVIOUR_NONE;
	for (i = 0; i < HOUSEHOLD_VEHICLES; i++)
	{
		uiVehicle = mcVehicles.GetOneOf(uiHousehold, i);
		if ((uiVehicle == BEHAVIOUR_NONE) || mcVehicles.IsTaxi(mcVehicles.Get(uiVehicle)) || mcVehicles.IsLent(mcVehicles.Get(uiVehicle)) || (mcStolenCars.FindCar(uiVehicle) != NULL))
		{
			continue;
		}
		if (mcVehicles.HasMoreOf(uiHousehold, i != 0))
		{
			return uiVehicle;
		}
		uiFirst = (uiFirst != BEHAVIOUR_NONE) ? uiFirst : uiVehicle;
	}
	return uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// They owe rent or have nothing left, or they've one that they don't need: another of the same kind, or more than go far in them and little money.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarToSell(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiVehicle;

	uiVehicle = GetCarToSell(uiHousehold);
	if (uiVehicle == BEHAVIOUR_NONE)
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
	if ((psHousehold->iMoney < (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent * CAR_RENTS_KEPT + CAR_MONEY_KEPT) && (NumFarToGo(uiHousehold, CAG_Teen) < mcVehicles.NumOf(uiHousehold)))
	{
		return true;
	}
	return mcVehicles.HasMoreOf(uiHousehold, mcVehicles.Get(uiVehicle)->uiKind == VK_Scooter);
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
// They owe nobody anything, and somebody has far to go to work.  They've none, or a car or a scooter and more than one of them who'd go in it, and a
// teenager only goes by scooter.  Whether there's one that they can pay for is for IsCarDealtWith.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsTimeToBuyCar(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	psHousehold = mpHouseholds->Get(uiHousehold);
	if ((mcVehicles.NumOf(uiHousehold) == HOUSEHOLD_VEHICLES) || (psHousehold->uiDebt != 0) || (psHousehold->uiWeeksOwed != 0) || (GetCarBudget(uiHousehold) <= 0) || !IsFarToWork(uiHousehold))
	{
		return false;
	}
	return (mcVehicles.GetOf(uiHousehold) == BEHAVIOUR_NONE) || (NumFarToGo(uiHousehold, (mcVehicles.GetCarOf(uiHousehold) != BEHAVIOUR_NONE) ? CAG_Teen : CAG_Grown) > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The best that a dealer has which costs no more than iMost and has somewhere to stand near a household's home, or BEHAVIOUR_NONE.  It's a car or a
// scooter, but not the one of them that they have.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCarAt(uint16 uiDealer, uint16 uiHousehold, int32 iMost)
{
	SSalePlace*	psSale;
	SInt32Vec2	sHome;
	uint16		uiBest;
	uint16		uiVehicle;
	uint16		uiAsked;
	uint16		uiMost;
	size		ui;
	bool		bCars;
	bool		bScooters;

	uiBest = BEHAVIOUR_NONE;
	uiMost = 0;
	sHome = GetHomeCell(mpHouseholds->Get(uiHousehold)->uiFirst);
	bCars = (mcVehicles.GetCarOf(uiHousehold) == BEHAVIOUR_NONE) && (mcVehicles.FindPlaceOfKind(VK_Car, sHome, CAR_PARK_HOME) != BEHAVIOUR_NONE);
	bScooters = (mcVehicles.GetScooterOf(uiHousehold) == BEHAVIOUR_NONE) && (mcVehicles.FindPlaceOfKind(VK_Scooter, sHome, CAR_PARK_HOME) != BEHAVIOUR_NONE);
	for (ui = 0; ui < mcVehicles.NumSales(); ui++)
	{
		psSale = mcVehicles.GetSale(ui);
		uiVehicle = mcVehicles.GetParked(psSale->uiPlace);
		if ((psSale->uiDealer != uiDealer) || (uiVehicle == BEHAVIOUR_NONE) || (mcVehicles.Get(uiVehicle)->uiOwnerKind != VO_Dealer) || !((mcVehicles.Get(uiVehicle)->uiKind == VK_Scooter) ? bScooters : bCars))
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
		return FindCarAt(uiDealer, uiHousehold, GetCarBudget(uiHousehold)) != BEHAVIOUR_NONE;
	}
	uiVehicle = GetCarToSell(uiHousehold);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mcDrives.GetState(uiVehicle) != DR_None))
	{
		return false;
	}
	uiPlace = mcVehicles.Get(uiVehicle)->uiPlace;
	return (mcVehicles.GetDealerAt(uiPlace) == uiDealer) || (mcDrives.GetWays()->IsReached(uiPlace) && (mcVehicles.FindPlaceToSell(uiDealer, mcVehicles.Get(uiVehicle)->uiKind) != BEHAVIOUR_NONE));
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
// Whether a game cell of the streets is where whoever's selling or buying one goes in, and not on their way home from there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsToDealer(uint16 uiWho, SInt32Vec2 sTo)
{
	uint16	uiDealer;

	uiDealer = GetDealerFor(uiWho);
	return (uiDealer != BEHAVIOUR_NONE) && (GetCellsApart(GetAreaCell(uiDealer), sTo) <= CAR_DEALER_NEAR);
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
	uiVehicle = GetCarToSell(uiHousehold);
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
	uiVehicle = FindCarAt(GetDealerFor(uiWho), uiHousehold, GetCarBudget(uiHousehold));
	if (uiVehicle == BEHAVIOUR_NONE)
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


//////////////////////////////////////////////////////////////////////////
//
// Whoever has it has another for each of them who goes far to work, or none does, and it's standing somewhere.  A taxi's for work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarToSpare(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mcVehicles.Get(uiVehicle);
	return (psVehicle->uiOwnerKind == VO_Household) && !mcVehicles.IsTaxi(psVehicle) && !mcVehicles.IsLent(psVehicle) && (mcDrives.GetState(uiVehicle) == DR_None) && (mcStolenCars.FindCar(uiVehicle) == NULL) && (NumFarToGo(psVehicle->uiOwner, CAG_Teen) < mcVehicles.NumOf(psVehicle->uiOwner));
}


//////////////////////////////////////////////////////////////////////////
//
// Of somebody who's fond of one of them and lives near, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCarToBorrow(uint16 uiHousehold)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint16			uiTheirs;
	uint16			uiVehicle;
	uint8			uiTie;
	int32			i;

	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			uiTheirs = (psTie->uiWho != BEHAVIOUR_NONE) ? GetPerson(psTie->uiWho)->uiHousehold : (uint16)BEHAVIOUR_NONE;
			if ((uiTheirs == BEHAVIOUR_NONE) || (uiTheirs == uiHousehold) || (GetCreature(psTie->uiWho)->uiAge < CAG_Grown) || (mpTies->GetFeeling(psTie->uiWho, uiWho) < CAR_LEND_LIKED))
			{
				continue;
			}
			for (i = 0; (i < HOUSEHOLD_VEHICLES) && (GetCellsApart(GetHomeCell(uiWho), GetHomeCell(psTie->uiWho)) <= CAR_LEND_FAR); i++)
			{
				uiVehicle = mcVehicles.GetOneOf(uiTheirs, i);
				if ((uiVehicle != BEHAVIOUR_NONE) && (mcVehicles.Get(uiVehicle)->uiOwner == uiTheirs) && IsCarToSpare(uiVehicle))
				{
					return uiVehicle;
				}
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Each morning a scooter shop that has few left gets a new one from outside the city, for half of what it'll ask.  Car
// dealers only sell what they've been sold.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::StockShops(void)
{
	uint16	uiArea;
	uint16	uiPlace;
	int32	iPrice;

	for (uiArea = (uint16)msParts.pcHomes->NumDwellings(); (uiArea < msParts.pcHomes->NumAreas()) && (muiMinute == CAR_STOCK_MINUTE) && (mcDrives.GetWays() != NULL); uiArea++)
	{
		uiPlace = ((GetArea(uiArea)->uiServices & ((uint32)1 << SV_Cars)) != 0) ? mcVehicles.AddStock(uiArea, HashMix32(muiSeed * 443 + (uint32)muiDay * 0x10000 + uiArea)) : (uint16)BEHAVIOUR_NONE;
		if (uiPlace != BEHAVIOUR_NONE)
		{
			iPrice = mcVehicles.GetAsked(VK_Scooter, uiPlace) >> 1;
			mcMoney.PayPlace(this, uiArea, -iPrice);
			mcMoney.PayAway(iPrice);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each evening those who have far to go to work and can't buy a car may ask for one.  It stands near by, so nobody has to bring it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LendCars(void)
{
	SHousehold*	psHousehold;
	uint16		uiVehicle;
	uint16		ui;

	if ((muiMinute != CAR_LEND_MINUTE) || (mcDrives.GetWays() == NULL))
	{
		return;
	}
	for (ui = 0; ui < mcVehicles.NumVehicles(); ui++)
	{
		if (mcVehicles.IsLent(mcVehicles.Get(ui)))
		{
			PassLentCar(ui);
		}
	}
	for (ui = 0; ui < mpHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = mpHouseholds->Get(ui);
		if ((psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE) || (HashMix32(((uint32)muiDay << 16) + ui) % CAR_LEND_ONE_IN != 0) || (mcVehicles.GetOf(ui) != BEHAVIOUR_NONE) || (psHousehold->iMoney < CAR_LEND_AT_LEAST) || IsTimeToBuyCar(ui) || !IsFarToWork(ui))
		{
			continue;
		}
		uiVehicle = FindCarToBorrow(ui);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			mcVehicles.Lend(uiVehicle, ui, CAR_LEND_DAYS);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's given back when it's time and nobody's in it, but the crooked keep it for as long again, which isn't forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassLentCar(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiFrom;
	uint16			uiOwner;

	psVehicle = mcVehicles.Get(uiVehicle);
	if (psVehicle->uiLentDays > 0)
	{
		psVehicle->uiLentDays--;
		return;
	}
	if (mcDrives.GetState(uiVehicle) != DR_None)
	{
		return;
	}
	uiFrom = mpHouseholds->Get(psVehicle->uiLentTo)->uiFirst;
	uiOwner = mpHouseholds->Get(psVehicle->uiOwner)->uiFirst;
	if ((uiFrom != BEHAVIOUR_NONE) && (uiOwner != BEHAVIOUR_NONE) && (GetScaleSide(GetPerson(uiFrom)->uiScales, PSC_Honest) == SS_Second) && (mpTies->GetFeeling(uiOwner, uiFrom) > TIE_AVOIDED))
	{
		Resent(uiOwner, uiFrom, CAR_LATE_COSTS, PTR_Kept);
		if (mpTies->GetFeeling(uiOwner, uiFrom) > TIE_AVOIDED)
		{
			psVehicle->uiLentDays = CAR_LEND_DAYS;
			return;
		}
	}
	mcVehicles.Lend(uiVehicle, BEHAVIOUR_NONE, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What a crew left standing in the road goes back to its own place within the hour, unless they're out on a call or somebody would see it go.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ClearRoads(void)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			ui;

	for (ui = 0; ui < mcVehicles.NumVehicles(); ui++)
	{
		psVehicle = mcVehicles.Get(ui);
		psPlace = mcVehicles.GetPlace(psVehicle->uiPlace);
		if ((psPlace->uiKeptFor != PARKING_IN_ROAD) || (psVehicle->uiOwnPlace == BEHAVIOUR_NONE) || (mcVehicles.GetParked(psVehicle->uiOwnPlace) != BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((mcDrives.GetState(ui) == DR_None) && !IsCrewOut(ui) && !IsForHurt(ui) && !mcWalkers.IsShown(MakeCellPlace(SInt32Vec2(psPlace->uiX, psPlace->uiY))))
		{
			Tow(ui, psVehicle->uiOwnPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody whose work it is to drive it is on a call.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCrewOut(uint16 uiVehicle)
{
	uint16	uiPost;
	uint16	uiWho;
	int32	i;

	for (i = 0; i < VEHICLE_SHIFTS; i++)
	{
		uiPost = mcVehicles.Get(uiVehicle)->auiPosts[i];
		uiWho = (uiPost != BEHAVIOUR_NONE) ? GetPost(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
		if ((uiWho != BEHAVIOUR_NONE) && IsSent(uiWho))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Tow(uint16 uiVehicle, uint16 uiTo)
{
	if (msParts.pcTraffic != NULL)
	{
		msParts.pcTraffic->TakeAway(mcVehicles.Get(uiVehicle)->uiPlace);
	}
	mcVehicles.MoveTo(uiVehicle, uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// What's to do with stolen cars, CStolenCars has.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::StartCar(SCrime* psCrime) { return mcStolenCars.StartCar(psCrime); }
bool CCityBehaviour::IsCarToFetch(uint16 uiHousehold) { return mcStolenCars.IsCarToFetch(uiHousehold); }
bool CCityBehaviour::TakeCarBack(uint16 uiWho) { return mcStolenCars.TakeCarBack(uiWho); }

