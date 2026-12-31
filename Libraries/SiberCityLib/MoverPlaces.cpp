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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "FootPaths.h"
#include "MoverPlaces.h"
#include "CityUnits.h"


#define MOVER_SORT_SHIFT	24
#define MOVER_LONG_AGO		64		//Ticks.  What was before that says nothing.
#define PERSON_FARTHEST		48		//WALK_UNITS that one can go in a tick: anything farther, and they were put there.
#define VEHICLE_FARTHEST	320
#define LIFT_FARTHEST		128
#define MOVER_SETTLES		(WALK_UNITS * 2)	//And what somebody shifts by as they sit down, or a car as it pulls out.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 MakeMover(EMoverSort eSort, uint32 uiNumber) { return ((uint32)eSort << MOVER_SORT_SHIFT) | uiNumber; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareMoverPlaces(const void* pvLeft, const void* pvRight)
{
	uint32	uiLeft;
	uint32	uiRight;

	uiLeft = ((const SMoverPlace*)pvLeft)->uiMover;
	uiRight = ((const SMoverPlace*)pvRight)->uiMover;
	return (uiLeft < uiRight) ? -1 : ((uiLeft > uiRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMoverPlaces::Init(void)
{
	masBefore.Init();
	masNow.Init();
	miTicks = -1;
	miGone = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMoverPlaces::Kill(void)
{
	masNow.Kill();
	masBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMoverPlaces::Begin(int32 iTicks)
{
	if (iTicks != miTicks)
	{
		masBefore.ReInit();
		miGone = iTicks - miTicks;
		if ((miTicks >= 0) && (miGone > 0) && (miGone <= MOVER_LONG_AGO))
		{
			masBefore.Copy(&masNow);
		}
		miTicks = iTicks;
	}
	masNow.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMoverPlaces::Keep(uint32 uiMover, SInt32Vec3 sPlace)
{
	SMoverPlace	sKept;

	sKept.uiMover = uiMover;
	sKept.sPlace = sPlace;
	masNow.InsertIntoSorted(CompareMoverPlaces, &sKept, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CMoverPlaces::GetBack(uint32 uiMover, SInt32Vec3 sPlace)
{
	SMoverPlace	sWanted;
	SInt32Vec3	sBack;
	EMoverSort	eSort;
	int32		iFarthest;
	size		uiPlace;

	sBack.Init(0, 0, 0);
	sWanted.uiMover = uiMover;
	if ((uiMover == MOVER_NOBODY) || !masBefore.FindInSorted(&sWanted, CompareMoverPlaces, &uiPlace))
	{
		return sBack;
	}
	eSort = (EMoverSort)(uiMover >> MOVER_SORT_SHIFT);
	iFarthest = ((eSort == MVS_Vehicle) ? VEHICLE_FARTHEST : (((eSort == MVS_Lift) || (eSort == MVS_Cradle)) ? LIFT_FARTHEST : PERSON_FARTHEST)) * miGone + MOVER_SETTLES;
	sWanted = *masBefore.Get(uiPlace);
	sWanted.sPlace.x -= sPlace.x;
	sWanted.sPlace.y -= sPlace.y;
	sWanted.sPlace.z -= sPlace.z;
	return ((abs(sWanted.sPlace.x) <= iFarthest) && (abs(sWanted.sPlace.y) <= iFarthest) && (abs(sWanted.sPlace.z) <= iFarthest)) ? sWanted.sPlace : sBack;
}

