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
#include "CityFormat.h"


//////////////////////////////////////////////////////////////////////////
//
// The run that a level of a column is in, NULL above its last.  uiColumn
// is x + y * REGION_SIZE in the region.
//
//////////////////////////////////////////////////////////////////////////
const SCityRun* FindCityRun(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn, uint8 uiLevel)
{
	const SCityRun*	psRun;
	uint16			uiRuns;

	uiRuns = pasColumns[uiColumn + 1].uiFirstRun - pasColumns[uiColumn].uiFirstRun;
	psRun = &pasRuns[pasColumns[uiColumn].uiFirstRun];
	while (uiRuns != 0)
	{
		if (uiLevel < psRun->uiLevels)
		{
			return psRun;
		}
		uiLevel -= psRun->uiLevels;
		psRun++;
		uiRuns--;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many levels there are before there is only air.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetColumnLevels(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn)
{
	uint16	uiRun;
	uint8	uiLevels;

	uiLevels = 0;
	for (uiRun = pasColumns[uiColumn].uiFirstRun; uiRun != pasColumns[uiColumn + 1].uiFirstRun; uiRun++)
	{
		uiLevels += pasRuns[uiRun].uiLevels;
	}
	return uiLevels;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a column's props start in its region's: the first that isn't in a
// column before it.  They're as many as have that column after it.
//
//////////////////////////////////////////////////////////////////////////
uint16 FindColumnProp(const SCityProp* pasProps, uint16 uiProps, uint8 uiColumn)
{
	uint16	uiFirst;
	uint16	uiMiddle;

	uiFirst = 0;
	while (uiFirst != uiProps)
	{
		uiMiddle = (uint16)(uiFirst + ((uiProps - uiFirst) >> 1));
		if (pasProps[uiMiddle].uiColumn < uiColumn)
		{
			uiFirst = uiMiddle + 1;
		}
		else
		{
			uiProps = uiMiddle;
		}
	}
	return uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// The level the ground is in.  Those under it are a foundation, which
// shows only where the ground drops beside the column.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetGroundLevel(const SCityColumn* psColumn)
{
	return psColumn->uiSlope >> GROUND_LEVEL_SHIFT;
}


//////////////////////////////////////////////////////////////////////////
//
// The height of one corner of a column's ground: 0 the north west, then
// round by way of the north east, in the order of the SLOPE_ flags.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetCornerHeight(const SCityColumn* psColumn, uint8 uiCorner)
{
	return psColumn->uiBase + GetGroundLevel(psColumn) * PATTERN_SIZE + ((psColumn->uiSlope >> uiCorner) & 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Of a region's columns with so many runs after them.
//
//////////////////////////////////////////////////////////////////////////
size GetRegionBytes(size uiRuns) { return sizeof(SCityRegionColumns) + uiRuns * sizeof(SCityRun); }


//////////////////////////////////////////////////////////////////////////
//
// How much higher than its base sloping ground is, in parts of a fine
// cell (GROUND_RISE_PARTS), at a place in half fine cells (0 to 16) from the game cell's
// north west corner.  The ground is two triangles, bent across the
// diagonal whose ends are alike; it's worked out from the corners each
// time and not stored.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetGroundRise(uint8 uiSlope, uint8 uiHalfX, uint8 uiHalfY)
{
	int16	iNorthWest;
	int16	iNorthEast;
	int16	iSouthEast;
	int16	iSouthWest;
	int16	iX;
	int16	iY;

	iNorthWest = uiSlope & 1;
	iNorthEast = (uiSlope >> 1) & 1;
	iSouthEast = (uiSlope >> 2) & 1;
	iSouthWest = (uiSlope >> 3) & 1;
	iX = uiHalfX;
	iY = uiHalfY;
	if (iNorthWest == iSouthEast)
	{
		if (iX >= iY)
		{
			return (uint8)(iNorthWest * 16 + (iNorthEast - iNorthWest) * iX + (iSouthEast - iNorthEast) * iY);
		}
		return (uint8)(iNorthWest * 16 + (iSouthWest - iNorthWest) * iY + (iSouthEast - iSouthWest) * iX);
	}
	if (iX + iY <= 16)
	{
		return (uint8)(iNorthWest * 16 + (iNorthEast - iNorthWest) * iX + (iSouthWest - iNorthWest) * iY);
	}
	return (uint8)(iSouthEast * 16 + (iSouthWest - iSouthEast) * (16 - iX) + (iNorthEast - iSouthEast) * (16 - iY));
}


//////////////////////////////////////////////////////////////////////////
//
// What it comes to in fine cells, to the nearest.
//
//////////////////////////////////////////////////////////////////////////
int32 GetWholeRise(int32 iRise)
{
	return (iRise + GROUND_RISE_PARTS / 2) / GROUND_RISE_PARTS;
}


//////////////////////////////////////////////////////////////////////////
//
// The class of a fine cell of a pattern that isn't turned.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetBlockClass(const SClassBlock* psBlock, uint8 x, uint8 y, uint8 z)
{
	uint8	uiPair;

	//Two to a byte.
	uiPair = psBlock->auiClasses[((((uint16)z << PATTERN_SHIFT) | y) << (PATTERN_SHIFT - 1)) | (x >> 1)];
	return ((x & 1) != 0) ? (uiPair >> 4) : (uiPair & 15);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the city has no picture of the pattern so.  uiSlope is that of its
// column, which one that leans has nothing to do with.
//
//////////////////////////////////////////////////////////////////////////
const SCityPictureEntry* FindCityPicture(const SCityPattern* psPattern, const SCityPictureEntry* pasPictures, uint8 uiTurn, uint8 uiSlope)
{
	const SCityPictureEntry*	psPicture;
	uint8						uiPictures;

	uiSlope = (psPattern->uiLean != SLOPE_FLAT) ? psPattern->uiLean : uiSlope;
	psPicture = &pasPictures[psPattern->uiFirstPicture];
	for (uiPictures = psPattern->uiPictures; uiPictures != 0; uiPictures--)
	{
		if ((psPicture->uiTurn == uiTurn) && (psPicture->uiSlope == uiSlope))
		{
			return psPicture;
		}
		psPicture++;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The lot a game cell is on, or CITY_NONE.  puiRegionLots is at the cell's
// region.
//
//////////////////////////////////////////////////////////////////////////
uint16 FindCityLot(const SCityLot* pasLots, const uint16* puiRegionLots, const uint16* puiLotNumbers, uint16 uiX, uint16 uiY)
{
	const SCityLot*	psLot;
	uint16			ui;

	for (ui = puiRegionLots[0]; ui < puiRegionLots[1]; ui++)
	{
		psLot = &pasLots[puiLotNumbers[ui]];
		if ((uiX >= psLot->uiX) && (uiY >= psLot->uiY) && ((uint16)(uiX - psLot->uiX) < psLot->uiWidth) && ((uint16)(uiY - psLot->uiY) < psLot->uiDepth))
		{
			return puiLotNumbers[ui];
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many sectors a layer of a city that many game cells across and down
// is.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetLayerSectors(uint16 uiWidth, uint16 uiDepth)
{
	uint32	uiBytes;

	uiBytes = (uint32)(uiWidth >> LAYER_SHIFT) * (uiDepth >> LAYER_SHIFT);
	return (uint16)((uiBytes + CITY_SECTOR_BYTES - 1) >> CITY_SECTOR_SHIFT);
}

