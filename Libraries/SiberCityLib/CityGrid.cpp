/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CityGrid.h"


#define IN_FRONT_UNITS		60		//A fine cell, for GetInFront's steps along the line of sight.
#define IN_FRONT_ACROSS		6		//What a step is in x and y, and
#define IN_FRONT_UP			5		//in z: the viewer is 6 cells along each of x and y for every 5 up.


//////////////////////////////////////////////////////////////////////////
//
// Air everywhere, on flat ground of height 0.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::Init(int32 iWidth, int32 iDepth, CPatternTable* pcPatterns)
{
	SCityRegion*	psRegion;
	size			ui;
	size			uiColumn;

	mpcPatterns = pcPatterns;
	msRegions.Init((iWidth + REGION_SIZE - 1) >> REGION_SHIFT, (iDepth + REGION_SIZE - 1) >> REGION_SHIFT);
	msSize.Init(msRegions.x << REGION_SHIFT, msRegions.y << REGION_SHIFT);
	masRegions.Init();
	masRegions.AddNum((size)msRegions.x * msRegions.y);
	for (ui = 0; ui < masRegions.NumElements(); ui++)
	{
		psRegion = masRegions.Get(ui);
		psRegion->asRuns.Init();
		for (uiColumn = 0; uiColumn <= REGION_COLUMNS; uiColumn++)
		{
			psRegion->sColumns.asColumns[uiColumn].uiFirstRun = 0;
			psRegion->sColumns.asColumns[uiColumn].uiBase = 0;
			psRegion->sColumns.asColumns[uiColumn].uiSlope = SLOPE_FLAT;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masRegions.NumElements(); ui++)
	{
		masRegions.Get(ui)->asRuns.Kill();
	}
	masRegions.Kill();
	mpcPatterns = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrid::GetWidth(void) const { return msSize.x; }
int32 CCityGrid::GetDepth(void) const { return msSize.y; }
CPatternTable* CCityGrid::GetPatterns(void) const { return mpcPatterns; }
size CCityGrid::NumRegions(void) const { return masRegions.NumElements(); }
SInt32Vec2 CCityGrid::GetRegionCounts(void) const { return msRegions; }
SCityRegion* CCityGrid::GetRegion(size uiRegion) { return masRegions.Get(uiRegion); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::IsInside(int32 x, int32 y) const
{
	return (x >= 0) && (y >= 0) && (x < msSize.x) && (y < msSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetRegionAndColumn(int32 x, int32 y, SCityRegion** ppsRegion)
{
	*ppsRegion = masRegions.Get((size)(y >> REGION_SHIFT) * msRegions.x + (x >> REGION_SHIFT));
	return (uint16)((x & (REGION_SIZE - 1)) + ((y & (REGION_SIZE - 1)) << REGION_SHIFT));
}


//////////////////////////////////////////////////////////////////////////
//
// (x, y) is inside the city.
//
//////////////////////////////////////////////////////////////////////////
SCityColumn* CCityGrid::GetColumn(int32 x, int32 y)
{
	SCityRegion*	psRegion;
	uint16			uiColumn;

	uiColumn = GetRegionAndColumn(x, y, &psRegion);
	return &psRegion->sColumns.asColumns[uiColumn];
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces everything on a square, from the ground up.  Levels that are
// alike become one run, and air at the top none.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetColumn(int32 x, int32 y, STurnedPattern* pasLevels, int32 iLevels)
{
	SCityRun		asRuns[CITY_LEVELS_MAX];
	SCityRegion*	psRegion;
	SCityColumn*	pasColumns;
	uint16			uiColumn;
	int32			iRuns;
	int32			iOld;
	int32			iLevel;
	size			ui;

	iLevels = Lesser(iLevels, CITY_LEVELS_MAX);
	while ((iLevels > 0) && (pasLevels[iLevels - 1].uiPattern == PATTERN_AIR))
	{
		iLevels--;
	}

	iRuns = 0;
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		if ((iRuns > 0) && (asRuns[iRuns - 1].uiPattern == pasLevels[iLevel].uiPattern) && (asRuns[iRuns - 1].uiTurn == pasLevels[iLevel].uiTurn))
		{
			asRuns[iRuns - 1].uiLevels++;
		}
		else
		{
			asRuns[iRuns].uiPattern = pasLevels[iLevel].uiPattern;
			asRuns[iRuns].uiTurn = pasLevels[iLevel].uiTurn;
			asRuns[iRuns].uiLevels = 1;
			iRuns++;
		}
	}

	uiColumn = GetRegionAndColumn(x, y, &psRegion);
	pasColumns = psRegion->sColumns.asColumns;
	iOld = pasColumns[uiColumn + 1].uiFirstRun - pasColumns[uiColumn].uiFirstRun;
	if (iOld > 0)
	{
		psRegion->asRuns.RemoveRange(pasColumns[uiColumn].uiFirstRun, pasColumns[uiColumn + 1].uiFirstRun);
	}
	if (iRuns > 0)
	{
		if (pasColumns[uiColumn].uiFirstRun == psRegion->asRuns.NumElements())
		{
			psRegion->asRuns.InsertBlockAfterEnd(asRuns, iRuns);
		}
		else
		{
			psRegion->asRuns.InsertBlockAt(asRuns, iRuns, pasColumns[uiColumn].uiFirstRun);
		}
	}
	for (ui = uiColumn + 1; (iRuns != iOld) && (ui <= REGION_COLUMNS); ui++)
	{
		pasColumns[ui].uiFirstRun = (uint16)(pasColumns[ui].uiFirstRun + iRuns - iOld);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetPattern(int32 x, int32 y, int32 iLevel, STurnedPattern sPattern)
{
	STurnedPattern	asLevels[CITY_LEVELS_MAX];
	int32			iLevels;
	int32			i;

	iLevels = Greater(GetLevels(x, y), iLevel + 1);
	for (i = 0; i < iLevels; i++)
	{
		asLevels[i] = GetPattern(x, y, i);
	}
	asLevels[iLevel] = sPattern;
	SetColumn(x, y, asLevels, iLevels);
}


//////////////////////////////////////////////////////////////////////////
//
// Air outside the city.
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CCityGrid::GetPattern(int32 x, int32 y, int32 iLevel)
{
	STurnedPattern	sPattern;
	SCityRegion*	psRegion;
	const SCityRun*	psRun;
	uint16			uiColumn;

	sPattern.uiPattern = PATTERN_AIR;
	sPattern.uiTurn = 0;
	sPattern.uiPad = 0;
	if (IsInside(x, y) && (iLevel >= 0) && (iLevel < CITY_LEVELS_MAX))
	{
		uiColumn = GetRegionAndColumn(x, y, &psRegion);
		psRun = FindCityRun(psRegion->sColumns.asColumns, psRegion->asRuns.GetData(), uiColumn, (uint8)iLevel);
		if (psRun != NULL)
		{
			sPattern.uiPattern = psRun->uiPattern;
			sPattern.uiTurn = psRun->uiTurn;
		}
	}
	return sPattern;
}


//////////////////////////////////////////////////////////////////////////
//
// At the same level from the ground, whatever height the two's ground is
// at.
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CCityGrid::GetNeighbour(int32 x, int32 y, int32 iLevel, ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eSide);
	return GetPattern(x + sStep.x, y + sStep.y, iLevel - GetGroundLevel(x, y) + GetGroundLevel(x + sStep.x, y + sStep.y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrid::GetLevels(int32 x, int32 y)
{
	SCityRegion*	psRegion;
	uint16			uiColumn;

	if (!IsInside(x, y))
	{
		return 0;
	}
	uiColumn = GetRegionAndColumn(x, y, &psRegion);
	return GetColumnLevels(psRegion->sColumns.asColumns, psRegion->asRuns.GetData(), uiColumn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetGround(int32 x, int32 y, uint8 uiBase, uint8 uiSlope)
{
	SCityColumn*	psColumn;

	psColumn = GetColumn(x, y);
	psColumn->uiBase = uiBase;
	psColumn->uiSlope = uiSlope;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGrid::GetBase(int32 x, int32 y) { return IsInside(x, y) ? GetColumn(x, y)->uiBase : 0; }
uint8 CCityGrid::GetSlope(int32 x, int32 y) { return IsInside(x, y) ? GetColumn(x, y)->uiSlope & SLOPE_MASK : SLOPE_FLAT; }
int32 CCityGrid::GetGroundLevel(int32 x, int32 y) { return IsInside(x, y) ? ::GetGroundLevel(GetColumn(x, y)) : 0; }
int32 CCityGrid::GetGroundHeight(int32 x, int32 y) { return GetBase(x, y) + GetGroundLevel(x, y) * PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
// Puts levels under a column that has none, its ground staying at the
// height it's at.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetFoundation(int32 x, int32 y, int32 iLevels, STurnedPattern sPattern)
{
	STurnedPattern	asLevels[CITY_LEVELS_MAX];
	SCityColumn*	psColumn;
	int32			iAbove;
	int32			i;

	iLevels = Lesser(iLevels, GROUND_LEVELS_MOST);
	iAbove = Lesser(GetLevels(x, y), CITY_LEVELS_MAX - iLevels);
	for (i = 0; i < iLevels; i++)
	{
		asLevels[i] = sPattern;
	}
	for (i = 0; i < iAbove; i++)
	{
		asLevels[iLevels + i] = GetPattern(x, y, i);
	}
	SetColumn(x, y, asLevels, iLevels + iAbove);

	psColumn = GetColumn(x, y);
	psColumn->uiBase = (uint8)(psColumn->uiBase - iLevels * PATTERN_SIZE);
	psColumn->uiSlope = (uint8)((psColumn->uiSlope & SLOPE_MASK) | (iLevels << GROUND_LEVEL_SHIFT));
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of the fine cell at a fine place: earth under the city's
// ground, air outside it.  On a slope what's in the column is as much
// higher as the ground is at the middle of that cell, to the nearest one.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetKind(int32 iFineX, int32 iFineY, int32 iFineZ)
{
	STurnedPattern	sPattern;
	SCityColumn*	psColumn;
	int32			x;
	int32			y;
	int32			iMask;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	if (!IsInside(x, y))
	{
		return FK_Air;
	}

	iMask = PATTERN_SIZE - 1;
	psColumn = GetColumn(x, y);
	iFineZ -= psColumn->uiBase;
	if ((psColumn->uiSlope & SLOPE_MASK) != SLOPE_FLAT)
	{
		iFineZ -= (GetGroundRise(psColumn->uiSlope & SLOPE_MASK, (uint8)((iFineX & iMask) * 2 + 1), (uint8)((iFineY & iMask) * 2 + 1)) + 8) >> 4;
	}
	if (iFineZ < 0)
	{
		return FK_Earth;
	}

	sPattern = GetPattern(x, y, iFineZ >> PATTERN_SHIFT);
	if (sPattern.uiPattern == PATTERN_AIR)
	{
		return FK_Air;
	}
	return GetTurnedKind(mpcPatterns->Get(sPattern.uiPattern), sPattern.uiTurn, iFineX & iMask, iFineY & iMask, iFineZ & iMask);
}


//////////////////////////////////////////////////////////////////////////
//
// What stands between a fine cell and whoever is looking at the city: the
// first cell towards them that is solid and can't be seen through.  False
// if there is none, so something drawn there over the city is in plain
// sight.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::GetInFront(SInt32Vec3 sFine, SInt32Vec3* psDest)
{
	SInt32Vec3	sLast;
	SInt32Vec3	sCell;
	SInt32Vec3	sPlace;
	uint8		uiFlags;
	int32		iTop;

	iTop = (CITY_LEVELS_MAX + 1) * PATTERN_SIZE;
	sLast = sFine;
	sPlace.Init(sFine.x * IN_FRONT_UNITS + IN_FRONT_UNITS / 2, sFine.y * IN_FRONT_UNITS + IN_FRONT_UNITS / 2, sFine.z * IN_FRONT_UNITS + IN_FRONT_UNITS / 2);
	for (;;)
	{
		sPlace.x += IN_FRONT_ACROSS;
		sPlace.y += IN_FRONT_ACROSS;
		sPlace.z += IN_FRONT_UP;
		sCell.Init(sPlace.x / IN_FRONT_UNITS, sPlace.y / IN_FRONT_UNITS, sPlace.z / IN_FRONT_UNITS);
		if ((sCell.x == sLast.x) && (sCell.y == sLast.y) && (sCell.z == sLast.z))
		{
			continue;
		}
		if (!IsInside(sCell.x >> PATTERN_SHIFT, sCell.y >> PATTERN_SHIFT) || (sCell.z >= iTop))
		{
			return false;
		}
		uiFlags = GetFineKind(GetKind(sCell.x, sCell.y, sCell.z))->uiFlags;
		if ((uiFlags & (KIND_SOLID | KIND_SEE_THROUGH)) == KIND_SOLID)
		{
			*psDest = sCell;
			return true;
		}
		sLast = sCell;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityGrid::NumRuns(void)
{
	size	ui;
	size	uiRuns;

	uiRuns = 0;
	for (ui = 0; ui < masRegions.NumElements(); ui++)
	{
		uiRuns += masRegions.Get(ui)->asRuns.NumElements();
	}
	return uiRuns;
}

