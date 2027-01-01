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
#include "LotWays.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CArrayTemplate<SRoomWay>* pasRooms, CArrayTemplate<uint16>* pauiCoreDoors, CArrayTemplate<uint16>* pauiGroundDoors, CArrayTemplate<uint16>* pauiRoofCores)
{
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpcPaths = pcPaths;
	mpasRooms = pasRooms;
	mpauiCoreDoors = pauiCoreDoors;
	mpauiGroundDoors = pauiGroundDoors;
	mpauiRoofCores = pauiRoofCores;
	mcFloor.Init(pcGrid, pcRooms);
	masDoors.Init();
	mauiRoomsLeft.Init();
	mauiCoresLeft.Init();
	masGroundLeft.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::Kill(void)
{
	masGroundLeft.Kill();
	mauiCoresLeft.Kill();
	mauiRoomsLeft.Kill();
	masDoors.Kill();
	mcFloor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A thread's part of the lots.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::ShareLots(void* pvShare, size uiFrom, size uiEnd)
{
	SLotWaysShare*	psShare;
	SLotDoors*		psDoors;
	CLotWays*		pcWays;
	size			ui;

	psShare = (SLotWaysShare*)pvShare;
	pcWays = &psShare->acWays[GetCityThread()];
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psDoors = psShare->asLots.Get(ui);
		psDoors->iThread = GetCityThread();
		psDoors->uiFrom = pcWays->masDoors.NumElements();
		pcWays->Make(psDoors->uiLot);
		psDoors->uiEnd = pcWays->masDoors.NumElements();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which door each room of the ground storey, each stair and the ground outside the
// rooms is got to from, the nearest of them that comes to it, and which stair the
// rooms over them are.
// None's through anybody else's rooms if there's another way.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::Make(size uiLot)
{
	SLotRooms*	psLot;
	size		uiFirst;
	size		uiDoor;
	size		ui;
	int32		iStoreys;
	int32		iStorey;
	int32		iOthers;

	psLot = mpcRooms->GetLot(uiLot);
	mcFloor.LoadStorey(uiLot, 0);
	uiFirst = masDoors.NumElements();
	AddDoors(uiLot);
	for (uiDoor = uiFirst; uiDoor < masDoors.NumElements(); uiDoor++)
	{
		FindPart(uiFirst, uiDoor);
	}
	for (iOthers = 0; iOthers < 2; iOthers++)
	{
		FindLeft(psLot, 0);
		FindGroundLeft(uiLot);
		ReachFromDoors(uiFirst, iOthers != 0);
	}

	iStoreys = 1;
	for (ui = 0; ui < psLot->uiCores; ui++)
	{
		iStoreys = Greater(iStoreys, (int32)mpcRooms->GetCore(psLot->uiFirstCore + ui)->iStoreys);
	}
	for (iStorey = 1; iStorey < iStoreys; iStorey++)
	{
		FindLeft(psLot, iStorey);
		if (!mauiRoomsLeft.IsEmpty())
		{
			mcFloor.LoadStorey(uiLot, iStorey);
			ReachFromCores(psLot, iStorey, false);
			ReachFromCores(psLot, iStorey, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts a lot's doors after those that are in the city already, and numbers them by where they are there.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::AddTo(const SLotDoors* psDoors, CArrayTemplate<SStreetDoor>* pasDoors)
{
	SLotRooms*		psLot;
	SStreetDoor*	psDoor;
	CInt32Rect*		pcRect;
	uint16*			puiDoor;
	size			uiFirst;
	size			ui;
	int32			x;
	int32			y;

	psLot = mpcRooms->GetLot(psDoors->uiLot);
	uiFirst = pasDoors->NumElements();
	for (ui = psDoors->uiFrom; ui < psDoors->uiEnd; ui++)
	{
		psDoor = pasDoors->Add(masDoors.Get(ui));
		psDoor->uiPart = (uint16)(psDoor->uiPart - psDoors->uiFrom + uiFirst);
	}
	for (ui = 0; ui < (size)psLot->uiRooms + psLot->uiCores; ui++)
	{
		puiDoor = (ui < psLot->uiRooms) ? &mpasRooms->Get(psLot->uiFirstRoom + ui)->uiDoor : mpauiCoreDoors->Get(psLot->uiFirstCore + ui - psLot->uiRooms);
		if (*puiDoor != CITY_NONE)
		{
			*puiDoor = (uint16)(*puiDoor - psDoors->uiFrom + uiFirst);
		}
	}
	pcRect = mpcRooms->GetRect(psDoors->uiLot);
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			puiDoor = GetGroundDoor(SInt32Vec2(x, y));
			if (*puiDoor != CITY_NONE)
			{
				*puiDoor = (uint16)(*puiDoor - psDoors->uiFrom + uiFirst);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The door that the ground of a game cell is got to from, among the city's.
//
//////////////////////////////////////////////////////////////////////////
uint16* CLotWays::GetGroundDoor(SInt32Vec2 sCell) { return mpauiGroundDoors->Get((size)sCell.y * mpcGrid->GetWidth() + sCell.x); }


//////////////////////////////////////////////////////////////////////////
//
// The game cells of a lot that are in no room, as a court between its buildings or the way in from the street to a stair, and that no door's
// been found for yet.  What's part of a street, as a yard that's open to anybody is, isn't got to by any.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::FindGroundLeft(size uiLot)
{
	CInt32Rect*	pcRect;
	SRoomCell*	psCell;
	SInt32Vec2	sCell;

	masGroundLeft.ReInit();
	pcRect = mpcRooms->GetRect(uiLot);
	for (sCell.y = pcRect->GetTop(); sCell.y < pcRect->GetBottom(); sCell.y++)
	{
		for (sCell.x = pcRect->GetLeft(); sCell.x < pcRect->GetRight(); sCell.x++)
		{
			psCell = mpcRooms->GetCell(sCell.x, sCell.y, 0);
			if ((*GetGroundDoor(sCell) == CITY_NONE) && ((psCell == NULL) || (psCell->uiRoom == CITY_NONE)) && (mpcRooms->GetLotAt(sCell.x, sCell.y) == uiLot) && !mpcPaths->IsWalkable(sCell.x, sCell.y))
			{
				masGroundLeft.Add(&sCell);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a lot's doors that can be walked to from another without going out.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::FindPart(size uiFirst, size uiDoor)
{
	size	ui;

	mcFloor.Reach(masDoors.Get(uiDoor)->sInside, true);
	masDoors.Get(uiDoor)->uiPart = (uint16)uiDoor;
	for (ui = uiFirst; ui < uiDoor; ui++)
	{
		if (mcFloor.IsReached(masDoors.Get(ui)->sInside))
		{
			masDoors.Get(uiDoor)->uiPart = masDoors.Get(ui)->uiPart;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rooms of a storey that there's no way found to yet, by a door to the ground storey's or a stair to the rest, and with the ground
// storey's the stairs.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::FindLeft(SLotRooms* psLot, int32 iStorey)
{
	SRoomWay*	psWay;
	size		ui;
	uint16		uiLeft;

	mauiRoomsLeft.ReInit();
	mauiCoresLeft.ReInit();
	for (ui = 0; ui < psLot->uiRooms; ui++)
	{
		uiLeft = (uint16)(psLot->uiFirstRoom + ui);
		psWay = mpasRooms->Get(uiLeft);
		if ((mpcRooms->GetRoom(uiLeft)->uiStorey == iStorey) && (((iStorey == 0) ? psWay->uiDoor : psWay->uiCore) == CITY_NONE))
		{
			mauiRoomsLeft.Add(&uiLeft);
		}
	}
	for (ui = 0; (iStorey == 0) && (ui < psLot->uiCores); ui++)
	{
		uiLeft = (uint16)(psLot->uiFirstCore + ui);
		if (*mpauiCoreDoors->Get(uiLeft) == CITY_NONE)
		{
			mauiCoresLeft.Add(&uiLeft);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds the nearest door for each room and stair that's left, through other people's rooms too if bOthers.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::ReachFromDoors(size uiFirst, bool bOthers)
{
	SRoomCore*	psCore;
	SCityRoom*	psRoom;
	size		uiDoor;
	size		ui;
	uint16		uiLeft;

	if (mauiRoomsLeft.IsEmpty() && mauiCoresLeft.IsEmpty())
	{
		return;
	}
	for (uiDoor = uiFirst; uiDoor < masDoors.NumElements(); uiDoor++)
	{
		mcFloor.Reach(masDoors.Get(uiDoor)->sInside, true, bOthers);
		ReachGround((uint16)uiDoor);
		for (ui = 0; ui < mauiCoresLeft.NumElements(); ui++)
		{
			uiLeft = *mauiCoresLeft.Get(ui);
			psCore = mpcRooms->GetCore(uiLeft);
			if (mcFloor.IsReached(GetStairFoot(psCore)))
			{
				KeepNearest(mpauiCoreDoors->Get(uiLeft), (uint16)uiDoor, psCore->sStair);
			}
		}
		for (ui = 0; ui < mauiRoomsLeft.NumElements(); ui++)
		{
			uiLeft = *mauiRoomsLeft.Get(ui);
			psRoom = mpcRooms->GetRoom(uiLeft);
			if (mcFloor.IsRoomReached(uiLeft))
			{
				KeepNearest(&mpasRooms->Get(uiLeft)->uiDoor, (uint16)uiDoor, SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds which of the ground that's left can be got to from the door that was reached from.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::ReachGround(uint16 uiDoor)
{
	SInt32Vec2*	psCell;
	size		ui;
	int32		i;

	for (ui = 0; ui < masGroundLeft.NumElements(); ui++)
	{
		psCell = masGroundLeft.Get(ui);
		for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
		{
			if (mcFloor.IsReached(SInt32Vec2(psCell->x * PATTERN_SIZE + i % PATTERN_SIZE, psCell->y * PATTERN_SIZE + i / PATTERN_SIZE)))
			{
				KeepNearest(GetGroundDoor(*psCell), uiDoor, *psCell);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearer of two doors to a game cell.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::KeepNearest(uint16* puiDoor, uint16 uiDoor, SInt32Vec2 sCell)
{
	SInt32Vec2	sOld;
	SInt32Vec2	sNew;

	if (*puiDoor != CITY_NONE)
	{
		sOld = masDoors.Get(*puiDoor)->sOutside;
		sNew = masDoors.Get(uiDoor)->sOutside;
		if (GetCellsApart(sNew, sCell) >= GetCellsApart(sOld, sCell))
		{
			return;
		}
	}
	*puiDoor = uiDoor;
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever the lot's edge can be walked through to the street: a door in a wall, a
// gap in a fence, or a side that's open.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::AddDoors(size uiLot)
{
	SStreetDoor		sDoor;
	SInt32Vec2		sAlong;
	SInt32Vec2		sCell;
	SInt32Vec2		sStep;
	CInt32Rect*		pcRect;
	int32			iSide;
	int32			iOpen;
	int32			x;
	int32			y;

	pcRect = mpcRooms->GetRect(uiLot);
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sAlong = GetSideAlong(iSide);
				if (IsWayOut(SInt32Vec2(x - sAlong.x, y - sAlong.y), (ECitySide)iSide) && IsOpenOn(SInt32Vec2(x - sAlong.x, y - sAlong.y), (ECitySide)iSide))
				{
					continue;	//It's been seen from the first that's open.
				}
				if (IsWayOut(SInt32Vec2(x, y), (ECitySide)iSide))
				{
					iOpen = 1;
					while (IsOpenOn(SInt32Vec2(x + sAlong.x * (iOpen - 1), y + sAlong.y * (iOpen - 1)), (ECitySide)iSide) && IsWayOut(SInt32Vec2(x + sAlong.x * iOpen, y + sAlong.y * iOpen), (ECitySide)iSide))
					{
						iOpen++;
					}
					sCell.Init(x + sAlong.x * (iOpen / 2), y + sAlong.y * (iOpen / 2));
					sStep = GetSideStep((ECitySide)iSide);
					sDoor.sInside = GetBesideWall(sCell, (ECitySide)iSide, -2);
					sDoor.sOutside.Init(sCell.x + sStep.x, sCell.y + sStep.y);
					sDoor.uiPart = CITY_NONE;
					sDoor.uiSide = (uint8)iSide;
					sDoor.uiBefore = (uint16)(iOpen / 2);
					sDoor.uiAfter = (uint16)(iOpen - 1 - iOpen / 2);
					masDoors.Add(&sDoor);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side of a game cell is where someone can walk out of the lot.
//
//////////////////////////////////////////////////////////////////////////
bool CLotWays::IsWayOut(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sOut;

	sStep = GetSideStep(eSide);
	sOut.Init(sCell.x + sStep.x, sCell.y + sStep.y);
	return mpcPaths->IsWalkable(sOut.x, sOut.y) && (mpcRooms->GetLotAt(sOut.x, sOut.y) != mcFloor.GetLot()) && mpcPaths->CanStep(sCell.x, sCell.y, sOut.x, sOut.y) &&
		mcFloor.IsFree(GetBesideWall(sCell, eSide, 0)) && mcFloor.IsFree(GetBesideWall(sCell, eSide, -1)) && mcFloor.CanStand(GetBesideWall(sCell, eSide, -2));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it can be walked along just inside a side, to the next game cell of it: there may be a wall between two rooms that each have a door.
//
//////////////////////////////////////////////////////////////////////////
bool CLotWays::IsOpenOn(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sAlong;
	SInt32Vec2	sInside;
	int32		i;

	sAlong = GetSideAlong(eSide);
	sInside = GetBesideWall(sCell, eSide, -2);
	for (i = 0; i <= PATTERN_SIZE; i++)
	{
		if (!mcFloor.CanStand(SInt32Vec2(sInside.x + sAlong.x * i, sInside.y + sAlong.y * i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Finds which of a storey's rooms that are left are got to from each stair's head, or from the lift.  The nearest stair that comes to a room is its.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::ReachFromCores(SLotRooms* psLot, int32 iStorey, bool bOthers)
{
	SRoomCore*	psCore;
	SRoomWay*	psWay;
	size		ui;
	size		uiRoom;
	uint16		uiCore;
	uint16		uiLeft;

	for (ui = 0; (ui < psLot->uiCores) && !mauiRoomsLeft.IsEmpty(); ui++)
	{
		uiCore = (uint16)(psLot->uiFirstCore + ui);
		psCore = mpcRooms->GetCore(uiCore);
		if ((iStorey >= psCore->iStoreys) || psCore->bShared)
		{
			continue;
		}
		mcFloor.Reach(GetStairFoot(psCore), true, bOthers);
		if (!bOthers)
		{
			ReachRoofs(iStorey, uiCore);
		}
		for (uiRoom = 0; uiRoom < mauiRoomsLeft.NumElements(); uiRoom++)
		{
			uiLeft = *mauiRoomsLeft.Get(uiRoom);
			psWay = mpasRooms->Get(uiLeft);
			if (((psWay->uiCore == CITY_NONE) || (GetFarToStair(uiLeft, uiCore) < GetFarToStair(uiLeft, psWay->uiCore))) && mcFloor.IsRoomReached(uiLeft))
			{
				psWay->uiCore = uiCore;
				psWay->uiDoor = *mpauiCoreDoors->Get(uiCore);
			}
		}
	}
	for (uiRoom = mauiRoomsLeft.NumElements(); uiRoom > 0; uiRoom--)
	{
		if (mpasRooms->Get(*mauiRoomsLeft.Get(uiRoom - 1))->uiCore != CITY_NONE)
		{
			mauiRoomsLeft.RemoveAt(uiRoom - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The roofs beside the storey that's loaded that were come out onto from a stair are got to by it: the first stair that comes to each of their
// game cells, which are the storey's that are in no room.  One that's only come out onto from somebody's flat is theirs, and isn't among them.
//
//////////////////////////////////////////////////////////////////////////
void CLotWays::ReachRoofs(int32 iStorey, uint16 uiCore)
{
	CInt32Rect*	pcRect;
	uint16*		puiCore;
	int32		x;
	int32		y;
	int32		i;

	pcRect = mpcRooms->GetRect(mcFloor.GetLot());
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			puiCore = mpauiRoofCores->Get((size)y * mpcGrid->GetWidth() + x);
			for (i = 0; (*puiCore == CITY_NONE) && (mpcRooms->GetLotAt(x, y) == mcFloor.GetLot()) && (mpcRooms->GetRoomAt(x, y, iStorey) == CITY_NONE) && (i < PATTERN_SIZE * PATTERN_SIZE); i++)
			{
				if (mcFloor.IsReached(SInt32Vec2(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE)))
				{
					*puiCore = uiCore;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the middle of a room, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
int32 CLotWays::GetFarToStair(uint16 uiRoom, uint16 uiCore)
{
	SCityRoom*	psRoom;

	psRoom = mpcRooms->GetRoom(uiRoom);
	return GetCellsApart(SInt32Vec2((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2), GetStairFoot(mpcRooms->GetCore(uiCore)));
}
