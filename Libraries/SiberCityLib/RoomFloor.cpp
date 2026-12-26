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
#include "RoomFloor.h"


#define BODY_BOTTOM		PROP_FOOT		//What's in the way of someone is from here,
#define BODY_TOP		PATTERN_SIZE	//up to here, in a storey's lower level.
#define PAST_ROUND		4				//How far round what's been put a way past it is looked for, before looking everywhere.

#define REACHED			1
#define REACHED_ROUND	2				//And by the way round what's been put.


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Init(CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	int32	i;

	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpsRoom = NULL;
	muiLot = CITY_NONE;
	miStorey = 0;
	msCorner.Init(0, 0);
	msSize.Init(0, 0);
	mauiFilled.Init();
	for (i = 0; i <= SQUEEZE_COST; i++)
	{
		amauiFound[i].Init();
	}
	msAvoided.Init(0, 0);
	miAvoided = 0;
	mauiReached.Init();
	mauiKept.Init();
	masDoors.Init();
	masQueue.Init();
	mauiQueue.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Kill(void)
{
	int32	i;

	for (i = 0; i <= SQUEEZE_COST; i++)
	{
		amauiFound[i].Kill();
	}
	mauiQueue.Kill();
	masQueue.Kill();
	masDoors.Kill();
	mauiKept.Kill();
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
uint16 CRoomFloor::GetLot(void) const { return muiLot; }
int32 CRoomFloor::GetStorey(void) const { return miStorey; }
size CRoomFloor::NumDoors(void) const { return masDoors.NumElements(); }
SInt32Vec2 CRoomFloor::GetDoor(size uiDoor) { return *masDoors.Get(uiDoor); }
size CRoomFloor::GetIndex(SInt32Vec2 sPlace) const { return (size)(sPlace.y - msCorner.y) * msSize.x + sPlace.x - msCorner.x; }
bool CRoomFloor::IsInside(SInt32Vec2 sPlace) const { return (sPlace.x >= msCorner.x) && (sPlace.y >= msCorner.y) && (sPlace.x < msCorner.x + msSize.x) && (sPlace.y < msCorner.y + msSize.y); }
bool CRoomFloor::IsWithinEdge(int32 x, int32 y) const { return (x > 0) && (y > 0) && (x < msSize.x - 1) && (y < msSize.y - 1); }
bool CRoomFloor::IsFree(SInt32Vec2 sPlace) { return IsInside(sPlace) && (*mauiFilled.Get(GetIndex(sPlace)) != FLOOR_FILLED); }
bool CRoomFloor::IsReached(SInt32Vec2 sPlace) { return IsInside(sPlace) && (*mauiReached.Get(GetIndex(sPlace)) != 0); }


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
		iLevel = mpcGrid->GetGroundLevel(x, y) + miStorey * LEVELS_IN_STOREY;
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
	const SFinePattern*	psPattern;
	STurnedPattern		sPattern;
	SCityProp*			psProp;
	SInt32Vec2			sPlace;
	size				uiProps;
	uint16				uiKind;
	uint8				uiTurn;
	bool				bFilled;
	int32				iLevel;
	int32				i;
	int32				j;
	int32				z;

	iLevel = mpcGrid->GetGroundLevel(x, y) + miStorey * LEVELS_IN_STOREY;
	sPattern = mpcGrid->GetPattern(x, y, iLevel);
	psPattern = mpcGrid->GetPatterns()->Get(sPattern.uiPattern);
	for (j = 0; j < PATTERN_SIZE; j++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			bFilled = false;
			for (z = BODY_BOTTOM; z < BODY_TOP; z++)
			{
				uiKind = GetTurnedKind(psPattern, sPattern.uiTurn, i, j, z);
				bFilled = bFilled || ((uiKind != FK_Air) && ((mpsRoom != NULL) || ((uiKind != FK_InsideDoor) && (uiKind != FK_Door) && (uiKind != FK_SteelDoor) && (uiKind != FK_RevolvingDoor))));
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
	bWay = (mpcRooms->GetKind(x + sStep.x, y + sStep.y, miStorey) != RK_None) && mpcRooms->CanPass(x, y, miStorey, eSide);
	sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetGroundLevel(x, y) + miStorey * LEVELS_IN_STOREY);
	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	uiKind = GetTurnedKind(mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, iX, iY, BODY_TOP - 2);
	if (((uiKind == FK_Door) || (uiKind == FK_SteelDoor) || (uiKind == FK_RevolvingDoor)))
	{
		bWay = true;
	}
	else if (mpcRooms->GetKind(x + sStep.x, y + sStep.y, miStorey) != RK_None)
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
// Whether nothing's in the way of any of the square of three that someone
// standing in the middle of it takes up.  It isn't on the floor's edge.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRoomAround(const uint8* puiCell, int32 iAcross)
{
	const uint8*	puiRow;
	int32			y;

	for (y = -1; y <= 1; y++)
	{
		puiRow = puiCell + y * iAcross;
		if ((puiRow[-1] == FLOOR_FILLED) || (puiRow[0] == FLOOR_FILLED) || (puiRow[1] == FLOOR_FILLED))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone on the floor's edge would be partly off it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::CanStand(SInt32Vec2 sPlace)
{
	const uint8*	puiCell;

	if (!IsWithinEdge(sPlace.x - msCorner.x, sPlace.y - msCorner.y))
	{
		return false;
	}
	puiCell = mauiFilled.Get(GetIndex(sPlace));
	return ((mpsRoom != NULL) || (*puiCell == FLOOR_FREE)) && IsRoomAround(puiCell, msSize.x);
}


//////////////////////////////////////////////////////////////////////////
//
// The place nearest to one that someone can stand, or that they can and that
// was reached.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindStand(SInt32Vec2 sNear, SInt32Vec2* psDest, bool bReached)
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
			if ((iFar < iBest) && (bReached ? IsReached(sPlace) : CanStand(sPlace)))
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
// Marks everywhere someone can walk to from a place, or squeeze to.
//
// A room is gone over again for every thing that's tried in it, which is most
// of making a city, so the cells are gone through by where they are in the
// arrays and not a place at a time.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::Reach(SInt32Vec2 sFrom, bool bSqueeze)
{
	SInt32Vec2		asSteps[CS_Max];
	const uint8*	puiFilled;
	uint8*			puiReached;
	uint32*			puiQueue;
	uint32			uiCell;
	size			uiNext;
	size			uiQueued;
	int32			iSide;
	int32			x;
	int32			y;
	bool			bFree;

	mauiReached.Zero();
	if (!(bSqueeze ? IsFree(sFrom) : CanStand(sFrom)))
	{
		return;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		asSteps[iSide] = GetSideStep((ECitySide)iSide);
	}
	mauiQueue.Resize(mauiFilled.NumElements());	//Each is queued once at most.
	puiFilled = mauiFilled.GetData();
	puiReached = mauiReached.GetData();
	puiQueue = mauiQueue.GetData();
	puiQueue[0] = (uint32)GetIndex(sFrom);
	puiReached[puiQueue[0]] = 1;
	uiQueued = 1;
	for (uiNext = 0; uiNext < uiQueued; uiNext++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			x = (int32)(puiQueue[uiNext] % msSize.x) + asSteps[iSide].x;
			y = (int32)(puiQueue[uiNext] / msSize.x) + asSteps[iSide].y;
			if ((x < 0) || (y < 0) || (x >= msSize.x) || (y >= msSize.y))
			{
				continue;
			}
			uiCell = (uint32)(y * msSize.x + x);
			if (puiReached[uiCell] != 0)
			{
				continue;
			}
			if (bSqueeze)
			{
				bFree = puiFilled[uiCell] != FLOOR_FILLED;
			}
			else
			{
				bFree = IsWithinEdge(x, y) && ((mpsRoom != NULL) || (puiFilled[uiCell] == FLOOR_FREE)) && IsRoomAround(&puiFilled[uiCell], msSize.x);
			}
			if (bFree)
			{
				puiReached[uiCell] = 1;
				puiQueue[uiQueued] = uiCell;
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
// as going SQUEEZE_COST times as far.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFloor::FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sStep;
	SInt32Vec2	sAt;
	size		ui;
	size		uiFar;

	pasDest->ReInit();
	if (!IsInside(sFrom) || !IsInside(sTo) || !SearchWay(sFrom, sTo))
	{
		return false;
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
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What ways are to keep further from than that, until it's 0 again.  A way that ends there has none.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFloor::SetAvoided(SInt32Vec2 sPlace, int32 iFar)
{
	msAvoided = sPlace;
	miAvoided = iFar;
}


bool CRoomFloor::IsAvoided(SInt32Vec2 sPlace) const { return (abs(sPlace.x - msAvoided.x) < miAvoided) && (abs(sPlace.y - msAvoided.y) < miAvoided); }


//////////////////////////////////////////////////////////////////////////
//
// Marks each that the nearest way is known from with the side to go to next.  Those
// found are kept by how much further they are than what's being looked at, so the
// nearest are always looked at first.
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

	mauiReached.Zero();
	for (iNow = 0; iNow <= SQUEEZE_COST; iNow++)
	{
		amauiFound[iNow].ReInit();
	}
	uiFound = (uint32)GetIndex(sTo) * CS_Max;
	amauiFound[0].Push(&uiFound);
	iNow = 0;
	for (iEmpty = 0; iEmpty <= SQUEEZE_COST; )
	{
		if (amauiFound[iNow].IsEmpty())
		{
			iNow = (iNow + 1) % (SQUEEZE_COST + 1);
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
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
			if (IsInside(sNext) && !IsReached(sNext) && !IsAvoided(sNext) && (IsFree(sNext) || ((sNext.x == sFrom.x) && (sNext.y == sFrom.y))))
			{
				iCost = CanStand(sNext) ? 1 : SQUEEZE_COST;
				uiFound = (uint32)GetIndex(sNext) * CS_Max + ((iSide + 2) & 3);
				amauiFound[(iNow + iCost) % (SQUEEZE_COST + 1)].Push(&uiFound);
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
		sPlace.Init(sFrom.x + ((sTo.x - sFrom.x) * i * 2 + iSteps) / (iSteps * 2), sFrom.y + ((sTo.y - sFrom.y) * i * 2 + iSteps) / (iSteps * 2));
		if (!CanStand(sPlace) || IsAvoided(sPlace))
		{
			return false;
		}
	}
	return true;
}
