/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "CitySides.h"
#include "GroundEdges.h"


#define EDGE_MIDDLE		(PATTERN_SIZE / 2)	//Of a game cell or a level, which is where it's asked what's there.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundEdges::Init(CCityGrid* pcGrid) { mpcGrid = pcGrid; }
void CGroundEdges::Kill(void) { mpcGrid = NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's ground that nobody made in the middle of a game cell at a height: none is past the city's edge.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::IsNatural(int32 x, int32 y, int32 iFineHeight)
{
	return IsNaturalKind(mpcGrid->GetPatternKind(x * PATTERN_SIZE + EDGE_MIDDLE, y * PATTERN_SIZE + EDGE_MIDDLE, iFineHeight));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anything in a column's level that somebody made, water aside.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::IsMade(int32 x, int32 y, int32 iLevel)
{
	const SFinePattern*	psPattern;
	uint16				uiKind;
	size				ui;

	psPattern = mpcGrid->GetPatterns()->Get(mpcGrid->GetPattern(x, y, iLevel).uiPattern);
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		uiKind = psPattern->auiKinds[ui];
		if ((uiKind != FK_Air) && (GetFineKind(uiKind)->eClass != FC_Water) && !IsNaturalKind(uiKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's natural ground in a column's own level, and not only under all of its levels.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::HasNatural(int32 x, int32 y, int32 iLevel)
{
	const SFinePattern*	psPattern;
	size				ui;

	psPattern = mpcGrid->GetPatterns()->Get(mpcGrid->GetPattern(x, y, iLevel).uiPattern);
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		if (IsNaturalKind(psPattern->auiKinds[ui]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's more air at the top of a level than at its bottom, as there is where some of a floor's in it, and not a roof.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::IsDugFromTop(int32 x, int32 y, int32 iLevel)
{
	const SFinePattern*	psPattern;
	size				uiTop;
	size				ui;
	int32				iMore;

	psPattern = mpcGrid->GetPatterns()->Get(mpcGrid->GetPattern(x, y, iLevel).uiPattern);
	uiTop = PATTERN_CELLS - PATTERN_SIZE * PATTERN_SIZE;
	iMore = 0;
	for (ui = 0; ui < PATTERN_SIZE * PATTERN_SIZE; ui++)
	{
		iMore += (psPattern->auiKinds[uiTop + ui] == FK_Air) ? 1 : 0;
		iMore -= (psPattern->auiKinds[ui] == FK_Air) ? 1 : 0;
	}
	return iMore > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's air that has the ground over it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::IsHollow(int32 iFineX, int32 iFineY, int32 iFineZ)
{
	int32	x;
	int32	y;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	return mpcGrid->IsInside(x, y) && (iFineZ < mpcGrid->GetGroundHeight(x, y)) && (mpcGrid->GetPatternKind(iFineX, iFineY, iFineZ) == FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// Where natural ground is by a cave, by the fine cells that are against it: a room's wall is between it and the ground, and the room
// isn't a cave.  What's over any of it is its roof, whatever's beside that, and a floor comes before a near wall, as what's uneven has some of the cave beside it as well as over it.
//
//////////////////////////////////////////////////////////////////////////
EGroundEdge CGroundEdges::FindCave(int32 x, int32 y, int32 iLevel)
{
	int32	iWest;
	int32	iNorth;
	int32	iEast;
	int32	iSouth;
	int32	iMiddleX;
	int32	iMiddleY;
	int32	iBottom;
	int32	iMiddle;

	iWest = x * PATTERN_SIZE - 1;
	iNorth = y * PATTERN_SIZE - 1;
	iEast = (x + 1) * PATTERN_SIZE;
	iSouth = (y + 1) * PATTERN_SIZE;
	iMiddleX = x * PATTERN_SIZE + EDGE_MIDDLE;
	iMiddleY = y * PATTERN_SIZE + EDGE_MIDDLE;
	iBottom = mpcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE;
	iMiddle = iBottom + EDGE_MIDDLE;
	if (IsHollow(iMiddleX, iMiddleY, iBottom - 1) || (IsHollow(iMiddleX, iMiddleY, iBottom) && !IsHollow(iMiddleX, iMiddleY, iBottom + PATTERN_SIZE - 1)))
	{
		return GE_Roof;
	}
	if (IsHollow(iMiddleX, iSouth, iMiddle) || IsHollow(iEast, iMiddleY, iMiddle))
	{
		return GE_FarWall;
	}
	if (IsHollow(iMiddleX, iMiddleY, iBottom + PATTERN_SIZE))
	{
		return GE_Floor;
	}
	if (IsHollow(iMiddleX, iNorth, iMiddle) || IsHollow(iWest, iMiddleY, iMiddle))
	{
		return GE_NearWall;
	}
	if (IsHollow(iEast, iSouth, iMiddle) || IsHollow(iEast, iNorth, iMiddle) || IsHollow(iWest, iSouth, iMiddle))
	{
		return GE_FarCorner;
	}
	if (IsDugFromTop(x, y, iLevel))
	{
		return GE_Floor;	//Only at a corner.
	}
	return IsHollow(iWest, iNorth, iMiddle) ? GE_NearCorner : GE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A wall is one by what's beside it, before what's under it: the foot of a near wall has ground under it too.
//
//////////////////////////////////////////////////////////////////////////
EGroundEdge CGroundEdges::Find(int32 x, int32 y, int32 iLevel)
{
	int32	iBottom;
	int32	iMiddle;

	if (!IsMade(x, y, iLevel))
	{
		return HasNatural(x, y, iLevel) ? FindCave(x, y, iLevel) : GE_None;
	}
	iBottom = mpcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE;
	iMiddle = iBottom + EDGE_MIDDLE;
	if (IsNatural(x, y - 1, iMiddle) || IsNatural(x - 1, y, iMiddle))
	{
		return GE_FarWall;
	}
	if (IsNatural(x, y + 1, iMiddle) || IsNatural(x + 1, y, iMiddle))
	{
		return GE_NearWall;
	}
	if (IsNatural(x, y, iBottom - 1))
	{
		return GE_Floor;
	}
	if (IsNatural(x - 1, y - 1, iMiddle) || IsNatural(x + 1, y - 1, iMiddle) || IsNatural(x - 1, y + 1, iMiddle))
	{
		return GE_FarCorner;
	}
	return IsNatural(x + 1, y + 1, iMiddle) ? GE_NearCorner : GE_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundEdges::IsShown(int32 x, int32 y, int32 iLevel)
{
	EGroundEdge	eEdge;

	eEdge = Find(x, y, iLevel);
	return (eEdge == GE_FarWall) || (eEdge == GE_Floor) || (eEdge == GE_FarCorner);
}


//////////////////////////////////////////////////////////////////////////
//
// How many levels a column's surface is under the ground round it: deep water's is a storey under its banks, so that what it's in
// is as far down as they are.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundEdges::GetSunk(int32 x, int32 y)
{
	int32	iSurface;

	iSurface = mpcGrid->GetGroundHeight(x, y);
	if ((mpcGrid->GetGroundLevel(x, y) == 0) || (GetFineKind(mpcGrid->GetGroundKind(x, y))->eClass != FC_Water))
	{
		return 0;
	}
	return (GetFineKind(mpcGrid->GetPatternKind(x * PATTERN_SIZE + EDGE_MIDDLE, y * PATTERN_SIZE + EDGE_MIDDLE, iSurface - 1))->eClass == FC_Water) ? LEVELS_IN_STOREY : 0;
}
