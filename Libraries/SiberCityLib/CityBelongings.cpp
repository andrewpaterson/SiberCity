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
#include "City.h"
#include "ShopTables.h"


#define SHELF_ROOM			40		//How many things a shop can have.
#define SHELF_IN_PAWNSHOP	10		//How many it has when it's been filled up.
#define SHELF_IN_REPAIRS	14
#define SHELF_IN_MARKET		24
#define SHELF_TRIES			6		//For each that's wanting.
#define SHELF_DEAR			1000	//Of what's worth more than this,
#define SHELF_DEAR_1_IN		8		//few are to be had.
#define FILLED_DAY			2		//Of the week,
#define FILLED_MINUTE		(6 * 60 + 30)
#define SHOWN_MINUTE		(4 * 60)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GetThingTerms(uint8 uiThing, SThingTerms* psDest)
{
	const SValuable*	psValuable;

	psValuable = GetValuable(uiThing);
	if (psValuable == NULL)
	{
		return false;
	}
	psDest->uiWorth = psValuable->uiWorth;
	psDest->uiSize = psValuable->uiSize;
	psDest->bOwn = psValuable->bOwn;
	psDest->uiWeapon = psValuable->uiWeapon;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsThingFor(uint16 uiWho, uint8 uiThing)
{
	const SValuable*	psValuable;

	psValuable = GetValuable(uiThing);
	if (psValuable->uiWeapon != WE_None)
	{
		return HasHome(uiWho) && IsWeaponFor(uiWho, uiThing);
	}
	return HasHome(uiWho) && (mpHouseholds->GetDwelling(GetHouseholdOf(uiWho)->uiDwelling)->uiRung >= psValuable->uiRung) && IsLikedBy(uiThing, psValuable->bOwn ? uiWho : GetPerson(uiWho)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindShelf(SPlace sPlace)
{
	uint16	uiShop;

	uiShop = msParts.pcHomes->GetAreaAt(sPlace);
	return (uiShop != BEHAVIOUR_NONE) ? *mauiShelves.Get(uiShop) : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The room shows it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ThingsChanged(uint16 uiHousehold)
{
	uint16	uiDwelling;

	uiDwelling = mpHouseholds->Get(uiHousehold)->uiDwelling;
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		mcThings.Show(uiDwelling, GetThings(uiHousehold), mcBroken.GetBrokenIn(uiHousehold));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every home, those that nobody lives in any more too, what's broken in the works, and counters that have been smashed.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShowThings(void)
{
	uint16	uiHousehold;
	uint16	ui;
	size	uiBroken;

	for (ui = 0; ui < mpHouseholds->NumDwellings(); ui++)
	{
		uiHousehold = mpHouseholds->GetDwelling(ui)->uiHousehold;
		mcThings.Show(ui, (uiHousehold != BEHAVIOUR_NONE) ? GetThings(uiHousehold) : (uint64)0, (uiHousehold != BEHAVIOUR_NONE) ? mcBroken.GetBrokenIn(uiHousehold) : (uint64)0);
	}
	for (uiBroken = 0; uiBroken < mcBroken.NumBroken(); uiBroken++)
	{
		if (mcBroken.GetBroken(uiBroken)->uiItem == ITEM_NONE)
		{
			mcThings.ShowMachine((size)mcBroken.GetBroken(uiBroken)->uiMachine, true);
		}
	}
	mcProtection.ShowSmashed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CHomeThings* CCityBehaviour::GetHomeThings(void) { return &mcThings; }
bool CCityBehaviour::IsBroken(uint32 uiItem) { return mcBroken.IsBroken(uiItem); }
bool CCityBehaviour::Mend(uint16 uiWho) { return mcBroken.Mend(uiWho); }
COwnedVehicles* CCityBehaviour::GetVehicles(void) { return &mcVehicles; }
CCityDrives* CCityBehaviour::GetDrives(void) { return &mcDrives; }
CBusCrews* CCityBehaviour::GetCrews(void) { return &mcCrews; }
CStationStaff* CCityBehaviour::GetStaff(void) { return &mcStaff; }
CCityVisitors* CCityBehaviour::GetVisitors(void) { return &mcVisitors; }
CCityRegulars* CCityBehaviour::GetRegulars(void) { return &mcRegulars; }
CStationBuskers* CCityBehaviour::GetBuskers(void) { return &mcBuskers; }
uint32 CCityBehaviour::GetShelf(uint16 uiShop) { return *mauiShelves.Get(uiShop); }


//////////////////////////////////////////////////////////////////////////
//
// What a shop sells of what people keep, a bit for each SOLD_...
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetSoldAt(uint16 uiShop)
{
	SHomeArea*	psArea;
	SCityHome*	psHome;
	uint8		uiSold;
	size		ui;

	psArea = GetArea(uiShop);
	if ((psArea->uiArea != HA_Shop) || (psArea->uiHome == CITY_NONE) || ((psArea->uiServices & ((uint32)1 << SV_Goods)) == 0))
	{
		return 0;
	}
	uiSold = 0;
	psHome = msParts.pcCity->GetRooms()->GetHome(psArea->uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		uiSold |= GetSoldIn(msParts.pcCity->GetRooms()->GetRoom(ui)->uiKind);
	}
	return uiSold;
}


//////////////////////////////////////////////////////////////////////////
//
// Each shop's, by where they are, and each police station's.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindShelves(void)
{
	SItemHolder*	psHolder;
	uint32			ui;
	uint32			uiNone;
	uint16			uiShop;

	uiNone = ITEM_NONE;
	mauiShelves.ReInit();
	mauiLostProperty.ReInit();
	for (ui = 0; ui < msParts.pcHomes->NumAreas(); ui++)
	{
		mauiShelves.Add(&uiNone);
	}
	for (ui = 0; ui < mpItems->NumHolders(); ui++)
	{
		psHolder = mpItems->GetHolder(ui);
		if (psHolder->uiKind == HOLDER_SHELF)
		{
			uiShop = msParts.pcHomes->GetAreaAt(psHolder->sPlace);
			if (uiShop != BEHAVIOUR_NONE)
			{
				*mauiShelves.Get(uiShop) = ui;
			}
		}
		else if (psHolder->uiKind == HOLDER_LOST)
		{
			mauiLostProperty.Add(&ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddShelves(void)
{
	uint32	uiSpot;
	uint16	ui;

	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		uiSpot = (GetSoldAt(ui) != 0) ? msParts.pcHomes->FindTaskSpot(ui, PTA_BuyThing) : HOME_SPOTS_NONE;
		if (uiSpot != HOME_SPOTS_NONE)
		{
			mpItems->AddHolder(GetSpot(uiSpot)->sPlace, HOLDER_SHELF, SHELF_ROOM);
		}
	}
	AddLostProperty();
	FindShelves();
}


//////////////////////////////////////////////////////////////////////////
//
// What's been sold since is made up with others, whatever there is: in every shop, or in those that have only a few left.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FillShelves(bool bShortOnly)
{
	uint16	ui;

	for (ui = 0; ui < mauiShelves.NumElements(); ui++)
	{
		if ((*mauiShelves.Get(ui) != ITEM_NONE) && (!bShortOnly || IsShortOfThings((uint16)ui)))
		{
			FillShelf(*mauiShelves.Get(ui), GetSoldAt(ui));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FillShelf(uint32 uiShelf, uint8 uiSold)
{
	const SValuable*	psValuable;
	uint8				uiThing;
	int32				iWanting;
	int32				iTries;

	iWanting = ((uiSold & SOLD_MARKET) != 0) ? SHELF_IN_MARKET : (((uiSold & SOLD_REPAIR) != 0) ? SHELF_IN_REPAIRS : SHELF_IN_PAWNSHOP);
	iWanting -= CountHeld(uiShelf, PIT_Valuable);
	for (iTries = iWanting * SHELF_TRIES; (iTries > 0) && (iWanting > 0); iTries--)
	{
		uiThing = (uint8)Random(0, VA_PaperFan - 1);
		psValuable = GetValuable(uiThing);
		if (((psValuable->uiSold & uiSold) != 0) && ((psValuable->uiWorth <= SHELF_DEAR) || (Random(1, SHELF_DEAR_1_IN) == 1)))
		{
			mpItems->AddHeld(PIT_Valuable, uiThing, uiShelf);
			iWanting--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shops' shelves fill up once a week if nobody brings them anything.  Where there are drivers that's only for a shop that none of them
// got to in time, as there's nowhere to park near it.  What was somebody's who has moved out is gone from there by the morning.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassThings(void)
{
	if ((muiDay % DAYS_IN_WEEK == FILLED_DAY) && (muiMinute == FILLED_MINUTE))
	{
		FillShelves((mcDrives.GetWays() != NULL) && mcVehicles.HasDrivers());
		AddWeapons();
	}
	if (muiMinute == SHOWN_MINUTE)
	{
		ShowThings();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they'd watch, listen to or sit at is still there and works, where it's theirs and not a building's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasForFun(SOffer* psOffer, uint32 uiOffer)
{
	SHomeArea*	psArea;
	uint64		uiAny;
	uint8		uiThing;

	psArea = GetArea(psOffer->uiArea);
	if ((psArea->uiArea != HA_Dwelling) || IsSleepersKind(psArea->uiKind))
	{
		return true;
	}
	switch (psOffer->uiTask)
	{
	case PTA_Television:
		uiAny = ((uint64)1 << VA_Television) | ((uint64)1 << VA_BigTelevision);
		break;
	case PTA_Terminal:
		uiAny = (uint64)1 << VA_Computer;
		break;
	case PTA_Music:
		uiThing = FindValuableOf(GetSpot(msParts.pcHomes->GetSpotOfOffer(uiOffer))->uiProp);
		uiAny = (uiThing != VALUABLE_NONE) ? (uint64)1 << uiThing : ~(uint64)0;
		break;
	default:
		return true;
	}
	return (mcThings.GetWorking(psOffer->uiArea) & uiAny) != 0;
}

