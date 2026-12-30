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
#include "CityHomes.h"
#include "CityMoney.h"
#include "ShopTables.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityMoney* CCityBehaviour::GetMoney(void) { return &mcMoney; }


//////////////////////////////////////////////////////////////////////////
//
// The other side of what somebody pays or is paid.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MoneyMoved(uint16 uiHousehold, uint16 uiWho, int32 iMoney, EMoneyWith eWith)
{
	uint16	uiArea;
	uint16	uiTask;

	if ((iMoney == 0) || (eWith == MW_Person))
	{
		return;
	}
	switch (eWith)
	{
	case MW_City:
	case MW_Care:
		mcMoney.PayCity(-iMoney);
		return;
	case MW_Elsewhere:
		mcMoney.PayAway(-iMoney);
		return;
	case MW_Shops:
		mcMoney.PayPool(MP_Shops, -iMoney);
		return;
	case MW_Repairers:
		mcMoney.PayPool(MP_Works, -iMoney);
		return;
	case MW_Landlord:
		mcMoney.PayRent(this, GetOwnerOfArea(mpHouseholds->Get(uiHousehold)->uiDwelling), -iMoney);
		return;
	case MW_Lender:
		uiArea = FindShopNear(uiHousehold, SV_Cards);
		break;
	case MW_Bank:
		MoveLoan(FindShopNear(uiHousehold, SV_Bank), -iMoney);
		return;
	case MW_Employer:
		uiTask = GetPost(GetPerson(uiWho)->uiPost)->uiTask;
		if (IsMedicsPost(GetPerson(uiWho)->uiPost) || (uiTask == PTA_DriveBus) || IsStationTask(uiTask))
		{
			mcMoney.PayCity(-iMoney);
			return;
		}
		uiArea = GetPost(GetPerson(uiWho)->uiPost)->uiWorkplace;
		break;
	default:
		uiArea = GetPaidArea(uiWho);
		break;
	}
	if (uiArea != BEHAVIOUR_NONE)
	{
		mcMoney.PayPlace(this, uiArea, -iMoney);
	}
	else if (eWith == MW_Here)
	{
		mcMoney.PayOwner(this, GetOwnerAt(GetPlace(uiWho)), -iMoney);
	}
	else
	{
		mcMoney.PayAway(-iMoney);		//Whoever drives a taxi works for nobody.  Visitors pay them that, besides what they're paid for each drive.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where what they came for is, or where they are.  BEHAVIOUR_NONE for somewhere that nobody runs, as a machine in the street is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetPaidArea(uint16 uiWho)
{
	uint32	uiOffer;
	uint16	uiArea;

	uiOffer = mpSteps->Get(uiWho)->sWant.uiOffer;
	uiArea = (uiOffer != ITEM_NONE) ? mpOffers->Get(uiOffer)->uiArea : msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
	return ((uiArea != BEHAVIOUR_NONE) && (GetArea(uiArea)->uiArea != HA_Dwelling) && (GetArea(uiArea)->uiArea != HA_Outdoors)) ? uiArea : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they live, which is where they'd have gone: a moneylender for SV_Cards.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindShopNear(uint16 uiHousehold, uint8 uiService)
{
	SInt32Vec2	sHome;
	uint16		uiNearest;
	uint16		ui;
	int32		iFar;
	int32		iNearest;

	if ((uiHousehold == BEHAVIOUR_NONE) || (mpHouseholds->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	sHome = GetDwellingCell(mpHouseholds->Get(uiHousehold)->uiDwelling);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		if ((GetArea(ui)->uiArea != HA_Shop) || ((GetArea(ui)->uiServices & ((uint32)1 << uiService)) == 0))
		{
			continue;
		}
		iFar = GetCellsApart(sHome, GetAreaCell(ui));
		if (iFar < iNearest)
		{
			uiNearest = ui;
			iNearest = iFar;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody takes anyone on who hasn't the money for it: the city has fewer police when it's poor.  When it's founded nobody's money is
// known yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayTakePost(uint16 uiWho, uint16 uiPost)
{
	uint16	uiArea;
	SOwner	sOwner;

	uiArea = GetPost(uiPost)->uiWorkplace;
	if ((mcMoney.NumPlaces() != 0) && (uiArea != POST_NO_WORKPLACE) && (mcMoney.GetPlace(uiArea) != NULL))
	{
		sOwner = GetOwnerOfArea(uiArea);
		if (IsShutDown(uiArea) || ((sOwner.uiKind == OW_City) && (mcMoney.GetCity()->iMoney < mcMoney.GetCity()->iLastCosts)) || ((sOwner.uiKind == OW_Corporation) && (mcMoney.GetCorporation(sOwner.uiWhich)->iMoney < 0)) || (mcMoney.GetPlace(uiArea)->iTill < 0))
		{
			return false;
		}
	}
	if ((GetWeapon(uiWho) != WE_None) && IsPostUnarmed(GetPost(uiPost)->uiDress))
	{
		return false;
	}
	return CPersonWorld::MayTakePost(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// Neither the law nor a hospital takes on anybody who has a weapon of their own.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPostUnarmed(uint8 uiDress) { return (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || IsDressOfLaw(uiDress); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's place it is works there for as long as it's theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::KeepsPost(uint16 uiWho)
{
	uint16	uiArea;

	uiArea = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetPost(GetPerson(uiWho)->uiPost)->uiWorkplace : (uint16)BEHAVIOUR_NONE;
	return (uiArea != BEHAVIOUR_NONE) && (mcMoney.GetPlace(uiArea) != NULL) && IsSameOwner(GetOwnerOfArea(uiArea), MakeOwner(OW_Person, uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeOverStall(uint16 uiWho, uint16 uiArea)
{
	if ((mcMoney.NumPlaces() != 0) && (uiArea != BEHAVIOUR_NONE) && (mcMoney.GetPlace(uiArea) != NULL) && msParts.pcHomes->IsStall(uiArea) && (GetOwnerOfArea(uiArea).uiKind != OW_Person))
	{
		mcOwners.SetOfArea(uiArea, MakeOwner(OW_Person, uiWho));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a bank lends isn't what it costs to run, nor is what it's given back what it takes, but for the interest.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MoveLoan(uint16 uiBank, int32 iMoney)
{
	int32	iInterest;

	if (uiBank == BEHAVIOUR_NONE)
	{
		mcMoney.PayAway(iMoney);
		return;
	}
	iInterest = (iMoney > 0) ? iMoney * HOME_INTEREST / (100 + HOME_INTEREST) : 0;
	if (iInterest > 0)
	{
		mcMoney.PayPlace(this, uiBank, iInterest);
	}
	mcMoney.MoveSavings(this, GetOwnerOfArea(uiBank), iMoney - iInterest);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest bank does if whoever has it isn't short of money for its own business.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLoanToBeHad(uint16 uiHousehold, int32 iMoney)
{
	SOwner	sOwner;
	uint16	uiBank;

	uiBank = FindShopNear(uiHousehold, SV_Bank);
	if (uiBank == BEHAVIOUR_NONE)
	{
		return false;
	}
	sOwner = GetOwnerOfArea(uiBank);
	return (sOwner.uiKind == OW_Corporation) && (mcMoney.GetCorporation(sOwner.uiWhich)->iMoney - iMoney > mcMoney.GetCorporation(sOwner.uiWhich)->iLastCosts);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who sell homes buy them as well.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HomeTraded(uint16 uiDwelling, int32 iMoney) { mcMoney.MoveSavings(this, GetSellerOfHome(GetArea(uiDwelling)->uiHome), iMoney); }
