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
#include "City.h"
#include "CityPlaces.h"
#include "CitySides.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "DriveGround.h"
#include "ParkingPlaces.h"
#include "StreetBuilder.h"
#include "CityUnits.h"


#define DRIVE_STEP			2					//Fine cells up or down from one game cell to the next, at most.
#define DRIVE_HIGH			4					//Fine cells over the ground that have to be clear.
#define DRIVE_OPEN_SHIFT	4
#define DRIVE_HALF			3					//And from the middle of a game cell to each side.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::Init(CDriveWays* pcWays)
{
	mpcWays = pcWays;
	mauiToRoad.Init();
	mauiFar.Init();
	mauiFree.Init();
	mauiOpen.Init();
	mauiLots.Init();
	masCells.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::Kill(void)
{
	masCells.Kill();
	mauiLots.Kill();
	mauiOpen.Kill();
	mauiFree.Kill();
	mauiFar.Kill();
	mauiToRoad.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8* CDriveGround::GetToRoad(SInt32Vec2 sCell) { return mauiToRoad.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(sCell.x, sCell.y)); }
bool CDriveGround::IsDriven(SInt32Vec2 sCell) { return mpcWays->GetCity()->GetLayout()->IsInside(sCell.x, sCell.y) && (*GetToRoad(sCell) != 0) && IsRoom(sCell.x, sCell.y); }
bool CDriveGround::IsPavement(SInt32Vec2 sCell) { return mpcWays->GetCity()->GetLayout()->GetGround(sCell.x, sCell.y) == CG_Pavement; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's something over the ground there that a vehicle would drive into.  A kerb's no higher than it can go over.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveGround::HasThing(int32 iFineX, int32 iFineY)
{
	return mpcWays->GetCity()->GetGrid()->HasSolid(iFineX, iFineY, (mpcWays->GetPaths()->GetRoom()->GetSurface(iFineX, iFineY) + WALK_UNITS / 2) / WALK_UNITS + 1, DRIVE_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle has room in a game cell.  There's none where others park.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveGround::IsRoom(int32 x, int32 y)
{
	SRoomCell*	psRoom;
	uint8*		puiFree;
	int32		i;
	int32		j;

	if (!mpcWays->GetCity()->GetLayout()->IsInside(x, y))
	{
		return false;
	}
	puiFree = mauiFree.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(x, y));
	if (*puiFree == 0)
	{
		psRoom = mpcWays->GetCity()->GetRooms()->GetCell(x, y, 0);
		*puiFree = ((psRoom == NULL) || (psRoom->uiRoom == CITY_NONE)) ? 1 : 2;
		for (j = PATTERN_SIZE / 2 - DRIVE_HALF; (j < PATTERN_SIZE / 2 + DRIVE_HALF) && (*puiFree == 1); j++)
		{
			for (i = PATTERN_SIZE / 2 - DRIVE_HALF; (i < PATTERN_SIZE / 2 + DRIVE_HALF) && (*puiFree == 1); i++)
			{
				*puiFree = HasThing(x * PATTERN_SIZE + i, y * PATTERN_SIZE + j) ? 2 : 1;
			}
		}
	}
	return *puiFree == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives through the places themselves, but for those in the road.  One that's half a game cell along takes up some of the next too.
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::TakePlaces(void)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		asCells[4];
	size			ui;
	int32			i;

	for (ui = 0; ui < mpcWays->GetCity()->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcWays->GetCity()->GetGrid()->GetParking()->Get(ui);
		if ((psPlace->uiKeptFor == PARKING_IN_ROAD) || (psPlace->uiKeptFor == PARKING_OUTSIDE))
		{
			continue;
		}
		asCells[0].Init(psPlace->uiX, psPlace->uiY);
		asCells[1] = GetTailCell(psPlace);
		for (i = 0; i < 2; i++)
		{
			asCells[i + 2] = ((psPlace->iAside == 0) || IsForScooters(psPlace->uiKeptFor)) ? asCells[i] : GetBeside(asCells[i].x, asCells[i].y, IsAlongX(psPlace->uiFacing) ? CS_South : CS_East);
		}
		for (i = 0; i < 4; i++)
		{
			if (mpcWays->GetCity()->GetLayout()->IsInside(asCells[i].x, asCells[i].y))
			{
				*mauiFree.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(asCells[i].x, asCells[i].y)) = 2;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can be driven from one game cell into the one beside it: there's no step, and no fence between them.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveGround::IsOpen(SInt32Vec2 sFrom, ECitySide eSide)
{
	uint8*	puiOpen;

	puiOpen = mauiOpen.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(sFrom.x, sFrom.y));
	if ((*puiOpen & (1 << eSide)) == 0)
	{
		*puiOpen = (uint8)(*puiOpen | (1 << eSide) | (FindOpen(sFrom, eSide) ? (1 << (eSide + DRIVE_OPEN_SHIFT)) : 0));
	}
	return (*puiOpen & (1 << (eSide + DRIVE_OPEN_SHIFT))) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The first time that it's asked.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveGround::FindOpen(SInt32Vec2 sFrom, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sTo;
	SInt32Vec2	sFine;
	int32		iAcross;
	int32		iAlong;

	sStep = GetSideStep(eSide);
	sTo.Init(sFrom.x + sStep.x, sFrom.y + sStep.y);
	if (!IsRoom(sTo.x, sTo.y) || (abs(mpcWays->GetCity()->GetGrid()->GetGroundHeight(sFrom.x, sFrom.y) - mpcWays->GetCity()->GetGrid()->GetGroundHeight(sTo.x, sTo.y)) > DRIVE_STEP))
	{
		return false;
	}
	for (iAlong = 0; iAlong < PATTERN_SIZE; iAlong++)
	{
		for (iAcross = -DRIVE_HALF; iAcross < DRIVE_HALF; iAcross++)
		{
			sFine.x = sFrom.x * PATTERN_SIZE + PATTERN_SIZE / 2 + sStep.x * iAlong + ((sStep.x == 0) ? iAcross : 0);
			sFine.y = sFrom.y * PATTERN_SIZE + PATTERN_SIZE / 2 + sStep.y * iAlong + ((sStep.y == 0) ? iAcross : 0);
			if (HasThing(sFine.x, sFine.y))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of the pavement along a lane that can be driven over to it: where the kerb's dropped for that, and nobody parks in the
// road between nor right beside that.
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::AddKerbs(uint16 uiLane)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	SInt32Vec2		sCell;
	int32			iAlong;
	int32			i;
	bool			bRoom;

	psLane = mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	for (iAlong = DRIVE_ENDS; iAlong + DRIVE_ENDS <= psLane->iLength; iAlong += TRAFFIC_CELL)
	{
		sPlace.Init(psLane->sStart.x + sStep.x * iAlong, psLane->sStart.y + sStep.y * iAlong);
		sCell.Init(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
		bRoom = true;
		for (i = 0; bRoom && (i < DRIVE_KERB_FAR) && (mpcWays->GetCity()->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street); i++)
		{
			bRoom = IsRoom(sCell.x, sCell.y) && IsRoom(sCell.x - sStep.x, sCell.y - sStep.y) && IsRoom(sCell.x + sStep.x, sCell.y + sStep.y);
			sCell.x += sStep.y;		//What's left of east is north.
			sCell.y -= sStep.x;
		}
		if (bRoom && (i < DRIVE_KERB_FAR) && mpcWays->GetCity()->GetLayout()->IsInside(sCell.x, sCell.y) && IsRoom(sCell.x, sCell.y) && (*GetToRoad(sCell) == 0) && IsWayIn(mpcWays->GetCity()->GetGrid(), sCell, (ECitySide)GetSideAfter(psLane->uiSide)))
		{
			*GetToRoad(sCell) = (uint8)(1 << GetSideAfter(psLane->uiSide));
			masCells.Add(&sCell);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the kerbs straight over the pavement, and from there every way in the lots that have places to park.
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::FindFromRoads(void)
{
	SLayoutCell*	psCell;
	SInt32Vec2		sCell;
	SInt32Vec2		sTo;
	uint8*			puiToRoad;
	uint16*			puiFar;
	uint16			uiFar;
	uint16			ui;
	size			uiAt;
	int32			iSide;
	bool			bOurs;

	masCells.ReInit();
	for (ui = 0; ui < mpcWays->GetTraffic()->GetNetwork()->NumLanes(); ui++)
	{
		if ((mpcWays->GetTraffic()->GetNetwork()->GetLane(ui)->uiRoad == TR_Street) && (mpcWays->GetTraffic()->GetNetwork()->GetLane(ui)->uiLane == 0))
		{
			AddKerbs(ui);
		}
	}
	for (uiAt = 0; uiAt < masCells.NumElements(); uiAt++)
	{
		sCell = *masCells.Get(uiAt);
		uiFar = *mauiFar.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(sCell.x, sCell.y));
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sTo = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
			psCell = mpcWays->GetCity()->GetLayout()->GetCell(sTo.x, sTo.y);
			if ((psCell == NULL) || (psCell->uiGround <= CG_Street) || (IsPavement(sCell) && ((*GetToRoad(sCell) & (1 << GetOppositeSide(iSide))) == 0)) || (IsPavement(sTo) && !IsPavement(sCell)))
			{
				continue;
			}
			bOurs = (psCell->uiGround == CG_Pavement) || ((psCell->uiLot != CITY_NONE) && (*mauiLots.Get(psCell->uiLot) != 0));
			puiToRoad = GetToRoad(sTo);
			puiFar = mauiFar.Get(mpcWays->GetCity()->GetLayout()->GetCellIndex(sTo.x, sTo.y));
			if (!bOurs || ((*puiToRoad != 0) && ((*puiFar != uiFar + 1) || IsPavement(sTo))) || !IsOpen(sCell, (ECitySide)iSide))
			{
				continue;
			}
			if (*puiToRoad == 0)
			{
				*puiFar = (uint16)(uiFar + 1);
				masCells.Add(&sTo);
			}
			*puiToRoad = (uint8)(*puiToRoad | (1 << GetOppositeSide(iSide)));
		}
	}
	masCells.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Which way it goes on to the road: the way that it's going already or, if it's to turn as soon as it can, another.
//
//////////////////////////////////////////////////////////////////////////
uint8 CDriveGround::PickSide(SInt32Vec2 sCell, uint8 uiAlong, bool bTurns)
{
	uint8	uiToRoad;
	uint8	uiSide;

	uiToRoad = *GetToRoad(sCell);
	if (((uiToRoad & (1 << uiAlong)) != 0) && (!bTurns || (uiToRoad == (1 << uiAlong))))
	{
		return uiAlong;
	}
	for (uiSide = 0; ((uiToRoad & (1 << uiSide)) == 0) || (uiSide == uiAlong); uiSide++)
	{
	}
	return uiSide;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room on that side of it too, with nothing between.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveGround::IsBeside(SInt32Vec2 sCell, uint8 uiSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)uiSide);
	return mpcWays->GetCity()->GetLayout()->IsInside(sBeside.x, sBeside.y) && (IsPavement(sCell) ? IsPavement(sBeside) : (IsDriven(sBeside) && !IsPavement(sBeside))) && IsOpen(sCell, (ECitySide)uiSide);
}


//////////////////////////////////////////////////////////////////////////
//
// How far to its right it keeps, from there on as far as it goes straight: half a game cell to one side or the other where that's in
// the middle of a lane that's two wide, or 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveGround::FindMiddle(SInt32Vec2 sCell, uint8 uiAlong)
{
	int32	iLeft;		//How many game cells only have room there.
	int32	iRight;
	bool	bLeft;
	bool	bRight;
	bool	bNoLeft;	//There's no room there somewhere on the way.
	bool	bNoRight;

	bNoLeft = false;
	bNoRight = false;
	iLeft = 0;
	iRight = 0;
	for (;;)
	{
		if (!mpcWays->GetCity()->GetLayout()->IsInside(sCell.x, sCell.y) || (mpcWays->GetCity()->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street))
		{
			break;
		}
		bLeft = IsBeside(sCell, (uint8)GetSideBefore(uiAlong));
		bRight = IsBeside(sCell, (uint8)GetSideAfter(uiAlong));
		if (!bLeft && !bRight)
		{
			return 0;
		}
		bNoLeft = bNoLeft || !bLeft;
		bNoRight = bNoRight || !bRight;
		iLeft += (bRight || IsPavement(sCell)) ? 0 : 1;
		iRight += (bLeft || IsPavement(sCell)) ? 0 : 1;
		if (PickSide(sCell, uiAlong, false) != uiAlong)
		{
			break;
		}
		sCell = GetBeside(sCell.x, sCell.y, (ECitySide)uiAlong);
	}
	if ((iRight > 0) && !bNoRight)
	{
		return TRAFFIC_CELL / 2;
	}
	return ((iLeft > 0) && !bNoLeft) ? -TRAFFIC_CELL / 2 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::Make(void)
{
	size	uiCells;

	uiCells = (size)mpcWays->GetCity()->GetLayout()->GetWidth() * mpcWays->GetCity()->GetLayout()->GetDepth();
	mauiToRoad.AddNum(uiCells);
	mauiToRoad.Zero();
	mauiFar.AddNum(uiCells);
	mauiFar.Zero();
	mauiFree.AddNum(uiCells);
	mauiFree.Zero();
	mauiOpen.AddNum(uiCells);
	mauiOpen.Zero();
	MarkLots();
	TakePlaces();
	FindFromRoads();
}


//////////////////////////////////////////////////////////////////////////
//
// Those that have a place to park.
//
//////////////////////////////////////////////////////////////////////////
void CDriveGround::MarkLots(void)
{
	SParkingPlace*	psPlace;
	size			ui;
	uint16			uiLot;

	mauiLots.AddNum(mpcWays->GetCity()->GetLayout()->GetLots()->NumElements() + 1);
	mauiLots.Zero();
	for (ui = 0; ui < mpcWays->GetCity()->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcWays->GetCity()->GetGrid()->GetParking()->Get(ui);
		uiLot = mpcWays->GetCity()->GetLayout()->GetCell(psPlace->uiX, psPlace->uiY)->uiLot;
		if (uiLot != CITY_NONE)
		{
			*mauiLots.Get(uiLot) = 1;
		}
	}
}

