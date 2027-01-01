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
#include "CityRides.h"
#include "CitySides.h"
#include "FootPaths.h"
#include "DriveWays.h"
#include "DriveFeet.h"
#include "ParkingPlaces.h"
#include "CityUnits.h"


#define FOOT_TURNS_APART	TRAFFIC_CELL				//How far it is from one turn to the next, and from a vehicle's middle to the nearest.
#define FOOT_ASIDE			(TRAFFIC_CELL * 7 / 10)		//From the middle of what's driven along, where there's the room.
#define FOOT_BY_DOOR		(TRAFFIC_CELL * 3 / 4)		//From a vehicle's middle, to its left.
#define FOOT_BY_SCOOTER		(TRAFFIC_CELL * 3 / 8)
#define FOOT_BY_BACK		TRAFFIC_CELL				//And as far back from there as its back is.
#define FOOT_ROUND			24		//Game cells farther than it looks that a walk may be, and still be short.
#define FOOT_AT_DOORS		60							//Ticks, with the code, and to get out again.
#define FOOT_HEADING		(TRAFFIC_CELL / 8)			//As far on as this is looked to for which way it goes.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveFeet::Init(CDriveWays* pcWays)
{
	mpcWays = pcWays;
	mpcGround = pcWays->GetGround();
	masFeet.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveFeet::Kill(void)
{
	masFeet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How whoever drives gets from the pavement to where a vehicle stands, and back: along the way that it's driven by, or straight to it at a
// kerb.  Nothing's driven to where nobody can walk.
//
//////////////////////////////////////////////////////////////////////////
void CDriveFeet::Make(void)
{
	SDriveFoot	sFoot;
	uint16		ui;

	for (ui = 0; ui < mpcWays->NumEnds(); ui++)
	{
		sFoot.sCell.Init(0, 0);
		sFoot.iTurns = 0;
		if (mpcWays->GetEnd(ui)->bOutside)
		{
			sFoot.sCell.Init(mpcWays->GetCity()->GetGrid()->GetParking()->Get(ui)->uiX, mpcWays->GetCity()->GetGrid()->GetParking()->Get(ui)->uiY);		//Nobody walks there.
			sFoot.iTurns = 1;
		}
		else if (mpcWays->IsReached(ui) && !(mpcWays->GetEnd(ui)->bKerb ? FindFootAtKerb(ui, &sFoot) : FindFootOfWay(ui, &sFoot)))
		{
			mpcWays->GetEnd(ui)->uiLane = CITY_NONE;
		}
		masFeet.Add(&sFoot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pavement beside its nose, or beside its tail, or that it stands on.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveFeet::FindFootAtKerb(uint16 uiPlace, SDriveFoot* psDest)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sTail;
	ECitySide		eLeft;

	psPlace = mpcWays->GetCity()->GetGrid()->GetParking()->Get(uiPlace);
	sTail = GetTailCell(psPlace);
	eLeft = GetSideBefore(psPlace->uiFacing);
	psDest->iTurns = 1;
	psDest->sCell = IsInScooterBay(mpcWays->GetCity()->GetLayout(), psPlace) ? SInt32Vec2(psPlace->uiX, psPlace->uiY) : GetBeside(psPlace->uiX, psPlace->uiY, eLeft);
	if (!mpcWays->GetPaths()->IsWalkable(psDest->sCell.x, psDest->sCell.y))
	{
		psDest->sCell = GetBeside(sTail.x, sTail.y, eLeft);
	}
	return mpcWays->GetPaths()->IsWalkable(psDest->sCell.x, psDest->sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the pavement that its way out comes to.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveFeet::FindFootOfWay(uint16 uiPlace, SDriveFoot* psDest)
{
	SDriveWay	sWay;
	SInt32Vec2	sSpot;
	SInt32Vec2	sHeading;
	int32		iAt;

	mpcWays->FindWayOut(uiPlace, &sWay);
	psDest->iTurns = 1;
	for (iAt = FOOT_TURNS_APART; iAt < sWay.iLength; iAt += FOOT_TURNS_APART)
	{
		mpcWays->GetSpot(&sWay, iAt, &sSpot, &sHeading);
		psDest->sCell.Init(sSpot.x / TRAFFIC_CELL, sSpot.y / TRAFFIC_CELL);
		if (mpcGround->IsPavement(psDest->sCell) && mpcWays->GetPaths()->IsWalkable(psDest->sCell.x, psDest->sCell.y))
		{
			return true;
		}
		psDest->iTurns++;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SDriveFoot* CDriveFeet::Get(uint16 uiPlace) { return masFeet.Get(uiPlace); }
SInt32Vec3 CDriveFeet::GetVehicleAt(uint16 uiPlace) { return GetParkedMiddle(mpcWays->GetCity()->GetGrid(), mpcWays->GetCity()->GetGrid()->GetParking()->Get(uiPlace)); }


//////////////////////////////////////////////////////////////////////////
//
// Where they walk to, in WALK_UNITS: the first is by the pavement and the last at the vehicle's door.  In between they keep to the side of
// what's driven along.  One more is at the corner of its back.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CDriveFeet::GetTurn(uint16 uiPlace, int32 iTurn)
{
	SParkingPlace*	psPlace;
	SDriveWay		sWay;
	SInt32Vec3		sTurn;
	SInt32Vec2		sSpot;
	SInt32Vec2		sOn;
	SInt32Vec2		sSide;
	SInt32Vec2		sHeading;
	int32			iAt;
	int32			iAside;

	if (iTurn >= Get(uiPlace)->iTurns - 1)
	{
		psPlace = mpcWays->GetCity()->GetGrid()->GetParking()->Get(uiPlace);
		sTurn = GetParkedMiddle(mpcWays->GetCity()->GetGrid(), psPlace);
		sSide = GetSideStep(GetSideBefore(psPlace->uiFacing));
		iAside = IsForScooters(psPlace->uiKeptFor) ? FOOT_BY_SCOOTER : FOOT_BY_DOOR;
		if (IsForScooters(psPlace->uiKeptFor) && (psPlace->iAside * (sSide.x + sSide.y) < 0) && !IsInScooterBay(mpcWays->GetCity()->GetLayout(), psPlace))
		{
			sSide.Init(-sSide.x, -sSide.y);		//The other of the two in the road is to its left.
		}
		sSpot.Init(sTurn.x + sSide.x * iAside, sTurn.y + sSide.y * iAside);
		if (iTurn == Get(uiPlace)->iTurns)
		{
			sSide = GetSideStep(GetOppositeSide(psPlace->uiFacing));
			sOn.Init(sSpot.x + sSide.x * FOOT_BY_BACK, sSpot.y + sSide.y * FOOT_BY_BACK);
			sSpot = mpcGround->HasThing(sOn.x / WALK_UNITS, sOn.y / WALK_UNITS) ? sSpot : sOn;
		}
	}
	else
	{
		mpcWays->FindWayOut(uiPlace, &sWay);
		iAt = (Get(uiPlace)->iTurns - 1 - iTurn) * FOOT_TURNS_APART;
		mpcWays->GetSpot(&sWay, iAt, &sSpot, &sHeading);
		mpcWays->GetSpot(&sWay, iAt + FOOT_HEADING, &sOn, &sHeading);
		sHeading.Init(sOn.x - sSpot.x, sOn.y - sSpot.y);
		sOn.Init(sSpot.x + sHeading.y * FOOT_ASIDE / FOOT_HEADING, sSpot.y - sHeading.x * FOOT_ASIDE / FOOT_HEADING);		//What's left of east is north.
		sSpot = mpcGround->HasThing(sOn.x / WALK_UNITS, sOn.y / WALK_UNITS) ? sSpot : sOn;
	}
	sTurn.Init(sSpot.x, sSpot.y, mpcWays->GetPaths()->GetRoom()->GetSurface(sSpot.x / WALK_UNITS, sSpot.y / WALK_UNITS));
	return sTurn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's hardly any farther than it looks on foot from there to a game cell of the streets.  Over a main road or a railway the next
// crossing can be a hundred game cells away.  Any of the city's threads may ask.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveFeet::IsWalkShort(uint16 uiPlace, SInt32Vec2 sTo)
{
	return !mpcWays->GetPaths()->IsWalkable(sTo.x, sTo.y) || mpcWays->GetPaths()->GetMeasures()->IsWithin(Get(uiPlace)->sCell, sTo, GetCellsApart(Get(uiPlace)->sCell, sTo) + FOOT_ROUND);
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells it is on foot from a vehicle that stands there to a game cell of the streets, with the way out of a car park.  INT32_MAX if it's
// more than iMost.  Any of the city's threads may ask.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveFeet::GetWalk(uint16 uiPlace, SInt32Vec2 sTo, int32 iMost)
{
	CFootMeasures*	pcMeasures;
	SDriveFoot*		psFoot;
	int32			iLeast;
	int32			iMiddle;

	psFoot = Get(uiPlace);
	pcMeasures = mpcWays->GetPaths()->GetMeasures();
	iLeast = GetCellsApart(psFoot->sCell, sTo);
	iMost -= psFoot->iTurns;
	if (iLeast > iMost)
	{
		return INT32_MAX;
	}
	if (!mpcWays->GetPaths()->IsWalkable(sTo.x, sTo.y))
	{
		return iLeast + psFoot->iTurns;
	}
	if (!pcMeasures->IsWithin(psFoot->sCell, sTo, iMost))
	{
		return INT32_MAX;
	}
	while (iLeast < iMost)
	{
		iMiddle = (iLeast + iMost) / 2;
		if (pcMeasures->IsWithin(psFoot->sCell, sTo, iMiddle))
		{
			iMost = iMiddle;
		}
		else
		{
			iLeast = iMiddle + 1;
		}
	}
	return iLeast + psFoot->iTurns;
}


//////////////////////////////////////////////////////////////////////////
//
// Of being driven from one place to park to another, by somebody who's at one game cell of the streets and going to another: as many ticks
// on foot as would be no worse.  INT32_MAX if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveFeet::GetTrouble(uint16 uiFrom, uint16 uiTo, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SDriveFoot*	psFrom;
	SDriveFoot*	psTo;
	int32		iTicks;

	iTicks = mpcWays->GetRoutes()->GetTicks(uiFrom, uiTo);
	if (iTicks == INT32_MAX)
	{
		return INT32_MAX;
	}
	psFrom = Get(uiFrom);
	psTo = Get(uiTo);
	return FOOT_AT_DOORS + (GetCellsApart(sFrom, psFrom->sCell) + psFrom->iTurns + psTo->iTurns + GetCellsApart(psTo->sCell, sTo)) * WALK_CELL_TICKS + DRIVE_AS_WALKED(DRIVE_LONGER(iTicks));
}

