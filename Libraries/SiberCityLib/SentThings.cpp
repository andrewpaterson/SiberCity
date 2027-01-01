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
#include "Loads.h"
#include "SentThings.h"
#include "Valuables.h"


#define SENT_ROOM		20		//That a warehouse has for them.
#define SENT_WALK		120		//Game cells to the door from where the van's parked, at most.
#define BOOT_NEAR		60		//Game cells to their car that somebody carries a big thing, at most.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiHolders.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::Kill(void)
{
	mauiHolders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By where a warehouse's goods are.
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::AddHolders(void)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint16		ui;

	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Warehouse) && (psArea->uiSpots > 0))
		{
			uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(ui, PAT_Round);
			mpcPeople->GetItems()->AddHolder(mpcPeople->GetSpot((uiSpot != HOME_SPOTS_NONE) ? uiSpot : psArea->uiFirstSpot)->sPlace, HOLDER_SENT, SENT_ROOM);
		}
	}
	FindHolders();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::FindHolders(void)
{
	uint32	ui;

	mauiHolders.ReInit();
	for (ui = 0; ui < mpcPeople->GetItems()->NumHolders(); ui++)
	{
		if (mpcPeople->GetItems()->GetHolder(ui)->uiKind == HOLDER_SENT)
		{
			mauiHolders.Add(&ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a car of theirs stands near by with room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CSentThings::HasBoot(uint16 uiWho, uint8 uiThing)
{
	SParkingPlace*	psPlace;
	uint16			uiCar;

	uiCar = (mpcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) ? mpcPeople->GetVehicles()->GetCarOf(mpcPeople->GetPerson(uiWho)->uiHousehold) : (uint16)BEHAVIOUR_NONE;
	if ((uiCar == BEHAVIOUR_NONE) || mpcPeople->GetDrives()->HasRiders(uiCar) || !mpcPeople->GetDrives()->MayDrive(uiWho, uiCar) || (GetRoomIn(mpcPeople->GetVehicles()->Get(uiCar)->uiKind) < GetBulkOfThing(uiThing)))
	{
		return false;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiCar)->uiPlace);
	return GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetPlace(uiWho))) <= BOOT_NEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's somebody's work to drive a van from there.
//
//////////////////////////////////////////////////////////////////////////
bool CSentThings::HasDriver(uint16 uiWarehouse)
{
	SOwnedVehicle*	psVehicle;
	uint16			ui;
	int32			iShift;

	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		for (iShift = 0; (iShift < VEHICLE_SHIFTS) && (psVehicle->uiOwnerKind == VO_Work) && (psVehicle->uiOwner == uiWarehouse); iShift++)
		{
			if ((psVehicle->auiPosts[iShift] != BEHAVIOUR_NONE) && (mpcPeople->GetWork()->Get(psVehicle->auiPosts[iShift])->uiWho != BEHAVIOUR_NONE))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The holder of the nearest that has room for another and somebody to bring it in a van.  ITEM_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSentThings::FindWarehouse(uint16 uiWho)
{
	SInt32Vec2	sHome;
	SPlace		sPlace;
	uint32		uiBest;
	size		ui;
	int32		iFar;
	int32		iBest;

	uiBest = ITEM_NONE;
	iBest = INT32_MAX;
	sHome = mpcPeople->GetHomeCell(uiWho);
	for (ui = 0; (mpcPeople->GetDrives()->GetWays() != NULL) && (ui < mauiHolders.NumElements()); ui++)
	{
		sPlace = mpcPeople->GetItems()->GetHolder(*mauiHolders.Get(ui))->sPlace;
		iFar = GetCellsApart(sHome, GetPlaceCell(sPlace));
		if ((iFar < iBest) && (mpcPeople->GetItems()->GetRoomLeft(*mauiHolders.Get(ui)) > 0) && HasDriver(mpcPeople->GetParts()->pcHomes->GetAreaAt(sPlace)))
		{
			iBest = iFar;
			uiBest = *mauiHolders.Get(ui);
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// In their arms, in their car, or else with a van.  What only a truck and some people could shift is never sold like that.
//
//////////////////////////////////////////////////////////////////////////
bool CSentThings::MayGetHome(uint16 uiWho, uint8 uiThing)
{
	if (GetBulkOfThing(uiThing) <= LOAD_HANDS)
	{
		return true;
	}
	return (GetValuable(uiThing)->uiSize == TZ_ForTwo) && mpcPeople->HasHome(uiWho) && !IsSent(mpcPeople->GetPerson(uiWho)->uiHousehold, uiThing) && (HasBoot(uiWho, uiThing) || (FindWarehouse(uiWho) != ITEM_NONE));
}
bool CSentThings::TakeHome(uint16 uiWho, uint32 uiItem)
{
	uint32	uiHolder;
	uint8	uiThing;

	uiThing = mpcPeople->GetItems()->GetState(uiItem);
	if ((GetBulkOfThing(uiThing) <= LOAD_HANDS) || HasBoot(uiWho, uiThing))
	{
		return mpcPeople->GetItems()->PickUp(uiItem, uiWho);
	}
	uiHolder = FindWarehouse(uiWho);
	return (uiHolder != ITEM_NONE) && mpcPeople->GetItems()->PutIn(uiItem, uiHolder);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's on its way to a household already.  A second one of a thing would be no use to them.  What was sent for by somebody who's
// dead or has left is nobody's.
//
//////////////////////////////////////////////////////////////////////////
bool CSentThings::IsSent(uint16 uiHousehold, uint8 uiThing)
{
	uint32	uiItem;
	uint16	uiOwner;
	size	ui;

	for (ui = 0; ui < mauiHolders.NumElements(); ui++)
	{
		for (uiItem = mpcPeople->GetItems()->GetFirstHeld(*mauiHolders.Get(ui)); uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetNext(uiItem))
		{
			uiOwner = mpcPeople->GetItems()->GetOwner(uiItem);
			if ((mpcPeople->GetItems()->GetState(uiItem) == uiThing) && (uiOwner != ITEM_NO_OWNER) && (mpcPeople->GetPerson(uiOwner)->uiHousehold == uiHousehold))
			{
				return true;
			}
		}
	}
	return false;
}
int32 CSentThings::NumWaiting(void)
{
	size	ui;
	int32	iWaiting;

	iWaiting = 0;
	for (ui = 0; ui < mauiHolders.NumElements(); ui++)
	{
		iWaiting += SENT_ROOM - mpcPeople->GetItems()->GetRoomLeft(*mauiHolders.Get(ui));
	}
	return iWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever bought it lives now, or BEHAVIOUR_NONE if that's nowhere.
//
//////////////////////////////////////////////////////////////////////////
uint16 CSentThings::GetDwellingFor(uint32 uiItem)
{
	uint16	uiWho;

	uiWho = mpcPeople->GetItems()->GetOwner(uiItem);
	return ((uiWho != ITEM_NO_OWNER) && (mpcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)) ? mpcPeople->GetHouseholds()->Get(mpcPeople->GetPerson(uiWho)->uiHousehold)->uiDwelling : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever loads at a warehouse takes the first there is that's for somewhere they can drive to.  It's theirs to carry until they've brought it, and ITEM_NONE
// if there's nothing to take.  What was for somebody who's dead or has left is thrown away, as it'd take up room there for good.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSentThings::PutInVan(uint16 uiDriver, uint16 uiVehicle)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	uint32		uiNext;
	uint16		uiDwelling;
	size		ui;

	pcItems = mpcPeople->GetItems();
	for (ui = 0; ui < mauiHolders.NumElements(); ui++)
	{
		if (mpcPeople->GetParts()->pcHomes->GetAreaAt(pcItems->GetHolder(*mauiHolders.Get(ui))->sPlace) != mpcPeople->GetWork()->GetOf(uiDriver)->uiWorkplace)
		{
			continue;
		}
		for (uiItem = pcItems->GetFirstHeld(*mauiHolders.Get(ui)); uiItem != ITEM_NONE; uiItem = uiNext)
		{
			uiNext = pcItems->GetNext(uiItem);
			if (pcItems->GetOwner(uiItem) == ITEM_NO_OWNER)
			{
				pcItems->Remove(uiItem);
				continue;
			}
			uiDwelling = GetDwellingFor(uiItem);
			if ((uiDwelling != BEHAVIOUR_NONE) && mpcPeople->GetDrives()->CanBeDrivenTo(uiVehicle, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetCreature(pcItems->GetOwner(uiItem))->sHome), SENT_WALK))
			{
				return pcItems->PickUp(uiItem, uiDriver) ? uiItem : ITEM_NONE;
			}
		}
	}
	return ITEM_NONE;
}
uint32 CSentThings::FindInVan(uint16 uiDriver)
{
	uint32	uiItem;

	uiItem = mpcPeople->GetItems()->FindCarried(uiDriver, PIT_Valuable);
	return ((uiItem != ITEM_NONE) && (GetBulk(PIT_Valuable, mpcPeople->GetItems()->GetState(uiItem)) > LOAD_HANDS) && (mpcPeople->GetItems()->GetOwner(uiItem) != uiDriver)) ? uiItem : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// It's the household's, and is seen in their home.  If they've nowhere to live any more, it's nobody's.
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::PutInHome(uint32 uiItem)
{
	uint16	uiHousehold;

	uiHousehold = (GetDwellingFor(uiItem) != BEHAVIOUR_NONE) ? mpcPeople->GetPerson(mpcPeople->GetItems()->GetOwner(uiItem))->uiHousehold : (uint16)BEHAVIOUR_NONE;
	if ((uiHousehold == BEHAVIOUR_NONE) || !mpcPeople->GetItems()->PutIn(uiItem, mpcPeople->GetHouseholds()->Get(uiHousehold)->uiThings))
	{
		mpcPeople->GetItems()->Remove(uiItem);
		return;
	}
	mpcPeople->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
	mpcPeople->GetBelongings()->Changed(uiHousehold);
}
bool CSentThings::Bring(uint16 uiDriver)
{
	uint32	uiItem;

	uiItem = FindInVan(uiDriver);
	if (uiItem != ITEM_NONE)
	{
		PutInHome(uiItem);
	}
	return uiItem != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What no van got to in a week has been fetched by its owners, with a friend to help.
//
//////////////////////////////////////////////////////////////////////////
void CSentThings::BringAll(void)
{
	uint32	uiItem;
	size	ui;

	for (ui = 0; ui < mauiHolders.NumElements(); ui++)
	{
		for (uiItem = mpcPeople->GetItems()->GetFirstHeld(*mauiHolders.Get(ui)); uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetFirstHeld(*mauiHolders.Get(ui)))
		{
			PutInHome(uiItem);
		}
	}
}

