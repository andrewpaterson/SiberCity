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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "FineKind.h"
#include "CityPlaces.h"
#include "RoomFloor.h"


#define BODY_BOTTOM		PROP_FOOT		//What's in the way of someone is from here,
#define BODY_TOP		PATTERN_SIZE	//up to here, in a storey's lower level.
#define OVERHEAD		10				//Fine cells over the bottom of something, and what it has there is over anybody's head.
#define PAST_ROUND		4				//How far round what's been put a way past it is looked for, before looking everywhere.

#define REACHED			1
#define REACHED_ROUND	2				//And by the way round what's been put.


//////////////////////////////////////////////////////////////////////////
//
// They outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CFloorPatterns::Init(CPatternTable* pcPatterns)
{
	mpcPatterns = pcPatterns;
	mauiFilled.Init();
	mauiKnown.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloorPatterns::Kill(void)
{
	mauiKnown.Kill();
	mauiFilled.Kill();
	mpcPatterns = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What has something in someone's way.  A storey's doors are walked through, and a room's are the end of it.
//
//////////////////////////////////////////////////////////////////////////
uint64 CFloorPatterns::GetFilled(STurnedPattern sPattern, bool bRoom)
{
	const SFinePattern*	psPattern;
	uint64				uiFilled;
	uint64				uiNone;
	uint16				uiKind;
	uint8				uiUnknown;
	size				uiIndex;
	int32				i;
	int32				z;

	uiIndex = ((size)sPattern.uiPattern * PATTERN_TURNS + sPattern.uiTurn) * 2 + (bRoom ? 1 : 0);
	uiNone = 0;
	uiUnknown = 0;
	while (mauiFilled.NumElements() <= uiIndex)
	{
		mauiFilled.Add(&uiNone);
		mauiKnown.Add(&uiUnknown);
	}
	if (*mauiKnown.Get(uiIndex) != 0)
	{
		return *mauiFilled.Get(uiIndex);
	}

	psPattern = mpcPatterns->Get(sPattern.uiPattern);
	uiFilled = 0;
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		for (z = BODY_BOTTOM; z < BODY_TOP; z++)
		{
			uiKind = GetTurnedKind(psPattern, sPattern.uiTurn, i % PATTERN_SIZE, i / PATTERN_SIZE, z);
			if ((uiKind != FK_Air) && (bRoom || !IsDoorKind(uiKind)))
			{
				uiFilled |= (uint64)1 << i;
			}
		}
	}
	for (i = 0; i < PATTERN_CELLS; i++)
	{
		uiFilled = IsIndoorStair(psPattern->auiKinds[i]) ? ~(uint64)0 : uiFilled;	//Nobody goes under a flight or into the hole of one, and one is stepped on to from beside it.
	}
	*mauiFilled.Get(uiIndex) = uiFilled;
	*mauiKnown.Get(uiIndex) = 1;
	return uiFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// They all outlive it.  pcPatterns may be NULL, and then it finds out for itself what's in the way in each.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CFloorPatterns* pcPatterns)
{
	int32	i;

	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpsRoom = NULL;
	muiLot = CITY_NONE;
	miStorey = 0;
	msCorner.Init(0, 0);
	msSize.Init(0, 0);
	mcOwnPatterns.Init((pcGrid != NULL) ? pcGrid->GetPatterns() : NULL);
	mpcPatterns = (pcPatterns != NULL) ? pcPatterns : &mcOwnPatterns;
	mauiFilled.Init();
	for (i = 0; i < FLOOR_COSTS; i++)
	{
		amauiFound[i].Init();
	}
	msAvoided.Init(0, 0);
	miAvoided = 0;
	mauiUnits.Init();
	muiFromUnit = CITY_NONE;
	muiToUnit = CITY_NONE;
	mbOthers = true;
	mauiReached.Init();
	mauiKept.Init();
	masDoors.Init();
	masQueue.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Kill(void)
{
	int32	i;

	for (i = 0; i < FLOOR_COSTS; i++)
	{
		amauiFound[i].Kill();
	}
	masQueue.Kill();
	masDoors.Kill();
	mauiKept.Kill();
	mauiReached.Kill();
	mauiUnits.Kill();
	mauiFilled.Kill();
	mcOwnPatterns.Kill();
	mpsRoom = NULL;
	mpcRooms = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCityRoom* CRoomFloor::GetRoom(void) const { return mpsRoom; }
uint16 CRoomFloor::GetLot(void) const { return muiLot; }
int32 CRoomFloor::GetStorey(void) const { return miStorey; }
size CRoomFloor::NumDoors(void) const { return masDoors.NumElements(); }
SInt32Vec2 CRoomFloor::GetDoor(size uiDoor) { return *masDoors.Get(uiDoor); }
size CRoomFloor::GetIndex(SInt32Vec2 sPlace) const { return (size)(sPlace.y - msCorner.y) * msSize.x + sPlace.x - msCorner.x; }
bool CRoomFloor::IsInside(SInt32Vec2 sPlace) const { return (sPlace.x >= msCorner.x) && (sPlace.y >= msCorner.y) && (sPlace.x < msCorner.x + msSize.x) && (sPlace.y < msCorner.y + msSize.y); }
bool CRoomFloor::IsFree(SInt32Vec2 sPlace) { return IsInside(sPlace) && (mauiFilled.GetData()[GetIndex(sPlace)] != FLOOR_FILLED); }
bool CRoomFloor::IsReached(SInt32Vec2 sPlace) { return IsInside(sPlace) && (mauiReached.GetData()[GetIndex(sPlace)] != 0); }


//////////////////////////////////////////////////////////////////////////
//
// With what the city has in it now.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Load(size uiRoom)
{
	int32	iSide;
	int32	x;
	int32	y;

	mpsRoom = mpcRooms->GetRoom(uiRoom);
	muiLot = mpsRoom->uiLot;
	miStorey = mpsRoom->uiStorey;
	LoadCells(SInt32Vec2(mpsRoom->uiX, mpsRoom->uiY), SInt32Vec2(mpsRoom->uiWidth, mpsRoom->uiDepth));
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
// All of it, whatever rooms it's divided into, and the open ground or the roofs
// beside it.  It has no doors that are its own.  Where someone can squeeze by but
// not stand is marked, so that's not looked for again and again.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::LoadStorey(size uiLot, int32 iStorey)
{
	CInt32Rect*	pcRect;
	SInt32Vec2	sPlace;
	size		ui;

	mpsRoom = NULL;
	muiLot = (uint16)uiLot;
	miStorey = iStorey;
	pcRect = mpcRooms->GetRect(uiLot);
	LoadCells(SInt32Vec2(pcRect->GetLeft(), pcRect->GetTop()), SInt32Vec2(pcRect->GetWidth(), pcRect->GetHeight()));
	for (ui = 0; ui < mauiFilled.NumElements(); ui++)
	{
		sPlace.Init(msCorner.x + (int32)(ui % msSize.x), msCorner.y + (int32)(ui / msSize.x));
		if (IsFree(sPlace) && !CanStand(sPlace))
		{
			*mauiFilled.Get(ui) = FLOOR_NARROW;
		}
	}
	LoadUnits();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::LoadUnits(void)
{
	uint16	uiUnit;
	int32	x;
	int32	y;

	for (y = msCorner.y / PATTERN_SIZE; y < (msCorner.y + msSize.y) / PATTERN_SIZE; y++)
	{
		for (x = msCorner.x / PATTERN_SIZE; x < (msCorner.x + msSize.x) / PATTERN_SIZE; x++)
		{
			uiUnit = FindUnit(x, y);
			mauiUnits.Add(&uiUnit);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose a game cell of the storey is.  An arcade's passage and a market hall are a shop's, but they're there to be walked through.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomFloor::FindUnit(int32 x, int32 y)
{
	SRoomCell*	psCell;
	uint16		uiHome;
	uint8		uiFirstKind;

	psCell = mpcRooms->GetCell(x, y, miStorey);
	if ((mpcRooms->GetLotAt(x, y) != muiLot) || (psCell == NULL) || (psCell->uiRoom == CITY_NONE))
	{
		return CITY_NONE;
	}
	uiHome = mpcRooms->GetRoom(psCell->uiRoom)->uiHome;
	if (uiHome == CITY_NONE)
	{
		return CITY_NONE;
	}
	uiFirstKind = mpcRooms->GetRoom(mpcRooms->GetHome(uiHome)->uiFirstRoom)->uiKind;
	return ((uiFirstKind == RK_Passage) || (uiFirstKind == RK_Market)) ? CITY_NONE : uiHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a fine cell of the storey that's loaded.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomFloor::GetUnit(SInt32Vec2 sPlace) const
{
	return mauiUnits.GetData()[(size)((sPlace.y - msCorner.y) >> PATTERN_SHIFT) * (msSize.x >> PATTERN_SHIFT) + ((sPlace.x - msCorner.x) >> PATTERN_SHIFT)];
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's somebody's who has neither end of the way.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsOthers(SInt32Vec2 sPlace) const
{
	uint16	uiUnit;

	uiUnit = GetUnit(sPlace);
	return (uiUnit != CITY_NONE) && (uiUnit != muiFromUnit) && (uiUnit != muiToUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody may go from one fine cell to the next without going out of anybody's home, firm or shop.  Both are from the corner.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanGoOn(SInt32Vec2 sPlace, SInt32Vec2 sNext) const
{
	uint16	uiUnit;

	uiUnit = GetUnit(SInt32Vec2(msCorner.x + sPlace.x, msCorner.y + sPlace.y));
	return (uiUnit == CITY_NONE) || (uiUnit == GetUnit(SInt32Vec2(msCorner.x + sNext.x, msCorner.y + sNext.y)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::LoadCells(SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	size	uiCells;
	int32	x;
	int32	y;

	msCorner.Init(sCorner.x * PATTERN_SIZE, sCorner.y * PATTERN_SIZE);
	msSize.Init(sSize.x * PATTERN_SIZE, sSize.y * PATTERN_SIZE);
	uiCells = (size)msSize.x * msSize.y;
	mauiFilled.ReInit();
	mauiFilled.AddNum(uiCells);
	memset(mauiFilled.GetData(), FLOOR_FILLED, uiCells);
	mauiReached.ReInit();
	mauiReached.AddNum(uiCells);
	mauiReached.Zero();
	masDoors.ReInit();
	mauiUnits.ReInit();
	for (y = sCorner.y; y < sCorner.y + sSize.y; y++)
	{
		for (x = sCorner.x; x < sCorner.x + sSize.x; x++)
		{
			if (IsInRoom(x, y))
			{
				LoadCell(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell is the loaded room's, or can be stood on at the loaded
// storey: a floor of it, a lower part's roof, or the lot's open ground.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsInRoom(int32 x, int32 y)
{
	SRoomCell*	psCell;
	int32		iLevel;

	if (mpsRoom == NULL)
	{
		iLevel = mpcGrid->GetStoreyLevel(x, y, miStorey);
		return (mpcRooms->GetLotAt(x, y) == muiLot) && ((miStorey == 0) || (mpcGrid->GetPattern(x, y, iLevel).uiPattern != PATTERN_AIR) || (mpcGrid->GetPattern(x, y, iLevel - 1).uiPattern != PATTERN_AIR));
	}
	psCell = mpcRooms->GetCell(x, y, miStorey);
	return (psCell != NULL) && (psCell->uiRoom != CITY_NONE) && (mpcRooms->GetRoom(psCell->uiRoom) == mpsRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// What's free of one of the room's game cells.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::LoadCell(int32 x, int32 y)
{
	SCityProp*	psProp;
	SInt32Vec3	sPlace;
	uint64		uiFilled;
	uint8*		puiRow;
	size		uiProps;
	int32		iLevel;
	int32		i;
	int32		j;

	iLevel = mpcGrid->GetStoreyLevel(x, y, miStorey);
	uiFilled = mpcPatterns->GetFilled(mpcGrid->GetPattern(x, y, iLevel), mpsRoom != NULL);
	puiRow = mauiFilled.GetData() + GetIndex(SInt32Vec2(x * PATTERN_SIZE, y * PATTERN_SIZE));
	for (j = 0; j < PATTERN_SIZE; j++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			puiRow[i] = (uint8)(((uiFilled & 1) != 0) ? FLOOR_FILLED : FLOOR_FREE);
			uiFilled >>= 1;
		}
		puiRow += msSize.x;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (psProp->uiLevel == iLevel)
		{
			sPlace = mpcGrid->GetPropPlace(x, y, psProp);
			Put(psProp->uiProp, GetPropTurn(psProp), SInt32Vec2(sPlace.x, sPlace.y));
		}
		psProp++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's in the middle of a side of a game cell, at the head of a door there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomFloor::GetSideKind(int32 x, int32 y, ECitySide eSide)
{
	STurnedPattern	sPattern;
	int32			iX;
	int32			iY;

	sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetStoreyLevel(x, y, miStorey));
	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	return GetTurnedKind(mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, iX, iY, BODY_TOP - 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who's just come in from a side of a game cell, if there's
// a way in there: from another room, from outside or up from the stair.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::AddDoor(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2		sBeside;
	SInt32Vec2		sPlace;
	uint16			uiKind;
	bool			bWay;
	int32			iX;
	int32			iY;
	int32			i;

	sBeside = GetBeside(x, y, eSide);
	if (IsInRoom(sBeside.x, sBeside.y))
	{
		return;
	}
	bWay = (mpcRooms->GetKind(sBeside.x, sBeside.y, miStorey) != RK_None) && mpcRooms->CanPass(x, y, miStorey, eSide);
	uiKind = GetSideKind(x, y, eSide);
	if (IsStreetDoorKind(uiKind))
	{
		bWay = true;
	}
	else if (mpcRooms->GetKind(sBeside.x, sBeside.y, miStorey) != RK_None)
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
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanStand(SInt32Vec2 sPlace)
{
	int32	x;
	int32	y;

	x = sPlace.x - msCorner.x;
	y = sPlace.y - msCorner.y;
	return (x > 0) && (y > 0) && (x < msSize.x - 1) && (y < msSize.y - 1) && IsClear(mauiFilled.GetData() + (size)y * msSize.x + x);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for someone in the middle of a square of three fine cells, all
// of them inside what's loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsClear(const uint8* puiFilled) const
{
	const uint8*	puiRow;
	int32			y;

	if ((mpsRoom == NULL) && (*puiFilled != FLOOR_FREE))
	{
		return false;
	}
	puiRow = puiFilled - msSize.x;
	for (y = 0; y < 3; y++)
	{
		if ((puiRow[-1] == FLOOR_FILLED) || (puiRow[0] == FLOOR_FILLED) || (puiRow[1] == FLOOR_FILLED))
		{
			return false;
		}
		puiRow += msSize.x;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the rectangle that the loaded room is within.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomFloor::GetMiddle(void)
{
	return SInt32Vec2(mpsRoom->uiX * PATTERN_SIZE + mpsRoom->uiWidth * PATTERN_SIZE / 2, mpsRoom->uiY * PATTERN_SIZE + mpsRoom->uiDepth * PATTERN_SIZE / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the room's walked from: its first door, or the first that can still be
// stood at if bClear, or as near its middle as there's room if it has none.
// False if there's nowhere to stand.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindStart(SInt32Vec2* psDest, bool bClear)
{
	size	ui;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		*psDest = GetDoor(ui);
		if (!bClear || CanStand(*psDest))
		{
			return true;
		}
	}
	return FindStand(GetMiddle(), psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The place nearest to one that someone can stand, or that they can and that
// was reached.  False if there's none.  They're looked at from there outwards,
// those as far as each other from the north west.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindStand(SInt32Vec2 sNear, SInt32Vec2* psDest, bool bReached)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sLast;
	int32		iMost;
	int32		iFar;
	int32		iAcross;
	int32		y;
	int32		iEnd;

	sLast.Init(msCorner.x + msSize.x - 1, msCorner.y + msSize.y - 1);
	iMost = Greater(abs(msCorner.x - sNear.x), abs(sLast.x - sNear.x)) + Greater(abs(msCorner.y - sNear.y), abs(sLast.y - sNear.y));
	for (iFar = 0; iFar <= iMost; iFar++)
	{
		iEnd = Lesser(sNear.y + iFar, sLast.y);
		for (y = Greater(sNear.y - iFar, msCorner.y); y <= iEnd; y++)
		{
			iAcross = iFar - abs(y - sNear.y);
			sPlace.Init(sNear.x - iAcross, y);
			if (IsInside(sPlace) && (bReached ? IsReached(sPlace) : CanStand(sPlace)))
			{
				*psDest = sPlace;
				return true;
			}
			sPlace.x = sNear.x + iAcross;
			if (IsInside(sPlace) && (bReached ? IsReached(sPlace) : CanStand(sPlace)))
			{
				*psDest = sPlace;
				return true;
			}
		}
	}
	return false;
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

	if (IsFlat(uiProp))
	{
		return CanLay(uiProp, uiTurn, sCorner);
	}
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
// Whether something flat can be on the floor there, which it can be under whatever stands on it, but not in a wall or on
// something else that's flat.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanLay(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner)
{
	SCityProp*	psProp;
	SInt32Vec2	sSize;
	uint64		uiFilled;
	size		uiProps;
	int32		iLevel;
	int32		iAt;
	int32		x;
	int32		y;
	int32		i;

	x = sCorner.x >> PATTERN_SHIFT;
	y = sCorner.y >> PATTERN_SHIFT;
	iLevel = mpcGrid->GetStoreyLevel(x, y, miStorey);
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (IsFlat(psProp->uiProp) && (psProp->uiLevel == iLevel))
		{
			return false;
		}
		psProp++;
	}
	uiFilled = mpcPatterns->GetFilled(mpcGrid->GetPattern(x, y, iLevel), mpsRoom != NULL);
	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		iAt = ((sCorner.y & (PATTERN_SIZE - 1)) + i / sSize.x) * PATTERN_SIZE + (sCorner.x & (PATTERN_SIZE - 1)) + i % sSize.x;
		if (((uiFilled >> iAt) & 1) != 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Or takes it away again.  The city isn't changed.  What's flat is in nobody's way, nor is what's over their heads, though in a room
// nothing's put under that.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Put(uint16 uiProp, uint8 uiTurn, SInt32Vec2 sCorner, bool bThere)
{
	const SPropShape*	psShape;
	SInt32Vec2			sPlace;
	int32				x;
	int32				y;
	int32				z;
	int32				iHigh;

	if (IsFlat(uiProp))
	{
		return;
	}
	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	iHigh = (mpsRoom == NULL) ? Lesser(psShape->iHeight, OVERHEAD) : psShape->iHeight;
	for (y = 0; y < psShape->asSizes[uiTurn].y; y++)
	{
		for (x = 0; x < psShape->asSizes[uiTurn].x; x++)
		{
			sPlace.Init(sCorner.x + x, sCorner.y + y);
			for (z = 0; IsInside(sPlace) && (z < iHigh); z++)
			{
				if (mpcGrid->GetPropTable()->GetKind(uiProp, uiTurn, x, y, z) != FK_Air)
				{
					*mauiFilled.Get(GetIndex(sPlace)) = (uint8)(bThere ? FLOOR_FILLED : FLOOR_FREE);
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Marks everywhere someone can walk to from a place, or squeeze to.  Unless bOthers, a home, firm or shop of a storey is gone
// into but not out of again, so what's marked is got to through nobody else's.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Reach(SInt32Vec2 sFrom, bool bSqueeze, bool bOthers)
{
	const uint8*	puiFilled;
	uint8*			puiReached;
	SInt32Vec2*		psQueue;
	SInt32Vec2		sPlace;
	SInt32Vec2		sNext;
	SInt32Vec2		asSteps[CS_Max];
	size			uiQueued;
	size			uiNext;
	size			ui;
	int32			iSide;
	int32			iEdge;		//How near the edge of what's loaded they can be.

	mauiReached.Zero();
	masQueue.ReInit();
	if (!(bSqueeze ? IsFree(sFrom) : CanStand(sFrom)))
	{
		return;
	}

	//Each is queued only once, and in here they're from the corner.
	masQueue.AddNum(mauiReached.NumElements());
	psQueue = masQueue.GetData();
	puiFilled = mauiFilled.GetData();
	puiReached = mauiReached.GetData();
	iEdge = bSqueeze ? 0 : 1;
	puiReached[GetIndex(sFrom)] = REACHED;
	psQueue[0].Init(sFrom.x - msCorner.x, sFrom.y - msCorner.y);
	uiQueued = 1;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		asSteps[iSide] = GetSideStep((ECitySide)iSide);
	}
	for (ui = 0; ui < uiQueued; ui++)
	{
		sPlace = psQueue[ui];
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sNext.Init(sPlace.x + asSteps[iSide].x, sPlace.y + asSteps[iSide].y);
			if ((sNext.x < iEdge) || (sNext.y < iEdge) || (sNext.x >= msSize.x - iEdge) || (sNext.y >= msSize.y - iEdge))
			{
				continue;
			}
			uiNext = (size)sNext.y * msSize.x + sNext.x;
			if ((puiReached[uiNext] == 0) && (bSqueeze ? (puiFilled[uiNext] != FLOOR_FILLED) : IsClear(puiFilled + uiNext)) && (bOthers || CanGoOn(sPlace, sNext)))
			{
				puiReached[uiNext] = REACHED;
				psQueue[uiQueued] = sNext;
				uiQueued++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same as Reach, sooner, when all that's changed since what's reached was last
// found is that things were put within a rectangle.  sFrom needn't be where it was.
//
// Nothing's cut off if all that's beside what can't be stood on any more is still
// joined up close by.  If it isn't, there may be another way further off.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::ReachPast(SInt32Vec2 sFrom, SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sRound;
	SInt32Vec2	sEnd;
	int32		x;
	int32		y;

	//Someone is a fine cell wider all round than where they are.
	masQueue.ReInit();
	for (y = sCorner.y - 1; y <= sCorner.y + sSize.y; y++)
	{
		for (x = sCorner.x - 1; x <= sCorner.x + sSize.x; x++)
		{
			sPlace.Init(x, y);
			if (IsReached(sPlace) && !CanStand(sPlace))
			{
				*mauiReached.Get(GetIndex(sPlace)) = 0;
				masQueue.Add(&sPlace);
			}
		}
	}
	sRound.Init(sCorner.x - PAST_ROUND, sCorner.y - PAST_ROUND);
	sEnd.Init(sCorner.x + sSize.x + PAST_ROUND, sCorner.y + sSize.y + PAST_ROUND);
	if (!IsReached(sFrom) || !IsJoinedRound(masQueue.NumElements(), sRound, sEnd))
	{
		Reach(sFrom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether everywhere reached that's beside the first uiLost places in the queue, which
// aren't any more, can be walked to from the rest of it without leaving a rectangle.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsJoinedRound(size uiLost, SInt32Vec2 sCorner, SInt32Vec2 sEnd)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sNext;
	SInt32Vec2	sStep;
	bool		bInside;
	bool		bJoined;
	size		ui;
	int32		iSide;

	//From only the first of them, and then from all that's come to.
	for (ui = 0; ui < masQueue.NumElements(); ui++)
	{
		sPlace = *masQueue.Get(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
			bInside = (sNext.x >= sCorner.x) && (sNext.y >= sCorner.y) && (sNext.x < sEnd.x) && (sNext.y < sEnd.y);
			if (bInside && ((ui >= uiLost) || (masQueue.NumElements() == uiLost)) && IsReached(sNext) && (*mauiReached.Get(GetIndex(sNext)) == REACHED))
			{
				*mauiReached.Get(GetIndex(sNext)) = REACHED_ROUND;
				masQueue.Add(&sNext);
			}
		}
	}

	bJoined = true;
	for (ui = 0; ui < uiLost; ui++)
	{
		sPlace = *masQueue.Get(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
			bJoined = bJoined && (!IsReached(sNext) || (*mauiReached.Get(GetIndex(sNext)) == REACHED_ROUND));
		}
	}
	for (ui = uiLost; ui < masQueue.NumElements(); ui++)
	{
		*mauiReached.Get(GetIndex(*masQueue.Get(ui))) = REACHED;
	}
	return bJoined;
}


//////////////////////////////////////////////////////////////////////////
//
// What's reached now, to be put back if what's put next is taken away again.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::KeepReached(void)
{
	mauiKept.ReInit();
	mauiKept.AddNum(mauiReached.NumElements());
	memcpy(mauiKept.GetData(), mauiReached.GetData(), mauiReached.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::PutBackReached(void)
{
	memcpy(mauiReached.GetData(), mauiKept.GetData(), mauiReached.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anywhere in one of a loaded storey's rooms was.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsRoomReached(size uiRoom)
{
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SInt32Vec2	sPlace;
	int32		x;
	int32		y;
	int32		i;

	psRoom = mpcRooms->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = mpcRooms->GetCell(x, y, psRoom->uiStorey);
			for (i = 0; (psCell != NULL) && (psCell->uiRoom == uiRoom) && (i < PATTERN_SIZE * PATTERN_SIZE); i++)
			{
				sPlace.Init(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE);
				if (IsReached(sPlace))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// From one place to another over what's loaded, as the ends of straight lines, the
// first of which is sFrom's own and isn't there.  Squeezing past something counts
// as going SQUEEZE_COST times as far.  It goes no nearer to sAvoided than iAvoided, if that
// isn't 0, and there's none that ends there.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, SInt32Vec2 sAvoided, int32 iAvoided)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sStep;
	SInt32Vec2	sAt;
	size		ui;
	size		uiFar;

	pasDest->ReInit();
	msAvoided = sAvoided;
	miAvoided = iAvoided;
	if (!IsInside(sFrom) || !IsInside(sTo))
	{
		return false;
	}
	mbOthers = mauiUnits.IsEmpty();
	if (!mbOthers)
	{
		muiFromUnit = GetUnit(sFrom);
		muiToUnit = GetUnit(sTo);
	}
	if (!SearchWay(sFrom, sTo))
	{
		if (mbOthers || (iAvoided != 0))
		{
			return false;
		}
		mbOthers = true;	//There's no other way.
		if (!SearchWay(sFrom, sTo))
		{
			return false;
		}
	}

	//The search was from the end, so it's followed from the start.
	masQueue.ReInit();
	sPlace = sFrom;
	masQueue.Add(&sPlace);
	while ((sPlace.x != sTo.x) || (sPlace.y != sTo.y))
	{
		sStep = GetSideStep((ECitySide)(*mauiReached.Get(GetIndex(sPlace)) - 1));
		sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
		masQueue.Add(&sPlace);
	}
	for (ui = 0; ui < masQueue.NumElements() - 1; ui = uiFar)
	{
		sAt = *masQueue.Get(ui);
		uiFar = ui + 1;
		while ((uiFar + 1 < masQueue.NumElements()) && IsStraight(sAt, *masQueue.Get(uiFar + 1)))
		{
			uiFar++;
		}
		pasDest->Add(masQueue.Get(uiFar));
	}
	Tighten(pasDest, sFrom);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was searched for may go along a wall and then off at a corner that could have been
// cut.  Each corner, the last first, is taken back along the line to it for as far as the
// one after it can still be seen.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Tighten(CArrayTemplate<SInt32Vec2>* pasWay, SInt32Vec2 sFrom)
{
	SInt32Vec2	sBefore;
	SInt32Vec2	sCorner;
	SInt32Vec2	sAfter;
	SInt32Vec2	sPlace;
	SInt32Vec2	sBest;
	size		ui;
	int32		iSteps;
	int32		i;

	for (ui = pasWay->NumElements(); ui > 1; ui--)
	{
		sAfter = *pasWay->Get(ui - 1);
		sCorner = *pasWay->Get(ui - 2);
		sBefore = (ui > 2) ? *pasWay->Get(ui - 3) : sFrom;
		sBest = sCorner;
		iSteps = Greater(abs(sBefore.x - sCorner.x), abs(sBefore.y - sCorner.y));
		for (i = 1; i < iSteps; i++)
		{
			sPlace.Init(GetPartWay(sCorner.x, sBefore.x, i, iSteps), GetPartWay(sCorner.y, sBefore.y, i, iSteps));
			if (!CanStand(sPlace) || IsAvoided(sPlace) || !IsStraight(sPlace, sAfter))
			{
				break;
			}
			sBest = sPlace;
		}
		if (IsStraight(sBefore, sBest))
		{
			*pasWay->Get(ui - 2) = sBest;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's too near what the way that's being looked for is to keep from.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsAvoided(SInt32Vec2 sPlace) const { return ((abs(sPlace.x - msAvoided.x) < miAvoided) && (abs(sPlace.y - msAvoided.y) < miAvoided)) || (!mbOthers && IsOthers(sPlace)); }


//////////////////////////////////////////////////////////////////////////
//
// Marks each that the nearest way is known from with the side to go to next.  Those
// found are kept by how much longer a way by them is at the least than one by what's
// being looked at, so that it goes towards sFrom first: a step away from it makes that
// two more, and one past something SQUEEZE_COST + 1 at the most.  Of ways that are as
// short as each other it looks along the side that it's farther by first, so that it
// keeps by the straight line.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::SearchWay(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sNext;
	SInt32Vec2	sStep;
	uint32		uiFound;	//An index, and the side of it that it was come to from.
	int32		iNow;
	int32		iEmpty;
	int32		iCost;
	int32		iSide;
	int32		iFirst;
	int32		i;
	bool		bAlongX;

	mauiReached.Zero();
	for (iNow = 0; iNow < FLOOR_COSTS; iNow++)
	{
		amauiFound[iNow].ReInit();
	}
	uiFound = (uint32)GetIndex(sTo) * CS_Max;
	amauiFound[0].Push(&uiFound);
	iNow = 0;
	for (iEmpty = 0; iEmpty < FLOOR_COSTS; )
	{
		if (amauiFound[iNow].IsEmpty())
		{
			iNow = (iNow + 1) % FLOOR_COSTS;
			iEmpty++;
			continue;
		}
		iEmpty = 0;
		amauiFound[iNow].Pop(&uiFound);
		sPlace.Init(msCorner.x + (int32)(uiFound / CS_Max % msSize.x), msCorner.y + (int32)(uiFound / CS_Max / msSize.x));
		if (IsReached(sPlace))
		{
			continue;
		}
		*mauiReached.Get(uiFound / CS_Max) = (uint8)(1 + uiFound % CS_Max);
		if ((sPlace.x == sFrom.x) && (sPlace.y == sFrom.y))
		{
			return true;
		}
		bAlongX = abs(sFrom.x - sPlace.x) >= abs(sFrom.y - sPlace.y);
		iFirst = GetSideOn(bAlongX, bAlongX ? (sFrom.x < sPlace.x) : (sFrom.y < sPlace.y));
		for (i = 1; i <= CS_Max; i++)
		{
			iSide = (iFirst + i) % CS_Max;		//What's found last is looked at first.
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
			if (IsInside(sNext) && !IsReached(sNext) && !IsAvoided(sNext) && (IsFree(sNext) || ((sNext.x == sFrom.x) && (sNext.y == sFrom.y))))
			{
				iCost = (CanStand(sNext) ? 1 : SQUEEZE_COST) + GetCellsApart(sNext, sFrom) - GetCellsApart(sPlace, sFrom);
				uiFound = (uint32)GetIndex(sNext) * CS_Max + GetOppositeSide(iSide);
				amauiFound[(iNow + iCost) % FLOOR_COSTS].Push(&uiFound);
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room all along a line.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sPlace;
	int32		iSteps;
	int32		i;

	iSteps = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
	for (i = 1; i < iSteps; i++)
	{
		sPlace.Init(GetPartWay(sFrom.x, sTo.x, i, iSteps), GetPartWay(sFrom.y, sTo.y, i, iSteps));
		if (!CanStand(sPlace) || IsAvoided(sPlace))
		{
			return false;
		}
	}
	return true;
}
