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
#include "CityRooms.h"
#include "CityWalkers.h"
#include "CityUnits.h"


#define KNOCK_FAR	(4 * WALK_UNITS)	//How near they come to where somebody else's rooms begin.


//////////////////////////////////////////////////////////////////////////
//
// Whose door they've to knock at on the way they're going, or CITY_NONE to go in.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetKnocks(uint16 uiWho, uint16 uiUnit)
{
	Get(uiWho)->uiKnocks = uiUnit;
	Get(uiWho)->uiKnocked = 0;
}
void CCityWalkers::SetStranger(uint16 uiWho, bool bStranger) { Get(uiWho)->bStranger = bStranger; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsInUnit(SInt32Vec2 sWalk, int32 iStorey, uint16 uiUnit)
{
	uint16	uiRoom;

	uiRoom = mpcWays->GetRoomAt(MakeCityPlace(SInt32Vec2(sWalk.x / WALK_UNITS, sWalk.y / WALK_UNITS), iStorey));
	return (uiRoom != CITY_NONE) && (mpcWays->GetHomeOf(uiRoom) == uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've come to a door that they've to be let in at.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldAtDoor(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;
	SInt32Vec3		sLine;
	SInt32Vec2		sAt;
	SInt32Vec2		sTo;
	size			ui;
	int32			iLeft;		//Of KNOCK_FAR.
	int32			iFar;

	if ((psWalker->uiKnocks == CITY_NONE) || (psWalker->uiLeg != WK_Indoors) || (psWalker->iHidden != 0))
	{
		return false;
	}
	sLine = psWalker->GetLine();
	sAt.Init(sLine.x, sLine.y);
	sTo.Init(psWalker->sNext.x, psWalker->sNext.y);
	if (IsInUnit(sAt, psWalker->iStorey, psWalker->uiKnocks))
	{
		return false;		//They're in already.
	}
	iLeft = KNOCK_FAR;
	for (ui = (size)psWalker->uiStep + 1; ; ui++)
	{
		iFar = Greater(abs(sTo.x - sAt.x), abs(sTo.y - sAt.y));
		if (iFar >= iLeft)
		{
			sTo.Init(sAt.x + (sTo.x - sAt.x) * iLeft / iFar, sAt.y + (sTo.y - sAt.y) * iLeft / iFar);
		}
		if (IsInUnit(sTo, psWalker->iStorey, psWalker->uiKnocks))
		{
			return true;
		}
		iLeft -= iFar;
		psStep = (ui < psWalker->asIndoors.NumElements()) ? psWalker->asIndoors.Get(ui) : NULL;
		if ((iLeft <= 0) || (psStep == NULL) || (psStep->iStorey != psWalker->iStorey))
		{
			return false;
		}
		sAt = sTo;
		sTo.Init(psStep->sPlace.x * WALK_UNITS + WALK_UNITS / 2, psStep->sPlace.y * WALK_UNITS + WALK_UNITS / 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tick more of standing at it, if they do.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::KnockAtDoor(SCityWalker* psWalker)
{
	if (!IsHeldAtDoor(psWalker))
	{
		return false;
	}
	psWalker->uiKnocked = (uint16)Lesser(psWalker->uiKnocked + 1, UINT16_MAX);
	return true;
}
