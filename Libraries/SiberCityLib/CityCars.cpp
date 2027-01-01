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
#include "Carriers.h"
#include "CityBehaviour.h"
#include "CityCars.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "ShopTables.h"


#define CAR_COSTS			15		//A week,
#define SALOON_COSTS		30
#define BAKKIE_COSTS		20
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
//
//
//////////////////////////////////////////////////////////////////////////
void CCityCars::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// What the household pays each week for its car and its scooter.  A taxi pays for itself.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCars::GetCost(uint16 uiHousehold) { return GetCostOf(mpcPeople->GetVehicles()->GetCarOf(uiHousehold)) + GetCostOf(mpcPeople->GetVehicles()->GetScooterOf(uiHousehold)); }
uint16 CCityCars::GetCostOf(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	if ((uiVehicle == BEHAVIOUR_NONE) || mpcPeople->GetVehicles()->IsTaxi(mpcPeople->GetVehicles()->Get(uiVehicle)))
	{
		return 0;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	switch (psVehicle->uiKind)
	{
	case VK_Saloon:		return SALOON_COSTS;
	case VK_Bakkie:		return BAKKIE_COSTS;
	case VK_Scooter:	return SCOOTER_COSTS;
	default:			return CAR_COSTS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of them who are uiYoungest or older work or learn too far away to walk there, and whether any grown-up does.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityCars::NumFarToGo(uint16 uiHousehold, uint8 uiYoungest)
{
	uint16	uiWho;
	uint16	uiPost;
	int32	iFar;

	iFar = 0;
	for (uiWho = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
	{
		uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
		iFar += ((uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetCreature(uiWho)->uiAge >= uiYoungest) && (GetCellsApart(mpcPeople->GetHomeCell(uiWho), GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace)) >= CAR_FAR_TO_WORK)) ? 1 : 0;
	}
	return iFar;
}
bool CCityCars::IsFarToWork(uint16 uiHousehold) { return NumFarToGo(uiHousehold, CAG_Grown) > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Which one they'd part with first, or BEHAVIOUR_NONE: another of the same kind that somebody brought with them, then their car, as a scooter costs so
// little to keep.  Not a taxi, nor what's lent or stolen.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCars::GetToSell(uint16 uiHousehold)
{
	uint16	uiFirst;
	uint16	uiVehicle;
	int32	i;

	uiFirst = BEHAVIOUR_NONE;
	for (i = 0; i < HOUSEHOLD_VEHICLES; i++)
	{
		uiVehicle = mpcPeople->GetVehicles()->GetOneOf(uiHousehold, i);
		if ((uiVehicle == BEHAVIOUR_NONE) || mpcPeople->GetVehicles()->IsTaxi(mpcPeople->GetVehicles()->Get(uiVehicle)) || mpcPeople->GetVehicles()->IsLent(mpcPeople->GetVehicles()->Get(uiVehicle)) || (mpcPeople->GetStolenCars()->FindCar(uiVehicle) != NULL))
		{
			continue;
		}
		if (mpcPeople->GetVehicles()->HasMoreOf(uiHousehold, i != 0))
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
// Visitors, who've no home here, keep the one that they came in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::IsAnyToSell(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiVehicle;

	uiVehicle = GetToSell(uiHousehold);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return false;
	}
	psHousehold = mpcPeople->GetHouseholds()->Get(uiHousehold);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		return false;
	}
	if ((psHousehold->uiWeeksOwed != 0) || (psHousehold->iMoney < CAR_MONEY_LEAST))
	{
		return true;
	}
	if ((mpcPeople->GetDay() + uiHousehold) % CAR_SELL_DAYS != 0)
	{
		return false;
	}
	if ((psHousehold->iMoney < (int32)mpcPeople->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent * CAR_RENTS_KEPT + CAR_MONEY_KEPT) && (NumFarToGo(uiHousehold, CAG_Teen) < mpcPeople->GetVehicles()->NumOf(uiHousehold)))
	{
		return true;
	}
	return mpcPeople->GetVehicles()->HasMoreOf(uiHousehold, mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Scooter);
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd give for a car at most.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityCars::GetBudget(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	psHousehold = mpcPeople->GetHouseholds()->Get(uiHousehold);
	return psHousehold->iMoney - (int32)mpcPeople->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent * CAR_RENTS_SPARE - CAR_MONEY_KEPT;
}


//////////////////////////////////////////////////////////////////////////
//
// They owe nobody anything, and somebody has far to go to work.  They've none, or a car or a scooter and more than one of them who'd go in it, and a
// teenager only goes by scooter.  Whether there's one that they can pay for is for IsCarDealtWith.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::IsTimeToBuy(uint16 uiHousehold)
{
	SHousehold*	psHousehold;

	psHousehold = mpcPeople->GetHouseholds()->Get(uiHousehold);
	if ((psHousehold->uiDwelling == BEHAVIOUR_NONE) || (mpcPeople->GetVehicles()->NumOf(uiHousehold) == HOUSEHOLD_VEHICLES) || (psHousehold->uiDebt != 0) || (psHousehold->uiWeeksOwed != 0) || (GetBudget(uiHousehold) <= 0) || !IsFarToWork(uiHousehold))
	{
		return false;
	}
	return (mpcPeople->GetVehicles()->GetOf(uiHousehold) == BEHAVIOUR_NONE) || (NumFarToGo(uiHousehold, (mpcPeople->GetVehicles()->GetCarOf(uiHousehold) != BEHAVIOUR_NONE) ? CAG_Teen : CAG_Grown) > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The best that a dealer has which costs no more than iMost and has somewhere to stand near a household's home, or BEHAVIOUR_NONE.  It's a car or a
// scooter, but not the one of them that they have, and not a bakkie for more than it has seats for.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCars::FindAt(uint16 uiDealer, uint16 uiHousehold, int32 iMost)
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
	sHome = mpcPeople->GetHomeCell(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst);
	bCars = (mpcPeople->GetVehicles()->GetCarOf(uiHousehold) == BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->FindPlaceOfKind(VK_Car, sHome, CAR_PARK_HOME) != BEHAVIOUR_NONE);
	bScooters = (mpcPeople->GetVehicles()->GetScooterOf(uiHousehold) == BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->FindPlaceOfKind(VK_Scooter, sHome, CAR_PARK_HOME) != BEHAVIOUR_NONE);
	for (ui = 0; ui < mpcPeople->GetVehicles()->GetSales()->NumSales(); ui++)
	{
		psSale = mpcPeople->GetVehicles()->GetSales()->Get(ui);
		uiVehicle = mpcPeople->GetVehicles()->GetParked(psSale->uiPlace);
		if ((psSale->uiDealer != uiDealer) || (uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind != VO_Dealer) || !((mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Scooter) ? bScooters : bCars))
		{
			continue;
		}
		if ((mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Bakkie) && (mpcPeople->GetHouseholds()->Get(uiHousehold)->uiPeople > GetVehicleSeats(VK_Bakkie)))
		{
			continue;
		}
		uiAsked = mpcPeople->GetVehicles()->GetSales()->GetAsked(mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind, psSale->uiPlace);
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
bool CCityCars::IsDealtWith(uint16 uiWho, uint16 uiTask, uint16 uiDealer)
{
	uint16	uiHousehold;
	uint16	uiVehicle;
	uint16	uiPlace;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	if (mpcPeople->GetDrives()->GetWays() == NULL)
	{
		return false;
	}
	if (uiTask == PTA_BuyCar)
	{
		return FindAt(uiDealer, uiHousehold, GetBudget(uiHousehold)) != BEHAVIOUR_NONE;
	}
	uiVehicle = GetToSell(uiHousehold);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->GetState(uiVehicle) != DR_None))
	{
		return false;
	}
	uiPlace = mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace;
	return (mpcPeople->GetVehicles()->GetSales()->GetDealerAt(uiPlace) == uiDealer) || (mpcPeople->GetDrives()->GetWays()->IsReached(uiPlace) && (mpcPeople->GetVehicles()->GetSales()->FindPlace(uiDealer, mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind) != BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're on their way to, or are at.  BEHAVIOUR_NONE for whoever isn't selling or buying one.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCars::GetDealerFor(uint16 uiWho)
{
	SWant*	psWant;

	psWant = &mpcPeople->GetSteps()->Get(uiWho)->sWant;
	return (IsCarTask(psWant->uiTask) && (psWant->uiOffer != ITEM_NONE)) ? mpcPeople->GetOffers()->Get(psWant->uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell of the streets is where whoever's selling or buying one goes in, and not on their way home from there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::IsToDealer(uint16 uiWho, SInt32Vec2 sTo)
{
	uint16	uiDealer;

	uiDealer = GetDealerFor(uiWho);
	return (uiDealer != BEHAVIOUR_NONE) && (GetCellsApart(mpcPeople->GetAreaCell(uiDealer), sTo) <= CAR_DEALER_NEAR);
}


//////////////////////////////////////////////////////////////////////////
//
// A dealer gives half of what they'll ask for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::Sell(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiHousehold;
	uint16			uiVehicle;
	uint16			uiDealer;
	uint16			uiPrice;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	uiVehicle = GetToSell(uiHousehold);
	uiDealer = GetDealerFor(uiWho);
	if ((uiVehicle == BEHAVIOUR_NONE) || (uiDealer == BEHAVIOUR_NONE))
	{
		return false;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if ((mpcPeople->GetDrives()->GetState(uiVehicle) != DR_None) || (mpcPeople->GetVehicles()->GetSales()->GetDealerAt(psVehicle->uiPlace) != uiDealer))
	{
		return false;
	}
	uiPrice = (uint16)(mpcPeople->GetVehicles()->GetSales()->GetAsked(psVehicle->uiKind, psVehicle->uiPlace) >> 1);
	mpcPeople->GetHouseholds()->Earn(uiHousehold, uiPrice);
	mpcPeople->GetMoney()->PayPlace(mpcPeople, uiDealer, -(int32)uiPrice);
	mpcPeople->GetVehicles()->SetOwner(uiVehicle, VO_Dealer, uiDealer);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It stands where it is until they drive it home.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::Buy(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiHousehold;
	uint16			uiVehicle;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	uiVehicle = FindAt(GetDealerFor(uiWho), uiHousehold, GetBudget(uiHousehold));
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return false;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (!mpcPeople->PayFor(uiWho, mpcPeople->GetVehicles()->GetSales()->GetAsked(psVehicle->uiKind, psVehicle->uiPlace)))
	{
		return false;
	}
	mpcPeople->GetVehicles()->SetOwner(uiVehicle, VO_Household, uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has it has another for each of them who goes far to work, or none does, and it's standing somewhere.  A taxi's for work, and a visitor's is what they
// go home in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::IsToSpare(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	return (psVehicle->uiOwnerKind == VO_Household) && (mpcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiDwelling != BEHAVIOUR_NONE) && !mpcPeople->GetVehicles()->IsTaxi(psVehicle) && !mpcPeople->GetVehicles()->IsLent(psVehicle) && (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_None) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL) && (NumFarToGo(psVehicle->uiOwner, CAG_Teen) < mpcPeople->GetVehicles()->NumOf(psVehicle->uiOwner));
}


//////////////////////////////////////////////////////////////////////////
//
// Of somebody who's fond of one of them and lives near, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCars::FindToBorrow(uint16 uiHousehold)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint16			uiTheirs;
	uint16			uiVehicle;
	int32			i;

	for (uiWho = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
	{
		for (psTie = mpcPeople->GetTies()->GetFirst(uiWho); psTie != NULL; psTie = mpcPeople->GetTies()->GetNext(uiWho, psTie))
		{
			uiTheirs = mpcPeople->GetPerson(psTie->uiWho)->uiHousehold;
			if ((uiTheirs == BEHAVIOUR_NONE) || (uiTheirs == uiHousehold) || (mpcPeople->GetCreature(psTie->uiWho)->uiAge < CAG_Grown) || (mpcPeople->GetTies()->GetFeeling(psTie->uiWho, uiWho) < CAR_LEND_LIKED))
			{
				continue;
			}
			for (i = 0; (i < HOUSEHOLD_VEHICLES) && (GetCellsApart(mpcPeople->GetHomeCell(uiWho), mpcPeople->GetHomeCell(psTie->uiWho)) <= CAR_LEND_FAR); i++)
			{
				uiVehicle = mpcPeople->GetVehicles()->GetOneOf(uiTheirs, i);
				if ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner == uiTheirs) && IsToSpare(uiVehicle))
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
void CCityCars::StockShops(void)
{
	uint16	uiArea;
	uint16	uiPlace;
	int32	iPrice;

	for (uiArea = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); (uiArea < mpcPeople->GetParts()->pcHomes->NumAreas()) && (mpcPeople->GetMinuteOfDay() == CAR_STOCK_MINUTE) && (mpcPeople->GetDrives()->GetWays() != NULL); uiArea++)
	{
		uiPlace = ((mpcPeople->GetArea(uiArea)->uiServices & ((uint32)1 << SV_Cars)) != 0) ? mpcPeople->GetVehicles()->GetSales()->AddStock(uiArea, HashMix32(mpcPeople->GetSeed() * 443 + (uint32)mpcPeople->GetDay() * 0x10000 + uiArea)) : (uint16)BEHAVIOUR_NONE;
		if (uiPlace != BEHAVIOUR_NONE)
		{
			iPrice = mpcPeople->GetVehicles()->GetSales()->GetAsked(VK_Scooter, uiPlace) >> 1;
			mpcPeople->GetMoney()->PayPlace(mpcPeople, uiArea, -iPrice);
			mpcPeople->GetMoney()->PayAway(iPrice);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each evening those who have far to go to work and can't buy a car may ask for one.  It stands near by, so nobody has to bring it.
//
//////////////////////////////////////////////////////////////////////////
void CCityCars::Lend(void)
{
	SHousehold*	psHousehold;
	uint16		uiVehicle;
	uint16		ui;

	if ((mpcPeople->GetMinuteOfDay() != CAR_LEND_MINUTE) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return;
	}
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		if (mpcPeople->GetVehicles()->IsLent(mpcPeople->GetVehicles()->Get(ui)))
		{
			PassLent(ui);
		}
	}
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		psHousehold = mpcPeople->GetHouseholds()->Get(ui);
		if ((psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE) || (HashMix32(((uint32)mpcPeople->GetDay() << 16) + ui) % CAR_LEND_ONE_IN != 0) || (mpcPeople->GetVehicles()->GetOf(ui) != BEHAVIOUR_NONE) || (psHousehold->iMoney < CAR_LEND_AT_LEAST) || IsTimeToBuy(ui) || !IsFarToWork(ui))
		{
			continue;
		}
		uiVehicle = FindToBorrow(ui);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			mpcPeople->GetVehicles()->Lend(uiVehicle, ui, CAR_LEND_DAYS);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's given back when it's time and nobody's in it, but the crooked keep it for as long again, which isn't forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CCityCars::PassLent(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiFrom;
	uint16			uiOwner;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (psVehicle->uiLentDays > 0)
	{
		psVehicle->uiLentDays--;
		return;
	}
	if (mpcPeople->GetDrives()->GetState(uiVehicle) != DR_None)
	{
		return;
	}
	uiFrom = mpcPeople->GetHouseholds()->Get(psVehicle->uiLentTo)->uiFirst;
	uiOwner = mpcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiFirst;
	if ((uiFrom != BEHAVIOUR_NONE) && (uiOwner != BEHAVIOUR_NONE) && (GetScaleSide(mpcPeople->GetPerson(uiFrom)->uiScales, PSC_Honest) == SS_Second) && (mpcPeople->GetTies()->GetFeeling(uiOwner, uiFrom) > TIE_AVOIDED))
	{
		mpcPeople->Resent(uiOwner, uiFrom, CAR_LATE_COSTS, PTR_Kept);
		if (mpcPeople->GetTies()->GetFeeling(uiOwner, uiFrom) > TIE_AVOIDED)
		{
			psVehicle->uiLentDays = CAR_LEND_DAYS;
			return;
		}
	}
	mpcPeople->GetVehicles()->Lend(uiVehicle, BEHAVIOUR_NONE, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What a crew left standing in the road goes back to its own place within the hour, unless they're out on a call or somebody would see it go.
//
//////////////////////////////////////////////////////////////////////////
void CCityCars::ClearRoads(void)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			ui;

	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		psPlace = mpcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace);
		if ((psPlace->uiKeptFor != PARKING_IN_ROAD) || (psVehicle->uiOwnPlace == BEHAVIOUR_NONE) || (mpcPeople->GetVehicles()->GetParked(psVehicle->uiOwnPlace) != BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((mpcPeople->GetDrives()->GetState(ui) == DR_None) && !IsCrewOut(ui) && !mpcPeople->GetHurt()->IsForHurt(ui) && !mpcPeople->GetWalkers()->IsShown(MakeCellPlace(SInt32Vec2(psPlace->uiX, psPlace->uiY))))
		{
			Tow(ui, psVehicle->uiOwnPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody whose work it is to drive it is on a call, or out emptying bins or bringing something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCars::IsCrewOut(uint16 uiVehicle)
{
	uint16	uiWho;
	int32	i;

	for (i = 0; i < VEHICLE_SHIFTS; i++)
	{
		uiWho = mpcPeople->GetCrewOf(uiVehicle, i);
		if ((uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetCases()->IsSent(uiWho) || (((mpcPeople->GetTaskOf(uiWho) == PTA_Collect) || (mpcPeople->GetTaskOf(uiWho) == PTA_Deliver)) && mpcPeople->GetRounds()->IsOn(uiWho) && mpcPeople->GetRounds()->IsAway(uiWho))))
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
void CCityCars::Tow(uint16 uiVehicle, uint16 uiTo)
{
	if (mpcPeople->GetParts()->pcTraffic != NULL)
	{
		mpcPeople->GetParts()->pcTraffic->GetTrips()->TakeAway(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	}
	mpcPeople->GetVehicles()->MoveTo(uiVehicle, uiTo);
}

