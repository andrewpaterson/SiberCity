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
#include "CityPlaces.h"
#include "CityGrid.h"
#include "DoorDetours.h"


#define DETOUR_STAIRS	0x80000000	//More than any game cell is.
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
	mpcWays = NULL;
	masInsides.Init();
	masSteps.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Kill(void)
{
	masSteps.Kill();
	masInsides.Kill();
	mpcWays = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorDetours::Make(CIndoorWays* pcWays)
{
	size	ui;

	mpcWays = pcWays;
	masInsides.AddNum(DETOUR_INSIDES);
	for (ui = 0; ui < DETOUR_INSIDES; ui++)
	{
		masInsides.Get(ui)->uiFrom = DETOUR_NONE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From somewhere in a door's building to so far along the inside of it, in fine cells, with the stairs or the lift, if they can go straight to it on the ground
// storey: it's never less than this, and GetLonger more where there are walls in the way.  Whoever's upstairs comes down by the same stair whichever door it is.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetLeastTo(SPlace sPlace, uint16 uiDoor, int32 iAlong)
{
	SInt32Vec2	sFoot;
	int32		iDown;

	sFoot = mpcWays->GetGroundFine(sPlace);
	iDown = (GetCoreDown(sPlace) != CITY_NONE) ? mpcWays->GetFar(sPlace, MakeCityPlace(sFoot, 0)) : 0;
	return iDown + GetLineFar(sFoot, mpcWays->GetDoors()->Get(uiDoor)->GetInside(iAlong)) / LINE_PARTS;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair or the lift that they come down by, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CDoorDetours::GetCoreDown(SPlace sPlace) { return (GetPlaceStorey(sPlace) != 0) ? mpcWays->GetCoreOf(sPlace) : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// How much longer than that the way is that's walked, or DETOUR_NO_WAY.  It's to the middle of the door, from the foot of the stair for whoever's upstairs, and
// otherwise as from the middle of the game cell they're in.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetLonger(SPlace sPlace, uint16 uiDoor)
{
	SInsideDetour*	psInside;
	SInt32Vec2		sCell;
	uint32			uiFrom;
	uint16			uiCore;

	uiCore = GetCoreDown(sPlace);
	if ((uiCore == CITY_NONE) && (GetPlaceStorey(sPlace) != 0))
	{
		return FindLonger(sPlace, uiDoor);
	}
	sCell = GetPlaceCell(sPlace);
	uiFrom = (uiCore != CITY_NONE) ? DETOUR_STAIRS + uiCore : (uint32)(sCell.y * mpcWays->GetGrid()->GetWidth() + sCell.x);
	psInside = masInsides.Get(HashMix32(uiFrom + HashMix32(uiDoor)) % DETOUR_INSIDES);
	if ((psInside->uiFrom != uiFrom) || (psInside->uiDoor != uiDoor))
	{
		sPlace = (uiCore != CITY_NONE) ? MakeCityPlace(mpcWays->GetGroundFine(sPlace), 0) : MakeCellPlace(sCell);
		psInside->iLonger = FindLonger(sPlace, uiDoor);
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
int32 CDoorDetours::FindLonger(SPlace sFrom, uint16 uiDoor)
{
	SPlace	sInside;
	int32	iFar;

	sInside = MakeCityPlace(mpcWays->GetDoors()->Get(uiDoor)->sInside, 0);
	iFar = GetWalked(sFrom, sInside);
	return (iFar != DETOUR_NO_WAY) ? Greater(iFar - GetLineFar(GetPlaceFine(sFrom), GetPlaceFine(sInside)) / LINE_PARTS, 0) : DETOUR_NO_WAY;
}


//////////////////////////////////////////////////////////////////////////
//
// What GetWalked can't be less than.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorDetours::GetLeast(SPlace sFrom, SPlace sTo)
{
	return GetLineFar(GetPlaceFine(sFrom), GetPlaceFine(sTo)) / LINE_PARTS + mpcWays->GetFar(sFrom, sTo) - GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(sTo));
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
