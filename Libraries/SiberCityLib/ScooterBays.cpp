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
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "PropBoxes.h"
#include "ServiceParking.h"
#include "StreetFittings.h"


#define BAY_MAIN_CHANCE		20		//Of 100 places along a main street's kerb that one could begin at, how many do,
#define BAY_STREET_CHANCE	25		//and along a street's, where they're only between the places for cars.
#define BAY_MAIN_ROOM		4		//Scooters in one, at most.
#define BAY_STREET_ROOM		3
#define BAY_APART			10		//Game cells along a main street from one to the next: room for an ambulance to stop in the road between.


//////////////////////////////////////////////////////////////////////////
//
// Room for a few scooters on the pavement, one behind the other along its kerb.  They're all along the main streets, where nobody parks in the
// road, and on the others wherever no car stands before them.  Nothing else has been put on the pavements yet but what's always there.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutScooterBays(CArrayTemplate<SParkingPlace>* pasBays)
{
	SStreetFeatures	sFeatures;
	ECitySide		eKerb;
	int32			iRoom;
	int32			iSide;
	int32			x;
	int32			y;
	bool			bMain;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if ((mpcLayout->GetGround(x, y) != CG_Pavement) || IsInBay(x, y))
			{
				continue;
			}
			mpcStreets->GetFeatures(x, y, &sFeatures);
			for (iSide = 0; (iSide < CS_Max) && (sFeatures.uiKerbs != (1 << iSide)); iSide++)
			{
			}
			if (iSide == CS_Max)
			{
				continue;
			}
			eKerb = (ECitySide)iSide;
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
				PutScooterBay(x, y, eKerb, iRoom, pasBays);
			}
		}
	}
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

	sAlong = GetSideStep(!IsAlongX(eKerb) ? CS_East : CS_South);
	for (i = 1; (i < BAY_APART) && !IsInBay(x - i * sAlong.x, y - i * sAlong.y); i++)
	{
	}
	return i < BAY_APART;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether so many have room from there on, and whoever goes by them does too.  There's a game cell free at each end, for them to come up over
// the kerb and to go down it, and nothing in the road before any of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsRoomForBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sAlong;
	SInt32Vec2		sCell;
	SInt32Vec2		sRoad;
	SInt32Vec2		sBack;
	int32			i;

	sAlong = GetSideStep(!IsAlongX(eKerb) ? CS_East : CS_South);
	for (i = -1; i <= iRoom; i++)
	{
		sCell.Init(x + i * sAlong.x, y + i * sAlong.y);
		sRoad = GetBeside(sCell.x, sCell.y, eKerb);
		sBack = GetBeside(sCell.x, sCell.y, GetOppositeSide(eKerb));
		if (!IsFree(sCell.x, sCell.y) || !IsEmpty(sRoad.x, sRoad.y) || (mpcGrid->GetGroundHeight(sCell.x, sCell.y) != mpcGrid->GetGroundHeight(x, y)))
		{
			return false;
		}
		mpcStreets->GetFeatures(sCell.x, sCell.y, &sFeatures);
		if ((sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0))
		{
			return false;
		}
		//Nobody comes out of a door or looks into a shop's window with one right before them.
		if ((mpcLayout->GetGround(sBack.x, sBack.y) == CG_Lot) && !IsPlainWall(sBack.x, sBack.y, eKerb))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Traffic keeps to the left, so they point the way that has the kerb on their right.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutScooterBay(int32 x, int32 y, ECitySide eKerb, int32 iRoom, CArrayTemplate<SParkingPlace>* pasBays)
{
	SParkingPlace	sPlace;
	SInt32Vec2		sAlong;
	int32			i;

	sAlong = GetSideStep(!IsAlongX(eKerb) ? CS_East : CS_South);
	for (i = 0; i < iRoom; i++)
	{
		sPlace.uiX = (uint16)(x + i * sAlong.x);
		sPlace.uiY = (uint16)(y + i * sAlong.y);
		sPlace.uiLevel = mpcGrid->GetGroundLevel(sPlace.uiX, sPlace.uiY);
		sPlace.uiFacing = GetSideBefore(eKerb);
		sPlace.iAside = (int8)(((eKerb == CS_South) || (eKerb == CS_East)) ? PATTERN_SIZE / 2 - SCOOTER_BAY_DEEP / 2 : SCOOTER_BAY_DEEP / 2 - PATTERN_SIZE / 2);
		sPlace.uiKeptFor = VK_Scooter;
		pasBays->Add(&sPlace);
		*mauiBays.Get(mpcLayout->GetCellIndex(sPlace.uiX, sPlace.uiY)) = 1;
	}
}


bool CStreetFittings::IsInBay(int32 x, int32 y) { return mpcLayout->IsInside(x, y) && (*mauiBays.Get(mpcLayout->GetCellIndex(x, y)) != 0); }
