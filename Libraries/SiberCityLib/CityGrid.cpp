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
#include "CityGrid.h"
#include "CitySides.h"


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
	mcProps.Init();
	mcOrder.Init(&mcProps);
	mcLayers.Init();
	msRegions.Init((iWidth + REGION_SIZE - 1) >> REGION_SHIFT, (iDepth + REGION_SIZE - 1) >> REGION_SHIFT);
	msSize.Init(msRegions.x << REGION_SHIFT, msRegions.y << REGION_SHIFT);
	masParking.Init();
	miHidden = 0;
	masRegions.Init();
	masRegions.AddNum((size)msRegions.x * msRegions.y);
	for (ui = 0; ui < masRegions.NumElements(); ui++)
	{
		psRegion = masRegions.Get(ui);
		psRegion->asRuns.Init();
		psRegion->asProps.Init();
		for (uiColumn = 0; uiColumn <= REGION_COLUMNS; uiColumn++)
		{
			psRegion->sColumns.asColumns[uiColumn].uiFirstRun = 0;
			psRegion->sColumns.asColumns[uiColumn].uiBase = 0;
			psRegion->sColumns.asColumns[uiColumn].uiSlope = SLOPE_FLAT;
			psRegion->sColumns.asColumns[uiColumn].uiUnder = 0;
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
		masRegions.Get(ui)->asProps.Kill();
		masRegions.Get(ui)->asRuns.Kill();
	}
	masRegions.Kill();
	masParking.Kill();
	mcLayers.Kill();
	mcOrder.Kill();
	mcProps.Kill();
	mpcPatterns = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrid::GetWidth(void) const { return msSize.x; }
int32 CCityGrid::GetDepth(void) const { return msSize.y; }
CPatternTable* CCityGrid::GetPatterns(void) const { return mpcPatterns; }
CPropTable* CCityGrid::GetPropTable(void) { return &mcProps; }
CGroundLayers* CCityGrid::GetLayers(void) { return &mcLayers; }
size CCityGrid::NumRegions(void) const { return masRegions.NumElements(); }
CArrayTemplate<SParkingPlace>* CCityGrid::GetParking(void) { return &masParking; }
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
	uint8			uiTurn;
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
		uiTurn = (uint8)(pasLevels[iLevel].uiTurn | (pasLevels[iLevel].uiLook << RUN_LOOK_SHIFT));
		if ((iRuns > 0) && (asRuns[iRuns - 1].uiPattern == pasLevels[iLevel].uiPattern) && (asRuns[iRuns - 1].uiTurn == uiTurn))
		{
			asRuns[iRuns - 1].uiLevels++;
		}
		else
		{
			asRuns[iRuns].uiPattern = pasLevels[iLevel].uiPattern;
			asRuns[iRuns].uiTurn = uiTurn;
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
		psRegion->asRuns.InsertBlockAt(asRuns, iRuns, pasColumns[uiColumn].uiFirstRun);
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

	if ((iLevel < 0) || (iLevel >= CITY_LEVELS_MAX))
	{
		return;
	}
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
	sPattern.uiLook = 0;
	if (IsInside(x, y) && (iLevel >= 0) && (iLevel < CITY_LEVELS_MAX))
	{
		uiColumn = GetRegionAndColumn(x, y, &psRegion);
		psRun = FindCityRun(psRegion->sColumns.asColumns, psRegion->asRuns.GetData(), uiColumn, (uint8)iLevel);
		if (psRun != NULL)
		{
			sPattern.uiPattern = psRun->uiPattern;
			sPattern.uiTurn = psRun->uiTurn & RUN_TURN_MASK;
			sPattern.uiLook = psRun->uiTurn >> RUN_LOOK_SHIFT;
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
void CCityGrid::SetGround(int32 x, int32 y, uint16 uiBase, uint8 uiSlope)
{
	SCityColumn*	psColumn;

	psColumn = GetColumn(x, y);
	psColumn->uiBase = uiBase;
	psColumn->uiSlope = uiSlope;
	psColumn->uiUnder = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetBase(int32 x, int32 y) { return IsInside(x, y) ? GetColumn(x, y)->uiBase : 0; }
uint8 CCityGrid::GetSlope(int32 x, int32 y) { return IsInside(x, y) ? GetColumn(x, y)->uiSlope : SLOPE_FLAT; }
int32 CCityGrid::GetGroundLevel(int32 x, int32 y) { return IsInside(x, y) ? ::GetGroundLevel(GetColumn(x, y)) : 0; }
int32 CCityGrid::GetGroundHeight(int32 x, int32 y) { return GetBase(x, y) + GetGroundLevel(x, y) * PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
// What the ground's made of there, clear of the lines and kerbs that may be along its sides.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetGroundKind(int32 x, int32 y) { return GetPatternKind(x * PATTERN_SIZE + 2, y * PATTERN_SIZE + 5, GetGroundHeight(x, y) + PROP_FOOT - 1); }


//////////////////////////////////////////////////////////////////////////
//
// How high a dropped kerb is over the road in the middle of a fine cell of it, of iFull.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrid::GetRamp(int32 iFineX, int32 iFineY, int32 iFull)
{
	STurnedPattern	sPattern;
	int32			x;
	int32			y;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	sPattern = GetPattern(x, y, GetGroundLevel(x, y));
	return GetRampRise(mpcPatterns->Get(sPattern.uiPattern), sPattern.uiTurn, (iFineX & (PATTERN_SIZE - 1)) * 2 + 1, (iFineY & (PATTERN_SIZE - 1)) * 2 + 1, PROP_FOOT - 1, 2, iFull);
}


//////////////////////////////////////////////////////////////////////////
//
// The slope that a pattern there is drawn on: its own if it leans, or the ground's.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGrid::GetPictureSlope(int32 x, int32 y, STurnedPattern sPattern)
{
	uint8	uiLean;

	uiLean = mpcPatterns->GetLean(sPattern.uiPattern);
	return (uiLean != SLOPE_FLAT) ? uiLean : GetSlope(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The level a storey's floor is in, and the height of that in fine cells: the
// ground's own is the first.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrid::GetStoreyLevel(int32 x, int32 y, int32 iStorey) { return GetGroundLevel(x, y) + iStorey * LEVELS_IN_STOREY; }
int32 CCityGrid::GetStoreyHeight(int32 x, int32 y, int32 iStorey) { return GetGroundHeight(x, y) + iStorey * LEVELS_IN_STOREY * PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the ground of two columns is as high and in the same level of each.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::IsSameGround(int32 x, int32 y, int32 iOtherX, int32 iOtherY)
{
	return (GetGroundHeight(x, y) == GetGroundHeight(iOtherX, iOtherY)) && (GetGroundLevel(x, y) == GetGroundLevel(iOtherX, iOtherY));
}


//////////////////////////////////////////////////////////////////////////
//
// Puts levels under a column that has none, the lowest first, its ground
// staying at the height it's at.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetFoundation(int32 x, int32 y, int32 iLevels, const STurnedPattern* pasLevels)
{
	STurnedPattern	asLevels[CITY_LEVELS_MAX];
	SCityColumn*	psColumn;
	SCityProp*		psProp;
	size			uiProps;
	int32			iAbove;
	int32			i;

	iLevels = Lesser(iLevels, GROUND_LEVELS_MOST);
	iAbove = Lesser(GetLevels(x, y), CITY_LEVELS_MAX - iLevels);
	for (i = 0; i < iLevels; i++)
	{
		asLevels[i] = pasLevels[i];
	}
	for (i = 0; i < iAbove; i++)
	{
		asLevels[iLevels + i] = GetPattern(x, y, i);
	}
	SetColumn(x, y, asLevels, iLevels + iAbove);
	for (uiProps = GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		psProp->uiLevel = (uint8)(psProp->uiLevel + iLevels);
		psProp++;
	}

	psColumn = GetColumn(x, y);
	psColumn->uiBase = (uint16)(psColumn->uiBase - iLevels * PATTERN_SIZE);
	psColumn->uiUnder = (uint8)iLevels;
}


//////////////////////////////////////////////////////////////////////////
//
// How many levels at the foot of a column are never seen from over the
// ground, as they're all under the height that nothing is seen below.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::SetHidden(int32 iHeight) { miHidden = iHeight; }
int32 CCityGrid::GetHiddenLevels(int32 x, int32 y) { return (miHidden > GetBase(x, y)) ? (miHidden - GetBase(x, y)) >> PATTERN_SHIFT : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Where it usually is: by the side it's turned to, on the level's floor.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::PutProp(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SInt32Vec3			sFine;

	psShape = mcProps.Get(uiProp);
	sFine.Init(psShape->asHomes[uiTurn].x, psShape->asHomes[uiTurn].y, psShape->iHomeHeight);
	AddProp(x, y, iLevel, sFine, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// sFine is in the level's game cell.  That level's props are kept in the order that they're drawn in.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::AddProp(int32 x, int32 y, int32 iLevel, SInt32Vec3 sFine, uint16 uiProp, uint8 uiTurn)
{
	SCityRegion*	psRegion;
	SCityProp*		psOther;
	SCityProp		sProp;
	uint16			uiFirst;	//Of the level's.
	uint16			uiAt;

	sProp.uiColumn = (uint8)GetRegionAndColumn(x, y, &psRegion);
	sProp.uiProp = uiProp;
	sProp.uiPlace = (uint8)(sFine.x | (sFine.y << PROP_PLACE_Y_SHIFT) | (uiTurn << PROP_TURN_SHIFT));
	sProp.uiLevel = (uint8)iLevel;
	sProp.uiHeight = (uint8)sFine.z;
	sProp.uiState = 0;
	sProp.uiPad = 0;

	uiFirst = FindColumnProp(psRegion->asProps.GetData(), (uint16)psRegion->asProps.NumElements(), sProp.uiColumn);
	for (uiAt = uiFirst; uiAt < psRegion->asProps.NumElements(); uiAt++)
	{
		psOther = psRegion->asProps.Get(uiAt);
		if ((psOther->uiColumn != sProp.uiColumn) || (psOther->uiLevel > sProp.uiLevel))
		{
			break;
		}
		uiFirst = (psOther->uiLevel < sProp.uiLevel) ? (uint16)(uiAt + 1) : uiFirst;
	}
	psRegion->asProps.InsertBlockAt(&sProp, 1, uiAt);
	mcOrder.Sort(psRegion->asProps.Get(uiFirst), (size)uiAt + 1 - uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// Its nose in this cell, pointing to that side, and its tail in the next
// behind.  Nothing else stands in either.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::PutVehicle(int32 x, int32 y, int32 iLevel, uint8 uiKind, uint8 uiColour, ECitySide eSide)
{
	SInt32Vec2	sBehind;
	uint16		uiNose;

	sBehind = GetSideStep(GetOppositeSide(eSide));
	uiNose = GetVehicleProp(uiKind, uiColour);
	PutProp(x, y, iLevel, uiNose, (uint8)eSide);
	LinkProp(x, y, GetOppositeSide(eSide));
	PutProp(x + sBehind.x, y + sBehind.y, iLevel, GetOtherHalf(uiNose), (uint8)GetOppositeSide(eSide));
	LinkProp(x + sBehind.x, y + sBehind.y, eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// The vehicle in a column stands where only some may: PROP_KEPT or PROP_SCOOTERS.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::KeepVehicle(int32 x, int32 y, uint8 uiFor)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		psProp->uiState |= IsVehicle(psProp->uiProp) ? uiFor : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of the vehicle that's in the column is in the next cell on that side.
//
//////////////////////////////////////////////////////////////////////////
void CCityGrid::LinkProp(int32 x, int32 y, ECitySide eSide)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsVehicle(psProp->uiProp))
		{
			psProp->uiHeight = (uint8)((psProp->uiHeight & PROP_HEIGHT_MASK) | PROP_HEIGHT_LINKED | (eSide << PROP_LINK_SHIFT));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many props the column has, the first of them at ppsProps.
//
//////////////////////////////////////////////////////////////////////////
size CCityGrid::GetProps(int32 x, int32 y, SCityProp** ppsProps)
{
	SCityRegion*	psRegion;
	SCityProp*		pasProps;
	uint16			uiColumn;
	uint16			uiProps;
	uint16			uiFirst;
	size			ui;

	*ppsProps = NULL;
	if (!IsInside(x, y))
	{
		return 0;
	}
	uiColumn = GetRegionAndColumn(x, y, &psRegion);
	uiProps = (uint16)psRegion->asProps.NumElements();
	pasProps = psRegion->asProps.GetData();
	uiFirst = FindColumnProp(pasProps, uiProps, (uint8)uiColumn);
	for (ui = uiFirst; (ui < uiProps) && (pasProps[ui].uiColumn == uiColumn); ui++);
	if (ui > uiFirst)
	{
		*ppsProps = &pasProps[uiFirst];
	}
	return ui - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::HasProps(int32 x, int32 y)
{
	SCityProp*	psProp;

	return GetProps(x, y, &psProp) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells higher than its base sloping ground is under the
// middle of what's sSize fine cells from sCorner in its game cell, to the
// nearest: how far a slope lifts what stands on it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetRiseUnder(uint8 uiSlope, SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	return GetWholeRise(GetGroundRise(uiSlope, (uint8)(sCorner.x * 2 + sSize.x), (uint8)(sCorner.y * 2 + sSize.y)));
}


//////////////////////////////////////////////////////////////////////////
//
// The fine place of the north west and lowest of a prop that's in the
// column at (x, y).
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityGrid::GetPropPlace(int32 x, int32 y, const SCityProp* psProp)
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sCorner;
	uint8		uiSlope;

	sCorner.Init(psProp->uiPlace & PROP_PLACE_MASK, (psProp->uiPlace >> PROP_PLACE_Y_SHIFT) & PROP_PLACE_MASK);
	sPlace.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y, GetBase(x, y) + psProp->uiLevel * PATTERN_SIZE + (psProp->uiHeight & PROP_HEIGHT_MASK));
	uiSlope = GetSlope(x, y);
	if (uiSlope != SLOPE_FLAT)
	{
		sPlace.z += GetRiseUnder(uiSlope, sCorner, mcProps.Get(psProp->uiProp)->asSizes[GetPropTurn(psProp)]);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a fine place, whether it's of the city or of something that
// stands in it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetKind(int32 iFineX, int32 iFineY, int32 iFineZ)
{
	uint16	uiKind;

	uiKind = GetPatternKind(iFineX, iFineY, iFineZ);
	return (uiKind == FK_Air) ? GetPropKind(iFineX, iFineY, iFineZ) : uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of the prop at a fine place, air if there is none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetPropKind(int32 iFineX, int32 iFineY, int32 iFineZ)
{
	SCityProp*	psProp;
	SInt32Vec3	sPlace;
	size		uiProps;
	uint16		uiKind;
	uint16		uiFlat;		//What's only under whatever else is there.
	int32		x;
	int32		y;

	uiFlat = FK_Air;
	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	for (uiProps = GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		sPlace = GetPropPlace(x, y, psProp);
		uiKind = mcProps.GetKind(psProp->uiProp, GetPropTurn(psProp), iFineX - sPlace.x, iFineY - sPlace.y, iFineZ - sPlace.z);
		if ((uiKind != FK_Air) && !IsFlat(psProp->uiProp))
		{
			return uiKind;
		}
		uiFlat = (uiKind != FK_Air) ? uiKind : uiFlat;
		psProp++;
	}
	return uiFlat;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of the iHigh fine cells from there up is solid.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::HasSolid(int32 iFineX, int32 iFineY, int32 iFineZ, int32 iHigh)
{
	uint16	uiKind;
	int32	i;
	bool	bProps;

	bProps = HasProps(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT);	//Hardly anywhere has any, so they're looked for once.
	for (i = 0; i < iHigh; i++)
	{
		uiKind = GetPatternKind(iFineX, iFineY, iFineZ + i);
		uiKind = ((uiKind == FK_Air) && bProps) ? GetPropKind(iFineX, iFineY, iFineZ + i) : uiKind;
		if (IsFineKindSolid(uiKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the bottom of a pattern is earth there, as it is under grass and isn't under whatever's been laid.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrid::IsEarth(STurnedPattern sPattern, int32 iFineX, int32 iFineY)
{
	return GetTurnedKind(mpcPatterns->Get(sPattern.uiPattern), sPattern.uiTurn, iFineX, iFineY, 0) == FK_Earth;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of the fine cell at a fine place: what the ground's layers say
// under the city's ground, or earth if it has none, and air outside it.  On a slope what's in the column is as much
// higher as the ground is at the middle of that cell, to the nearest one.
// So is a pattern that leans, by itself.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGrid::GetPatternKind(int32 iFineX, int32 iFineY, int32 iFineZ)
{
	STurnedPattern	sPattern;
	SCityColumn*	psColumn;
	int32			x;
	int32			y;
	int32			iMask;
	int32			iLevel;
	int32			iUp;		//In the level.
	int32			iBottom;
	uint8			uiLean;
	bool			bOpen;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	if (!IsInside(x, y))
	{
		return FK_Air;
	}

	iMask = PATTERN_SIZE - 1;
	psColumn = GetColumn(x, y);
	iBottom = psColumn->uiBase;
	if (psColumn->uiSlope != SLOPE_FLAT)
	{
		iBottom += GetRiseUnder(psColumn->uiSlope, SInt32Vec2(iFineX & iMask, iFineY & iMask), SInt32Vec2(1, 1));
	}
	if (iFineZ < iBottom)
	{
		bOpen = (psColumn->uiUnder == 0) && IsEarth(GetPattern(x, y, 0), iFineX & iMask, iFineY & iMask);
		return mcLayers.GetKind(iFineX, iFineY, iFineZ, bOpen ? iBottom : GROUND_PAVED);
	}
	iFineZ -= iBottom;

	iLevel = iFineZ >> PATTERN_SHIFT;
	iUp = iFineZ & iMask;
	sPattern = GetPattern(x, y, iLevel);
	if ((iUp == 0) && (iLevel > 0) && (sPattern.uiPattern == PATTERN_AIR))
	{
		sPattern = GetPattern(x, y, iLevel - 1);		//The top of one that leans goes up into the air over it.
		uiLean = mpcPatterns->GetLean(sPattern.uiPattern);
		if ((uiLean == SLOPE_FLAT) || (GetRiseUnder(uiLean & SLOPE_MASK, SInt32Vec2(iFineX & iMask, iFineY & iMask), SInt32Vec2(1, 1)) == 0))
		{
			return FK_Air;
		}
		iUp = PATTERN_SIZE - 1;
	}
	else if (sPattern.uiPattern == PATTERN_AIR)
	{
		return FK_Air;
	}
	else
	{
		uiLean = mpcPatterns->GetLean(sPattern.uiPattern);
		iUp -= (uiLean != SLOPE_FLAT) ? GetRiseUnder(uiLean & SLOPE_MASK, SInt32Vec2(iFineX & iMask, iFineY & iMask), SInt32Vec2(1, 1)) : 0;
		if (iUp < 0)
		{
			sPattern = ((uiLean & LEAN_DOWN) != 0) ? sPattern : GetPattern(x, y, iLevel - 1);
			iUp = ((uiLean & LEAN_DOWN) != 0) ? 0 : PATTERN_SIZE - 1;
		}
	}
	return GetTurnedKind(mpcPatterns->Get(sPattern.uiPattern), sPattern.uiTurn, iFineX & iMask, iFineY & iMask, iUp);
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

	iTop = sFine.z + CITY_HEIGHTS_MOST + (CITY_LEVELS_MAX + 1) * PATTERN_SIZE;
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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityGrid::NumProps(void)
{
	size	ui;
	size	uiProps;

	uiProps = 0;
	for (ui = 0; ui < masRegions.NumElements(); ui++)
	{
		uiProps += masRegions.Get(ui)->asProps.NumElements();
	}
	return uiProps;
}

