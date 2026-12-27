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
#include "CityHomes.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "CityTraffic.h"
#include "HomeTables.h"
#include "OwnedVehicles.h"
#include "Props.h"
#include "VehicleColours.h"


#define CAR_FAR				110		//Game cells from their home that somebody's car stands, at most.
#define CAR_WRONG_KIND		30		//How much farther off one is that isn't the kind they'd have,
#define WORK_HAS_ONE		12		//and a workplace for each vehicle that it has,
#define WORK_NOT_FOR_TRUCK	25		//and a shop or an office for a truck.
#define WORK_FULL			200		//As many as one workplace has.
#define SALOON_RUNG			3		//Those on this rung of the ladder of homes or higher would have a saloon.

#define CAR_IN_STUDIO		72		//Of 100 households in each kind of home, how many have a car.
#define CAR_IN_FLAT			88
#define CAR_IN_HOUSE		97
#define CAR_IN_BED			27


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Init(void) { masVehicles.Init(); }
void COwnedVehicles::Kill(void) { masVehicles.Kill(); }
bool COwnedVehicles::Write(CFileWriter* pcFile) { return masVehicles.Write(pcFile); }
bool COwnedVehicles::Read(CFileReader* pcFile) { return masVehicles.Read(pcFile); }
size COwnedVehicles::NumVehicles(void) const { return masVehicles.NumElements(); }
SOwnedVehicle* COwnedVehicles::Get(size uiVehicle) { return masVehicles.Get(uiVehicle); }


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
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTailCell(const SOwnedVehicle* psVehicle)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(GetOppositeSide((ECitySide)psVehicle->uiFacing));
	return SInt32Vec2(psVehicle->uiX + sStep.x, psVehicle->uiY + sStep.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's yet, but for those that are the city's.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::Find(CCityMaker* pcCity)
{
	int32	x;
	int32	y;

	masVehicles.ReInit();
	for (y = 0; y < pcCity->mcGrid.GetDepth(); y++)
	{
		for (x = 0; x < pcCity->mcGrid.GetWidth(); x++)
		{
			AddParked(pcCity, x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::AddParked(CCityMaker* pcCity, int32 x, int32 y)
{
	SOwnedVehicle	sVehicle;
	SCityProp*		psProp;
	size			uiProps;
	uint16			uiProp;

	for (uiProps = pcCity->mcGrid.GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		uiProp = psProp->uiProp;
		if (!IsVehicle(uiProp) || IsTail(uiProp))
		{
			continue;
		}
		memset(&sVehicle, 0, sizeof(SOwnedVehicle));
		sVehicle.uiX = (uint16)x;
		sVehicle.uiY = (uint16)y;
		sVehicle.uiLevel = psProp->uiLevel;
		sVehicle.uiFacing = (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT);
		sVehicle.uiKind = GetVehicleKind(uiProp);
		sVehicle.uiColour = GetVehicleColour(uiProp);
		sVehicle.uiOwnerKind = IsOwnVehicle(uiProp) ? (uint8)VO_City : (uint8)VO_Household;
		sVehicle.uiOwner = BEHAVIOUR_NONE;
		masVehicles.Add(&sVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those with a home to themselves have the first pick of what's parked near it, the richest first.  What's left of the cars, and every
// van and truck, is somebody's for their work.
//
//////////////////////////////////////////////////////////////////////////
void COwnedVehicles::ShareOut(CCityHomes* pcHomes, CHouseholds* pcHouseholds, uint32 uiSeed)
{
	CArrayTemplate<uint8>	auiHas;
	SHomeArea*				psArea;
	SOwnedVehicle*			psVehicle;
	SDwelling*				psDwelling;
	size					uiVehicle;
	int32					iRung;
	uint16					ui;

	for (iRung = HOME_RUNGS - 1; iRung >= 0; iRung--)
	{
		for (ui = 0; ui < pcHouseholds->NumDwellings(); ui++)
		{
			psDwelling = pcHouseholds->GetDwelling(ui);
			psArea = pcHomes->GetArea(ui);
			if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) || (psDwelling->uiRung != iRung) || ((int32)(HashMix32(uiSeed * 193 + ui) % 100) >= GetCarChance(psArea->uiKind)))
			{
				continue;
			}
			uiVehicle = FindForHousehold(GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace), iRung >= SALOON_RUNG);
			if (uiVehicle < masVehicles.NumElements())
			{
				masVehicles.Get(uiVehicle)->uiOwner = psDwelling->uiHousehold;
			}
		}
	}

	auiHas.Init();
	auiHas.AddNum(pcHomes->NumAreas());
	auiHas.Zero();
	for (uiVehicle = 0; uiVehicle < masVehicles.NumElements(); uiVehicle++)
	{
		psVehicle = masVehicles.Get(uiVehicle);
		if ((psVehicle->uiOwnerKind == VO_Household) && (psVehicle->uiOwner == BEHAVIOUR_NONE))
		{
			ui = FindWorkplace(pcHomes, &auiHas, psVehicle);
			psVehicle->uiOwnerKind = (uint8)((ui != BEHAVIOUR_NONE) ? VO_Work : VO_City);
			psVehicle->uiOwner = ui;
			if (ui != BEHAVIOUR_NONE)
			{
				(*auiHas.Get(ui))++;
			}
		}
	}
	auiHas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest car that's nobody's, or NumVehicles if there's none near.
//
//////////////////////////////////////////////////////////////////////////
size COwnedVehicles::FindForHousehold(SInt32Vec2 sHome, bool bSaloon)
{
	SOwnedVehicle*	psVehicle;
	size			uiBest;
	size			ui;
	int32			iBest;
	int32			iFar;

	uiBest = masVehicles.NumElements();
	iBest = INT32_MAX;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (((psVehicle->uiKind != VK_Car) && (psVehicle->uiKind != VK_Saloon)) || (psVehicle->uiOwner != BEHAVIOUR_NONE))
		{
			continue;
		}
		iFar = abs(psVehicle->uiX - sHome.x) + abs(psVehicle->uiY - sHome.y);
		if (iFar > CAR_FAR)
		{
			continue;
		}
		iFar += ((psVehicle->uiKind == VK_Saloon) != bSaloon) ? CAR_WRONG_KIND : 0;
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
// The nearest that hasn't several already, or BEHAVIOUR_NONE in a city with no work.  Not a stall in the street.
//
//////////////////////////////////////////////////////////////////////////
uint16 COwnedVehicles::FindWorkplace(CCityHomes* pcHomes, CArrayTemplate<uint8>* pauiHas, const SOwnedVehicle* psVehicle)
{
	SHomeArea*	psArea;
	SInt32Vec2	sCell;
	uint16		uiBest;
	uint16		ui;
	int32		iBest;
	int32		iFar;

	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		if (((psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop)) || (psArea->uiHome == CITY_NONE) || (psArea->uiSpots == 0) || (*pauiHas->Get(ui) >= WORK_FULL))
		{
			continue;
		}
		sCell = GetPlaceCell(pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace);
		iFar = abs(psVehicle->uiX - sCell.x) + abs(psVehicle->uiY - sCell.y) + *pauiHas->Get(ui) * WORK_HAS_ONE;
		iFar += ((psVehicle->uiKind == VK_Truck) && (psArea->uiKind < HK_Factory)) ? WORK_NOT_FOR_TRUCK : 0;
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
	SOwnedVehicle*	psVehicle;
	SInt32Vec2		sTail;
	size			ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		sTail = GetTailCell(psVehicle);
		if (((psVehicle->uiX == sCell.x) && (psVehicle->uiY == sCell.y)) || ((sTail.x == sCell.x) && (sTail.y == sCell.y)))
		{
			return psVehicle;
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

