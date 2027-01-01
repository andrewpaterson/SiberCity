/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CitySides.h"
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "Props.h"
#include "CityUnits.h"


//////////////////////////////////////////////////////////////////////////
//
// The one behind a place's own, with a vehicle's tail in it.  A scooter's no longer than its own.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTailCell(const SParkingPlace* psPlace) { return IsForScooters(psPlace->uiKeptFor) ? SInt32Vec2(psPlace->uiX, psPlace->uiY) : GetBeside(psPlace->uiX, psPlace->uiY, GetOppositeSide(psPlace->uiFacing)); }


//////////////////////////////////////////////////////////////////////////
//
// Where the middle of whatever stands there is, in WALK_UNITS and at the height of its wheels.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetParkedMiddle(CCityGrid* pcGrid, const SParkingPlace* psPlace)
{
	SInt32Vec2	sTail;
	int32		iAside;

	sTail = GetTailCell(psPlace);
	iAside = psPlace->iAside * WALK_UNITS;
	return SInt32Vec3((psPlace->uiX + sTail.x + 1) * TRAFFIC_CELL / 2 + (IsAlongX(psPlace->uiFacing) ? 0 : iAside), (psPlace->uiY + sTail.y + 1) * TRAFFIC_CELL / 2 + (IsAlongX(psPlace->uiFacing) ? iAside : 0),
		(pcGrid->GetBase(psPlace->uiX, psPlace->uiY) + psPlace->uiLevel * PATTERN_SIZE + PROP_FOOT) * WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a car park's bay is along from its game cell, 0 anywhere else.
//
//////////////////////////////////////////////////////////////////////////
static int8 GetAside(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;
	int32		iAlong;
	int32		iBack;

	psLot = pcLayout->GetLotAt(x, y);
	if ((psLot == NULL) || (psLot->eUse != LU_CarPark))
	{
		return 0;
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return (int8)(((iAlong - CAR_PARK_LANE) % PARKING_BAY_CELLS == 1) ? PARKING_BAY_ASIDE : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's in a game cell is on a car dealer's plinth, and stays there.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnPlinth(CCityGrid* pcGrid, int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if ((psProp->uiProp >= PR_CarPlinth) && (psProp->uiProp < PR_SalesDesk))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's on a pavement, by the kerb that's to its right.
//
//////////////////////////////////////////////////////////////////////////
bool IsInScooterBay(CCityLayout* pcLayout, const SParkingPlace* psPlace) { return IsForScooters(psPlace->uiKeptFor) && (pcLayout->GetGround(psPlace->uiX, psPlace->uiY) == CG_Pavement); }


//////////////////////////////////////////////////////////////////////////
//
// Whether only what a dealer sells stands there, and whether only scooters do.
//
//////////////////////////////////////////////////////////////////////////
bool IsKeptForSale(uint8 uiKeptFor) { return (uiKeptFor == PARKING_FOR_SALE) || (uiKeptFor == PARKING_FOR_OLD) || (uiKeptFor == PARKING_FOR_SCOOTERS); }
bool IsForScooters(uint8 uiKeptFor) { return (uiKeptFor == VK_Scooter) || (uiKeptFor == PARKING_FOR_SCOOTERS) || (uiKeptFor == PARKING_FOR_CALLS); }


//////////////////////////////////////////////////////////////////////////
//
// For anybody, or for what's for sale in the car park that a dealer has.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetParkingFor(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = pcLayout->GetLotAt(x, y);
	if ((psLot == NULL) || (psLot->eDealer == DL_None))
	{
		return PARKING_FOR_ANY;
	}
	return (uint8)((psLot->eDealer == DL_Cheap) ? PARKING_FOR_OLD : PARKING_FOR_SALE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell of a road is beside its pavement, on that side.
//
//////////////////////////////////////////////////////////////////////////
static bool IsByPavement(CCityLayout* pcLayout, SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(sCell.x, sCell.y, eSide);
	return pcLayout->IsInside(sCell.x, sCell.y) && pcLayout->IsInside(sBeside.x, sBeside.y) && (pcLayout->GetGround(sCell.x, sCell.y) <= CG_Street) && (pcLayout->GetGround(sBeside.x, sBeside.y) == CG_Pavement);
}


//////////////////////////////////////////////////////////////////////////
//
// Where an ambulance may stop in the road, all along every one, with the pavement to its left.  Which of them are any use is known once
// there are lanes.
//
//////////////////////////////////////////////////////////////////////////
static void AddPlacesInRoads(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	SParkingPlace	sPlace;
	ECitySide		eLeft;
	int32			x;
	int32			y;
	int32			iSide;

	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sPlace.uiX = (uint16)x;
				sPlace.uiY = (uint16)y;
				sPlace.uiLevel = 0;
				sPlace.uiFacing = (uint8)iSide;
				sPlace.iAside = 0;
				sPlace.uiKeptFor = PARKING_IN_ROAD;
				eLeft = GetSideBefore(iSide);
				if (((IsAlongX(iSide) ? x : y) % IN_ROAD_EVERY == 0) && IsByPavement(pcLayout, SInt32Vec2(x, y), eLeft) && IsByPavement(pcLayout, GetTailCell(&sPlace), eLeft))
				{
					pcGrid->GetParking()->Add(&sPlace);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the cars of those who live elsewhere are while they aren't here: where the roads go out of the city, pointing that way.  The more places there are to
// park the more of them there are, and they're shared out among the roads, the wide ones first and last.
//
//////////////////////////////////////////////////////////////////////////
static void AddPlacesOutside(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	CArrayTemplate<SParkingPlace>	asEnds;
	SParkingPlace					sPlace;
	size							uiPlaces;
	size							ui;
	int32							iSide;
	int32							iMost;
	int32							iWide;
	int32							i;

	asEnds.Init();
	memset(&sPlace, 0, sizeof(SParkingPlace));
	sPlace.uiKeptFor = PARKING_OUTSIDE;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sPlace.uiFacing = (uint8)iSide;
		iMost = IsAlongX(iSide) ? pcGrid->GetDepth() : pcGrid->GetWidth();
		iWide = 0;
		for (i = 0; i < iMost; i++)
		{
			sPlace.uiX = (uint16)(IsAlongX(iSide) ? ((GetSideStep((ECitySide)iSide).x > 0) ? pcGrid->GetWidth() - 1 : 0) : i);
			sPlace.uiY = (uint16)(IsAlongX(iSide) ? i : ((GetSideStep((ECitySide)iSide).y > 0) ? pcGrid->GetDepth() - 1 : 0));
			iWide = (pcLayout->GetGround(sPlace.uiX, sPlace.uiY) <= CG_Street) ? iWide + 1 : 0;
			if (iWide % OUTSIDE_WIDE == OUTSIDE_WIDE / 2)
			{
				asEnds.Add(&sPlace);
			}
		}
	}

	uiPlaces = 0;
	for (ui = 0; ui < pcGrid->GetParking()->NumElements(); ui++)
	{
		uiPlaces += (pcGrid->GetParking()->Get(ui)->uiKeptFor == PARKING_FOR_ANY) ? 1 : 0;
	}
	for (ui = 0; (ui < uiPlaces / OUTSIDE_EVERY) && !asEnds.IsEmpty(); ui++)
	{
		pcGrid->GetParking()->Add(asEnds.Get(ui % asEnds.NumElements()));
	}
	asEnds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size NumPlacesOutside(CCityGrid* pcGrid)
{
	size	uiNum;
	size	ui;

	uiNum = 0;
	for (ui = 0; ui < pcGrid->GetParking()->NumElements(); ui++)
	{
		uiNum += (pcGrid->GetParking()->Get(ui)->uiKeptFor == PARKING_OUTSIDE) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// While the city's made a vehicle stands in every place, for what's put there afterwards to keep off it.  This is once it's all made:
// they're gone for good, and what's kept is where they were.  Those that are the city's own say that only its own go there, a car
// dealer's that only what's for sale does, and some that only whoever's called to help does.  Where
// one's held for scooters there's room for two of them, and pasBays has those on the pavements.  Those outside come after them, and then those in the roads.
//
//////////////////////////////////////////////////////////////////////////
void FindParkingPlaces(CCityLayout* pcLayout, CCityGrid* pcGrid, CArrayTemplate<SParkingPlace>* pasBays)
{
	SParkingPlace	sPlace;
	SInt32Vec2		sBehind;
	SCityProp*		psProp;
	size			uiProps;
	size			ui;
	int32			x;
	int32			y;

	pcGrid->GetParking()->ReInit();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (!IsVehicle(psProp->uiProp) || IsOnPlinth(pcGrid, x, y))
				{
					continue;
				}
				psProp->uiState |= PROP_GONE;
				if (!IsTail(psProp->uiProp))
				{
					sPlace.uiX = (uint16)x;
					sPlace.uiY = (uint16)y;
					sPlace.uiLevel = psProp->uiLevel;
					sPlace.uiFacing = GetPropTurn(psProp);
					sPlace.iAside = GetAside(pcLayout, x, y);
					sPlace.uiKeptFor = IsOwnVehicle(psProp->uiProp) ? GetVehicleKind(psProp->uiProp) : GetParkingFor(pcLayout, x, y);
					sPlace.uiKeptFor = ((psProp->uiState & PROP_KEPT) != 0) ? (uint8)PARKING_FOR_HELP : sPlace.uiKeptFor;
					sPlace.uiKeptFor = ((psProp->uiState & PROP_SCOOTERS) != 0) ? (uint8)VK_Scooter : sPlace.uiKeptFor;
					sBehind = GetBeside(x, y, GetOppositeSide(sPlace.uiFacing));
					pcGrid->GetParking()->Add(&sPlace);
					if (sPlace.uiKeptFor == VK_Scooter)
					{
						sPlace.uiX = (uint16)sBehind.x;
						sPlace.uiY = (uint16)sBehind.y;
						pcGrid->GetParking()->Add(&sPlace);
					}
				}
			}
		}
	}
	for (ui = 0; ui < pasBays->NumElements(); ui++)
	{
		pcGrid->GetParking()->Add(pasBays->Get(ui));
	}
	AddPlacesOutside(pcLayout, pcGrid);
	AddPlacesInRoads(pcLayout, pcGrid);
}

