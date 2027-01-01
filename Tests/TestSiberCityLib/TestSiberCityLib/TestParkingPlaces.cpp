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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/Props.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Every place is where its nose and its tail are held in the ground, never to be seen, and there's nothing of a vehicle anywhere else but on a
// car dealer's plinths, where it is seen.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlacesHeld(CCity* pcCity)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	SParkingPlace*					psPlace;
	SCityProp*						psProp;
	SRoomCell*						psCell;
	SInt32Vec2						sTail;
	SInt32Vec3						sMiddle;
	size							uiProps;
	size							ui;
	int32							iHalves;
	int32							iSeen;
	int32							iShown;
	int32							iHalvesHeld;
	int32							iWrong;
	int32							x;
	int32							y;

	iHalves = 0;
	iSeen = 0;
	iShown = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (!IsVehicle(psProp->uiProp))
				{
					continue;
				}
				psCell = pcCity->GetRooms()->GetCell(x, y, 0);
				if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE) && (pcCity->GetRooms()->GetRoom(psCell->uiRoom)->uiKind == RK_Showroom))
				{
					iShown += ((psProp->uiState & PROP_GONE) == 0) ? 1 : 0;
					continue;
				}
				iHalves++;
				iSeen += ((psProp->uiState & PROP_GONE) == 0) ? 1 : 0;
			}
		}
	}
	pasPlaces = pcCity->GetGrid()->GetParking();
	iHalvesHeld = 0;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		iHalvesHeld += (IsPlaceInRoad(pcCity, (uint16)ui) || IsPlaceOutside(pcCity, (uint16)ui) || IsInScooterBay(pcCity->GetLayout(), pasPlaces->Get(ui))) ? 0 : ((pasPlaces->Get(ui)->uiKeptFor == VK_Scooter) ? 1 : 2);		//Two for scooters are held by one of any other, but on a pavement.
	}
	AssertInt(iHalvesHeld, iHalves);
	AssertInt(0, iSeen);
	AssertInt(0, iShown & 1);
	iWrong = 0;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		if (IsPlaceInRoad(pcCity, (uint16)ui) || IsPlaceOutside(pcCity, (uint16)ui) || IsInScooterBay(pcCity->GetLayout(), psPlace))
		{
			continue;
		}
		sTail = GetTailCell(psPlace);
		sMiddle = GetParkedMiddle(pcCity->GetGrid(), psPlace);
		iWrong += pcCity->GetGrid()->HasSolid(psPlace->uiX * PATTERN_SIZE + PATTERN_SIZE / 2, psPlace->uiY * PATTERN_SIZE + PATTERN_SIZE / 2, sMiddle.z / WALK_UNITS + 2, 2) ? 0 : 1;
		iWrong += pcCity->GetGrid()->HasSolid(sTail.x * PATTERN_SIZE + PATTERN_SIZE / 2, sTail.y * PATTERN_SIZE + PATTERN_SIZE / 2, sMiddle.z / WALK_UNITS + 2, 2) ? 0 : 1;
		iWrong += (abs(sMiddle.x - (psPlace->uiX * TRAFFIC_CELL + TRAFFIC_CELL / 2)) + abs(sMiddle.y - (psPlace->uiY * TRAFFIC_CELL + TRAFFIC_CELL / 2)) <= TRAFFIC_CELL) ? 0 : 1;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Between two that stand side by side in a car park there are at least 90 cm, and between most of them just that.
//
//////////////////////////////////////////////////////////////////////////
static void TestBaysApart(CCity* pcCity)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	SLayoutLot*						psLot;
	SInt32Vec3						sMiddle;
	SInt32Vec3						sOther;
	size							ui;
	size							uiOther;
	int32							iBays;
	int32							iWide;
	int32							iNear;
	int32							iWrong;
	int32							iAcross;
	int32							iAlong;

	pasPlaces = pcCity->GetGrid()->GetParking();
	iWide = gasVehicleKinds[VK_Car].iWide * WALK_UNITS;
	iBays = 0;
	iNear = 0;
	iWrong = 0;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLotAt(pasPlaces->Get(ui)->uiX, pasPlaces->Get(ui)->uiY);
		if ((psLot == NULL) || (psLot->eUse != LU_CarPark))
		{
			continue;
		}
		iBays++;
		sMiddle = GetParkedMiddle(pcCity->GetGrid(), pasPlaces->Get(ui));
		for (uiOther = ui + 1; uiOther < pasPlaces->NumElements(); uiOther++)
		{
			sOther = GetParkedMiddle(pcCity->GetGrid(), pasPlaces->Get(uiOther));
			iAcross = IsAlongX(pasPlaces->Get(ui)->uiFacing) ? abs(sMiddle.y - sOther.y) : abs(sMiddle.x - sOther.x);
			iAlong = IsAlongX(pasPlaces->Get(ui)->uiFacing) ? abs(sMiddle.x - sOther.x) : abs(sMiddle.y - sOther.y);
			if ((iAlong == 0) && (iAcross < 2 * iWide))
			{
				iNear += (iAcross == iWide + PARKING_BAY_ASIDE * WALK_UNITS) ? 1 : 0;
				iWrong += (iAcross < iWide + PARKING_BAY_ASIDE * WALK_UNITS) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iBays > 150);
	AssertTrue(iNear > iBays / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// There's room to walk between the backs of two that stand back to back, wherever that's off the road.
//
//////////////////////////////////////////////////////////////////////////
static void TestBacksApart(CCity* pcCity)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	SParkingPlace*					psPlace;
	SParkingPlace*					psOther;
	SInt32Vec3						sMiddle;
	SInt32Vec3						sOther;
	size							ui;
	size							uiOther;
	int32							iBacks;
	int32							iWrong;
	int32							iAcross;
	int32							iAlong;

	pasPlaces = pcCity->GetGrid()->GetParking();
	iBacks = 0;
	iWrong = 0;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		if (pcCity->GetLayout()->GetLotAt(psPlace->uiX, psPlace->uiY) == NULL)
		{
			continue;
		}
		sMiddle = GetParkedMiddle(pcCity->GetGrid(), psPlace);
		for (uiOther = ui + 1; uiOther < pasPlaces->NumElements(); uiOther++)
		{
			psOther = pasPlaces->Get(uiOther);
			if ((psOther->uiFacing != GetOppositeSide(psPlace->uiFacing)) || (pcCity->GetLayout()->GetLotAt(psOther->uiX, psOther->uiY) == NULL))
			{
				continue;
			}
			sOther = GetParkedMiddle(pcCity->GetGrid(), psOther);
			iAcross = IsAlongX(psPlace->uiFacing) ? abs(sMiddle.y - sOther.y) : abs(sMiddle.x - sOther.x);
			iAlong = IsAlongX(psPlace->uiFacing) ? sMiddle.x - sOther.x : sMiddle.y - sOther.y;
			iAlong = ((psPlace->uiFacing == CS_East) || (psPlace->uiFacing == CS_South)) ? iAlong : -iAlong;		//How far this one's in front of the other.
			if ((iAcross < gasVehicleKinds[VK_Car].iWide * WALK_UNITS) && (iAlong > 0) && (iAlong <= 4 * TRAFFIC_CELL))
			{
				iBacks++;
				iWrong += (iAlong < 3 * TRAFFIC_CELL) ? 1 : 0;		//A car is two game cells long.
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iBacks > 40);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestParkingPlaces(void)
{
	CCity		cCity;

	BeginTests();

	cCity.Init();
	MakeCity(&cCity, 3, 256, 256);
	TestPlacesHeld(&cCity);
	TestBaysApart(&cCity);
	TestBacksApart(&cCity);
	cCity.Kill();

	TestStatistics();
}

