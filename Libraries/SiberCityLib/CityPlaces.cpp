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
#include "CityPlaces.h"
#include "FinePattern.h"


#define PLACE_MASK	((1 << CITY_PLACE_BITS) - 1)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPlace MakeCityPlace(SInt32Vec2 sFine, int32 iStorey)
{
	SPlace	sPlace;
	uint32	uiPlace;

	uiPlace = (uint32)(sFine.x & PLACE_MASK) | ((uint32)(sFine.y & PLACE_MASK) << CITY_PLACE_BITS) | ((uint32)iStorey << (2 * CITY_PLACE_BITS));
	sPlace.Init((uint16)uiPlace, (uint16)(uiPlace >> 16));
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a game cell.
//
//////////////////////////////////////////////////////////////////////////
SPlace MakeCellPlace(SInt32Vec2 sCell, int32 iStorey) { return MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2), iStorey); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPlaceFine(SPlace sPlace)
{
	uint32	uiPlace;

	uiPlace = sPlace.uiLow | ((uint32)sPlace.uiHigh << 16);
	return SInt32Vec2((int32)(uiPlace & PLACE_MASK), (int32)((uiPlace >> CITY_PLACE_BITS) & PLACE_MASK));
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell it's in.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPlaceCell(SPlace sPlace)
{
	SInt32Vec2	sFine;

	sFine = GetPlaceFine(sPlace);
	return SInt32Vec2(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetPlaceStorey(SPlace sPlace)
{
	return sPlace.uiHigh >> (2 * CITY_PLACE_BITS - 16);
}


//////////////////////////////////////////////////////////////////////////
//
// How far one cell is from another, going only along x and along y: game cells or
// fine ones.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCellsApart(SInt32Vec2 sOne, SInt32Vec2 sOther) { return abs(sOne.x - sOther.x) + abs(sOne.y - sOther.y); }


//////////////////////////////////////////////////////////////////////////
//
// Inside a lot's building that can't be gone into yet: it's by its door that they're near anyone.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetInsideOf(const SCityLot* psLot)
{
	return MakeCellPlace(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY), CITY_PLACE_INSIDE);
}


//////////////////////////////////////////////////////////////////////////
//
// The lot whose inside a place is, as those are that can't be gone into: it's by the lot's door, out in the street.
// CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 FindLotInside(CArrayTemplate<SCityLot>* pasLots, SPlace sPlace)
{
	size	ui;

	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		if (GetInsideOf(pasLots->Get(ui)).Is(sPlace))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}

