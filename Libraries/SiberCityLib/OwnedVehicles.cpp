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
#include "CityPlaces.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "HomeTables.h"
#include "OwnedVehicles.h"
#include "ParkingPlaces.h"
#include "TableRows.h"
#include "VehicleColours.h"


#define CAR_FAR				180		//Game cells from their home that somebody's car stands, at most,
#define WORK_FAR			160		//and from a workplace that its vehicles do.
#define SALOONS_ONE_IN		4		//Of households' cars: the richest have them.
#define TAXIS_ONE_IN		25		//Of the rest.
#define WORK_PLACES			5		//One place in so many can be a workplace's vehicle's.
#define PLACES_FREE			12		//One in so many is left free for whoever comes.
#define PARKED_COLOURS		100
#define CARS_COLOURS		75		//Of 100: the chances that a car's colour is picked from, as its last is a taxi's.

#define CAR_IN_BED			5		//Of 100 households in each kind of home, how many have a car.
#define CAR_IN_STUDIO		80
#define CAR_IN_FLAT			92
#define CAR_IN_HOUSE		97


//What a kind of workplace has: so many of 100 have a van, and how many trucks.
struct SWorkVehicles
{
	uint8	uiHome;			//EHomeKind.
	uint8	uiVans;
	uint8	uiTrucks;
};


//Those that need them most are first, as they've the first choice of places.
static const SWorkVehicles	gasWorkVehicles[] =
{
	{HK_Warehouse,	100,	2},
	{HK_Depot,		100,	1},
	{HK_Factory,	100,	1},
	{HK_Shop,		45,		0},
	{HK_Workshop,	60,		0},
	{HK_Station,	100,	0},
	{HK_Exchange,	50,		0},
	{HK_Agency,		25,		0},
	{HK_Firm,		25,		0},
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Kill(void)
{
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
SOwnedVehicle* COwnedVehicles::Get(size uiVehicle) { return masVehicles.Get(uiVehicle); }
SParkingPlace* COwnedVehicles::GetPlace(size uiPlace) { return mpcGrid->GetParking()->Get(uiPlace); }
SInt32Vec3 COwnedVehicles::GetMiddle(const SOwnedVehicle* psVehicle) { return GetParkedMiddle(mpcGrid, GetPlace(psVehicle->uiPlace)); }
uint8 COwnedVehicles::GetFacing(const SOwnedVehicle* psVehicle) { return GetPlace(psVehicle->uiPlace)->uiFacing; }


//////////////////////////////////////////////////////////////////////////
//
// Which city's places they stand in: that of whoever there are, if they've been read.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::SetGrid(CCityGrid* pcGrid)
{
	size	ui;

	mpcGrid = pcGrid;
	mauiParked.ReInit();
	mauiParked.AddNum(pcGrid->GetParking()->NumElements());
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		*mauiParked.Get(ui) = BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		*mauiParked.Get(masVehicles.Get(ui)->uiPlace) = (uint16)ui;
	}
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
// The city's own in the places that are kept for them, then what's needed for work, and a car for most who can pay for one, as long as
// there are places.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Make(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CDriveWays* pcDriveWays, uint32 uiSeed)
{
	masVehicles.ReInit();
	mpcDriveWays = pcDriveWays;
	SetGrid(mpcGrid);
	AddCitys(uiSeed);
	AddWork(pcHomes, uiSeed);
	AddHouseholds(pcHomes, pcHouseholds, uiSeed);
	mpcDriveWays = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::Add(uint16 uiPlace, uint8 uiKind, EVehicleOwner eOwner, uint16 uiOwner, uint8 uiColour)
{
	SOwnedVehicle	sVehicle;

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
	*mauiParked.Get(uiPlace) = (uint16)masVehicles.NumElements();
	masVehicles.Add(&sVehicle);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing in a place that's kept for nobody, and it can be driven to.
//
//////////////////////////////////////////////////////////////////////////
bool COwnedVehicles::IsFree(uint16 uiPlace)
{
	return (*mauiParked.Get(uiPlace) == BEHAVIOUR_NONE) && (GetPlace(uiPlace)->uiKeptFor == PARKING_FOR_ANY) && ((mpcDriveWays == NULL) || mpcDriveWays->IsReached(uiPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// How many places that anybody's may stand in have nothing in them.
//
//////////////////////////////////////////////////////////////////////////
size COwnedVehicles::NumFree(void)
{
	size	uiFree;
	uint16	ui;

	uiFree = 0;
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		uiFree += IsFree(ui) ? 1 : 0;
	}
	return uiFree;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest free one that's kept for nobody, or BEHAVIOUR_NONE if there's none within iFar game cells.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindPlace(SInt32Vec2 sNear, int32 iFar)
{
	SParkingPlace*	psPlace;
	uint16			uiBest;
	uint16			ui;
	int32			iAway;

	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		psPlace = GetPlace(ui);
		iAway = abs(psPlace->uiX - sNear.x) + abs(psPlace->uiY - sNear.y);
		if ((iAway <= iFar) && IsFree(ui))
		{
			iFar = iAway - 1;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// With their lamps out, as they aren't called to anything.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddCitys(uint32 uiSeed)
{
	uint8	uiKind;
	uint16	ui;

	for (ui = 0; ui < mauiParked.NumElements(); ui++)
	{
		uiKind = GetPlace(ui)->uiKeptFor;
		if (uiKind != PARKING_FOR_ANY)
		{
			Add(ui, uiKind, VO_City, BEHAVIOUR_NONE, HasBeacons(uiKind) ? (uint8)BEACON_OUT : PickVehicleColour(uiKind, (int32)(HashMix32(uiSeed * 389 + ui) % 100)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The richest choose first where it stands, and the first of them have saloons.  Some of the rest are taxis, which is how they pay for it.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, uint32 uiSeed)
{
	CArrayTemplate<uint16>	auiDwellings;
	SDwelling*				psDwelling;
	SInt32Vec2				sHome;
	uint32					uiChance;
	uint16					ui;
	size					uiFree;
	size					uiOf;
	int32					iRung;
	bool					bSaloon;

	auiDwellings.Init();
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
	uiFree = NumFree();
	for (uiOf = 0; (uiOf < auiDwellings.NumElements()) && (uiFree * PLACES_FREE > mauiParked.NumElements()); uiOf++)
	{
		ui = *auiDwellings.Get(uiOf);
		uiChance = HashMix32(uiSeed * 211 + ui);
		bSaloon = uiOf < auiDwellings.NumElements() / SALOONS_ONE_IN;
		sHome = GetPlaceCell(pcHomes->GetSpot(pcHomes->GetArea(ui)->uiFirstSpot)->sPlace);
		uiFree -= Add(FindPlace(sHome, CAR_FAR), bSaloon ? (uint8)VK_Saloon : (uint8)VK_Car, VO_Household, pcHouseholds->GetDwelling(ui)->uiHousehold,
			(!bSaloon && (uiChance / 128 % TAXIS_ONE_IN == 0)) ? (uint8)TAXI_COLOUR : PickVehicleColour(bSaloon ? (uint8)VK_Saloon : (uint8)VK_Car, (int32)(uiChance % (bSaloon ? PARKED_COLOURS : CARS_COLOURS)))) ? 1 : 0;
	}
	auiDwellings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Firms', shops' and works' vans and trucks, until they've all of the places that they may.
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
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That with its nose or its tail in a game cell, or NULL.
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
		if (((psPlace->uiX == sCell.x) && (psPlace->uiY == sCell.y)) || ((sTail.x == sCell.x) && (sTail.y == sCell.y)))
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
SOwnedVehicle* COwnedVehicles::FindOf(uint16 uiHousehold)
{
	size	ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		if ((masVehicles.Get(ui)->uiOwnerKind == VO_Household) && (masVehicles.Get(ui)->uiOwner == uiHousehold))
		{
			return masVehicles.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// "a car", "a taxi".
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Describe(CChars* pszDest, const SOwnedVehicle* psVehicle)
{
	static const char*	aszKinds[] = { "a car", "a saloon", "a van", "a truck", "a police car", "a bus", "an ambulance", "a rubbish truck" };

	pszDest->Append(((psVehicle->uiKind == VK_Car) && (psVehicle->uiColour == TAXI_COLOUR)) ? "a taxi" : aszKinds[psVehicle->uiKind]);
}

