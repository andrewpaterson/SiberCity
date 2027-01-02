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
#ifndef __CITY_GRID_H__
#define __CITY_GRID_H__
#include "BaseLib/Int32Vec3.h"
#include "CityFormat.h"
#include "GroundLayers.h"
#include "PropOrder.h"
#include "Props.h"


#define CITY_LEVELS_MAX		255		//A run's and a column's levels are 8 bits.
#define LEVELS_IN_STOREY	2
#define STOREY_HEIGHT		(PATTERN_SIZE * LEVELS_IN_STOREY)	//In fine cells.
#define CITY_HEIGHTS_MOST	64		//How far apart the highest and the lowest ground may be, in fine cells: 14 m.


//A region in memory: as its file has it, but its runs and its props are arrays that can grow.
struct SCityRegion
{
	SCityRegionColumns			sColumns;
	CArrayTemplate<SCityRun>	asRuns;
	CArrayTemplate<SCityProp>	asProps;
};


//The city a game cell at a time: which pattern, in which turn, is at each square and level, and how high each square's
//ground is.  It's kept as regions of columns of runs, which is how the file and the machines that run the city have it
//(CityFormat.h), and read by the same functions.
//
//A place in it is a game cell, x eastwards, y southwards and a level, 0 the lowest: the one the ground is in, but where
//the column has a foundation.  A fine place is in
//fine cells from the city's north west corner, and its height is from height 0, not from the ground.
//
//Props stand in the columns' air.  One is within a game cell's square but may be some levels high, and on a slope it
//stands upright, at the height the ground is under its middle.
class CCityGrid
{
protected:
	SInt32Vec2					msSize;		//A whole number of regions each way.
	SInt32Vec2					msRegions;
	CArrayTemplate<SCityRegion>	masRegions;
	CPatternTable*				mpcPatterns;
	CPropTable					mcProps;
	CPropOrder					mcOrder;
	CGroundLayers				mcLayers;		//What's under every column.
	CArrayTemplate<SParkingPlace>	masParking;		//Where vehicles can stand, a row of the city at a time.
	int32						miHidden;	//Under this height nothing's seen from over the ground, in fine cells.

public:
	void				Init(int32 iWidth, int32 iDepth, CPatternTable* pcPatterns);
	void				Kill(void);

	int32				GetWidth(void) const;
	int32				GetDepth(void) const;
	CPatternTable*		GetPatterns(void) const;
	CPropTable*			GetPropTable(void);
	CGroundLayers*		GetLayers(void);
	bool				IsInside(int32 x, int32 y) const;

	size				NumRegions(void) const;
	SInt32Vec2			GetRegionCounts(void) const;
	SCityRegion*		GetRegion(size uiRegion);
	SCityColumn*		GetColumn(int32 x, int32 y);

	void				SetColumn(int32 x, int32 y, STurnedPattern* pasLevels, int32 iLevels);
	void				SetPattern(int32 x, int32 y, int32 iLevel, STurnedPattern sPattern);
	STurnedPattern		GetPattern(int32 x, int32 y, int32 iLevel);
	STurnedPattern		GetNeighbour(int32 x, int32 y, int32 iLevel, ECitySide eSide);
	int32				GetLevels(int32 x, int32 y);

	void				SetGround(int32 x, int32 y, uint16 uiBase, uint8 uiSlope);
	uint16				GetBase(int32 x, int32 y);
	uint8				GetSlope(int32 x, int32 y);
	uint8				GetPictureSlope(int32 x, int32 y, STurnedPattern sPattern);
	void				SetFoundation(int32 x, int32 y, int32 iLevels, const STurnedPattern* pasLevels);
	void				SetHidden(int32 iHeight);
	int32				GetHiddenLevels(int32 x, int32 y);
	int32				GetGroundLevel(int32 x, int32 y);
	int32				GetGroundHeight(int32 x, int32 y);
	uint16				GetGroundKind(int32 x, int32 y);
	int32				GetRamp(int32 iFineX, int32 iFineY, int32 iFull);
	int32				GetStoreyLevel(int32 x, int32 y, int32 iStorey);
	int32				GetStoreyHeight(int32 x, int32 y, int32 iStorey);
	bool				IsSameGround(int32 x, int32 y, int32 iOtherX, int32 iOtherY);

	void				PutProp(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn);
	void				AddProp(int32 x, int32 y, int32 iLevel, SInt32Vec3 sFine, uint16 uiProp, uint8 uiTurn);
	void				PutVehicle(int32 x, int32 y, int32 iLevel, uint8 uiKind, uint8 uiColour, ECitySide eSide);
	void				KeepVehicle(int32 x, int32 y, uint8 uiFor);
	void				LinkProp(int32 x, int32 y, ECitySide eSide);
	size				GetProps(int32 x, int32 y, SCityProp** ppsProps);
	bool				HasProps(int32 x, int32 y);
	SInt32Vec3			GetPropPlace(int32 x, int32 y, const SCityProp* psProp);
	CArrayTemplate<SParkingPlace>*	GetParking(void);

	uint16				GetKind(int32 iFineX, int32 iFineY, int32 iFineZ);
	uint16				GetPatternKind(int32 iFineX, int32 iFineY, int32 iFineZ);
	uint16				GetPropKind(int32 iFineX, int32 iFineY, int32 iFineZ);
	bool				HasSolid(int32 iFineX, int32 iFineY, int32 iFineZ, int32 iHigh);
	bool				GetInFront(SInt32Vec3 sFine, SInt32Vec3* psDest);

	size				NumRuns(void);
	size				NumProps(void);

protected:
	bool				IsEarth(STurnedPattern sPattern, int32 iFineX, int32 iFineY);
	uint16				GetRegionAndColumn(int32 x, int32 y, SCityRegion** ppsRegion);
};


int32	GetRiseUnder(uint8 uiSlope, SInt32Vec2 sCorner, SInt32Vec2 sSize);


#endif // __CITY_GRID_H__

