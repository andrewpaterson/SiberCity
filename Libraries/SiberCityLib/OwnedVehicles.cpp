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
#include <stdlib.h>
#include "CityGrid.h"
#include "CityHomes.h"
#include "City.h"
#include "DriveWays.h"
#include "OwnedVehicles.h"
#include "ParkingPlaces.h"
#include "TableRows.h"
#include "VehicleColours.h"
#include "SavedItems.h"


#define IN_ROAD_APART		20		//Game cells that two vehicles that are to stand in the road are apart, at least.
#define WALK_ROUND			24		//Game cells farther than it's looked for that a place may be on foot.
#define KEPT_FARTHER		6		//Game cells that a place kept for whoever comes to help may be past another, and still be the one they take.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Init(void)
{
	mpcGrid = NULL;
	mpcDriveWays = NULL;
	masVehicles.Init();
	mauiParked.Init();
	mauiOwned.Init();
	muiOffRoads = 0;
	mauiDriven.Init();
	mauiCarOf.Init();
	mauiScooterOf.Init();
	mauiMore.Init();
	mauiOfPosts.Init();
	mcSales.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Kill(void)
{
	mcSales.Kill();
	mauiOfPosts.Kill();
	mauiMore.Kill();
	mauiScooterOf.Kill();
	mauiCarOf.Kill();
	mauiDriven.Kill();
	mauiOwned.Kill();
	mauiParked.Kill();
	masVehicles.Kill();
	mpcDriveWays = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::WriteNow(CFileWriter* pcFile) { return WriteItems(pcFile, &mauiParked) && WriteFew(pcFile, &mauiDriven); }
bool COwnedVehicles::ReadNow(CFileReader* pcFile) { return ReadAllItems(pcFile, &mauiParked) && ReadFew(pcFile, &mauiDriven); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::Write(CFileWriter* pcFile) { return masVehicles.Write(pcFile); }
bool COwnedVehicles::Read(CFileReader* pcFile) { return masVehicles.Read(pcFile); }
size COwnedVehicles::NumVehicles(void) const { return masVehicles.NumElements(); }
size COwnedVehicles::NumPlaces(void) const { return mauiParked.NumElements(); }
size COwnedVehicles::NumOffRoads(void) const { return muiOffRoads; }
SOwnedVehicle* COwnedVehicles::Get(size uiVehicle) { return masVehicles.Get(uiVehicle); }
SParkingPlace* COwnedVehicles::GetPlace(size uiPlace) { return mpcGrid->GetParking()->Get(uiPlace); }
uint16 COwnedVehicles::GetParked(size uiPlace) { return *mauiParked.Get(uiPlace); }		//BEHAVIOUR_NONE if it's free.
SInt32Vec3 COwnedVehicles::GetMiddle(const SOwnedVehicle* psVehicle) { return GetParkedMiddle(mpcGrid, GetPlace(psVehicle->uiPlace)); }
uint8 COwnedVehicles::GetFacing(const SOwnedVehicle* psVehicle) { return GetPlace(psVehicle->uiPlace)->uiFacing; }


//////////////////////////////////////////////////////////////////////////
//
// Which city's places they stand in: that of whoever there are, if they've been read.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::SetGrid(CCityGrid* pcGrid, CDriveWays* pcDriveWays)
{
	size	ui;

	mpcGrid = pcGrid;
	mpcDriveWays = pcDriveWays;
	mauiParked.ReInit();
	mauiParked.AddNum(pcGrid->GetParking()->NumElements());
	mauiOwned.ReInit();
	mauiOwned.AddNum(mauiParked.NumElements());
	muiOffRoads = mauiParked.NumElements();
	while ((muiOffRoads > 0) && (GetPlace(muiOffRoads - 1)->uiKeptFor == PARKING_IN_ROAD))
	{
		muiOffRoads--;
	}
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		*mauiParked.Get(ui) = BEHAVIOUR_NONE;
		*mauiOwned.Get(ui) = BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		*mauiParked.Get(masVehicles.Get(ui)->uiPlace) = (uint16)ui;
		if (masVehicles.Get(ui)->uiOwnPlace != BEHAVIOUR_NONE)
		{
			*mauiOwned.Get(masVehicles.Get(ui)->uiOwnPlace) = (uint16)ui;
		}
	}
	mauiDriven.ReInit();
	mauiDriven.AddNum(masVehicles.NumElements());
	mauiDriven.Zero();
	FindOwners();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::FindOwners(void)
{
	uint16	ui;

	mauiCarOf.ReInit();
	mauiScooterOf.ReInit();
	mauiMore.ReInit();
	mauiOfPosts.ReInit();
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		AddOwner(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddOwner(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiDriver;
	int32			i;
	bool			bScooter;

	psVehicle = masVehicles.Get(uiVehicle);
	for (i = 0; i < VEHICLE_SHIFTS; i++)
	{
		if (psVehicle->auiPosts[i] != BEHAVIOUR_NONE)
		{
			PutIn(&mauiOfPosts, psVehicle->auiPosts[i], uiVehicle);
		}
	}
	uiDriver = IsLent(psVehicle) ? psVehicle->uiLentTo : psVehicle->uiOwner;
	if (psVehicle->uiOwnerKind != VO_Household)
	{
		return;
	}
	bScooter = psVehicle->uiKind == VK_Scooter;
	if ((bScooter ? GetScooterOf(uiDriver) : GetCarOf(uiDriver)) == BEHAVIOUR_NONE)
	{
		PutIn(bScooter ? &mauiScooterOf : &mauiCarOf, uiDriver, uiVehicle);
	}
	else
	{
		mauiMore.Add(&uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::PutIn(CArrayTemplate<uint16>* pauiOf, uint16 ui, uint16 uiVehicle)
{
	uint16	uiNone;

	uiNone = BEHAVIOUR_NONE;
	while (pauiOf->NumElements() <= ui)
	{
		pauiOf->Add(&uiNone);
	}
	*pauiOf->Get(ui) = uiVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a post drives it from now on.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::SetPost(uint16 uiVehicle, int32 iShift, uint16 uiPost)
{
	masVehicles.Get(uiVehicle)->auiPosts[iShift] = uiPost;
	PutIn(&mauiOfPosts, uiPost, uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// What a household has to go in, or BEHAVIOUR_NONE: their car, their scooter, or the car before the scooter.  Then what whoever has a post drives,
// and what a place is kept for.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::GetCarOf(uint16 uiHousehold) { return (uiHousehold < mauiCarOf.NumElements()) ? *mauiCarOf.Get(uiHousehold) : (uint16)BEHAVIOUR_NONE; }
uint16 COwnedVehicles::GetScooterOf(uint16 uiHousehold) { return (uiHousehold < mauiScooterOf.NumElements()) ? *mauiScooterOf.Get(uiHousehold) : (uint16)BEHAVIOUR_NONE; }
uint16 COwnedVehicles::GetOneOf(uint16 uiHousehold, int32 iOne) { return (iOne == 0) ? GetCarOf(uiHousehold) : GetScooterOf(uiHousehold); }		//Of HOUSEHOLD_VEHICLES.
uint16 COwnedVehicles::GetOf(uint16 uiHousehold) { return (GetCarOf(uiHousehold) != BEHAVIOUR_NONE) ? GetCarOf(uiHousehold) : GetScooterOf(uiHousehold); }
int32 COwnedVehicles::NumOf(uint16 uiHousehold) { return ((GetCarOf(uiHousehold) != BEHAVIOUR_NONE) ? 1 : 0) + ((GetScooterOf(uiHousehold) != BEHAVIOUR_NONE) ? 1 : 0); }
uint16 COwnedVehicles::GetOfPost(uint16 uiPost) { return (uiPost < mauiOfPosts.NumElements()) ? *mauiOfPosts.Get(uiPost) : (uint16)BEHAVIOUR_NONE; }
uint16 COwnedVehicles::GetOwnerOfPlace(uint16 uiPlace) { return *mauiOwned.Get(uiPlace); }
bool COwnedVehicles::HasDrivers(void) const { return mauiOfPosts.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they've another car or scooter besides that.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::HasMoreOf(uint16 uiHousehold, bool bScooters)
{
	SOwnedVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < mauiMore.NumElements(); ui++)
	{
		psVehicle = Get(*mauiMore.Get(ui));
		if ((psVehicle->uiOwner == uiHousehold) && ((psVehicle->uiKind == VK_Scooter) == bScooters))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A place that something's on its way to is kept for it, and it's in that from when it leaves the one it stood in.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Keep(uint16 uiPlace, uint16 uiVehicle) { *mauiParked.Get(uiPlace) = uiVehicle; }
void COwnedVehicles::Release(uint16 uiPlace) { *mauiParked.Get(uiPlace) = BEHAVIOUR_NONE; }
void COwnedVehicles::SetDriven(uint16 uiVehicle, bool bDriven) { *mauiDriven.Get(uiVehicle) = bDriven ? 1 : 0; }
bool COwnedVehicles::IsDriven(size uiVehicle) { return *mauiDriven.Get(uiVehicle) != 0; }
void COwnedVehicles::MoveTo(uint16 uiVehicle, uint16 uiPlace)
{
	Release(masVehicles.Get(uiVehicle)->uiPlace);
	masVehicles.Get(uiVehicle)->uiPlace = uiPlace;
	Keep(uiPlace, uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::Add(uint16 uiPlace, uint8 uiKind, EVehicleOwner eOwner, uint16 uiOwner, uint8 uiColour)
{
	SOwnedVehicle	sVehicle;
	uint8			uiDriven;

	if (uiPlace == BEHAVIOUR_NONE)
	{
		return false;
	}
	memset(&sVehicle, 0, sizeof(SOwnedVehicle));
	sVehicle.uiPlace = uiPlace;
	sVehicle.uiKind = uiKind;
	sVehicle.uiColour = uiColour;
	sVehicle.uiOwnerKind = (uint8)eOwner;
	sVehicle.uiOwner = uiOwner;
	sVehicle.auiPosts[0] = BEHAVIOUR_NONE;
	sVehicle.auiPosts[1] = BEHAVIOUR_NONE;
	sVehicle.uiLentTo = BEHAVIOUR_NONE;
	sVehicle.uiOwnPlace = ((eOwner == VO_Household) || (eOwner == VO_Dealer)) ? (uint16)BEHAVIOUR_NONE : uiPlace;
	*mauiParked.Get(uiPlace) = (uint16)masVehicles.NumElements();
	if (sVehicle.uiOwnPlace != BEHAVIOUR_NONE)
	{
		*mauiOwned.Get(uiPlace) = (uint16)masVehicles.NumElements();
	}
	masVehicles.Add(&sVehicle);
	uiDriven = 0;
	mauiDriven.Add(&uiDriven);
	AddOwner((uint16)(masVehicles.NumElements() - 1));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing in a place that's kept for nobody and is no vehicle's own, and it can be driven to.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsFree(uint16 uiPlace, uint8 uiFor)
{
	return (*mauiParked.Get(uiPlace) == BEHAVIOUR_NONE) && (*mauiOwned.Get(uiPlace) == BEHAVIOUR_NONE) && (GetPlace(uiPlace)->uiKeptFor == uiFor) && ((mpcDriveWays == NULL) || mpcDriveWays->IsReached(uiPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// Free, and either anybody's or kept for vehicles like that one.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsFreeForKind(uint16 uiPlace, uint8 uiKind)
{
	return IsFree(uiPlace) || (HasBeacons(uiKind) && IsFree(uiPlace, PARKING_FOR_HELP)) || ((uiKind == VK_Scooter) && (IsFree(uiPlace, VK_Scooter) || IsFree(uiPlace, PARKING_FOR_CALLS)));
}


//////////////////////////////////////////////////////////////////////////
//
// How many places that anybody's may stand in have nothing in them, or of another sort.
//
//////////////////////////////////////////////////////////////////////////
size COwnedVehicles::NumFree(uint8 uiFor)
{
	size	uiFree;
	uint16	ui;

	uiFree = 0;
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		uiFree += IsFree(ui, uiFor) ? 1 : 0;
	}
	return uiFree;
}


//////////////////////////////////////////////////////////////////////////
//
// In game cells.
//
//////////////////////////////////////////////////////////////////////////
int32 COwnedVehicles::GetAway(uint16 uiPlace, SInt32Vec2 sNear)
{
	SParkingPlace*	psPlace;

	psPlace = GetPlace(uiPlace);
	return abs(psPlace->uiX - sNear.x) + abs(psPlace->uiY - sNear.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest free one that's kept for nobody, or BEHAVIOUR_NONE if there's none within iFar game cells.  One that's a long way round to
// walk to only does if they all are.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlace(SInt32Vec2 sNear, int32 iFar, uint8 uiFor)
{
	uint16	uiBest;
	uint16	uiNearest;
	uint16	ui;
	int32	iAway;
	int32	iLeast;

	uiBest = BEHAVIOUR_NONE;
	uiNearest = BEHAVIOUR_NONE;
	iLeast = iFar;
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		iAway = GetAway(ui, sNear);
		if ((iAway > iFar) || !IsFree(ui, uiFor))
		{
			continue;
		}
		if (iAway <= iLeast)
		{
			iLeast = iAway - 1;
			uiNearest = ui;
		}
		if ((mpcDriveWays != NULL) && mpcDriveWays->IsReached(ui) && mpcDriveWays->GetFeet()->IsWalkShort(ui, sNear))
		{
			iFar = iAway - 1;
			uiBest = ui;
		}
	}
	return (uiBest != BEHAVIOUR_NONE) ? uiBest : uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for a kind that somebody drives for themselves.  A scooter goes in a car's place only if there's none for scooters.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlaceOfKind(uint8 uiKind, SInt32Vec2 sNear, int32 iFar)
{
	uint16	uiPlace;

	uiPlace = (uiKind == VK_Scooter) ? FindPlace(sNear, iFar, VK_Scooter) : (uint16)BEHAVIOUR_NONE;
	return (uiPlace != BEHAVIOUR_NONE) ? uiPlace : FindPlace(sNear, iFar);
}


//////////////////////////////////////////////////////////////////////////
//
// The free one of a sort that's the least to walk from, of those within iFar game cells that can be driven to, or BEHAVIOUR_NONE.  piWalk has how far that is,
// and only one that's nearer than what it has to begin with will do.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindLeastWalk(SInt32Vec2 sNear, int32 iFar, uint8 uiFor, int32* piWalk)
{
	uint16	uiBest;
	uint16	ui;
	int32	iWalk;

	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; (ui < mauiParked.NumElements()) && (mpcDriveWays != NULL); ui++)
	{
		if ((GetAway(ui, sNear) > iFar) || !IsFree(ui, uiFor) || !mpcDriveWays->IsReached(ui))
		{
			continue;
		}
		iWalk = mpcDriveWays->GetFeet()->GetWalk(ui, sNear, *piWalk - 1);
		if (iWalk < *piWalk)
		{
			*piWalk = iWalk;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something stands in the road near a place, or is on its way to.  Two on opposite sides of a street would leave no way between them.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsAnyInRoadBy(uint16 uiPlace)
{
	SInt32Vec2	sAt;
	size		ui;

	sAt.Init(GetPlace(uiPlace)->uiX, GetPlace(uiPlace)->uiY);
	for (ui = muiOffRoads; ui < mauiParked.NumElements(); ui++)
	{
		if ((*mauiParked.Get(ui) != BEHAVIOUR_NONE) && (GetAway((uint16)ui, sAt) < IN_ROAD_APART))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's the least to walk for one vehicle, whose own place is the one if it's on its way back and has any.  An ambulance or a police car stops where that's
// kept for them if it can.  If they're all a long way round to walk, it's the nearest.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlaceFor(uint16 uiVehicle, SInt32Vec2 sNear, int32 iFar, bool bBack)
{
	uint16	uiOwn;
	uint16	uiKept;
	uint16	uiAny;
	uint8	uiKind;
	int32	iKept;
	int32	iAny;

	uiOwn = masVehicles.Get(uiVehicle)->uiOwnPlace;
	if (bBack && (uiOwn != BEHAVIOUR_NONE) && (*mauiParked.Get(uiOwn) == BEHAVIOUR_NONE))
	{
		return uiOwn;
	}
	uiKind = masVehicles.Get(uiVehicle)->uiKind;
	iKept = iFar + WALK_ROUND;
	iAny = iKept;
	uiKept = HasBeacons(uiKind) ? FindLeastWalk(sNear, iFar, PARKING_FOR_HELP, &iKept) : (uint16)BEHAVIOUR_NONE;
	uiKept = ((uiKind == VK_Scooter) && !bBack) ? FindLeastWalk(sNear, iFar, PARKING_FOR_CALLS, &iKept) : uiKept;
	uiAny = (uiKind == VK_Scooter) ? FindLeastWalk(sNear, iFar, VK_Scooter, &iAny) : (uint16)BEHAVIOUR_NONE;
	uiAny = (uiAny == BEHAVIOUR_NONE) ? FindLeastWalk(sNear, iFar, PARKING_FOR_ANY, &iAny) : uiAny;
	if ((uiKept == BEHAVIOUR_NONE) && (uiAny == BEHAVIOUR_NONE))
	{
		return FindPlaceOfKind(uiKind, sNear, iFar);
	}
	return ((uiKept != BEHAVIOUR_NONE) && ((uiAny == BEHAVIOUR_NONE) || (iKept <= iAny + KEPT_FARTHER))) ? uiKept : uiAny;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 COwnedVehicles::NumOwnedBy(uint8 uiOwnerKind, uint16 uiOwner)
{
	size	ui;
	int32	iNum;

	iNum = 0;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		iNum += ((Get(ui)->uiOwnerKind == uiOwnerKind) && (Get(ui)->uiOwner == uiOwner)) ? 1 : 0;
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
// It has a sign on its roof, and somebody who drives it for a living.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsTaxi(const SOwnedVehicle* psVehicle) { return (psVehicle->uiKind == VK_Car) && (psVehicle->uiColour == TAXI_COLOUR); }


//////////////////////////////////////////////////////////////////////////
//
// Of the city, or on its way from there.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsOutside(const SOwnedVehicle* psVehicle) { return GetPlace(psVehicle->uiPlace)->uiKeptFor == PARKING_OUTSIDE; }


//////////////////////////////////////////////////////////////////////////
//
// All that one household has is the other's from now on.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Give(uint16 uiHousehold, uint16 uiInto)
{
	size	ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		if ((masVehicles.Get(ui)->uiOwnerKind == VO_Household) && (masVehicles.Get(ui)->uiOwner == uiHousehold))
		{
			masVehicles.Get(ui)->uiOwner = uiInto;
		}
		if (masVehicles.Get(ui)->uiLentTo == uiHousehold)
		{
			masVehicles.Get(ui)->uiLentTo = BEHAVIOUR_NONE;
		}
	}
	FindOwners();
}


//////////////////////////////////////////////////////////////////////////
//
// It's theirs from now on, wherever it stands.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::SetOwner(uint16 uiVehicle, EVehicleOwner eOwner, uint16 uiOwner)
{
	masVehicles.Get(uiVehicle)->uiOwnerKind = (uint8)eOwner;
	masVehicles.Get(uiVehicle)->uiOwner = uiOwner;
	masVehicles.Get(uiVehicle)->uiLentTo = BEHAVIOUR_NONE;
	FindOwners();
}


//////////////////////////////////////////////////////////////////////////
//
// Another household drives it instead of whoever has it, or BEHAVIOUR_NONE does and it's as it was.  It stands where it is until somebody
// of theirs goes in it.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Lend(uint16 uiVehicle, uint16 uiHousehold, uint8 uiDays)
{
	masVehicles.Get(uiVehicle)->uiLentTo = uiHousehold;
	masVehicles.Get(uiVehicle)->uiLentDays = uiDays;
	FindOwners();
}


bool COwnedVehicles::IsLent(const SOwnedVehicle* psVehicle) const { return (psVehicle->uiOwnerKind == VO_Household) && (psVehicle->uiLentTo != BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// That which stands with its nose or its tail in a game cell, or NULL.  The first if two scooters do.
//
//////////////////////////////////////////////////////////////////////////
SOwnedVehicle* COwnedVehicles::FindAt(SInt32Vec2 sCell)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sTail;
	size			ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psPlace = GetPlace(masVehicles.Get(ui)->uiPlace);
		sTail = GetTailCell(psPlace);
		if (!IsDriven(ui) && !IsOutside(masVehicles.Get(ui)) && (((psPlace->uiX == sCell.x) && (psPlace->uiY == sCell.y)) || ((sTail.x == sCell.x) && (sTail.y == sCell.y))))
		{
			return masVehicles.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A household's first, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SOwnedVehicle* COwnedVehicles::FindOf(uint16 uiHousehold) { return (GetOf(uiHousehold) != BEHAVIOUR_NONE) ? masVehicles.Get(GetOf(uiHousehold)) : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// "a car", "a taxi".  Nobody owns a train.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Describe(CChars* pszDest, const SOwnedVehicle* psVehicle)
{
	static const char*	aszKinds[] = { "a car", "a saloon", "a van", "a truck", "a police car", "a bus", "an ambulance", "a rubbish truck", "an armoured van", "a scooter", "a bakkie" };
	static_assert(NUM_ROWS(aszKinds) == VK_TrainFront, "What each kind that goes on the roads is called.");

	pszDest->Append(IsTaxi(psVehicle) ? "a taxi" : aszKinds[psVehicle->uiKind]);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has one, and every place is free.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Clear(void)
{
	masVehicles.ReInit();
	SetGrid(mpcGrid, mpcDriveWays);
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CDriveWays* COwnedVehicles::GetDriveWays(void) { return mpcDriveWays; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CVehicleSales* COwnedVehicles::GetSales(void) { return &mcSales; }


