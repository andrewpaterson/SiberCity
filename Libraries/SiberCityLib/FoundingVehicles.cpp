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
#include "ProceduralLib/PersonHouseholds.h"
#include <stdlib.h>
#include "Carriers.h"
#include "CityHomes.h"
#include "City.h"
#include "CityPlaces.h"
#include "DriveWays.h"
#include "OwnedVehicles.h"
#include "FoundingVehicles.h"
#include "ParkingPlaces.h"
#include "ShopTables.h"
#include "TableRows.h"
#include "VehicleColours.h"


#define WORK_FAR			60		//Game cells from a workplace that its vehicles stand, at most.
#define SALOONS_ONE_IN		4		//Of households' cars: the richest have them.
#define BAKKIES_OF_CARS		25		//Of 100 that aren't, of those who fit in one,
#define BAKKIES_OF_VANS		50		//and of 100 shops' vans.
#define KEEPER_FAR			40		//Game cells from one of the city's vehicles to the depot or the station whose it is.
#define STATION_CARS		2		//Of the police's that are driven, at each.
#define WORK_PLACES			5		//One place in so many can be a workplace's vehicle's.
#define COURIER_CHANCE		50		//Of 100 stalls and shops that sell something to eat, how many have a scooter for a courier,
#define COURIER_SCOOTER_FAR	20		//if there's a place for one this near, or they'd be as quick on foot,
#define COURIER_PLACES		5		//as long as they've no more than one in so many of the places for scooters.
#define PLACES_FREE			30		//One in so many is left free for whoever comes.

#define HOMES_TO_A_CAR		4		//At least.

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
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::Init(COwnedVehicles* pcVehicles)
{
	mpcVehicles = pcVehicles;
}


//////////////////////////////////////////////////////////////////////////
//
// The city's own in the places that are kept for them, and then what's needed for work.  None of them has a driver yet.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::MakeWork(CCityHomes* pcHomes, uint32 uiSeed)
{
	mpcVehicles->Clear();
	AddCitys(pcHomes, uiSeed);
	AddWork(pcHomes, uiSeed);
	AddCouriers(pcHomes, uiSeed);
}


//////////////////////////////////////////////////////////////////////////
//
// Rubbish trucks are a depot's, and a few of the police's cars a station's, and their people drive them.  The rest only stand there.  Their
// lamps are out, as they aren't called to anything.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddCitys(CCityHomes* pcHomes, uint32 uiSeed)
{
	uint16	uiOwner;
	uint16	ui;
	uint8	uiKind;

	for (ui = 0; ui < mpcVehicles->NumPlaces(); ui++)
	{
		uiKind = mpcVehicles->GetPlace(ui)->uiKeptFor;
		if ((uiKind == PARKING_FOR_ANY) || IsForScooters(uiKind) || (uiKind == PARKING_FOR_HELP) || (uiKind == PARKING_IN_ROAD) || (uiKind == PARKING_OUTSIDE) || IsKeptForSale(uiKind))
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
		if (HasBeacons(uiKind) && (uiOwner != BEHAVIOUR_NONE) && (mpcVehicles->NumOwnedBy(VO_City, uiOwner) >= STATION_CARS))
		{
			uiOwner = BEHAVIOUR_NONE;
		}
		mpcVehicles->Add(ui, uiKind, VO_City, uiOwner, HasBeacons(uiKind) ? (uint8)BEACON_OUT : PickVehicleColour(uiKind, (int32)(HashMix32(uiSeed * 389 + ui) % 100)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the police's vehicles there that nobody drives is the enforcers' van from now on.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingVehicles::MakeArmoured(CCityHomes* pcHomes, uint16 uiStation)
{
	SInt32Vec2	sStation;
	uint16		uiBest;
	uint16		ui;
	int32		iBest;

	sStation = GetPlaceCell(pcHomes->GetSpot(pcHomes->GetArea(uiStation)->uiFirstSpot)->sPlace);
	uiBest = BEHAVIOUR_NONE;
	iBest = KEEPER_FAR + 1;
	for (ui = 0; ui < mpcVehicles->NumVehicles(); ui++)
	{
		if ((mpcVehicles->Get(ui)->uiKind == VK_Police) && (mpcVehicles->Get(ui)->uiOwner == BEHAVIOUR_NONE) && (mpcVehicles->GetAway(mpcVehicles->Get(ui)->uiPlace, sStation) < iBest) && (mpcVehicles->GetDriveWays() != NULL) && mpcVehicles->GetDriveWays()->IsReached(mpcVehicles->Get(ui)->uiPlace))
		{
			iBest = mpcVehicles->GetAway(mpcVehicles->Get(ui)->uiPlace, sStation);
			uiBest = ui;
		}
	}
	if (uiBest == BEHAVIOUR_NONE)
	{
		return false;
	}
	mpcVehicles->Get(uiBest)->uiKind = VK_ArmouredVan;
	mpcVehicles->Get(uiBest)->uiOwner = uiStation;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest workplace of a kind to where one of the city's stands.  BEHAVIOUR_NONE if it can't be driven out of there, or none's near.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingVehicles::FindKeeper(CCityHomes* pcHomes, uint16 uiPlace, uint8 uiKind)
{
	SParkingPlace*	psPlace;
	SHomeArea*		psArea;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iBest;

	uiBest = BEHAVIOUR_NONE;
	if ((mpcVehicles->GetDriveWays() == NULL) || !mpcVehicles->GetDriveWays()->IsReached(uiPlace))
	{
		return uiBest;
	}
	psPlace = mpcVehicles->GetPlace(uiPlace);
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
void CFoundingVehicles::MakeHouseholds(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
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
	uiMay = mpcVehicles->NumVehicles() + NumMayHaveCars(pcHouseholds);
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
		for (uiOf = 0; (uiOf < auiDwellings.NumElements()) && (mpcVehicles->NumVehicles() < uiMay) && (mpcVehicles->NumFree() * PLACES_FREE > mpcVehicles->NumPlaces()); uiOf++)
		{
			ui = *auiDwellings.Get(uiOf);
			if (mpcVehicles->FindOf(pcHouseholds->GetDwelling(ui)->uiHousehold) == NULL)
			{
				sHome = GetPlaceCell(pcHomes->GetSpot(pcHomes->GetArea(ui)->uiFirstSpot)->sPlace);
				AddCar(mpcVehicles->FindPlace(sHome, gaiCarFar[i]), pcHouseholds, pcHouseholds->GetDwelling(ui)->uiHousehold, uiOf < auiDwellings.NumElements() / SALOONS_ONE_IN, HashMix32(uiSeed * 211 + ui));
			}
		}
	}
	for (uiOf = 0; uiOf < auiAtWork.NumElements(); uiOf++)
	{
		mpcVehicles->Release(*auiAtWork.Get(uiOf));
	}
	AddSecondScooters(pcHouseholds, pasCommutes, uiSeed);
	AddScooters(pcHomes, pcHouseholds, pasCommutes, uiSeed);
	mpcVehicles->GetSales()->AddForSale(uiSeed);
	auiDwellings.Kill();
	auiAtWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// For a few of those who have a car, and for more of them if there's a teenager to go on it, or a small child to go behind.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddSecondScooters(CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint32		uiChance;
	uint16		ui;
	int32		iOf;

	for (ui = 0; ui < pcHouseholds->NumDwellings(); ui++)
	{
		psDwelling = pcHouseholds->GetDwelling(ui);
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (mpcVehicles->GetCarOf(psDwelling->uiHousehold) == BEHAVIOUR_NONE))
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
bool CFoundingVehicles::AddScooter(SInt32Vec2 sHome, int32 iFar, uint16 uiHousehold, uint32 uiChance)
{
	uint16	uiPlace;

	uiPlace = mpcVehicles->FindPlace(sHome, iFar, VK_Scooter);
	if ((uiPlace == BEHAVIOUR_NONE) || ((mpcVehicles->GetDriveWays() != NULL) && !mpcVehicles->GetDriveWays()->GetFeet()->IsWalkShort(uiPlace, sHome)))
	{
		return false;
	}
	return mpcVehicles->Add(uiPlace, VK_Scooter, VO_Household, uiHousehold, PickVehicleColour(VK_Scooter, (int32)((uiChance >> 8) % PARKED_COLOURS)));
}


//////////////////////////////////////////////////////////////////////////
//
// For those who've no car: first those with a small child, then those who go far to work, the farthest before the others, and then anybody, until
// only so many of the places for scooters are free.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddScooters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed)
{
	size	uiMay;
	size	uiRound;
	int32	iLeast;

	uiMay = mpcVehicles->NumFree(VK_Scooter);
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
void CFoundingVehicles::AddScootersFor(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, uint32 uiSeed, int32 iFar, int32 iLeast, size* puiMay)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint32		uiChance;
	uint16		ui;
	int32		iLikelier;

	for (ui = 0; (ui < pcHouseholds->NumDwellings()) && (*puiMay > 0); ui++)
	{
		psDwelling = pcHouseholds->GetDwelling(ui);
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (mpcVehicles->FindOf(psDwelling->uiHousehold) != NULL))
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
size CFoundingVehicles::NumMayHaveCars(CHouseholds* pcHouseholds)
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
void CFoundingVehicles::AddCommuters(CCityHomes* pcHomes, CHouseholds* pcHouseholds, CArrayTemplate<SCommute>* pasCommutes, CArrayTemplate<uint16>* pauiAtWork, uint32 uiSeed)
{
	SDwelling*	psDwelling;
	SCommute*	psCommute;
	uint16		uiAtHome;
	uint16		uiAtWork;
	uint16		ui;
	int32		iFar;

	for (iFar = COMMUTE_FARTHEST; iFar >= COMMUTE_NEAR; iFar -= COMMUTE_BAND)
	{
		for (ui = 0; (ui < pcHouseholds->NumDwellings()) && (mpcVehicles->GetDriveWays() != NULL); ui++)
		{
			psDwelling = pcHouseholds->GetDwelling(ui);
			if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (mpcVehicles->FindOf(psDwelling->uiHousehold) != NULL) || ((int32)(HashMix32(uiSeed * 193 + ui) % 100) >= GetCarChance(pcHomes->GetArea(ui)->uiKind) * COMMUTE_LIKELIER))
			{
				continue;
			}
			psCommute = pasCommutes->Get(psDwelling->uiHousehold);
			uiAtHome = (psCommute->iFar >= iFar) ? mpcVehicles->FindPlace(psCommute->sHome, COMMUTE_PARKS) : (uint16)BEHAVIOUR_NONE;
			uiAtWork = (uiAtHome != BEHAVIOUR_NONE) ? FindPlaceAtWork(uiAtHome, psCommute) : (uint16)BEHAVIOUR_NONE;
			if (uiAtWork != BEHAVIOUR_NONE)
			{
				AddCar(uiAtHome, pcHouseholds, psDwelling->uiHousehold, psDwelling->uiRung == HOME_RUNGS - 1, HashMix32(uiSeed * 211 + ui));
				mpcVehicles->Keep(uiAtWork, mpcVehicles->GetOf(psDwelling->uiHousehold));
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
uint16 CFoundingVehicles::FindPlaceAtWork(uint16 uiAtHome, SCommute* psCommute)
{
	uint16	uiAtWork;

	uiAtWork = mpcVehicles->FindPlace(psCommute->sWork, COMMUTE_PARKS);
	if ((uiAtWork == BEHAVIOUR_NONE) || (uiAtWork == uiAtHome) || (mpcVehicles->GetDriveWays()->GetFeet()->GetTrouble(uiAtHome, uiAtWork, psCommute->sHome, psCommute->sWork) >= DRIVE_LIKED(psCommute->iTicks)))
	{
		return BEHAVIOUR_NONE;
	}
	return uiAtWork;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who don't need more than its two seats have a bakkie.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddCar(uint16 uiPlace, CHouseholds* pcHouseholds, uint16 uiHousehold, bool bSaloon, uint32 uiChance)
{
	uint8	uiKind;

	uiKind = bSaloon ? (uint8)VK_Saloon : (uint8)VK_Car;
	uiKind = (!bSaloon && (pcHouseholds->Get(uiHousehold)->uiPeople <= GetVehicleSeats(VK_Bakkie)) && ((uiChance >> 16) % 100 < BAKKIES_OF_CARS)) ? (uint8)VK_Bakkie : uiKind;
	mpcVehicles->Add(uiPlace, uiKind, VO_Household, uiHousehold, PickVehicleColour(uiKind, (int32)(uiChance % ((uiKind != VK_Car) ? PARKED_COLOURS : CARS_COLOURS))));
}


//////////////////////////////////////////////////////////////////////////
//
// A car that somebody in a household earns their living with.  Which it is, or BEHAVIOUR_NONE if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingVehicles::AddTaxi(uint16 uiPlace, uint16 uiHousehold)
{
	return mpcVehicles->Add(uiPlace, VK_Car, VO_Household, uiHousehold, TAXI_COLOUR) ? (uint16)(mpcVehicles->NumVehicles() - 1) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Shops' and works' vans and trucks, until they've all of the places that they may.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddWork(CCityHomes* pcHomes, uint32 uiSeed)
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

	uiMay = mpcVehicles->NumFree() / WORK_PLACES;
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
				uiKind = ((uiKind == VK_Van) && (psHas->uiHome == HK_Shop) && ((uiChance >> 16) % 100 < BAKKIES_OF_VANS)) ? (uint8)VK_Bakkie : uiKind;
				uiMay -= mpcVehicles->Add(mpcVehicles->FindPlace(sCell, WORK_FAR), uiKind, VO_Work, ui, PickVehicleColour(uiKind, (int32)((uiChance / 128 + i * 31) % PARKED_COLOURS))) ? 1 : 0;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Scooters for some of those who sell something to eat, to take it to whoever wants it.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingVehicles::AddCouriers(CCityHomes* pcHomes, uint32 uiSeed)
{
	SHomeArea*	psArea;
	SInt32Vec2	sCell;
	uint32		uiChance;
	size		uiMay;
	uint16		uiPlace;
	uint16		uiCalls;
	uint16		ui;

	uiMay = (mpcVehicles->NumFree(VK_Scooter) + COURIER_PLACES - 1) / COURIER_PLACES;
	for (ui = (uint16)pcHomes->NumDwellings(); (ui < pcHomes->NumAreas()) && (uiMay > 0); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		uiChance = HashMix32(uiSeed * 431 + ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || ((psArea->uiServices & ((1u << SV_Eating) | (1u << SV_Food) | (1u << SV_Stall))) == 0) || (uiChance % 100 >= COURIER_CHANCE))
		{
			continue;
		}
		sCell = GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace);
		uiPlace = mpcVehicles->FindPlace(sCell, COURIER_SCOOTER_FAR, VK_Scooter);
		uiCalls = mpcVehicles->FindPlace(sCell, COURIER_SCOOTER_FAR, PARKING_FOR_CALLS);
		uiPlace = ((uiCalls != BEHAVIOUR_NONE) && ((uiPlace == BEHAVIOUR_NONE) || (mpcVehicles->GetAway(uiCalls, sCell) < mpcVehicles->GetAway(uiPlace, sCell)))) ? uiCalls : uiPlace;
		uiMay -= mpcVehicles->Add(uiPlace, VK_Scooter, VO_Work, ui, PickVehicleColour(VK_Scooter, (int32)((uiChance >> 8) % PARKED_COLOURS))) ? 1 : 0;
	}
}

