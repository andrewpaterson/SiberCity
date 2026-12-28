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
#include "CityTraffic.h"
#include "ServiceParking.h"
#include "StreetBuilder.h"


#define SERVICE_MOST	5		//At one building.
#define SERVICE_HIGH	4		//Fine cells over the ground that have to be clear for one.


//////////////////////////////////////////////////////////////////////////
//
// What of the city's own is kept at what a lot's for, or VK_Max.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetServiceVehicle(ELotUse eUse)
{
	switch (eUse)
	{
	case LU_Police:		return VK_Police;
	case LU_Clinic:		return VK_Ambulance;
	case LU_Warehouse:	return VK_RubbishTruck;
	default:			return VK_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lot that a game cell's in, or that it's right in front of on the pavement.  NULL if there's none, or it isn't where the city keeps its
// own.
//
//////////////////////////////////////////////////////////////////////////
static SLayoutLot* FindServiceLot(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	int32		iSide;
	int32		i;

	psLot = pcLayout->GetLotAt(x, y);
	if (psLot != NULL)
	{
		return (GetServiceVehicle(psLot->eUse) != VK_Max) ? psLot : NULL;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (i = 0; (i < PAVEMENT_MOST) && (pcLayout->GetGround(x + i * sStep.x, y + i * sStep.y) == CG_Pavement); i++)
		{
		}
		psLot = pcLayout->GetLotAt(x + i * sStep.x, y + i * sStep.y);
		if ((i > 0) && (psLot != NULL) && (psLot->eFront == GetOppositeSide((ECitySide)iSide)) && (GetServiceVehicle(psLot->eUse) != VK_Max))
		{
			return psLot;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the city's own comes over it, in the lot or on the pavement, on its way out by the front.
//
//////////////////////////////////////////////////////////////////////////
bool IsBeforeServiceVehicle(CCityLayout* pcLayout, CCityGrid* pcGrid, int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	int32		iAlong;
	int32		iBack;

	psLot = FindServiceLot(pcLayout, x, y);
	if (psLot == NULL)
	{
		return false;
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	for (iBack++; iBack < GetLotDepth(psLot); iBack++)
	{
		sCell = GetLotPlace(psLot, iAlong, iBack);
		if (pcGrid->GetProps(sCell.x, sCell.y, &psProp) > 0)
		{
			return IsOwnVehicle(psProp->uiProp) && !IsTail(psProp->uiProp);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CServiceParking::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CServiceParking::Kill(void)
{
	mcPlacer.Kill();
	mpcRooms = NULL;
	mpcGrid = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns how many.
//
//////////////////////////////////////////////////////////////////////////
size CServiceParking::ParkAll(void)
{
	size	uiLot;
	size	uiParked;
	uint8	uiKind;

	uiParked = 0;
	for (uiLot = 0; uiLot < mpcLayout->GetLots()->NumElements(); uiLot++)
	{
		uiKind = GetKind(uiLot);
		uiParked += (uiKind != VK_Max) ? ParkIn(uiLot, uiKind) : 0;
	}
	return uiParked;
}


//////////////////////////////////////////////////////////////////////////
//
// Only a warehouse that's a depot has any.
//
//////////////////////////////////////////////////////////////////////////
uint8 CServiceParking::GetKind(size uiLot)
{
	uint8	uiKind;

	uiKind = GetServiceVehicle(mpcLayout->GetLots()->Get(uiLot)->eUse);
	return ((uiKind == VK_RubbishTruck) && !HasDepot(uiLot)) ? (uint8)VK_Max : uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CServiceParking::HasDepot(size uiLot)
{
	SCityRoom*	psRoom;
	size		ui;

	for (ui = 0; ui < mpcRooms->NumRooms(); ui++)
	{
		psRoom = mpcRooms->GetRoom(ui);
		if ((psRoom->uiLot == uiLot) && (psRoom->uiKind == RK_Garage))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle's in any of the four game cells round this one.
//
//////////////////////////////////////////////////////////////////////////
bool CServiceParking::IsBesideAnother(int32 x, int32 y)
{
	SCityProp*	psProp;
	SInt32Vec2	sStep;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (mpcLayout->IsInside(x + sStep.x, y + sStep.y) && (mpcGrid->GetProps(x + sStep.x, y + sStep.y, &psProp) > 0) && IsVehicle(psProp->uiProp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing in front of it as far as a street, nor parked there or right beside that.
//
//////////////////////////////////////////////////////////////////////////
bool CServiceParking::IsWayOut(SInt32Vec2 sNose, ECitySide eFront)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;
	int32		iX;
	int32		iY;

	sStep = GetSideStep(eFront);
	sCell = sNose + sStep;
	while (mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) >= CG_Pavement))
	{
		iX = sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2;
		iY = sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2;
		if (mpcGrid->HasProps(sCell.x, sCell.y) || mpcGrid->HasSolid(iX, iY, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT + 1, SERVICE_HIGH))
		{
			return false;
		}
		sCell += sStep;
	}
	return mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Street) && !mpcGrid->HasProps(sCell.x, sCell.y) &&
		!mpcGrid->HasProps(sCell.x + sStep.y, sCell.y + sStep.x) && !mpcGrid->HasProps(sCell.x - sStep.y, sCell.y - sStep.x);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing that's solid stands on the pavement in front of it, whatever's between them.
//
//////////////////////////////////////////////////////////////////////////
bool CServiceParking::IsPavementClear(SInt32Vec2 sNose, ECitySide eFront)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;

	sStep = GetSideStep(eFront);
	for (sCell = sNose + sStep; mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) >= CG_Pavement); sCell += sStep)
	{
		if ((mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement) &&
			mpcGrid->HasSolid(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT + 1, SERVICE_HIGH))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// From the front backwards, and first those that come straight out from there on to the road, with room to walk between any two of them,
// and not in anybody's way to a door.
//
//////////////////////////////////////////////////////////////////////////
size CServiceParking::ParkIn(size uiLot, uint8 uiKind)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sNose;
	SInt32Vec2	sTail;
	uint16		uiNose;
	size		uiParked;
	int32		iAlong;
	int32		iBack;
	int32		i;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	uiNose = GetVehicleProp(uiKind, 0);
	uiParked = 0;
	for (i = 0; i < 2 * (GetLotDepth(psLot) - 1); i++)
	{
		iBack = i % (GetLotDepth(psLot) - 1);
		for (iAlong = 0; (iAlong < GetLotLength(psLot)) && (uiParked < SERVICE_MOST); iAlong++)
		{
			sNose = GetLotPlace(psLot, iAlong, iBack);
			sTail = GetLotPlace(psLot, iAlong, iBack + 1);
			if (IsClear(sNose.x, sNose.y, uiLot, uiNose, psLot->eFront) && IsClear(sTail.x, sTail.y, uiLot, GetOtherHalf(uiNose), GetOppositeSide(psLot->eFront)) && mpcGrid->IsSameGround(sNose.x, sNose.y, sTail.x, sTail.y) &&
				!IsBesideAnother(sNose.x, sNose.y) && !IsBesideAnother(sTail.x, sTail.y) && ((i != iBack) ? IsPavementClear(sNose, psLot->eFront) : IsWayOut(sNose, psLot->eFront)))
			{
				Park(sNose, uiNose, psLot->eFront);
				uiParked++;
			}
		}
	}
	return uiParked;
}


//////////////////////////////////////////////////////////////////////////
//
// Its nose in a game cell, pointing to that side, and its tail in the one behind.  A lot's ground is higher than a road,
// where CCityGrid::PutVehicle has one stand.
//
//////////////////////////////////////////////////////////////////////////
void CServiceParking::Park(SInt32Vec2 sNose, uint16 uiNose, ECitySide eSide)
{
	SInt32Vec2	sTail;
	ECitySide	eBack;

	eBack = GetOppositeSide(eSide);
	sTail = GetSideStep(eBack);
	sTail.Init(sNose.x + sTail.x, sNose.y + sTail.y);
	mcPlacer.Put(sNose.x, sNose.y, mpcGrid->GetGroundHeight(sNose.x, sNose.y) + PROP_FOOT, uiNose, (uint8)eSide);
	mpcGrid->LinkProp(sNose.x, sNose.y, eBack);
	mcPlacer.Put(sTail.x, sTail.y, mpcGrid->GetGroundHeight(sTail.x, sTail.y) + PROP_FOOT, GetOtherHalf(uiNose), (uint8)eBack);
	mpcGrid->LinkProp(sTail.x, sTail.y, eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Open ground of the lot's with nothing on it and room for that half of a vehicle, that nobody goes in or out by.
//
//////////////////////////////////////////////////////////////////////////
bool CServiceParking::IsClear(int32 x, int32 y, size uiLot, uint16 uiProp, uint8 uiTurn)
{
	return mpcLayout->IsInside(x, y) && (mpcLayout->GetCell(x, y)->uiLot == uiLot) && !mpcBuildings->IsBuilt(x, y, 0) && !mpcGrid->HasProps(x, y) &&
		!mpcBuildings->IsWay(x, y) && !mpcBuildings->IsBeforeDoor(x, y) && mcPlacer.CanPut(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, uiProp, uiTurn);
}

