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
// A wall is one by what's beside it, before what's under it: the foot of a near wall has ground under it too.
//
//////////////////////////////////////////////////////////////////////////
EGroundEdge CGroundEdges::Find(int32 x, int32 y, int32 iLevel)
{
	int32	iBottom;
	int32	iMiddle;

	if (!IsMade(x, y, iLevel))
	{
		return GE_None;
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
