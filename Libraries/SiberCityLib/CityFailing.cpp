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
#include "CityPlaces.h"
#include "Props.h"
#include "ShopTables.h"


#define WEEKS_SHORT			3		//A small business shuts when it's owed more than it has for so many weeks,
#define WEEKS_SHORT_MOST	4		//and a corporation's sold.
#define PRICE_WEEKS			5		//What a shop costs to take over, in weeks of what it pays its people when it has them all.
#define PRICE_LEAST			400
#define PRICE_FOR_BANK		2		//One part in so many of it goes to pay what the last who had it still owed.
#define TAKEN_ONE_IN		3		//Weeks that somebody comes forward for a shop that's empty.
#define TAKER_FAR			40		//Game cells from their home to it.
#define TAKER_RENTS			4		//Weeks of rent that they keep back.


//////////////////////////////////////////////////////////////////////////
//
// After the books are closed: which small businesses and which corporations can go on, and who takes over a shop that stands empty.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassBusinesses(void)
{
	SPlaceBook*			psBook;
	SCorporationBook*	psCorporation;
	uint16				ui;

	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psBook = mcMoney.GetPlace(ui);
		if (psBook->uiShut != 0)
		{
			if (Random(1, TAKEN_ONE_IN) == 1)
			{
				FindTaker(ui);
			}
			continue;
		}
		if (GetOwnerOfArea(ui).uiKind != OW_Person)
		{
			psBook->uiShort = 0;
			continue;
		}
		PayShopLoan(ui);
		psBook->uiShort = (uint8)((psBook->iTill < 0) ? psBook->uiShort + 1 : 0);
		if (psBook->uiShort >= WEEKS_SHORT)
		{
			ShutPlace(ui);
		}
	}
	for (ui = 0; ui < mcMoney.NumCorporations(); ui++)
	{
		psCorporation = mcMoney.GetCorporation(ui);
		psCorporation->uiShort = (uint16)((psCorporation->iMoney < 0) ? psCorporation->uiShort + 1 : 0);
		if ((psCorporation->uiShort >= WEEKS_SHORT_MOST) && (mcOwners.GetCorporation(ui)->uiFailed == 0))
		{
			SellCorporation(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This week's part of what whoever has it borrowed to take it over.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PayShopLoan(uint16 uiArea)
{
	SPlaceBook*	psBook;
	int32		iPart;

	psBook = mcMoney.GetPlace(uiArea);
	if (psBook->iLoan > 0)
	{
		iPart = Lesser(psBook->iLoan, (int32)psBook->uiLoanWeek);
		psBook->iLoan -= iPart;
		psBook->iTill -= iPart;
		MoveLoan(mcShops.FindNear(GetPerson(GetOwnerOfArea(uiArea).uiWhich)->uiHousehold, SV_Bank), iPart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It goes back to whose building it is, and everybody there's without work.  Those outside the city that it owes never see their money.  A
// stall's whoever's who sells from it next, so it isn't shut.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShutPlace(uint16 uiArea)
{
	SPlaceBook*	psBook;
	SPost*		psPost;
	uint16		ui;

	for (ui = 0; ui < GetWork()->Num(); ui++)
	{
		psPost = GetWork()->Get(ui);
		if ((psPost->uiWorkplace == uiArea) && (psPost->uiWho != BEHAVIOUR_NONE))
		{
			GetWork()->Give(psPost->uiWho, BEHAVIOUR_NONE);
		}
	}
	psBook = mcMoney.GetPlace(uiArea);
	mcMoney.PayAway(psBook->iTill);
	psBook->iTill = 0;
	psBook->uiShort = 0;
	psBook->uiShut = msParts.pcHomes->IsStall(uiArea) ? 0 : 1;
	mcOwners.SetOfArea(uiArea, MakeOwner((psBook->uiShut != 0) ? OW_Lot : OW_City));
}


bool CCityBehaviour::IsShutDown(uint16 uiArea) { return (mcMoney.GetPlace(uiArea) != NULL) && (mcMoney.GetPlace(uiArea)->uiShut != 0); }


//////////////////////////////////////////////////////////////////////////
//
// With all its people for some weeks, which is what whoever takes it over has to pay them with.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetPlacePrice(uint16 uiArea)
{
	uint16	ui;
	int32	iWages;

	iWages = 0;
	for (ui = 0; ui < GetWork()->Num(); ui++)
	{
		iWages += ((GetWork()->Get(ui)->uiWorkplace == uiArea) && !IsNightMedics(ui)) ? (int32)GetWork()->Get(ui)->uiWage * WORK_DAYS : 0;
	}
	return Greater(iWages * PRICE_WEEKS, PRICE_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// What whoever has a place does there: what it's open for, and of that what's paid the most.  BEHAVIOUR_NONE if nobody works there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindPostOfOwner(uint16 uiArea)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiBest;
	uint16				ui;
	int32				iMost;
	int32				iPay;

	uiBest = BEHAVIOUR_NONE;
	iMost = 0;
	for (ui = 0; ui < GetWork()->Num(); ui++)
	{
		psPost = GetWork()->Get(ui);
		if ((psPost->uiWorkplace != uiArea) || (psPost->uiWage == 0) || (psPost->uiWho != BEHAVIOUR_NONE) || IsNightMedics(ui))
		{
			continue;
		}
		psKind = GetWorkOf(ui);
		iPay = psPost->uiWage + (((psKind != NULL) && (psKind->uiOpens != SV_None)) ? INT16_MAX : 0);
		if (iPay > iMost)
		{
			uiBest = ui;
			iMost = iPay;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown and well who lives near it and has a quarter of the price, with a bank that lends the rest, or all of it.  Whoever's driven or
// has no work comes first, and then whoever's nearest.  Nobody who has a business already does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindTaker(uint16 uiArea)
{
	SHousehold*	psHousehold;
	SPerson*	psPerson;
	uint16		uiFound;
	uint16		uiWho;
	int32		iPrice;
	int32		iSpare;
	int32		iScore;
	int32		iBest;
	int32		iFar;

	if (FindPostOfOwner(uiArea) == BEHAVIOUR_NONE)
	{
		return false;
	}
	iPrice = GetPlacePrice(uiArea);
	uiFound = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psPerson = GetPerson(uiWho);
		if ((GetCreature(uiWho)->uiAge != CAG_Grown) || (GetCreature(uiWho)->uiUnwell != 0) || (psPerson->uiHousehold == BEHAVIOUR_NONE))
		{
			continue;
		}
		psHousehold = mpHouseholds->Get(psPerson->uiHousehold);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			continue;
		}
		iSpare = psHousehold->iMoney - TAKER_RENTS * mpHouseholds->GetWeeksCost(psPerson->uiHousehold);
		iFar = GetCellsApart(GetDwellingCell(psHousehold->uiDwelling), GetAreaCell(uiArea));
		iScore = iFar + ((GetScaleSide(psPerson->uiScales, PSC_Driven) != SS_First) ? TAKER_FAR : 0) + ((psPerson->uiPost != BEHAVIOUR_NONE) ? TAKER_FAR : 0);
		if ((iSpare * 100 < iPrice * HOME_DEPOSIT) || (iFar > TAKER_FAR) || (iScore >= iBest) || GetWork()->Keeps(uiWho) || (mcOwners.FindCorporationOf(uiWho) != CORPORATION_NONE))
		{
			continue;
		}
		if ((iSpare >= iPrice) || IsLoanToBeHad(psPerson->uiHousehold, iPrice - iSpare))
		{
			uiFound = uiWho;
			iBest = iScore;
		}
	}
	if (uiFound == BEHAVIOUR_NONE)
	{
		return false;
	}
	TakeOver(uiFound, uiArea);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They pay what they can of the price and borrow the rest.  A part of it's for the bank that lent to the last who had it, and the rest is what
// the shop begins with.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeOver(uint16 uiWho, uint16 uiArea)
{
	SPlaceBook*	psBook;
	uint16		uiHousehold;
	uint16		uiPost;
	uint16		uiBank;
	int32		iPrice;
	int32		iPaid;
	int32		iOld;

	psBook = mcMoney.GetPlace(uiArea);
	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiPost = FindPostOfOwner(uiArea);
	uiBank = mcShops.FindNear(uiHousehold, SV_Bank);
	iPrice = GetPlacePrice(uiArea);
	iPaid = Lesser(iPrice, mpHouseholds->Get(uiHousehold)->iMoney - TAKER_RENTS * mpHouseholds->GetWeeksCost(uiHousehold));
	iOld = Lesser(psBook->iLoan, iPrice / PRICE_FOR_BANK);
	mpHouseholds->Spend(uiHousehold, iPaid);
	psBook->iTill += iPrice - iOld;
	psBook->iLoan = 0;
	psBook->uiLoanWeek = 0;
	if (iOld > 0)
	{
		MoveLoan(uiBank, iOld);
	}
	if (iPaid < iPrice)
	{
		MoveLoan(uiBank, iPaid - iPrice);
		psBook->iLoan = (iPrice - iPaid) * (100 + HOME_INTEREST) / 100;
		psBook->uiLoanWeek = (uint16)(psBook->iLoan / HOME_LOAN_WEEKS + 1);
	}
	psBook->uiShut = 0;
	psBook->uiShort = 0;
	mcOwners.SetOfArea(uiArea, MakeOwner(OW_Person, uiWho));
	GetWork()->Lose(uiWho);
	GetWork()->Give(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// All that it has, and what it owes, goes to the one with the most money, and everyone who works there stays.  The last corporation can't
// be sold.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SellCorporation(uint16 uiCorporation)
{
	uint16	uiBuyer;
	uint16	ui;

	uiBuyer = CORPORATION_NONE;
	for (ui = 0; ui < mcMoney.NumCorporations(); ui++)
	{
		if ((ui != uiCorporation) && (mcOwners.GetCorporation(ui)->uiFailed == 0) && ((uiBuyer == CORPORATION_NONE) || (mcMoney.GetCorporation(ui)->iMoney > mcMoney.GetCorporation(uiBuyer)->iMoney)))
		{
			uiBuyer = ui;
		}
	}
	if (uiBuyer == CORPORATION_NONE)
	{
		return;
	}
	mcOwners.HandOver(uiCorporation, uiBuyer);
	mcMoney.GetCorporation(uiBuyer)->iMoney += mcMoney.GetCorporation(uiCorporation)->iMoney;
	mcMoney.GetCorporation(uiCorporation)->iMoney = 0;
	mcMoney.GetCorporation(uiCorporation)->uiShort = 0;
}

