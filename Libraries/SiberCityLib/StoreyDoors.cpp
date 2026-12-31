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
#include "BaseLib/IntegerHelper.h"
#include "CityChance.h"
#include "TableRows.h"
#include "RoomPlanner.h"
#include "StoreyDoors.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
	muiCutOff = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many rooms of all the lots planned can't be got to.
//
//////////////////////////////////////////////////////////////////////////
size CStoreyDoors::NumCutOff(void) const { return muiCutOff; }


//////////////////////////////////////////////////////////////////////////
//
// Wherever one room ends and another starts.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::WriteWalls(void)
{
	static const ECitySide	aeSides[] = {CS_North, CS_West};
	SRoomCell*				psCell;
	SInt32Vec2				sStep;
	uint16					uiHere;
	uint16					uiThere;
	int32					i;
	int32					x;
	int32					y;

	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			uiHere = mpcStorey->Get(x, y);
			for (i = 0; (i < 2) && (uiHere != PC_Outside); i++)
			{
				sStep = GetSideStep(aeSides[i]);
				uiThere = mpcStorey->Get(x + sStep.x, y + sStep.y);
				if ((uiThere != PC_Outside) && (uiThere != uiHere) && ((uiThere >= PC_Room) || (uiHere >= PC_Room)))
				{
					psCell = mpcStorey->GetRoomCell(x, y);
					psCell->uiWalls |= 1 << aeSides[i];
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A home at a time, and what's everybody's a room at a time.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::PutAll(void)
{
	size	uiFirst;
	size	uiEnd;

	for (uiFirst = 0; uiFirst < mpcStorey->GetRooms()->NumElements(); uiFirst = uiEnd)
	{
		uiEnd = uiFirst + 1;
		while ((uiEnd < mpcStorey->GetRooms()->NumElements()) && (mpcStorey->GetRooms()->Get(uiFirst)->uiHome != CITY_NONE) && (mpcStorey->GetRooms()->Get(uiEnd)->uiHome == mpcStorey->GetRooms()->Get(uiFirst)->uiHome))
		{
			uiEnd++;
		}
		if ((!mpcStorey->GetRooms()->Get(uiFirst)->bReached || (uiEnd > uiFirst + 1)) && !ReachRooms(uiFirst, uiEnd))
		{
			muiCutOff++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Doors for some rooms, so that all of them can be got to from the way: one
// from that, but in a house, a firm or a shop with its own building as many
// as are beside it, and then from room to room, through a bedroom only if there's nothing else.  False if any
// can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::ReachRooms(size uiFirst, size uiEnd)
{
	size	ui;

	if (!ReachFromWay(uiFirst, uiEnd) && !mpcStorey->IsHouse() && !mpcStorey->IsShops())
	{
		ReachFromRoof(uiFirst, uiEnd);
	}
	while (ReachFromRooms(uiFirst, uiEnd))
	{
	}
	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		if (!mpcStorey->GetRooms()->Get(ui)->bReached && (mpcStorey->CountCells((uint16)(PC_Room + ui)) > 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if none of them's beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::ReachFromWay(size uiFirst, size uiEnd)
{
	SPlanRoom*	psRoom;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		uiBest;
	size		ui;
	bool		bWay;

	bWay = false;
	do
	{
		//The last door found is always the best room's, as only a better one's is looked for.
		uiBest = SIZE_MAX;
		for (ui = uiFirst; ui < uiEnd; ui++)
		{
			psRoom = mpcStorey->GetRooms()->Get(ui);
			if (!psRoom->bReached && ((uiBest == SIZE_MAX) || (gasRoomKinds[psRoom->uiKind].uiDoorway < gasRoomKinds[mpcStorey->GetRooms()->Get(uiBest)->uiKind].uiDoorway)) && Find(PC_Way, (uint16)(PC_Room + ui), &sPlace, &eSide))
			{
				uiBest = ui;
			}
		}
		if (uiBest == SIZE_MAX)
		{
			return bWay;
		}
		Put(sPlace, eSide, true);
		mpcStorey->GetRooms()->Get(uiBest)->bReached = true;
		bWay = true;
	}
	while (mpcStorey->IsHouse() || mpcStorey->IsOffices() || (mpcStorey->GetPlan() == SP_Shop));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of them that has a roof beside it.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::ReachFromRoof(size uiFirst, size uiEnd)
{
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		ui;

	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		if (FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			PutRoofDoor(sPlace, eSide);
			mpcStorey->GetRooms()->Get(ui)->bReached = true;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One more, from the best to go through of those that have been got to.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::ReachFromRooms(size uiFirst, size uiEnd)
{
	SPlanRoom*	psBest;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		uiFrom;
	size		ui;
	int32		iBest;
	int32		iCost;

	iBest = INT32_MAX;
	psBest = NULL;
	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		for (uiFrom = uiFirst; (uiFrom < uiEnd) && !mpcStorey->GetRooms()->Get(ui)->bReached; uiFrom++)
		{
			iCost = gasRoomKinds[mpcStorey->GetRooms()->Get(uiFrom)->uiKind].uiDoorway;
			if (mpcStorey->GetRooms()->Get(uiFrom)->bReached && (iCost < iBest) && Find((uint16)(PC_Room + uiFrom), (uint16)(PC_Room + ui), &sPlace, &eSide))
			{
				iBest = iCost;
				psBest = mpcStorey->GetRooms()->Get(ui);
			}
		}
	}
	if (psBest == NULL)
	{
		return false;
	}
	Put(sPlace, eSide, mpcStorey->IsOffices() || mpcStorey->IsShops() || (psBest->uiKind == RK_Bathroom) || (psBest->uiKind == RK_Bedroom));
	psBest->bReached = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A place where two rooms, or a room and the way, are side by side: one of
// them by chance.  False if they aren't.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::Find(uint16 uiFrom, uint16 uiTo, SInt32Vec2* psPlace, ECitySide* peSide) { return FindSide(uiFrom, uiTo, false, psPlace, peSide); }


//////////////////////////////////////////////////////////////////////////
//
// A place where a room, or the way, has a roof or open ground outside it,
// on a side that's seen if there's any.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::FindRoofDoor(uint16 uiCell, SInt32Vec2* psPlace, ECitySide* peSide) { return FindSide(uiCell, PC_Outside, true, psPlace, peSide); }


//////////////////////////////////////////////////////////////////////////
//
// The side with the highest chance of all those that a room's game cells have
// with uiTo beyond them, or a roof if bRoof.  Where it is isn't touched if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::FindSide(uint16 uiFrom, uint16 uiTo, bool bRoof, SInt32Vec2* psPlace, ECitySide* peSide)
{
	SInt32Vec2	sBeside;
	int32		iMost;
	int32		iChance;
	int32		iSide;
	int32		x;
	int32		y;

	iMost = -1;
	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (mpcStorey->Get(x, y) == uiFrom); iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				if (bRoof ? !mpcStorey->IsRoof(sBeside.x, sBeside.y) : (mpcStorey->Get(sBeside.x, sBeside.y) != uiTo))
				{
					continue;
				}
				iChance = GetChance(x + mpcStorey->GetLot()->cRect.GetLeft(), y + mpcStorey->GetLot()->cRect.GetTop(), (bRoof ? CH_RoofDoor : CH_Door) + iSide + mpcStorey->GetNumber() * 4);
				iChance += (bRoof && IsSeenSide(iSide)) ? 100 : 0;
				if (iChance > iMost)
				{
					iMost = iChance;
					psPlace->Init(x, y);
					*peSide = (ECitySide)iSide;
				}
			}
		}
	}
	return iMost >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// In the inside wall on a side of a place.  If not bDoor it's a way through with
// no door in it.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::Put(SInt32Vec2 sPlace, ECitySide eSide, bool bDoor) { mpcPlanner->GetCityRooms()->PutDoor(sPlace.x + mpcStorey->GetLot()->cRect.GetLeft(), sPlace.y + mpcStorey->GetLot()->cRect.GetTop(), mpcStorey->GetNumber(), eSide, bDoor); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::PutRoofDoor(SInt32Vec2 sPlace, ECitySide eSide) { mpcStorey->GetRoomCell(sPlace.x, sPlace.y)->uiRoofDoors |= 1 << eSide; }


//////////////////////////////////////////////////////////////////////////
//
// The way has one if there's a roof beside it, and so has what's lived in
// by day and the big room of a storey that's nearly all one.  Shacks have had theirs.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::PutRoofDoors(void)
{
	SPlanRoom*	psRoom;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		ui;

	if (mpcStorey->GetNumber() == 0)
	{
		return;
	}
	if (FindRoofDoor(PC_Way, &sPlace, &eSide))
	{
		PutRoofDoor(sPlace, eSide);
	}
	for (ui = 0; ui < mpcStorey->GetRooms()->NumElements(); ui++)
	{
		psRoom = mpcStorey->GetRooms()->Get(ui);
		if (((mpcStorey->IsWideOpen() && (psRoom->uiKind == mpcPlanner->GetFirms()->GetBigRoom())) || (psRoom->uiKind == RK_Living) || (psRoom->uiKind == RK_OpenPlan) || (psRoom->uiKind == RK_Studio) || (psRoom->uiKind == RK_Common)) && FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			PutRoofDoor(sPlace, eSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every roof that a shack's door is onto can be come out on from inside.  That's by a door of the way's if it's beside the
// roof, so that nobody has to go through anyone's home, and otherwise by a room's.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyDoors::LetOutToShacks(void)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sRoof;
	ECitySide	eSide;
	size		uiRoom;
	size		ui;
	int32		x;
	int32		y;
	bool		bDoor;

	for (ui = 0; (mpcStorey->GetNumber() > 0) && (ui < mpcStorey->GetRooms()->NumElements()); ui++)
	{
		if ((mpcStorey->GetRooms()->Get(ui)->uiKind != RK_Shack) || !FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			continue;
		}
		sRoof = GetBeside(sPlace.x, sPlace.y, eSide);
		for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
			{
				if ((mpcStorey->Get(x, y) == PC_Outside) && mpcStorey->IsRoof(x, y))
				{
					mpcStorey->Set(x, y, PLAN_ROOF);
				}
			}
		}
		mpcStorey->Flood(sRoof.x, sRoof.y, PLAN_ROOF, PLAN_ONE);
		bDoor = !IsComeOutOn(PLAN_ONE, true) && FindSide(PC_Way, PLAN_ONE, false, &sPlace, &eSide);
		for (uiRoom = 0; !bDoor && !IsComeOutOn(PLAN_ONE, false) && (uiRoom < mpcStorey->GetRooms()->NumElements()); uiRoom++)
		{
			bDoor = (mpcStorey->GetRooms()->Get(uiRoom)->uiKind != RK_Shack) && FindSide((uint16)(PC_Room + uiRoom), PLAN_ONE, false, &sPlace, &eSide);
		}
		if (bDoor)
		{
			PutRoofDoor(sPlace, eSide);
		}
		mpcStorey->ChangeAll(PLAN_ONE, PC_Outside);
		mpcStorey->ChangeAll(PLAN_ROOF, PC_Outside);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the way has a door onto a roof that's marked, or if not bWay anything has but a shack.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyDoors::IsComeOutOn(uint16 uiRoof, bool bWay)
{
	SInt32Vec2	sBeside;
	uint16		uiCell;
	int32		iSide;
	int32		x;
	int32		y;

	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			uiCell = mpcStorey->Get(x, y);
			if ((uiCell != PC_Way) && (bWay || (uiCell < PC_Room) || (uiCell >= PC_Room + mpcStorey->GetRooms()->NumElements()) || (mpcStorey->GetRooms()->Get(uiCell - PC_Room)->uiKind == RK_Shack)))
			{
				continue;
			}
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				if ((mpcStorey->Get(sBeside.x, sBeside.y) == uiRoof) && (((mpcStorey->GetRoomCell(x, y)->uiRoofDoors >> iSide) & 1) != 0))
				{
					return true;
				}
			}
		}
	}
	return false;
}

