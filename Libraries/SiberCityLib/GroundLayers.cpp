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
#include "CityNumbers.h"
#include "FineKind.h"
#include "GroundLayers.h"


#define SAMPLE_FINE_SHIFT	(GROUND_SAMPLE_SHIFT + PATTERN_SHIFT)
#define SAMPLE_FINE			(1 << SAMPLE_FINE_SHIFT)	//Fine cells from one sample to the next.
#define ROUGH_SHIFT			3
#define ROUGH_SIZE			(1 << ROUGH_SHIFT)			//Fine cells from one place that the roughness is chosen at to the next.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundLayers::Init(void)
{
	msSamples.Init(0, 0);
	masTable.Init();
	masSamples.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundLayers::Kill(void)
{
	masSamples.Kill();
	masTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One at each end, for what's between the last two to be worked out.
//
//////////////////////////////////////////////////////////////////////////
int32 CountGroundSamples(int32 iCells) { return iCells / GROUND_SAMPLE_SIZE + 1; }


//////////////////////////////////////////////////////////////////////////
//
// The samples are all nothing until they're set.
//
//////////////////////////////////////////////////////////////////////////
void CGroundLayers::Begin(int32 iWidth, int32 iDepth, const SCityGroundLayer* pasTable, size uiLayers)
{
	size	ui;

	msSamples.Init(CountGroundSamples(iWidth), CountGroundSamples(iDepth));
	masTable.ReInit();
	for (ui = 0; (ui < uiLayers) && (ui < GROUND_LAYERS_MOST); ui++)
	{
		*masTable.Add() = pasTable[ui];
	}
	masSamples.ReInit();
	masSamples.AddNum((size)msSamples.x * msSamples.y);
	memset(masSamples.GetData(), 0, masSamples.ByteSize());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CGroundLayers::GetSampleCounts(void) const { return msSamples; }
SCityGround* CGroundLayers::GetSample(int32 x, int32 y) { return masSamples.Get((size)y * msSamples.x + x); }
CArrayTemplate<SCityGroundLayer>* CGroundLayers::GetTable(void) { return &masTable; }
CArrayTemplate<SCityGround>* CGroundLayers::GetSamples(void) { return &masSamples; }
bool CGroundLayers::IsMade(void) const { return masTable.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// The sample to the north west of a fine place, and how far from it that is.
//
//////////////////////////////////////////////////////////////////////////
size CGroundLayers::FindPart(int32 iFineX, int32 iFineY, SInt32Vec2* psPart)
{
	psPart->Init(iFineX & (SAMPLE_FINE - 1), iFineY & (SAMPLE_FINE - 1));
	return (size)(iFineY >> SAMPLE_FINE_SHIFT) * msSamples.x + (iFineX >> SAMPLE_FINE_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
// Straight from each of four corners to the next, and to the nearest whole number.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBetween(int32 iNorthWest, int32 iNorthEast, int32 iSouthWest, int32 iSouthEast, SInt32Vec2 sPart, int32 iShift)
{
	int32	iSize;

	iSize = 1 << iShift;
	return ((iNorthWest * (iSize - sPart.x) + iNorthEast * sPart.x) * (iSize - sPart.y) + (iSouthWest * (iSize - sPart.x) + iSouthEast * sPart.x) * sPart.y + iSize * iSize / 2) >> (iShift * 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundLayers::GetLand(int32 iFineX, int32 iFineY)
{
	SCityGround*	psNorth;
	SCityGround*	psSouth;
	SInt32Vec2		sPart;

	psNorth = masSamples.Get(FindPart(iFineX, iFineY, &sPart));
	psSouth = psNorth + msSamples.x;
	return GetBetween(psNorth[0].uiLand, psNorth[1].uiLand, psSouth[0].uiLand, psSouth[1].uiLand, sPart, SAMPLE_FINE_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundLayers::GetWater(int32 iFineX, int32 iFineY)
{
	SCityGround*	psNorth;
	SCityGround*	psSouth;
	SInt32Vec2		sPart;

	psNorth = masSamples.Get(FindPart(iFineX, iFineY, &sPart));
	psSouth = psNorth + msSamples.x;
	return GetBetween(psNorth[0].uiWater, psNorth[1].uiWater, psSouth[0].uiWater, psSouth[1].uiWater, sPart, SAMPLE_FINE_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
// A layer that isn't there at all isn't made by its roughness.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundLayers::GetThickness(int32 iFineX, int32 iFineY, size uiLayer)
{
	SCityGround*	psNorth;
	SCityGround*	psSouth;
	SInt32Vec2		sPart;
	int32			iThick;

	psNorth = masSamples.Get(FindPart(iFineX, iFineY, &sPart));
	psSouth = psNorth + msSamples.x;
	iThick = GetBetween(psNorth[0].auiThick[uiLayer], psNorth[1].auiThick[uiLayer], psSouth[0].auiThick[uiLayer], psSouth[1].auiThick[uiLayer], sPart, SAMPLE_FINE_SHIFT);
	return (iThick > 0) ? iThick + GetRoughness(iFineX, iFineY, uiLayer) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// By the place alone, 0 to as much as the table has for that layer.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundLayers::GetRoughness(int32 iFineX, int32 iFineY, size uiLayer)
{
	int32	aiCorners[4];
	int32	iRough;
	int32	i;

	iRough = masTable.Get(uiLayer)->uiRough;
	if (iRough == 0)
	{
		return 0;
	}
	for (i = 0; i < 4; i++)
	{
		aiCorners[i] = (int32)(MixNumber(MixNumber((uint32)((iFineX >> ROUGH_SHIFT) + (i & 1)) * 64 + (uint32)uiLayer) + (uint32)((iFineY >> ROUGH_SHIFT) + (i >> 1))) % (uint32)(iRough + 1));
	}
	return GetBetween(aiCorners[0], aiCorners[1], aiCorners[2], aiCorners[3], SInt32Vec2(iFineX & (ROUGH_SIZE - 1), iFineY & (ROUGH_SIZE - 1)), ROUGH_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
// Down from the land through each layer, but for a skin, which is down from what's on it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundLayers::GetKind(int32 iFineX, int32 iFineY, int32 iFineZ, int32 iSurface)
{
	SCityGroundLayer*	psLayer;
	size				ui;
	int32				iTop;

	if (masTable.NumElements() == 0)
	{
		return FK_Earth;
	}
	iTop = GetLand(iFineX, iFineY);
	for (ui = 0; ui + 1 < masTable.NumElements(); ui++)
	{
		psLayer = masTable.Get(ui);
		if ((psLayer->uiFlags & GROUND_LAYER_SKIN) != 0)
		{
			if ((iSurface != GROUND_PAVED) && (iFineZ >= iSurface - GetThickness(iFineX, iFineY, ui)))
			{
				return psLayer->uiKind;
			}
			continue;
		}
		if (iFineZ >= iTop)
		{
			return FK_Fill;
		}
		iTop -= GetThickness(iFineX, iFineY, ui);
		if (iFineZ >= iTop)
		{
			return psLayer->uiKind;
		}
	}
	return (iFineZ >= GetLand(iFineX, iFineY)) ? (uint16)FK_Fill : masTable.Tail()->uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundLayers::GetLastTop(int32 iFineX, int32 iFineY)
{
	size	ui;
	int32	iTop;

	iTop = GetLand(iFineX, iFineY);
	for (ui = 0; ui + 1 < masTable.NumElements(); ui++)
	{
		iTop -= ((masTable.Get(ui)->uiFlags & GROUND_LAYER_SKIN) != 0) ? 0 : GetThickness(iFineX, iFineY, ui);
	}
	return iTop;
}

