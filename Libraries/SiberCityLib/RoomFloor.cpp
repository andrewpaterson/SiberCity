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
#include "BaseLib/IntegerHelper.h"
#include "FineKind.h"
#include "RoomFloor.h"


#define BODY_BOTTOM		PROP_FOOT		//What's in the way of someone is from here,
#define BODY_TOP		PATTERN_SIZE	//up to here, in a storey's lower level.


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Init(CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpsRoom = NULL;
	msCorner.Init(0, 0);
	msSize.Init(0, 0);
	mauiFilled.Init();
	mauiReached.Init();
	masDoors.Init();
	masQueue.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Kill(void)
{
	masQueue.Kill();
	masDoors.Kill();
	mauiReached.Kill();
	mauiFilled.Kill();
	mpsRoom = NULL;
	mpcRooms = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCityRoom* CRoomFloor::GetRoom(void) const { return mpsRoom; }
size CRoomFloor::NumDoors(void) const { return masDoors.NumElements(); }
SInt32Vec2 CRoomFloor::GetDoor(size uiDoor) { return *masDoors.Get(uiDoor); }
size CRoomFloor::GetIndex(SInt32Vec2 sPlace) const { return (size)(sPlace.y - msCorner.y) * msSize.x + sPlace.x - msCorner.x; }
bool CRoomFloor::IsInside(SInt32Vec2 sPlace) const { return (sPlace.x >= msCorner.x) && (sPlace.y >= msCorner.y) && (sPlace.x < msCorner.x + msSize.x) && (sPlace.y < msCorner.y + msSize.y); }
bool CRoomFloor::IsFree(SInt32Vec2 sPlace) { return IsInside(sPlace) && (*mauiFilled.Get(GetIndex(sPlace)) == 0); }
bool CRoomFloor::IsReached(SInt32Vec2 sPlace) { return IsInside(sPlace) && (*mauiReached.Get(GetIndex(sPlace)) != 0); }


//////////////////////////////////////////////////////////////////////////
//
// With what the city has in it now.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Load(size uiRoom)
{
	uint8	uiFilled;
	size	ui;
	int32	iSide;
	int32	x;
	int32	y;

	mpsRoom = mpcRooms->GetRoom(uiRoom);
	msCorner.Init(mpsRoom->uiX * PATTERN_SIZE, mpsRoom->uiY * PATTERN_SIZE);
	msSize.Init(mpsRoom->uiWidth * PATTERN_SIZE, mpsRoom->uiDepth * PATTERN_SIZE);
	uiFilled = 1;
	mauiFilled.Kill();
	mauiFilled.Init();
	mauiReached.Kill();
	mauiReached.Init();
	masDoors.Kill();
	masDoors.Init();
	for (ui = 0; ui < (size)msSize.x * msSize.y; ui++)
	{
		mauiFilled.Add(&uiFilled);
		mauiReached.Add(&uiFilled);
	}

	for (y = mpsRoom->uiY; y < mpsRoom->uiY + mpsRoom->uiDepth; y++)
	{
		for (x = mpsRoom->uiX; x < mpsRoom->uiX + mpsRoom->uiWidth; x++)
		{
			if (IsInRoom(x, y))
			{
				LoadCell(x, y);
			}
		}
	}
	for (y = mpsRoom->uiY; y < mpsRoom->uiY + mpsRoom->uiDepth; y++)
	{
		for (x = mpsRoom->uiX; x < mpsRoom->uiX + mpsRoom->uiWidth; x++)
		{
			for (iSide = 0; (iSide < CS_Max) && IsInRoom(x, y); iSide++)
			{
				AddDoor(x, y, (ECitySide)iSide);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell is the loaded room's.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsInRoom(int32 x, int32 y)
{
	SRoomCell*	psCell;

	psCell = mpcRooms->GetCell(x, y, mpsRoom->uiStorey);
	return (psCell != NULL) && (psCell->uiRoom != CITY_NONE) && (mpcRooms->GetRoom(psCell->uiRoom) == mpsRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// What's free of one of the room's game cells.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::LoadCell(int32 x, int32 y)
{
	const SFinePattern*	psPattern;
	STurnedPattern		sPattern;
	SCityProp*			psProp;
	SInt32Vec2			sPlace;
	size				uiProps;
	uint8				uiTurn;
	bool				bFilled;
	int32				iLevel;
	int32				i;
	int32				j;
	int32				z;

	iLevel = mpcGrid->GetGroundLevel(x, y) + mpsRoom->uiStorey * LEVELS_IN_STOREY;
	sPattern = mpcGrid->GetPattern(x, y, iLevel);
	psPattern = mpcGrid->GetPatterns()->Get(sPattern.uiPattern);
	for (j = 0; j < PATTERN_SIZE; j++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			bFilled = false;
			for (z = BODY_BOTTOM; z < BODY_TOP; z++)
			{
				bFilled = bFilled || (GetTurnedKind(psPattern, sPattern.uiTurn, i, j, z) != FK_Air);
			}
			sPlace.Init(x * PATTERN_SIZE + i, y * PATTERN_SIZE + j);
			*mauiFilled.Get(GetIndex(sPlace)) = bFilled ? 1 : 0;
		}
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (psProp->uiLevel == iLevel)
		{
			uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
			sPlace.Init(x * PATTERN_SIZE + (psProp->uiPlace & PROP_PLACE_MASK), y * PATTERN_SIZE + ((psProp->uiPlace >> PROP_PLACE_Y_SHIFT) & PROP_PLACE_MASK));
			Put(psProp->uiProp, uiTurn, sPlace);
		}
		psProp++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who's just come in from a side of a game cell, if there's
// a way in there: from another room, from outside or up from the stair.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::AddDoor(int32 x, int32 y, ECitySide eSide)
{
	STurnedPattern	sPattern;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	uint16			uiKind;
	bool			bWay;
	int32			iX;
	int32			iY;
	int32			i;

	sStep = GetSideStep(eSide);
	if (IsInRoom(x + sStep.x, y + sStep.y))
	{
		return;
	}
	bWay = (mpcRooms->GetKind(x + sStep.x, y + sStep.y, mpsRoom->uiStorey) != RK_None) && mpcRooms->CanPass(x, y, mpsRoom->uiStorey, eSide);
	sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetGroundLevel(x, y) + mpsRoom->uiStorey * LEVELS_IN_STOREY);
	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	uiKind = GetTurnedKind(mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, iX, iY, BODY_TOP - 2);
	if (((uiKind == FK_Door) || (uiKind == FK_SteelDoor) || (uiKind == FK_RevolvingDoor)))
	{
		bWay = true;
	}
	else if (mpcRooms->GetKind(x + sStep.x, y + sStep.y, mpsRoom->uiStorey) != RK_None)
	{
		//A wall that's another building's has no way through it.
		bWay = bWay && ((uiKind == FK_Air) || ((GetFineKind(uiKind)->uiFlags & KIND_INSIDE) != 0));
	}
	for (i = 1; bWay && (i < PATTERN_SIZE / 2); i++)
	{
		GetSidePlace(eSide, PATTERN_SIZE / 2, i, &iX, &iY);
		sPlace.Init(x * PATTERN_SIZE + iX, y * PATTERN_SIZE + iY);
		if (CanStand(sPlace))
		{
			masDoors.Add(&sPlace);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanStand(SInt32Vec2 sPlace)
{
	SInt32Vec2	sCell;
	int32		x;
	int32		y;

	for (y = -1; y <= 1; y++)
	{
		for (x = -1; x <= 1; x++)
		{
			sCell.Init(sPlace.x + x, sPlace.y + y);
			if (!IsFree(sCell))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The place nearest to one that someone can stand.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindStand(SInt32Vec2 sNear, SInt32Vec2* psDest)
{
	SInt32Vec2	sPlace;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	iBest = INT32_MAX;
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			sPlace.Init(msCorner.x + x, msCorner.y + y);
			iFar = abs(sPlace.x - sNear.x) + abs(sPlace.y - sNear.y);
			if ((iFar < iBest) && CanStand(sPlace))
			{
				iBest = iFar;
				*psDest = sPlace;
			}
		}
	}
	return iBest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of a prop would be on what's free.  sCorner is the north
// west of what it stands on.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanPut(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner)
{
	const SPropShape*	psShape;
	SInt32Vec2			sPlace;
	int32				x;
	int32				y;
	int32				z;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	for (y = 0; y < psShape->asSizes[uiTurn].y; y++)
	{
		for (x = 0; x < psShape->asSizes[uiTurn].x; x++)
		{
			sPlace.Init(sCorner.x + x, sCorner.y + y);
			for (z = 0; !IsFree(sPlace) && (z < psShape->iHeight); z++)
			{
				if (mpcGrid->GetPropTable()->GetKind(uiProp, uiTurn, x, y, z) != FK_Air)
				{
					return false;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Or takes it away again.  The city isn't changed.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Put(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner, bool bThere)
{
	const SPropShape*	psShape;
	SInt32Vec2			sPlace;
	int32				x;
	int32				y;
	int32				z;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	for (y = 0; y < psShape->asSizes[uiTurn].y; y++)
	{
		for (x = 0; x < psShape->asSizes[uiTurn].x; x++)
		{
			sPlace.Init(sCorner.x + x, sCorner.y + y);
			for (z = 0; IsInside(sPlace) && (z < psShape->iHeight); z++)
			{
				if (mpcGrid->GetPropTable()->GetKind(uiProp, uiTurn, x, y, z) != FK_Air)
				{
					*mauiFilled.Get(GetIndex(sPlace)) = bThere ? 1 : 0;
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds everywhere that can be walked to from a place.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Reach(SInt32Vec2 sFrom)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sStep;
	size		ui;
	int32		iSide;

	for (ui = 0; ui < mauiReached.NumElements(); ui++)
	{
		*mauiReached.Get(ui) = 0;
	}
	masQueue.Kill();
	masQueue.Init();
	if (CanStand(sFrom))
	{
		*mauiReached.Get(GetIndex(sFrom)) = 1;
		masQueue.Add(&sFrom);
	}
	for (ui = 0; ui < masQueue.NumElements(); ui++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sPlace = *masQueue.Get(ui);
			sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
			if (!IsReached(sPlace) && CanStand(sPlace))
			{
				*mauiReached.Get(GetIndex(sPlace)) = 1;
				masQueue.Add(&sPlace);
			}
		}
	}
}

