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
#include "BuildingPatterns.h"
#include "FineKind.h"
#include "RoomParts.h"


#define ROOM_OPEN_LEAST	18						//Of the 36 fine cells inside its walls, those clear at the top of a room.


//////////////////////////////////////////////////////////////////////////
//
// Whether an outside wall is along that side of the pattern.  Its ends don't
// say so, as they may be another wall's.
//
//////////////////////////////////////////////////////////////////////////
bool HasOutsideWall(const SFinePattern* psPattern, ECitySide eSide)
{
	uint16	uiKind;
	int32	i;
	int32	x;
	int32	y;
	int32	z;

	for (z = FLOOR_SURFACE_Z + 1; z < PATTERN_SIZE; z++)
	{
		for (i = 1; i < PATTERN_SIZE - 1; i++)
		{
			GetSidePlace(eSide, i, 0, &x, &y);
			uiKind = psPattern->auiKinds[GetFineIndex(x, y, z)];
			if ((uiKind != FK_Air) && ((GetFineKind(uiKind)->uiFlags & KIND_INSIDE) == 0))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room between its walls: it isn't solid.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOpen(const SFinePattern* psPattern)
{
	int32	iOpen;
	int32	x;
	int32	y;

	iOpen = 0;
	for (y = 1; y < PATTERN_SIZE - 1; y++)
	{
		for (x = 1; x < PATTERN_SIZE - 1; x++)
		{
			iOpen += (psPattern->auiKinds[GetFineIndex(x, y, PATTERN_SIZE - 1)] == FK_Air) ? 1 : 0;
		}
	}
	return iOpen >= ROOM_OPEN_LEAST;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of a stair is in it.  Its steps, its banisters and what holds it up go along the pattern's sides as an outside
// wall does, but they aren't cut off low as one is: the next pattern has the rest of the flight.
//
//////////////////////////////////////////////////////////////////////////
static bool HasSteps(const SFinePattern* psPattern)
{
	size	ui;

	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		if (IsIndoorStair(psPattern->auiKinds[ui]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the last step of the flight below is in it, which goes along one of its far sides.  That's all of a flight there is in it but for
// the banisters.
//
//////////////////////////////////////////////////////////////////////////
static bool HasLastStep(const SFinePattern* psPattern)
{
	return IsIndoorTread(psPattern->auiKinds[GetFineIndex(PATTERN_SIZE / 2, 0, 0)]) || IsIndoorTread(psPattern->auiKinds[GetFineIndex(0, PATTERN_SIZE / 2, 0)]);
}


//////////////////////////////////////////////////////////////////////////
//
// How high the doorway along that side of the pattern goes, in fine cells, or -1 if there isn't one.  One with no door in it is a frame.  A
// shutter that goes up is one if it's as wide as its game cell: a shop has one over its window that isn't.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetDoorwayTop(const SFinePattern* psPattern, int32 iSide)
{
	uint16	uiKind;
	int32	i;
	int32	x;
	int32	y;
	int32	z;

	for (z = PATTERN_SIZE - 1; z >= 0; z--)
	{
		for (i = 0; i < PATTERN_SIZE - 1; i++)
		{
			GetSidePlace(iSide, i, 0, &x, &y);
			uiKind = psPattern->auiKinds[GetFineIndex(x, y, z)];
			if ((i == 0) ? IsRisingDoorKind(uiKind) : (IsSlidingDoorKind(uiKind) || (uiKind == FK_DoorFrame)))
			{
				return z;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks the fine cells of the doorway along that side, if there's one: the door and its frame, which is a cell's bars for the door in them.
// False if there isn't.
//
//////////////////////////////////////////////////////////////////////////
static bool MarkDoorway(bool* pabDest, const SFinePattern* psPattern, int32 iSide)
{
	uint16	uiKind;
	size	uiCell;
	int32	iTop;
	int32	i;
	int32	x;
	int32	y;
	int32	z;

	iTop = GetDoorwayTop(psPattern, iSide);
	for (z = 0; (iTop >= 0) && (z <= Lesser(iTop + 1, PATTERN_SIZE - 1)); z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			GetSidePlace(iSide, i, 0, &x, &y);
			uiCell = GetFineIndex(x, y, z);
			uiKind = psPattern->auiKinds[uiCell];
			pabDest[uiCell] = pabDest[uiCell] || IsSlidingDoorKind(uiKind) || IsRisingDoorKind(uiKind) || (uiKind == FK_DoorFrame) || (uiKind == FK_SteelGirder) || (uiKind == FK_GoodsLiftFrame) ||
				((uiKind == FK_CellBars) && (i > 0) && (i < PATTERN_SIZE - 1));
		}
	}
	return iTop >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of the doorways on the sides nearest whoever's looking, or on the far ones.
//
//////////////////////////////////////////////////////////////////////////
static bool MarkDoorways(bool* pabDest, const SFinePattern* psPattern, bool bNear)
{
	int32	iSide;
	bool	bAny;

	memset(pabDest, 0, PATTERN_CELLS * sizeof(bool));
	bAny = false;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		bAny |= (IsSeenSide(iSide) == bNear) && MarkDoorway(pabDest, psPattern, iSide);
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's water in it, and something else too.
//
//////////////////////////////////////////////////////////////////////////
static bool HasWaterOver(const SFinePattern* psPattern)
{
	size	ui;
	bool	bWater;
	bool	bOther;

	bWater = false;
	bOther = false;
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		bWater = bWater || (psPattern->auiKinds[ui] == FK_Water);
		bOther = bOther || ((psPattern->auiKinds[ui] != FK_Water) && (psPattern->auiKinds[ui] != FK_Air));
	}
	return bWater && bOther;
}


//////////////////////////////////////////////////////////////////////////
//
// The pattern is as it's seen: already turned.
//
//////////////////////////////////////////////////////////////////////////
bool IsFarPart(ERoomPart ePart) { return (ePart == RP_Far) || (ePart == RP_Flight) || (ePart == RP_Landing) || (ePart == RP_NearDoors); }
bool HasRoomPart(const SFinePattern* psPattern, ERoomPart ePart)
{
	bool	abDoors[PATTERN_CELLS];
	size	ui;

	if (ePart == RP_Flight)
	{
		return HasSteps(psPattern);
	}
	if (ePart == RP_Landing)
	{
		return HasLastStep(psPattern);
	}
	if (ePart == RP_Dry)
	{
		return HasWaterOver(psPattern);
	}
	if (!IsOpen(psPattern))
	{
		return false;
	}
	if (ePart == RP_Far)
	{
		return HasOutsideWall(psPattern, CS_North) || HasOutsideWall(psPattern, CS_West) || MarkDoorways(abDoors, psPattern, false);
	}
	if (ePart == RP_NearDoors)
	{
		return MarkDoorways(abDoors, psPattern, true);
	}
	if (((ePart != RP_Cut) || !HasSteps(psPattern)) && (HasOutsideWall(psPattern, CS_East) || HasOutsideWall(psPattern, CS_South)))
	{
		return true;
	}
	for (ui = 0; (ui < PATTERN_CELLS) && (ePart == RP_Cut); ui++)
	{
		if ((GetFineKind(psPattern->auiKinds[ui])->uiFlags & KIND_INSIDE) != 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A cut leaves the outside walls on the far sides, with their corners, as
// they are, and a stair, and every door with its frame.  What's dry is all
// there but for the water.
//
//////////////////////////////////////////////////////////////////////////
void MakeRoomPart(SFinePattern* psDest, const SFinePattern* psPattern, ERoomPart ePart)
{
	bool	abNearDoors[PATTERN_CELLS];
	bool	abFarDoors[PATTERN_CELLS];
	uint16	uiKind;
	size	uiCell;
	bool	bNorth;
	bool	bEast;
	bool	bSouth;
	bool	bWest;
	bool	bNear;
	bool	bFar;
	bool	bInside;
	bool	bBars;
	bool	bSteps;
	int32	x;
	int32	y;
	int32	z;

	//Bars are seen through, so they're left as high as they are.
	bBars = false;
	for (z = 0; z < PATTERN_CELLS; z++)
	{
		bBars = bBars || (psPattern->auiKinds[z] == FK_CellBars);
	}
	MarkDoorways(abNearDoors, psPattern, true);
	MarkDoorways(abFarDoors, psPattern, false);
	bSteps = HasSteps(psPattern);
	bNorth = HasOutsideWall(psPattern, CS_North);
	bEast = HasOutsideWall(psPattern, CS_East);
	bSouth = HasOutsideWall(psPattern, CS_South);
	bWest = HasOutsideWall(psPattern, CS_West);
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (y = 0; y < PATTERN_SIZE; y++)
		{
			for (x = 0; x < PATTERN_SIZE; x++)
			{
				uiCell = GetFineIndex(x, y, z);
				uiKind = psPattern->auiKinds[uiCell];
				bInside = (GetFineKind(uiKind)->uiFlags & KIND_INSIDE) != 0;
				bNear = !bInside && (z > FLOOR_SURFACE_Z) && ((bEast && (x == PATTERN_SIZE - 1)) || (bSouth && (y == PATTERN_SIZE - 1)));
				bFar = (bNorth && (y == 0)) || (bWest && (x == 0));
				if (((ePart == RP_Dry) && (uiKind == FK_Water)) ||
					((ePart == RP_Far) && (bInside || !bFar) && !abFarDoors[uiCell]) ||
					((ePart == RP_NearDoors) && !abNearDoors[uiCell]) ||
					((ePart == RP_Landing) && (uiKind != FK_Banister) && ((z != 0) || !IsIndoorTread(uiKind))) ||
					((ePart == RP_Flight) && (bInside || !bFar) && !abFarDoors[uiCell] && !IsIndoorStair(uiKind)) ||
					(((ePart == RP_Front) || (ePart == RP_CutFront)) && !bNear) ||
					(((ePart == RP_Cut) || (ePart == RP_CutFront)) && (z >= ROOM_CUT_Z) && !abNearDoors[uiCell] && !abFarDoors[uiCell] && ((bInside && !bBars) || (bNear && !bFar && !bSteps))))
				{
					uiKind = FK_Air;
				}
				psDest->auiKinds[uiCell] = uiKind;
			}
		}
	}
}

