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
#include "BaseLib/HashOf.h"
#include <stdlib.h>
#include "CityHomes.h"
#include "City.h"
#include "CityPlaces.h"
#include "DriveWays.h"
#include "OwnedVehicles.h"
#include "VehicleSales.h"
#include "ParkingPlaces.h"
#include "ShopTables.h"
#include "VehicleColours.h"


#define PRICE_OF_CAR		800		//As a dealer asks,
#define PRICE_OF_SALOON		2000
#define PRICE_OF_BAKKIE		1100
#define PRICE_OF_SCOOTER	200
#define PRICE_OLD			60		//and so many hundredths of it for one that has been driven for years.
#define FOR_SALE_FULL		50		//How many of 100 places at a dealer's have something in them, to begin with.
#define FOR_SALE_SALOONS	30		//Of 100 of them,
#define FOR_SALE_OLD		10		//and of the old ones,
#define FOR_SALE_BAKKIES	15		//and how many of either are bakkies.
#define FOR_SALE_SCOOTERS	75		//And of 100 places before a scooter shop, how many have one.
#define STOCK_FREE			6		//A shop gets no new ones when fewer than one in so many of the places for scooters are free.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleSales::Init(COwnedVehicles* pcVehicles)
{
	mpcVehicles = pcVehicles;
	masSales.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleSales::Kill(void)
{
	masSales.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whose each place is that's kept for what's for sale.  Those that can't be driven to are left out.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleSales::Make(CCityHomes* pcHomes)
{
	SSalePlace	sSale;
	uint16		ui;

	masSales.ReInit();
	for (ui = 0; (ui < mpcVehicles->NumPlaces()) && (mpcVehicles->GetDriveWays() != NULL); ui++)
	{
		sSale.uiPlace = ui;
		sSale.uiDealer = (IsKeptForSale(mpcVehicles->GetPlace(ui)->uiKeptFor) && mpcVehicles->GetDriveWays()->IsReached(ui)) ? FindDealer(pcHomes, ui) : (uint16)BEHAVIOUR_NONE;
		if (sSale.uiDealer != BEHAVIOUR_NONE)
		{
			masSales.Add(&sSale);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest shop to it that sells what stands there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVehicleSales::FindDealer(CCityHomes* pcHomes, uint16 uiPlace)
{
	SParkingPlace*	psPlace;
	SHomeArea*		psArea;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iBest;

	psPlace = mpcVehicles->GetPlace(uiPlace);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || (psArea->uiLot == CITY_NONE) || ((psArea->uiServices & ((uint32)1 << SV_Cars)) == 0) ||
			((mpcVehicles->GetDriveWays()->GetCity()->GetLayout()->GetLots()->Get(psArea->uiLot)->eDealer == DL_Scooters) != IsForScooters(psPlace->uiKeptFor)))
		{
			continue;
		}
		iFar = GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace));
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CVehicleSales::NumSales(void) const { return masSales.NumElements(); }
SSalePlace* CVehicleSales::Get(size ui) { return masSales.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whose place it is to sell from, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVehicleSales::GetDealerAt(uint16 uiPlace)
{
	size	ui;

	for (ui = 0; ui < masSales.NumElements(); ui++)
	{
		if (masSales.Get(ui)->uiPlace == uiPlace)
		{
			return masSales.Get(ui)->uiDealer;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A new scooter for a shop that has sold more than half of what it has room for, while there's still somewhere in the city to leave them.  Its place, or
// BEHAVIOUR_NONE if it wants none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVehicleSales::AddStock(uint16 uiDealer, uint32 uiChance)
{
	SSalePlace*	psSale;
	size		ui;
	size		uiPlaces;
	uint16		uiPlace;
	int32		iRoom;
	int32		iHas;

	iRoom = 0;
	iHas = 0;
	for (ui = 0; ui < masSales.NumElements(); ui++)
	{
		psSale = masSales.Get(ui);
		if ((psSale->uiDealer == uiDealer) && IsForScooters(mpcVehicles->GetPlace(psSale->uiPlace)->uiKeptFor))
		{
			iRoom++;
			iHas += (mpcVehicles->GetParked(psSale->uiPlace) != BEHAVIOUR_NONE) ? 1 : 0;
		}
	}
	if (iHas * 2 >= iRoom)
	{
		return BEHAVIOUR_NONE;
	}
	uiPlaces = 0;
	for (ui = 0; ui < mpcVehicles->NumPlaces(); ui++)
	{
		uiPlaces += (mpcVehicles->GetPlace(ui)->uiKeptFor == VK_Scooter) ? 1 : 0;
	}
	uiPlace = (mpcVehicles->NumFree(VK_Scooter) * STOCK_FREE > uiPlaces) ? FindPlace(uiDealer, VK_Scooter) : (uint16)BEHAVIOUR_NONE;
	return mpcVehicles->Add(uiPlace, VK_Scooter, VO_Dealer, uiDealer, PickVehicleColour(VK_Scooter, (int32)(uiChance % PARKED_COLOURS))) ? uiPlace : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a dealer has room for one more of a kind, or BEHAVIOUR_NONE if they've none or don't sell those.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVehicleSales::FindPlace(uint16 uiDealer, uint8 uiKind)
{
	size	ui;

	for (ui = 0; ui < masSales.NumElements(); ui++)
	{
		if ((masSales.Get(ui)->uiDealer == uiDealer) && (mpcVehicles->GetParked(masSales.Get(ui)->uiPlace) == BEHAVIOUR_NONE) && (IsForScooters(mpcVehicles->GetPlace(masSales.Get(ui)->uiPlace)->uiKeptFor) == (uiKind == VK_Scooter)))
		{
			return masSales.Get(ui)->uiPlace;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What a dealer asks for a kind of vehicle in one of their places.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVehicleSales::GetAsked(uint8 uiKind, uint16 uiPlace)
{
	uint16	uiPrice;

	switch (uiKind)
	{
	case VK_Saloon:		uiPrice = PRICE_OF_SALOON; break;
	case VK_Bakkie:		uiPrice = PRICE_OF_BAKKIE; break;
	case VK_Scooter:	uiPrice = PRICE_OF_SCOOTER; break;
	default:			uiPrice = PRICE_OF_CAR; break;
	}
	return (mpcVehicles->GetPlace(uiPlace)->uiKeptFor == PARKING_FOR_OLD) ? (uint16)((uint32)uiPrice * PRICE_OLD / 100) : uiPrice;
}


//////////////////////////////////////////////////////////////////////////
//
// About half of the car dealers' places have one in them, and most of a scooter shop's.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleSales::AddForSale(uint32 uiSeed)
{
	SSalePlace*	psSale;
	size		ui;
	uint32		uiChance;
	uint8		uiKind;
	bool		bOld;
	bool		bScooters;

	for (ui = 0; ui < masSales.NumElements(); ui++)
	{
		psSale = masSales.Get(ui);
		uiChance = HashMix32(uiSeed * 419 + psSale->uiPlace);
		bScooters = IsForScooters(mpcVehicles->GetPlace(psSale->uiPlace)->uiKeptFor);
		if ((mpcVehicles->GetParked(psSale->uiPlace) != BEHAVIOUR_NONE) || ((int32)(uiChance % 100) >= (bScooters ? FOR_SALE_SCOOTERS : FOR_SALE_FULL)))
		{
			continue;
		}
		bOld = mpcVehicles->GetPlace(psSale->uiPlace)->uiKeptFor == PARKING_FOR_OLD;
		uiKind = (uint8)(((int32)((uiChance >> 8) % 100) < (bOld ? FOR_SALE_OLD : FOR_SALE_SALOONS)) ? VK_Saloon : VK_Car);
		uiKind = ((uiChance >> 8) % 100 >= 100 - FOR_SALE_BAKKIES) ? (uint8)VK_Bakkie : uiKind;
		uiKind = bScooters ? (uint8)VK_Scooter : uiKind;
		mpcVehicles->Add(psSale->uiPlace, uiKind, VO_Dealer, psSale->uiDealer, PickVehicleColour(uiKind, (int32)((uiChance >> 16) % ((uiKind != VK_Car) ? PARKED_COLOURS : CARS_COLOURS))));
	}
}

