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
#include "IndoorWays.h"
#include "IndoorDoors.h"


//////////////////////////////////////////////////////////////////////////
//
// How far along it from its middle is the nearest to a game cell, less than 0 to the north or the west.
//
//////////////////////////////////////////////////////////////////////////
int32 SStreetDoor::GetAlong(SInt32Vec2 sCell) const
{
	return Lesser(Greater(IsAlongX(uiSide) ? sCell.y - sOutside.y : sCell.x - sOutside.x, -(int32)uiBefore), (int32)uiAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// The two sides of it, so far along it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 SStreetDoor::GetInside(int32 iAlong) const { return SInt32Vec2(sInside.x + GetSideAlong(uiSide).x * iAlong * PATTERN_SIZE, sInside.y + GetSideAlong(uiSide).y * iAlong * PATTERN_SIZE); }
SInt32Vec2 SStreetDoor::GetOutside(int32 iAlong) const { return SInt32Vec2(sOutside.x + GetSideAlong(uiSide).x * iAlong, sOutside.y + GetSideAlong(uiSide).y * iAlong); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::Init(CIndoorWays* pcWays)
{
	mpcWays = pcWays;
	masDoors.Init();
	masRooms.Init();
	mauiCoreDoors.Init();
	mauiGroundDoors.Init();
	mauiYardDoors.Init();
	mauiRoofCores.Init();
	muiNoWay = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::Kill(void)
{
	mauiRoofCores.Kill();
	mauiYardDoors.Kill();
	mauiGroundDoors.Kill();
	mauiCoreDoors.Kill();
	masRooms.Kill();
	masDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The doors to the street of every lot that's divided, in the lots' order, and by which each of their rooms and stairs is got to.  Each
// thread finds those of its lots as if it had no others, so the doors are only numbered here.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::MakeLots(CCityThreads* pcThreads)
{
	SLotWaysShare	sShare;
	SLotRooms*		psLot;
	SLotDoors*		psDoors;
	size			ui;
	uint16			uiNone;
	int32			i;

	uiNone = CITY_NONE;
	for (ui = 0; ui < (size)mpcWays->GetGrid()->GetWidth() * mpcWays->GetGrid()->GetDepth(); ui++)
	{
		mauiGroundDoors.Add(&uiNone);
		mauiRoofCores.Add(&uiNone);
	}
	sShare.asLots.Init();
	for (ui = 0; ui < mpcWays->GetRooms()->NumLots(); ui++)
	{
		if (mpcWays->GetRooms()->IsDivided(ui))
		{
			psLot = mpcWays->GetRooms()->GetLot(ui);
			while (mauiCoreDoors.NumElements() < (size)psLot->uiFirstCore + psLot->uiCores)
			{
				mauiCoreDoors.Add(&uiNone);
			}
			sShare.asLots.Add()->uiLot = ui;
		}
	}
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acWays[i].Init(mpcWays->GetGrid(), mpcWays->GetRooms(), mpcWays->GetPaths(), &masRooms, &mauiCoreDoors, &mauiGroundDoors, &mauiRoofCores);
	}
	ShareAmong(pcThreads, CLotWays::ShareLots, &sShare, sShare.asLots.NumElements(), LOTS_EACH);
	for (ui = 0; ui < sShare.asLots.NumElements(); ui++)
	{
		psDoors = sShare.asLots.Get(ui);
		sShare.acWays[psDoors->iThread].AddTo(psDoors, &masDoors);
	}
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acWays[i].Kill();
	}
	sShare.asLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndoorDoors::NumDoors(void) const { return masDoors.NumElements(); }
SStreetDoor* CIndoorDoors::Get(size uiDoor) { return masDoors.Get(uiDoor); }
SRoomWay* CIndoorDoors::GetRoomWay(size uiRoom) { return masRooms.Get(uiRoom); }
size CIndoorDoors::NumCores(void) const { return mauiCoreDoors.NumElements(); }
size CIndoorDoors::NumNoWay(void) const { return muiNoWay; }


//////////////////////////////////////////////////////////////////////////
//
// The door to the street of whoever's somewhere, or CITY_NONE: on a stair too, as nobody stops there.  Somebody in a prison's yard goes out by
// the prison's, and somebody on a roof by the door of the stair that they came out onto it from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorDoors::GetDoorOf(SPlace sPlace)
{
	SInt32Vec2	sCell;
	uint16		uiRoom;
	uint16		uiLot;

	uiRoom = mpcWays->GetRoomAt(sPlace);
	if (uiRoom != CITY_NONE)
	{
		return masRooms.Get(uiRoom)->uiDoor;
	}
	if (GetRoofCore(sPlace) != CITY_NONE)
	{
		return *mauiCoreDoors.Get(GetRoofCore(sPlace));
	}
	uiLot = mpcWays->GetLotOf(sPlace);
	if ((uiLot != CITY_NONE) && (*mauiYardDoors.Get(uiLot) == CITY_NONE) && (GetPlaceStorey(sPlace) == 0))
	{
		sCell = GetPlaceCell(sPlace);
		return *mauiGroundDoors.Get((size)sCell.y * mpcWays->GetGrid()->GetWidth() + sCell.x);
	}
	return (uiLot != CITY_NONE) ? *mauiYardDoors.Get(uiLot) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair that whoever's on a roof came out onto it from, or CITY_NONE: for anywhere else too, and for a roof that no door opens onto.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorDoors::GetRoofCore(SPlace sPlace)
{
	CCityGrid*	pcGrid;
	SInt32Vec2	sCell;
	int32		iStorey;

	pcGrid = mpcWays->GetGrid();
	sCell = GetPlaceCell(sPlace);
	iStorey = GetPlaceStorey(sPlace);
	if ((iStorey <= 0) || (iStorey == CITY_PLACE_INSIDE) || !pcGrid->IsInside(sCell.x, sCell.y) || (mpcWays->GetRoomAt(sPlace) != CITY_NONE))
	{
		return CITY_NONE;
	}
	if ((pcGrid->GetStoreyLevel(sCell.x, sCell.y, iStorey) >= pcGrid->GetLevels(sCell.x, sCell.y)) || (pcGrid->GetStoreyLevel(sCell.x, sCell.y, iStorey + 1) < pcGrid->GetLevels(sCell.x, sCell.y)))
	{
		return CITY_NONE;		//It's not the roof's storey.
	}
	return *mauiRoofCores.Get((size)sCell.y * pcGrid->GetWidth() + sCell.x);
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the street by a place's door, or the place's own if it's out there already.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorDoors::GetStreetCell(SPlace sPlace)
{
	uint16	uiDoor;

	uiDoor = GetDoorOf(sPlace);
	return (uiDoor != CITY_NONE) ? Get(uiDoor)->sOutside : GetPlaceCell(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Of each lot that's divided into rooms.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::Make(CCityThreads* pcThreads)
{
	SRoomWay	sNone;
	size		ui;

	sNone.uiCore = CITY_NONE;
	sNone.uiDoor = CITY_NONE;
	for (ui = 0; ui < mpcWays->GetRooms()->NumRooms(); ui++)
	{
		masRooms.Add(&sNone);
	}
	MakeLots(pcThreads);
	MakeYards();
	CountNoWay();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::MakeYards(void)
{
	size	ui;
	uint16	uiNone;

	uiNone = CITY_NONE;
	for (ui = 0; ui < mpcWays->GetRooms()->NumLots(); ui++)
	{
		mauiYardDoors.Add(&uiNone);
	}
	for (ui = 0; ui < mpcWays->GetRooms()->NumRooms(); ui++)
	{
		if ((mpcWays->GetRooms()->GetRoom(ui)->uiKind == RK_PrisonCell) && (masRooms.Get(ui)->uiDoor != CITY_NONE))
		{
			*mauiYardDoors.Get(mpcWays->GetRooms()->GetRoom(ui)->uiLot) = masRooms.Get(ui)->uiDoor;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A store may be shut up.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorDoors::CountNoWay(void)
{
	uint8	uiKind;
	size	ui;

	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		uiKind = mpcWays->GetRooms()->GetRoom(ui)->uiKind;
		muiNoWay += ((masRooms.Get(ui)->uiDoor == CITY_NONE) && (uiKind != RK_Core) && (uiKind != RK_Store)) ? 1 : 0;
	}
}

