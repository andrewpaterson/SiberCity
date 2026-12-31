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
#include "BaseLib/HashOf.h"
#include "ProceduralLib/PersonHouseholds.h"
#include "CityGrid.h"
#include "CityHomes.h"
#include "City.h"
#include "CityPlaces.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "HomeTables.h"
#include "OwnedVehicles.h"
#include "ParkingPlaces.h"
#include "ShopTables.h"
#include "TableRows.h"
#include "VehicleColours.h"


#define KEPT_FARTHER		6		//Game cells that a place kept for whoever comes to help may be past another, and still be the one they take.
#define WORK_FAR			60		//Game cells from a workplace that its vehicles stand, at most.
#define SALOONS_ONE_IN		4		//Of households' cars: the richest have them.
#define KEEPER_FAR			40		//Game cells from one of the city's vehicles to the depot or the station whose it is.
#define STATION_CARS		2		//Of the police's that are driven, at each.
#define WORK_PLACES			5		//One place in so many can be a workplace's vehicle's.
#define COURIER_CHANCE		50		//Of 100 stalls and shops that sell something to eat, how many have a scooter for a courier,
#define COURIER_SCOOTER_FAR	20		//if there's a place for one this near, or they'd be as quick on foot,
#define COURIER_PLACES		5		//as long as they've no more than one in so many of the places for scooters.
#define PLACES_FREE			30		//One in so many is left free for whoever comes.
#define PARKED_COLOURS		100
#define CARS_COLOURS		72		//Of 100: the chances that a car's colour is picked from, as its last is a taxi's.

#define HOMES_TO_A_CAR		4		//At least.
#define PRICE_OF_CAR		800		//As a dealer asks,
#define PRICE_OF_SALOON		2000
#define PRICE_OF_SCOOTER	200
#define PRICE_OLD			60		//and so many hundredths of it for one that has been driven for years.
#define FOR_SALE_FULL		50		//How many of 100 places at a dealer's have something in them, to begin with.
#define FOR_SALE_SALOONS	30		//Of 100 of them,
#define FOR_SALE_OLD		10		//and of the old ones.
#define FOR_SALE_SCOOTERS	75		//And of 100 places before a scooter shop, how many have one.
#define STOCK_FREE			6		//A shop gets no new ones when fewer than one in so many of the places for scooters are free.

#define CAR_IN_BED			25		//Of 100 households in each kind of home, how many have a car.
#define CAR_IN_STUDIO		85
#define CAR_IN_FLAT			92
#define CAR_IN_HOUSE		97

#define SCOOTER_IN_SHACK	10		//And of 100 of those who've no car, how many have a scooter.
#define SCOOTER_IN_BED		35
#define SCOOTER_IN_HOME		50
#define SCOOTER_BY_CAR		10		//And of 100 with a car, how many have one besides it,
#define SCOOTER_FOR_TEEN	20		//or with a teenager,
#define SCOOTER_FOR_CHILD	50		//or with a small child to take out on it.
#define SCOOTER_COMMUTE		60		//Game cells to work: of those who go as far as that, those who go about the farthest choose first,
#define SCOOTER_LIKELIER	2		//and they're so many times likelier to have one, as are those with a small child.
#define SCOOTER_FAMILIES	-1		//Whoever has a small child, however far they go to work.
#define SCOOTERS_FREE		3		//One in so many of the places for scooters is left free, to go to.

#define COMMUTE_NEAR		60		//Game cells: those who work nearer than this don't drive there.
#define COMMUTE_FARTHEST	600		//Those who go about the farthest choose first,
#define COMMUTE_BAND		60		//by as much as this.
#define COMMUTE_PARKS		35		//From home, and from work.
#define COMMUTE_LIKELIER	4		//How many times likelier they are to have a car than others in such a home.


//What a kind of workplace has: so many of 100 have a van, and how many trucks.  Each of them has a driver, and drives a round or two a day,
//so there are only as many as the streets are to have on them.
struct SWorkVehicles
{
	uint8	uiHome;			//EHomeKind.
	uint8	uiVans;
	uint8	uiTrucks;
};


//Game cells from their home that somebody's car or scooter stands, at most: each round has those who found nowhere nearer.
static const int32	gaiCarFar[] = { 25, 50, 90, 180 };
static const int32	gaiScooterFar[] = { 25, 50 };


//Those that need them most are first, as they've the first choice of places.
static const SWorkVehicles	gasWorkVehicles[] =
{
	{HK_Warehouse,	100,	1},
	{HK_Depot,		100,	0},
	{HK_Factory,	0,		1},
	{HK_Shop,		8,		0},
};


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
	mauiDriven.Init();
	mauiCarOf.Init();
	mauiScooterOf.Init();
	mauiMore.Init();
	mauiOfPosts.Init();
	masSales.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Kill(void)
{
	masSales.Kill();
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
// How many of 100 households in a kind of home have a car: hardly anybody with only a bed, and nearly everybody with a house.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCarChance(uint8 uiHomeKind)
{
	switch (uiHomeKind)
	{
	case HK_Squat:
	case HK_Shack:
		return 0;
	case HK_Pods:
	case HK_Dormitory:
		return CAR_IN_BED;
	case HK_Studio:
	case HK_HotelRoom:
	case HK_Caretaker:
	case HK_SharedFlat:
		return CAR_IN_STUDIO;
	case HK_OverShop:
	case HK_FamilyFlat:
		return CAR_IN_FLAT;
	default:
		return CAR_IN_HOUSE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's own in the places that are kept for them, and then what's needed for work.  None of them has a driver yet.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::MakeWork(CCityHomes* pcHomes, uint32 uiSeed)
{
	masVehicles.ReInit();
	SetGrid(mpcGrid, mpcDriveWays);
	AddCitys(pcHomes, uiSeed);
	AddWork(pcHomes, uiSeed);
	AddCouriers(pcHomes, uiSeed);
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
// The same for one vehicle, whose own place is the one if it's on its way back and has any.  An ambulance or a police car stops where that's
// kept for them if it can.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlaceFor(uint16 uiVehicle, SInt32Vec2 sNear, int32 iFar, bool bBack)
{
	uint16	uiOwn;
	uint16	uiKept;
	uint16	uiAny;

	uiOwn = masVehicles.Get(uiVehicle)->uiOwnPlace;
	if (bBack && (uiOwn != BEHAVIOUR_NONE) && (*mauiParked.Get(uiOwn) == BEHAVIOUR_NONE))
	{
		return uiOwn;
	}
	uiKept = HasBeacons(masVehicles.Get(uiVehicle)->uiKind) ? FindPlace(sNear, iFar, PARKING_FOR_HELP) : (uint16)BEHAVIOUR_NONE;
	uiKept = ((masVehicles.Get(uiVehicle)->uiKind == VK_Scooter) && !bBack) ? FindPlace(sNear, iFar, PARKING_FOR_CALLS) : uiKept;
	uiAny = FindPlaceOfKind(masVehicles.Get(uiVehicle)->uiKind, sNear, iFar);
	return ((uiKept != BEHAVIOUR_NONE) && ((uiAny == BEHAVIOUR_NONE) || (GetAway(uiKept, sNear) <= GetAway(uiAny, sNear) + KEPT_FARTHER))) ? uiKept : uiAny;
}


//////////////////////////////////////////////////////////////////////////
//
// Rubbish trucks are a depot's, and a few of the police's cars a station's, and their people drive them.  The rest only stand there.  Their
// lamps are out, as they aren't called to anything.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddCitys(CCityHomes* pcHomes, uint32 uiSeed)
{
	uint16	uiOwner;
	uint16	ui;
	uint8	uiKind;

	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		uiKind = GetPlace(ui)->uiKeptFor;
		if ((uiKind == PARKING_FOR_ANY) || IsForScooters(uiKind) || (uiKind == PARKING_FOR_HELP) || (uiKind == PARKING_IN_ROAD) || IsKeptForSale(uiKind))
		{
			continue;
		}
		uiOwner = BEHAVIOUR_NONE;
		if (uiKind == VK_RubbishTruck)
		{
			uiOwner = FindKeeper(pcHomes, ui, HK_Depot);
		}
		else if (HasBeacons(uiKind))
		{
			uiOwner = FindKeeper(pcHomes, ui, (uint8)((uiKind == VK_Police) ? HK_Police : HK_Hospital));
		}
		if (HasBeacons(uiKind) && (uiOwner != BEHAVIOUR_NONE) && (NumOwnedBy(VO_City, uiOwner) >= STATION_CARS))
		{
			uiOwner = BEHAVIOUR_NONE;
		}
		Add(ui, uiKind, VO_City, uiOwner, HasBeacons(uiKind) ? (uint8)BEACON_OUT : PickVehicleColour(uiKind, (int32)(HashMix32(uiSeed * 389 + ui) % 100)));
	}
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
// The nearest of the police's vehicles there that nobody drives is the enforcers' van from now on.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::MakeArmoured(CCityHomes* pcHomes, uint16 uiStation)
{
	SInt32Vec2	sStation;
	uint16		uiBest;
	uint16		ui;
	int32		iBest;

	sStation = GetPlaceCell(pcHomes->GetSpot(pcHomes->GetArea(uiStation)->uiFirstSpot)->sPlace);
	uiBest = BEHAVIOUR_NONE;
	iBest = KEEPER_FAR + 1;
	for (ui = 0; ui < NumVehicles(); ui++)
	{
		if ((Get(ui)->uiKind == VK_Police) && (Get(ui)->uiOwner == BEHAVIOUR_NONE) && (GetAway(Get(ui)->uiPlace, sStation) < iBest) && (mpcDriveWays != NULL) && mpcDriveWays->IsReached(Get(ui)->uiPlace))
		{
			iBest = GetAway(Get(ui)->uiPlace, sStation);
			uiBest = ui;
		}
	}
	if (uiBest == BEHAVIOUR_NONE)
	{
		return false;
	}
	Get(uiBest)->uiKind = VK_ArmouredVan;
	Get(uiBest)->uiOwner = uiStation;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest workplace of a kind to where one of the city's stands.  BEHAVIOUR_NONE if it can't be driven out of there, or none's near.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindKeeper(CCityHomes* pcHomes, uint16 uiPlace, uint8 uiKind)
{
	SParkingPlace*	psPlace;
	SHomeArea*		psArea;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iBest;

	uiBest = BEHAVIOUR_NONE;
	if ((mpcDriveWays == NULL) || !mpcDriveWays->IsReached(uiPlace))
	{
		return uiBest;
	}
	psPlace = GetPlace(uiPlace);
	iBest = KEEPER_FAR + 1;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		if (((psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop)) || (psArea->uiKind != uiKind) || (psArea->uiHome == CITY_NONE) || (psArea->uiSpots == 0))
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
// A car for most who can pay for one, as long as there are places.  Those who'd drive to work have one first.  Then those who've somewhere near home to keep it, and of them the richest choose first and
// have saloons.  A few of them have a scooter as well, and some of those who are left have one.  The dealers have some others for sale.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::MakeHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
{
	CArrayTemplate<uint16>	auiAtWork;
	CArrayTemplate<uint16>	auiDwellings;
	SDwelling*				psDwelling;
	SInt32Vec2				sHome;
	uint16					ui;
	size					uiMay;
	size					uiOf;
	size					i;
	int32					iRung;

	auiAtWork.Init();
	auiDwellings.Init();
	uiMay = masVehicles.NumElements() + NumMayHaveCars(pcHouseholds);
	AddCommuters(pcHomes, pcHouseholds, pasCommutes, &auiAtWork, uiSeed);
	for (iRung = HOME_RUNGS - 1; iRung >= 0; iRung--)
	{
		for (ui = 0; ui < pcHouseholds->NumDwellings(); ui++)
		{
			psDwelling = pcHouseholds->GetDwelling(ui);
			if ((psDwelling->uiHousehold != BEHAVIOUR_NONE) && (psDwelling->uiRung == iRung) && ((int32)(HashMix32(uiSeed * 193 + ui) % 100) < GetCarChance(pcHomes->GetArea(ui)->uiKind)))
			{
				auiDwellings.Add(&ui);
			}
		}
	}
	for (i = 0; i < NUM_ROWS(gaiCarFar); i++)
	{
		for (uiOf = 0; (uiOf < auiDwellings.NumElements()) && (masVehicles.NumElements() < uiMay) && (NumFree() * PLACES_FREE > mauiParked.NumElements()); uiOf++)
		{
			ui = *auiDwellings.Get(uiOf);
			if (FindOf(pcHouseholds->GetDwelling(ui)->uiHousehold) == NULL)
			{
				sHome = GetPlaceCell(pcHomes->GetSpot(pcHomes->GetArea(ui)->uiFirstSpot)->sPlace);
				AddCar(FindPlace(sHome, gaiCarFar[i]), pcHouseholds->GetDwelling(ui)->uiHousehold, uiOf < auiDwellings.NumElements() / SALOONS_ONE_IN, HashMix32(uiSeed * 211 + ui));
			}
		}
	}
	for (uiOf = 0; uiOf < auiAtWork.NumElements(); uiOf++)
	{
		Release(*auiAtWork.Get(uiOf));
	}
	AddSecondScooters(pcHouseholds, pasCommutes, uiSeed);
	AddScooters(pcHomes, pcHouseholds, pasCommutes, uiSeed);
	AddForSale(uiSeed);
	auiDwellings.Kill();
	auiAtWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Of 100 households in a kind of home that have no car, how many have a scooter.
//
//////////////////////////////////////////////////////////////////////////
int32 GetScooterChance(uint8 uiHomeKind)
{
	switch (uiHomeKind)
	{
	case HK_Squat:
	case HK_Shack:
		return SCOOTER_IN_SHACK;
	case HK_Pods:
	case HK_Dormitory:
		return SCOOTER_IN_BED;
	default:
		return SCOOTER_IN_HOME;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For a few of those who have a car, and for more of them if there's a teenager to go on it, or a small child to go behind.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddSecondScooters(CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint32		uiChance;
	uint16		ui;
	int32		iOf;

	for (ui = 0; ui < pcHouseholds->NumDwellings(); ui++)
	{
		psDwelling = pcHouseholds->GetDwelling(ui);
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (GetCarOf(psDwelling->uiHousehold) == BEHAVIOUR_NONE))
		{
			continue;
		}
		psCommute = pasCommutes->Get(psDwelling->uiHousehold);
		iOf = psCommute->bChild ? SCOOTER_FOR_CHILD : (psCommute->bTeen ? SCOOTER_FOR_TEEN : SCOOTER_BY_CAR);
		uiChance = HashMix32(uiSeed * 239 + ui);
		if ((int32)(uiChance % 100) >= iOf)
		{
			continue;
		}
		AddScooter(psCommute->sHome, gaiScooterFar[NUM_ROWS(gaiScooterFar) - 1], psDwelling->uiHousehold, uiChance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a place at most iFar from their home, that isn't a long walk round to.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::AddScooter(SInt32Vec2 sHome, int32 iFar, uint16 uiHousehold, uint32 uiChance)
{
	uint16	uiPlace;

	uiPlace = FindPlace(sHome, iFar, VK_Scooter);
	if ((uiPlace == BEHAVIOUR_NONE) || ((mpcDriveWays != NULL) && !mpcDriveWays->GetFeet()->IsWalkShort(uiPlace, sHome)))
	{
		return false;
	}
	return Add(uiPlace, VK_Scooter, VO_Household, uiHousehold, PickVehicleColour(VK_Scooter, (int32)((uiChance >> 8) % PARKED_COLOURS)));
}


//////////////////////////////////////////////////////////////////////////
//
// For those who've no car: first those with a small child, then those who go far to work, the farthest before the others, and then anybody, until
// only so many of the places for scooters are free.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddScooters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
{
	size	uiMay;
	size	uiRound;
	int32	iLeast;

	uiMay = NumFree(VK_Scooter);
	uiMay -= uiMay / SCOOTERS_FREE;
	for (uiRound = 0; uiRound < NUM_ROWS(gaiScooterFar); uiRound++)
	{
		AddScootersFor(pcHomes, pcHouseholds, pasCommutes, uiSeed, gaiScooterFar[uiRound], SCOOTER_FAMILIES, &uiMay);
	}
	for (uiRound = 0; uiRound < NUM_ROWS(gaiScooterFar); uiRound++)
	{
		for (iLeast = COMMUTE_FARTHEST; iLeast >= 0; iLeast -= COMMUTE_BAND)
		{
			AddScootersFor(pcHomes, pcHouseholds, pasCommutes, uiSeed, gaiScooterFar[uiRound], iLeast, &uiMay);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who go from iLeast game cells to a band more than that, or SCOOTER_FAMILIES, with a place at most iFar from their home.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddScootersFor(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed, int32 iFar, int32 iLeast, size* puiMay)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint32		uiChance;
	uint16		ui;
	int32		iLikelier;

	for (ui = 0; (ui < pcHouseholds->NumDwellings()) && (*puiMay > 0); ui++)
	{
		psDwelling = pcHouseholds->GetDwelling(ui);
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (FindOf(psDwelling->uiHousehold) != NULL))
		{
			continue;
		}
		psCommute = pasCommutes->Get(psDwelling->uiHousehold);
		if ((iLeast == SCOOTER_FAMILIES) ? !psCommute->bChild : (Lesser(psCommute->iFar, COMMUTE_FARTHEST) / COMMUTE_BAND * COMMUTE_BAND != iLeast))
		{
			continue;
		}
		uiChance = HashMix32(uiSeed * 227 + ui);
		iLikelier = (psCommute->bChild || (psCommute->iFar >= SCOOTER_COMMUTE)) ? SCOOTER_LIKELIER : 1;
		if ((int32)(uiChance % 100) >= GetScooterChance(pcHomes->GetArea(ui)->uiKind) * iLikelier)
		{
			continue;
		}
		*puiMay -= AddScooter(psCommute->sHome, iFar, psDwelling->uiHousehold, uiChance) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a city's households do at most, however rich they are.
//
//////////////////////////////////////////////////////////////////////////
size COwnedVehicles::NumMayHaveCars(CHouseholds* pcHouseholds)
{
	size	uiHomes;
	uint16	ui;

	uiHomes = 0;
	for (ui = 0; ui < pcHouseholds->NumDwellings(); ui++)
	{
		uiHomes += (pcHouseholds->GetDwelling(ui)->uiHousehold != BEHAVIOUR_NONE) ? 1 : 0;
	}
	return uiHomes / HOMES_TO_A_CAR;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with the farthest to go choose first, and need somewhere for it at home and at work.  The places at work are kept for them until
// everybody else has theirs: pauiAtWork has them.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddCommuters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, CArrayTemplate<uint16>* pauiAtWork, uint32 uiSeed)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint16		uiAtHome;
	uint16		uiAtWork;
	uint16		ui;
	int32		iFar;

	for (iFar = COMMUTE_FARTHEST; iFar >= COMMUTE_NEAR; iFar -= COMMUTE_BAND)
	{
		for (ui = 0; (ui < pcHouseholds->NumDwellings()) && (mpcDriveWays != NULL); ui++)
		{
			psDwelling = pcHouseholds->GetDwelling(ui);
			if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (FindOf(psDwelling->uiHousehold) != NULL) || ((int32)(HashMix32(uiSeed * 193 + ui) % 100) >= GetCarChance(pcHomes->GetArea(ui)->uiKind) * COMMUTE_LIKELIER))
			{
				continue;
			}
			psCommute = pasCommutes->Get(psDwelling->uiHousehold);
			uiAtHome = (psCommute->iFar >= iFar) ? FindPlace(psCommute->sHome, COMMUTE_PARKS) : (uint16)BEHAVIOUR_NONE;
			uiAtWork = (uiAtHome != BEHAVIOUR_NONE) ? FindPlaceAtWork(uiAtHome, psCommute) : (uint16)BEHAVIOUR_NONE;
			if (uiAtWork != BEHAVIOUR_NONE)
			{
				AddCar(uiAtHome, psDwelling->uiHousehold, psDwelling->uiRung == HOME_RUNGS - 1, HashMix32(uiSeed * 211 + ui));
				Keep(uiAtWork, GetOf(psDwelling->uiHousehold));
				pauiAtWork->Add(&uiAtWork);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they'd leave it by day, or BEHAVIOUR_NONE if there's nowhere or they'd sooner go any other way.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlaceAtWork(uint16 uiAtHome, SCommute* psCommute)
{
	uint16	uiAtWork;

	uiAtWork = FindPlace(psCommute->sWork, COMMUTE_PARKS);
	if ((uiAtWork == BEHAVIOUR_NONE) || (uiAtWork == uiAtHome) || (mpcDriveWays->GetFeet()->GetTrouble(uiAtHome, uiAtWork, psCommute->sHome, psCommute->sWork) >= psCommute->iTicks))
	{
		return BEHAVIOUR_NONE;
	}
	return uiAtWork;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddCar(uint16 uiPlace, uint16 uiHousehold, bool bSaloon, uint32 uiChance)
{
	uint8	uiKind;

	uiKind = bSaloon ? (uint8)VK_Saloon : (uint8)VK_Car;
	Add(uiPlace, uiKind, VO_Household, uiHousehold, PickVehicleColour(uiKind, (int32)(uiChance % (bSaloon ? PARKED_COLOURS : CARS_COLOURS))));
}


//////////////////////////////////////////////////////////////////////////
//
// A car that somebody in a household earns their living with.  Which it is, or BEHAVIOUR_NONE if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::AddTaxi(uint16 uiPlace, uint16 uiHousehold)
{
	return Add(uiPlace, VK_Car, VO_Household, uiHousehold, TAXI_COLOUR) ? (uint16)(masVehicles.NumElements() - 1) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// It has a sign on its roof, and somebody who drives it for a living.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsTaxi(const SOwnedVehicle* psVehicle) { return (psVehicle->uiKind == VK_Car) && (psVehicle->uiColour == TAXI_COLOUR); }


//////////////////////////////////////////////////////////////////////////
//
// Shops' and works' vans and trucks, until they've all of the places that they may.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddWork(CCityHomes* pcHomes, uint32 uiSeed)
{
	const SWorkVehicles*	psHas;
	SHomeArea*				psArea;
	SInt32Vec2				sCell;
	uint32					uiChance;
	size					uiMay;
	size					uiRow;
	uint8					uiKind;
	uint16					ui;
	int32					i;

	uiMay = NumFree() / WORK_PLACES;
	for (uiRow = 0; uiRow < NUM_ROWS(gasWorkVehicles); uiRow++)
	{
		psHas = &gasWorkVehicles[uiRow];
		for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
		{
			psArea = pcHomes->GetArea(ui);
			if (((psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop)) || (psArea->uiKind != psHas->uiHome) || (psArea->uiHome == CITY_NONE) || (psArea->uiSpots == 0))
			{
				continue;
			}
			uiChance = HashMix32(uiSeed * 397 + ui);
			sCell = GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace);
			for (i = (uiChance % 100 < psHas->uiVans) ? 0 : 1; (i <= psHas->uiTrucks) && (uiMay > 0); i++)
			{
				uiKind = (i == 0) ? (uint8)VK_Van : (uint8)VK_Truck;
				uiMay -= Add(FindPlace(sCell, WORK_FAR), uiKind, VO_Work, ui, PickVehicleColour(uiKind, (int32)((uiChance / 128 + i * 31) % PARKED_COLOURS))) ? 1 : 0;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Scooters for some of those who sell something to eat, to take it to whoever wants it.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddCouriers(CCityHomes* pcHomes, uint32 uiSeed)
{
	SHomeArea*	psArea;
	SInt32Vec2	sCell;
	uint32		uiChance;
	size		uiMay;
	uint16		uiPlace;
	uint16		uiCalls;
	uint16		ui;

	uiMay = (NumFree(VK_Scooter) + COURIER_PLACES - 1) / COURIER_PLACES;
	for (ui = (uint16)pcHomes->NumDwellings(); (ui < pcHomes->NumAreas()) && (uiMay > 0); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		uiChance = HashMix32(uiSeed * 431 + ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || ((psArea->uiServices & ((1u << SV_Eating) | (1u << SV_Food) | (1u << SV_Stall))) == 0) || (uiChance % 100 >= COURIER_CHANCE))
		{
			continue;
		}
		sCell = GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace);
		uiPlace = FindPlace(sCell, COURIER_SCOOTER_FAR, VK_Scooter);
		uiCalls = FindPlace(sCell, COURIER_SCOOTER_FAR, PARKING_FOR_CALLS);
		uiPlace = ((uiCalls != BEHAVIOUR_NONE) && ((uiPlace == BEHAVIOUR_NONE) || (GetAway(uiCalls, sCell) < GetAway(uiPlace, sCell)))) ? uiCalls : uiPlace;
		uiMay -= Add(uiPlace, VK_Scooter, VO_Work, ui, PickVehicleColour(VK_Scooter, (int32)((uiChance >> 8) % PARKED_COLOURS))) ? 1 : 0;
	}
}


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
// Whose each place is that's kept for what's for sale.  Those that can't be driven to are left out.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::FindDealers(CCityHomes* pcHomes)
{
	SSalePlace	sSale;
	uint16		ui;

	masSales.ReInit();
	for (ui = 0; (ui < mauiParked.NumElements()) && (mpcDriveWays != NULL); ui++)
	{
		sSale.uiPlace = ui;
		sSale.uiDealer = (IsKeptForSale(GetPlace(ui)->uiKeptFor) && mpcDriveWays->IsReached(ui)) ? FindDealer(pcHomes, ui) : (uint16)BEHAVIOUR_NONE;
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
uint16 COwnedVehicles::FindDealer(CCityHomes* pcHomes, uint16 uiPlace)
{
	SParkingPlace*	psPlace;
	SHomeArea*		psArea;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iBest;

	psPlace = GetPlace(uiPlace);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || (psArea->uiLot == CITY_NONE) || ((psArea->uiServices & ((uint32)1 << SV_Cars)) == 0) ||
			((mpcDriveWays->GetCity()->GetLayout()->GetLots()->Get(psArea->uiLot)->eDealer == DL_Scooters) != IsForScooters(psPlace->uiKeptFor)))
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
size COwnedVehicles::NumSales(void) const { return masSales.NumElements(); }
SSalePlace* COwnedVehicles::GetSale(size ui) { return masSales.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whose place it is to sell from, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::GetDealerAt(uint16 uiPlace)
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
uint16 COwnedVehicles::AddStock(uint16 uiDealer, uint32 uiChance)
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
		if ((psSale->uiDealer == uiDealer) && IsForScooters(GetPlace(psSale->uiPlace)->uiKeptFor))
		{
			iRoom++;
			iHas += (GetParked(psSale->uiPlace) != BEHAVIOUR_NONE) ? 1 : 0;
		}
	}
	if (iHas * 2 >= iRoom)
	{
		return BEHAVIOUR_NONE;
	}
	uiPlaces = 0;
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		uiPlaces += (GetPlace(ui)->uiKeptFor == VK_Scooter) ? 1 : 0;
	}
	uiPlace = (NumFree(VK_Scooter) * STOCK_FREE > uiPlaces) ? FindPlaceToSell(uiDealer, VK_Scooter) : (uint16)BEHAVIOUR_NONE;
	return Add(uiPlace, VK_Scooter, VO_Dealer, uiDealer, PickVehicleColour(VK_Scooter, (int32)(uiChance % PARKED_COLOURS))) ? uiPlace : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a dealer has room for one more of a kind, or BEHAVIOUR_NONE if they've none or don't sell those.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlaceToSell(uint16 uiDealer, uint8 uiKind)
{
	size	ui;

	for (ui = 0; ui < masSales.NumElements(); ui++)
	{
		if ((masSales.Get(ui)->uiDealer == uiDealer) && (GetParked(masSales.Get(ui)->uiPlace) == BEHAVIOUR_NONE) && (IsForScooters(GetPlace(masSales.Get(ui)->uiPlace)->uiKeptFor) == (uiKind == VK_Scooter)))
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
uint16 COwnedVehicles::GetAsked(uint8 uiKind, uint16 uiPlace)
{
	uint16	uiPrice;

	uiPrice = (uint16)((uiKind == VK_Saloon) ? PRICE_OF_SALOON : ((uiKind == VK_Scooter) ? PRICE_OF_SCOOTER : PRICE_OF_CAR));
	return (GetPlace(uiPlace)->uiKeptFor == PARKING_FOR_OLD) ? (uint16)((uint32)uiPrice * PRICE_OLD / 100) : uiPrice;
}


//////////////////////////////////////////////////////////////////////////
//
// About half of the car dealers' places have one in them, and most of a scooter shop's.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddForSale(uint32 uiSeed)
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
		bScooters = IsForScooters(GetPlace(psSale->uiPlace)->uiKeptFor);
		if ((GetParked(psSale->uiPlace) != BEHAVIOUR_NONE) || ((int32)(uiChance % 100) >= (bScooters ? FOR_SALE_SCOOTERS : FOR_SALE_FULL)))
		{
			continue;
		}
		bOld = GetPlace(psSale->uiPlace)->uiKeptFor == PARKING_FOR_OLD;
		uiKind = (uint8)(((int32)((uiChance >> 8) % 100) < (bOld ? FOR_SALE_OLD : FOR_SALE_SALOONS)) ? VK_Saloon : VK_Car);
		uiKind = bScooters ? (uint8)VK_Scooter : uiKind;
		Add(psSale->uiPlace, uiKind, VO_Dealer, psSale->uiDealer, PickVehicleColour(uiKind, (int32)((uiChance >> 16) % ((uiKind != VK_Car) ? PARKED_COLOURS : CARS_COLOURS))));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That which stands with its nose or its tail in a game cell, or NULL.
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
		if (!IsDriven(ui) && (((psPlace->uiX == sCell.x) && (psPlace->uiY == sCell.y)) || ((sTail.x == sCell.x) && (sTail.y == sCell.y))))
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
	static const char*	aszKinds[] = { "a car", "a saloon", "a van", "a truck", "a police car", "a bus", "an ambulance", "a rubbish truck", "an armoured van", "a scooter" };
	static_assert(NUM_ROWS(aszKinds) == VK_TrainFront, "What each kind that goes on the roads is called.");

	pszDest->Append(IsTaxi(psVehicle) ? "a taxi" : aszKinds[psVehicle->uiKind]);
}

