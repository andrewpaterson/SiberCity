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
#include "AreaMover.h"
#include "CityBehaviour.h"
#include "CityUnits.h"
#include "PersonPreview.h"


static_assert(WALK_UNITS == DEPTH_UNITS, "How near somebody or a vehicle is, is where they are in WALK_UNITS, x and y added up.");


//////////////////////////////////////////////////////////////////////////
//
// Of nothing yet.
//
//////////////////////////////////////////////////////////////////////////
void SAreaMover::Init(void)
{
	pcPicture = NULL;
	pcDepths = NULL;
	sCorner.Init(0, 0);
	iDepth = 0;
	bLong = false;
	uiWho = BEHAVIOUR_NONE;
	uiVehicle = BEHAVIOUR_NONE;
	uiDriver = BEHAVIOUR_NONE;
	uiDriven = BEHAVIOUR_NONE;
	uiAtWheel = BEHAVIOUR_NONE;
	pcWithin = NULL;
	pcSeats = NULL;
	iSeats = 0;
	bAround = false;
	sWithin.Init(0, 0);
	pcGlass = NULL;
	iGlass = 0;
	bHangs = false;
	bMark = false;
	iRows = 0;
	uiMover = MOVER_NOBODY;
	sPlace.Init(0, 0, 0);
	sBack.Init(0, 0, 0);
	uiLiftCar = LIFT_CAR_NONE;
	uiParts = 0;
	uiFirst = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a picture whose upper left is there on the area, at a place.  The room it takes is still to be said.
//
//////////////////////////////////////////////////////////////////////////
void SAreaMover::Init(CColourPicture* pcColours, CDepthPicture* pcNear, SInt32Vec2 sUpperLeft, SInt32Vec3 sAt)
{
	Init();
	pcPicture = pcColours;
	pcDepths = pcNear;
	sCorner = sUpperLeft;
	iDepth = sAt.x + sAt.y;
	sPlace = sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place, someone's feet or a vehicle's middle, is on the area's
// picture.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sFeet;

	sNorth = pArea->GetPlace(0, 0, 0);
	sFeet = GetWalkScreenPlace(sPlace);
	sFeet.x += sNorth.x;
	sFeet.y += sNorth.y;
	return sFeet;
}

