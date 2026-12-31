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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityLayout.h"
#include "CityPlaces.h"
#include "CityRooms.h"
#include "DoorDetours.h"
#include "FootPaths.h"


#define DETOUR_NEAR		32		//Game cells off that the ways are looked for to,
#define DETOUR_MOST		96		//and how long they are at most.
#define DETOUR_STAIRS	0x10000	//More than any room is.
#define DETOUR_NONE		0xffffffff


//////////////////////////////////////////////////////////////////////////
//
// In a straight line, in LINE_PARTS of what they're in.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLineFar(SInt32Vec2 sOne, SInt32Vec2 sOther)
{
	return SquareRoot(((sOne.x - sOther.x) * (sOne.x - sOther.x) + (sOne.y - sOther.y) * (sOne.y - sOther.y)) * LINE_PARTS * LINE_PARTS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Init(void)
{
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRooms = NULL;
	muiSearch = 0;
	masInsides.Init();
	masSteps.Init();
	masDetours.Init();
	mauiSeen.Init();
	masReached.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Kill(void)
{
	masReached.Kill();
	mauiSeen.Kill();
	masDetours.Kill();
	masSteps.Kill();
	masInsides.Kill();
	mpcRooms = NULL;
	mpcWays = NULL;
	mpcPaths = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRooms* pcRooms)
{
	size	ui;

	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRooms = pcRooms;
	masInsides.AddNum(DETOUR_INSIDES);
	for (ui = 0; ui < DETOUR_INSIDES; ui++)
	{
		masInsides.Get(ui)->uiFrom = DETOUR_NONE;
	}
	masDetours.AddNum(pcWays->GetDoors()->NumDoors());
	masDetours.Zero();
	mauiSeen.AddNum((size)pcPaths->GetLayout()->GetWidth() * pcPaths->GetLayout()->GetDepth());
	mauiSeen.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
// For somebody who goes from outside a door to a game cell that's farther off than what's looked at.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetLonger(uint16 uiDoor, SInt32Vec2 sTo)
{
	SDoorDetours*	psDetours;
	SInt32Vec2		sStreet;

	sStreet = mpcWays->GetDoors()->Get(uiDoor)->sOutside;
	psDetours = masDetours.Get(uiDoor);
	if (!psDetours->bFound)
	{
		Find(psDetours, sStreet);
	}
	return psDetours->auiLonger[GetWayOff(sStreet, sTo)];
}


//////////////////////////////////////////////////////////////////////////
//
// From somewhere in a door's building to the middle of it.  Whoever's upstairs comes down by the same stair whichever door it is, so that it's from there, and
// otherwise from the middle of their room.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetLongerInside(SPlace sPlace, uint16 uiDoor)
{
	SInsideDetour*	psInside;
	SCityRoom*		psRoom;
	uint32			uiFrom;
	uint16			uiCore;

	uiCore = (GetPlaceStorey(sPlace) != 0) ? mpcWays->GetCoreOf(sPlace) : (uint16)CITY_NONE;
	uiFrom = (uiCore != CITY_NONE) ? DETOUR_STAIRS + uiCore : mpcWays->GetRoomAt(sPlace);
	if ((uiCore == CITY_NONE) && ((GetPlaceStorey(sPlace) != 0) || (uiFrom == CITY_NONE)))
	{
		return FindInside(sPlace, uiDoor);
	}
	psInside = masInsides.Get(HashMix32(uiFrom + HashMix32(uiDoor)) % DETOUR_INSIDES);
	if ((psInside->uiFrom != uiFrom) || (psInside->uiDoor != uiDoor))
	{
		if (uiCore != CITY_NONE)
		{
			sPlace = MakeCityPlace(mpcWays->GetGroundFine(sPlace), 0);
		}
		else
		{
			psRoom = mpcRooms->GetRoom(uiFrom);
			sPlace = MakeCityPlace(SInt32Vec2((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2), 0);
		}
		psInside->iLonger = FindInside(sPlace, uiDoor);
		psInside->uiFrom = uiFrom;
		psInside->uiDoor = uiDoor;
	}
	return psInside->iLonger;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::FindInside(SPlace sFrom, uint16 uiDoor)
{
	SPlace	sInside;
	int32	iFar;

	sInside = MakeCityPlace(mpcWays->GetDoors()->Get(uiDoor)->sInside, 0);
	iFar = GetWalked(sFrom, sInside);
	return (iFar != DETOUR_NO_WAY) ? iFar - mpcWays->GetFarByStair(sFrom, sInside) : DETOUR_NO_WAY;
}


//////////////////////////////////////////////////////////////////////////
//
// From one place in a building to another by the way that's walked, in fine cells, with the stairs or the lift.  DETOUR_NO_WAY if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetWalked(SPlace sFrom, SPlace sTo)
{
	SInt32Vec2	sAt;
	size		ui;
	int32		iFar;

	if (!mpcWays->FindWay(&masSteps, sFrom, sTo))
	{
		return DETOUR_NO_WAY;
	}
	iFar = 0;
	sAt = GetPlaceFine(sFrom);
	for (ui = 0; ui < masSteps.NumElements(); ui++)
	{
		iFar += GetLineFar(sAt, masSteps.Get(ui)->sPlace);
		sAt = masSteps.Get(ui)->sPlace;
	}
	return iFar / LINE_PARTS + mpcWays->GetFar(sFrom, sTo) - GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Goes over everywhere that can be walked to, the nearest first, until it's DETOUR_NEAR off, and keeps the least that any way is longer than it looks to there.  Where nothing is one way off it's as long as that by the nearest way beside it.
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Find(SDoorDetours* psDetours, SInt32Vec2 sStreet)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sBeside;
	uint16		auiLonger[DETOUR_WAYS];
	size		ui;
	size		uiEnd;
	int32		iFar;
	int32		iOff;
	int32		i;

	for (i = 0; i < DETOUR_WAYS; i++)
	{
		auiLonger[i] = (DETOUR_MOST - DETOUR_NEAR) * PATTERN_SIZE;
	}
	muiSearch++;
	masReached.ReInit();
	Come(sStreet);
	ui = 0;
	for (iFar = 0; (iFar < DETOUR_MOST) && (ui < masReached.NumElements()); iFar++)
	{
		uiEnd = masReached.NumElements();
		for (; ui < uiEnd; ui++)
		{
			sCell = *masReached.Get(ui);
			iOff = GetCellsApart(sStreet, sCell);
			if (iOff >= DETOUR_NEAR)
			{
				i = GetWayOff(sStreet, sCell);
				auiLonger[i] = (uint16)Lesser((int32)auiLonger[i], (iFar - iOff) * PATTERN_SIZE);
				continue;
			}
			for (i = 0; i < CS_Max; i++)
			{
				sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)i);
				if (mpcPaths->IsWalkable(sBeside.x, sBeside.y) && mpcPaths->CanStep(sCell.x, sCell.y, sBeside.x, sBeside.y))
				{
					Come(sBeside);
				}
			}
		}
	}
	for (i = 0; i < DETOUR_WAYS; i++)
	{
		psDetours->auiLonger[i] = (uint16)Lesser((int32)auiLonger[i], Lesser((int32)auiLonger[(i + 1) % DETOUR_WAYS], (int32)auiLonger[(i + DETOUR_WAYS - 1) % DETOUR_WAYS]) + PATTERN_SIZE * DETOUR_NEAR / 4);
	}
	psDetours->bFound = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Come(SInt32Vec2 sCell)
{
	uint32*	puiSeen;

	puiSeen = mauiSeen.Get(mpcPaths->GetLayout()->GetCellIndex(sCell.x, sCell.y));
	if (*puiSeen != muiSearch)
	{
		*puiSeen = muiSearch;
		masReached.Add(&sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the DETOUR_WAYS it is, one beside the other all the way round.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetWayOff(SInt32Vec2 sFrom, SInt32Vec2 sTo) const
{
	int32	x;
	int32	y;
	bool	bAlongX;

	x = sTo.x - sFrom.x;
	y = sTo.y - sFrom.y;
	bAlongX = abs(x) >= abs(y);
	if (y >= 0)
	{
		return (x >= 0) ? (bAlongX ? 0 : 1) : (bAlongX ? 3 : 2);
	}
	return (x < 0) ? (bAlongX ? 4 : 5) : (bAlongX ? 7 : 6);
}

