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
#include "CityChance.h"
#include "CityPlaces.h"
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "PropBoxes.h"
#include "ServiceParking.h"
#include "StreetFittings.h"


#define BAY_MAIN_CHANCE		30		//Of 100 places along a main street's kerb that one could begin at, how many do,
#define BAY_STREET_CHANCE	35		//and along a street's, where they're only between the places for cars.
#define BAY_MAIN_ROOM		4		//Scooters in one, at most.
#define BAY_STREET_ROOM		3
#define SHOP_PLACES			8		//What a scooter shop has for sale, at most,
#define SHOP_BAY_ROOM		4		//with so many together if there's room,
#define SHOP_BAY_LEAST		2		//or fewer, but never one by itself,
#define SHOP_BAY_FAR		24		//and no more game cells than this from the middle of its front.
#define SCHOOL_BAY_FAR		24		//The same of where whoever brings a child to school stops, with
#define SCHOOL_BAY_ROOM		4		//room for so many at most,
#define FRONT_BAY_FAR		12		//and of where whoever comes to a shop or a stack of them does.
#define FRONT_BAY_ROOM		3
#define DOOR_BAY_FAR		20		//The same before flats, for whoever brings something to the door.
#define DOOR_BAY_ROOM		1
#define BAY_APART			10		//Game cells along a main street from one to the next: room for an ambulance to stop in the road between.


//////////////////////////////////////////////////////////////////////////
//
// Room for a few scooters on the pavement along its kerb, two abreast where it's wide, with a gap from each to the one behind it.  They're all along the main streets, where nobody parks in the
// road, and on the others wherever no car stands before them, but schools, shops and flats have some by them first.  Nothing else has been put on the pavements yet but what's always there.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutScooterBays(CArrayTemplate<SParkingPlace>* pasBays)
{
	ECitySide		eKerb;
	int32			iRoom;
	int32			x;
	int32			y;
	bool			bMain;

	PutShopBays(pasBays);
	PutBaysTo(LU_School, SCHOOL_BAY_ROOM, SCHOOL_BAY_FAR, pasBays);
	PutBaysTo(LU_Shops, FRONT_BAY_ROOM, FRONT_BAY_FAR, pasBays);
	PutBaysTo(LU_Apartments, DOOR_BAY_ROOM, DOOR_BAY_FAR, pasBays);
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if ((mpcLayout->GetGround(x, y) != CG_Pavement) || IsInBay(x, y))
			{
				continue;
			}
			eKerb = GetOnlyKerb(x, y);
			if (eKerb == CS_Max)
			{
				continue;
			}
			bMain = mpcLayout->GetGround(x + GetSideStep(eKerb).x, y + GetSideStep(eKerb).y) == CG_Arterial;
			if ((GetChance(x, y, CH_ScooterBay) >= (bMain ? BAY_MAIN_CHANCE : BAY_STREET_CHANCE)) || (bMain && IsByBay(x, y, eKerb)))
			{
				continue;
			}
			for (iRoom = bMain ? BAY_MAIN_ROOM : BAY_STREET_ROOM; (iRoom > 0) && !IsRoomForBay(x, y, eKerb, iRoom); iRoom--)
			{
			}
			if (iRoom > 0)
			{
				PutScooterBay(x, y, eKerb, iRoom, VK_Scooter, pasBays);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which side of a pavement's game cell is its kerb.  CS_Max if none is, or more than one.
//
//////////////////////////////////////////////////////////////////////////
ECitySide CStreetFittings::GetOnlyKerb(int32 x, int32 y)
{
	SStreetFeatures	sFeatures;
	int32			iSide;

	mpcStreets->GetFeatures(x, y, &sFeatures);
	for (iSide = 0; (iSide < CS_Max) && (sFeatures.uiKerbs != (1 << iSide)); iSide++)
	{
	}
	return (ECitySide)iSide;
}


//////////////////////////////////////////////////////////////////////////
//
// What a scooter shop sells stands near it, before anybody else has the room there.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutShopBays(CArrayTemplate<SParkingPlace>* pasBays)
{
	SLayoutLot*	psLot;
	size		ui;
	int32		iRoom;
	int32		iLeft;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if (psLot->eDealer != DL_Scooters)
		{
			continue;
		}
		iLeft = SHOP_PLACES;
		for (iRoom = SHOP_BAY_ROOM; iRoom >= SHOP_BAY_LEAST; iRoom--)
		{
			while ((iLeft >= iRoom) && PutBayBefore(psLot, iRoom, SHOP_BAY_FAR, PARKING_FOR_SCOOTERS, pasBays))
			{
				iLeft -= iRoom;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Room for up to so many near each lot that's used for something, to come to it by scooter.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutBaysTo(ELotUse eUse, int32 iMost, int32 iFar, CArrayTemplate<SParkingPlace>* pasBays)
{
	SLayoutLot*	psLot;
	size		ui;
	int32		iRoom;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if (psLot->eUse != eUse)
		{
			continue;
		}
		for (iRoom = iMost; (iRoom > 0) && !PutBayBefore(psLot, iRoom, iFar, PARKING_FOR_CALLS, pasBays); iRoom--)
		{
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the nearest stretch of kerb to the middle of its front that has room for so many, and is no farther from that than iMostFar.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::PutBayBefore(SLayoutLot* psLot, int32 iRoom, int32 iMostFar, uint8 uiKeptFor, CArrayTemplate<SParkingPlace>* pasBays)
{
	SInt32Vec2	sFront;
	SInt32Vec2	sBest;
	ECitySide	eKerb;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	sFront = GetLotPlace(psLot, GetLotLength(psLot) / 2, 0);
	sBest = sFront;
	iBest = iMostFar + 1;
	for (y = sFront.y - iMostFar; y <= sFront.y + iMostFar; y++)
	{
		for (x = sFront.x - iMostFar; x <= sFront.x + iMostFar; x++)
		{
			iFar = GetCellsApart(SInt32Vec2(x, y), sFront);
			if ((iFar >= iBest) || !mpcLayout->IsInside(x, y) || (mpcLayout->GetGround(x, y) != CG_Pavement))
			{
				continue;
			}
			eKerb = GetOnlyKerb(x, y);
			if ((eKerb == psLot->eFront) && IsRoomForBay(x, y, eKerb, iRoom))
			{
				iBest = iFar;
				sBest.Init(x, y);
			}
		}
	}
	if (iBest > iMostFar)
	{
		return false;
	}
	PutScooterBay(sBest.x, sBest.y, psLot->eFront, iRoom, uiKeptFor, pasBays);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another's a little before it along the same kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsByBay(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sAlong;
	int32		i;

	sAlong = GetSideAlong(eKerb);
	for (i = 1; (i < BAY_APART) && !IsInBay(x - i * sAlong.x, y - i * sAlong.y); i++)
	{
	}
	return i < BAY_APART;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether so many have room from there on, and whoever goes by them does too.  There's a game cell free at each end and between each and the next,
// for them to come up over the kerb and to go down it, and nothing in the road before any of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsRoomForBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sAlong;
	SInt32Vec2		sCell;
	SInt32Vec2		sRoad;
	SInt32Vec2		sBack;
	int32			iLong;
	int32			i;

	sAlong = GetSideAlong(eKerb);
	iLong = GetBayLong(iRoom, HasTwoAbreast(x, y, eKerb, iRoom));
	for (i = -1; i <= iLong; i++)
	{
		sCell.Init(x + i * sAlong.x, y + i * sAlong.y);
		sRoad = GetBeside(sCell.x, sCell.y, eKerb);
		sBack = GetBeside(sCell.x, sCell.y, GetOppositeSide(eKerb));
		if (!IsFree(sCell.x, sCell.y) || IsInBay(sCell.x, sCell.y) || !IsEmpty(sRoad.x, sRoad.y) || (mpcGrid->GetGroundHeight(sCell.x, sCell.y) != mpcGrid->GetGroundHeight(x, y)))
		{
			return false;
		}
		mpcStreets->GetFeatures(sCell.x, sCell.y, &sFeatures);
		if ((sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0))
		{
			return false;
		}
		//Nobody comes out of a door or looks into a shop's window with one right before them, but for the window of a shop that sells them.
		if ((mpcLayout->GetGround(sBack.x, sBack.y) == CG_Lot) && !IsPlainWall(sBack.x, sBack.y, eKerb) && !IsScooterWindow(sBack.x, sBack.y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells so many take along the kerb, with one between each and the next.
//
//////////////////////////////////////////////////////////////////////////
int32 CStreetFittings::GetBayLong(int32 iRoom, bool bAbreast) { return (bAbreast ? (iRoom + 1) / 2 : iRoom) * 2 - 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for a second beside each, a game cell farther from the kerb, and for whoever goes by them past that.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::HasTwoAbreast(int32 x, int32 y, ECitySide eKerb, int32 iRoom)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sAlong;
	SInt32Vec2		sBack;
	SInt32Vec2		sPast;
	int32			i;

	sAlong = GetSideAlong(eKerb);
	for (i = -1; (iRoom > 1) && (i <= GetBayLong(iRoom, true)); i++)
	{
		sBack = GetBeside(x + i * sAlong.x, y + i * sAlong.y, GetOppositeSide(eKerb));
		sPast = GetBeside(sBack.x, sBack.y, GetOppositeSide(eKerb));
		if (!IsFree(sBack.x, sBack.y) || IsInBay(sBack.x, sBack.y) || !mpcLayout->IsInside(sPast.x, sPast.y) || (mpcLayout->GetGround(sBack.x, sBack.y) != CG_Pavement) ||
			(mpcLayout->GetGround(sPast.x, sPast.y) != CG_Pavement) || (mpcGrid->GetGroundHeight(sBack.x, sBack.y) != mpcGrid->GetGroundHeight(x, y)))
		{
			return false;
		}
		mpcStreets->GetFeatures(sBack.x, sBack.y, &sFeatures);
		if (sFeatures.uiKerbs != 0)
		{
			return false;
		}
	}
	return iRoom > 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scooter shop has a window there, and not its door.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsScooterWindow(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	int32		iAlong;
	int32		iBack;

	psLot = mpcLayout->GetLotAt(x, y);
	if ((psLot->eDealer != DL_Scooters) || !mpcPlan->IsBuilt(x, y, 0))
	{
		return false;
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return !IsDoorAlong(mpcPlan->GetUnit(x, y), iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// Traffic keeps to the left, so they point the way that has the kerb on their right.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutScooterBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom, uint8 uiKeptFor, CArrayTemplate<SParkingPlace>* pasBays)
{
	SParkingPlace	sPlace;
	SInt32Vec2		sAlong;
	SInt32Vec2		sCell;
	bool			bAbreast;
	int32			iRow;
	int32			i;

	sAlong = GetSideAlong(eKerb);
	bAbreast = HasTwoAbreast(x, y, eKerb, iRoom);
	for (i = 0; i < GetBayLong(iRoom, bAbreast); i++)
	{
		sCell.Init(x + i * sAlong.x, y + i * sAlong.y);
		*mauiBays.Get(mpcLayout->GetCellIndex(sCell.x, sCell.y)) = 1;
		if (bAbreast)
		{
			sCell = GetBeside(sCell.x, sCell.y, GetOppositeSide(eKerb));
			*mauiBays.Get(mpcLayout->GetCellIndex(sCell.x, sCell.y)) = 1;
		}
	}
	for (i = 0; i < iRoom; i++)
	{
		iRow = (bAbreast ? i / 2 : i) * 2;
		sCell.Init(x + iRow * sAlong.x, y + iRow * sAlong.y);
		if (bAbreast && (i % 2 != 0))
		{
			sCell = GetBeside(sCell.x, sCell.y, GetOppositeSide(eKerb));
		}
		sPlace.uiX = (uint16)sCell.x;
		sPlace.uiY = (uint16)sCell.y;
		sPlace.uiLevel = mpcGrid->GetGroundLevel(sPlace.uiX, sPlace.uiY);
		sPlace.uiFacing = GetSideBefore(eKerb);
		sPlace.iAside = (int8)(IsSeenSide(eKerb) ? PATTERN_SIZE / 2 - SCOOTER_BAY_DEEP / 2 : SCOOTER_BAY_DEEP / 2 - PATTERN_SIZE / 2);
		sPlace.uiKeptFor = uiKeptFor;
		pasBays->Add(&sPlace);
	}
}


bool CStreetFittings::IsInBay(int32 x, int32 y) { return mpcLayout->IsInside(x, y) && (*mauiBays.Get(mpcLayout->GetCellIndex(x, y)) != 0); }
