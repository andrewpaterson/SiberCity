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
//////////////////////////////////////////////////////////////////////////
//
// Homes that are got into by a window that somebody left open.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"


#define BARS_PRICE		70
#define BARS_KEEPS		60		//They don't have them put on with less than this left.
#define BARS_CHANCE		75		//Of 100 who can pay for them, how many do.


//////////////////////////////////////////////////////////////////////////
//
// The first that's open and can be got in at from the street, or CITY_WINDOW_NONE.  psDest may be NULL.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBurglaries::FindWindowInto(uint16 uiUnit, SWindowClimb* psDest)
{
	SWindowClimb	sClimb;
	SCityHome*		psUnit;
	CCityWindows*	pcWindows;
	uint32			uiWindow;
	uint32			uiFound;
	uint16			uiRoom;

	if (uiUnit == CITY_NONE)
	{
		return CITY_WINDOW_NONE;
	}
	psUnit = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit);
	pcWindows = mpcPeople->GetWindows()->GetWindows();
	uiFound = CITY_WINDOW_NONE;
	sClimb.Init();
	for (uiRoom = psUnit->uiFirstRoom; (uiFound == CITY_WINDOW_NONE) && (uiRoom < psUnit->uiFirstRoom + psUnit->uiRooms); uiRoom++)
	{
		if ((mpcPeople->GetWindows()->NumOpenIn(uiRoom) == 0) || (mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiHome != uiUnit))
		{
			continue;
		}
		for (uiWindow = pcWindows->GetFirst(uiRoom); (uiFound == CITY_WINDOW_NONE) && (uiWindow < pcWindows->GetFirst(uiRoom) + pcWindows->NumIn(uiRoom)); uiWindow++)
		{
			if (mpcPeople->GetWindows()->IsOpen(uiWindow) && !mpcPeople->GetWindows()->IsBarred(uiWindow) && FindWindowClimb(mpcPeople->GetParts()->pcCity, mpcPeople->GetParts()->pcWays, mpcPeople->GetParts()->pcPaths, pcWindows->Get(uiWindow), (psDest != NULL) ? psDest : &sClimb))
			{
				uiFound = uiWindow;
			}
		}
	}
	sClimb.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're about to go in at one, from out of doors.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBurglaries::FindClimbOf(uint16 uiWho, SPlace sFrom, SPlace sTo, SWindowClimb* psDest)
{
	SCrime*	psCrime;
	uint16	uiUnit;

	psCrime = mpcPeople->GetCrimes()->FindBy(uiWho);
	if ((psCrime == NULL) || (psCrime->uiKind != CRM_Burglary) || (psCrime->uiWho != uiWho) || (psCrime->uiState != CRS_At) || (GetPlaceStorey(sFrom) != 0) || (mpcPeople->GetRoomAt(sFrom) != CITY_NONE))
	{
		return false;
	}
	uiUnit = mpcPeople->GetArea(psCrime->uiWhat)->uiHome;
	return (uiUnit != CITY_NONE) && (mpcPeople->GetDoors()->GetUnitAt(sTo) == uiUnit) && (FindWindowInto(uiUnit, psDest) != CITY_WINDOW_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Under the window that they mean to get in at, or by the door if there's none.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBurglaries::GetOutsideFor(SCrime* psCrime)
{
	SWindowClimb	sClimb;
	SPlace			sPlace;

	sPlace = GetOutsideOf(psCrime->uiWhat);
	if (psCrime->uiKind == CRM_Burglary)
	{
		sClimb.Init();
		sPlace = (FindWindowInto(mpcPeople->GetArea(psCrime->uiWhat)->uiHome, &sClimb) != CITY_WINDOW_NONE) ? MakeCellPlace(sClimb.sStreet) : sPlace;
		sClimb.Kill();
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// What was open when they came home to it is how it was done.  They shut it, and mostly have bars put on if they can pay for them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBurglaries::MakeWindowsSafe(uint16 uiWhat)
{
	uint32	uiWindow;
	uint16	uiHousehold;
	uint16	uiUnit;
	bool	bBars;

	uiUnit = mpcPeople->GetArea(uiWhat)->uiHome;
	uiWindow = FindWindowInto(uiUnit, NULL);
	if (uiWindow == CITY_WINDOW_NONE)
	{
		return;
	}
	bBars = true;
	if (uiWhat < mpcPeople->GetParts()->pcHomes->NumDwellings())
	{
		uiHousehold = mpcPeople->GetHouseholds()->GetDwelling(uiWhat)->uiHousehold;
		bBars = (uiHousehold != BEHAVIOUR_NONE) && (HashMix32(((uint32)mpcPeople->GetDay() << 16) + uiHousehold) % 100 < BARS_CHANCE) && (mpcPeople->GetHouseholds()->Get(uiHousehold)->iMoney >= BARS_PRICE + BARS_KEEPS) && mpcPeople->PayFor(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst, BARS_PRICE);
	}
	if (bBars)
	{
		BarWindows(uiUnit);
	}
	for (; uiWindow != CITY_WINDOW_NONE; uiWindow = FindWindowInto(uiUnit, NULL))
	{
		mpcPeople->GetRoomAir()->OpenWindow(uiWindow, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of its that can be got at from outside.
//
//////////////////////////////////////////////////////////////////////////
void CCityBurglaries::BarWindows(uint16 uiUnit)
{
	SCityHome*		psUnit;
	CCityWindows*	pcWindows;
	uint32			uiWindow;
	uint32			uiEnd;
	uint16			uiLast;

	psUnit = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit);
	pcWindows = mpcPeople->GetWindows()->GetWindows();
	uiLast = (uint16)(psUnit->uiFirstRoom + psUnit->uiRooms - 1);
	uiEnd = pcWindows->GetFirst(uiLast) + pcWindows->NumIn(uiLast);
	for (uiWindow = pcWindows->GetFirst(psUnit->uiFirstRoom); uiWindow < uiEnd; uiWindow++)
	{
		if (((pcWindows->Get(uiWindow)->uiFlags & (WINDOW_LOW | WINDOW_BY_ESCAPE)) != 0) && (mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(pcWindows->Get(uiWindow)->uiRoom)->uiHome == uiUnit))
		{
			mpcPeople->GetWindows()->Bar(uiWindow);
		}
	}
}

