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


#define SERVICE_MOST	5		//At one building.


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
// With room to walk between any two of them, and not in anybody's way to a door.
//
//////////////////////////////////////////////////////////////////////////
size CServiceParking::ParkIn(size uiLot, uint8 uiKind)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sBehind;
	size		uiParked;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	sBehind = GetSideStep(GetOppositeSide(psLot->eFront));
	uiParked = 0;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); (x < psLot->cRect.GetRight()) && (uiParked < SERVICE_MOST); x++)
		{
			if (IsClear(x, y, uiLot, GetVehicleProp(uiKind, 0), psLot->eFront) && IsClear(x + sBehind.x, y + sBehind.y, uiLot, GetOtherHalf(GetVehicleProp(uiKind, 0)), GetOppositeSide(psLot->eFront)) &&
				(mpcGrid->GetGroundHeight(x, y) == mpcGrid->GetGroundHeight(x + sBehind.x, y + sBehind.y)) && (mpcGrid->GetGroundLevel(x, y) == mpcGrid->GetGroundLevel(x + sBehind.x, y + sBehind.y)) &&
				!IsBesideAnother(x, y) && !IsBesideAnother(x + sBehind.x, y + sBehind.y))
			{
				Park(SInt32Vec2(x, y), GetVehicleProp(uiKind, 0), psLot->eFront);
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
	SCityProp*	psProp;

	return mpcLayout->IsInside(x, y) && (mpcLayout->GetCell(x, y)->uiLot == uiLot) && !mpcBuildings->IsBuilt(x, y, 0) && (mpcGrid->GetProps(x, y, &psProp) == 0) &&
		!mpcBuildings->IsWay(x, y) && !mpcBuildings->IsBeforeDoor(x, y) && mcPlacer.CanPut(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, uiProp, uiTurn);
}

