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
#include "BaseLib/StdRandom.h"
#include "CityGrid.h"
#include "CityGround.h"
#include "CityNumbers.h"
#include "FineKind.h"
#include "TableRows.h"


#define HILL_SIZE			144			//Game cells between the places the land's height is chosen at.
#define VALLEY_FLOOR		8			//Game cells beside a line that are as low as it is,
#define VALLEY_CELLS		3			//and how many more the land takes to rise a fine cell.


#define SPREAD_SIZE			40			//Game cells between the places that how thick a layer is is chosen at.
#define SPREAD_FULL			256			//All of what a layer's thickness can be more by.
#define WET_CELLS			56			//How far from a canal there's any silt or sand.
#define WET_FULL			256
#define WATER_DRY			-20			//How high the water stands under the lowest ground where there's no canal.


enum EMadeLayer
{
	ML_Topsoil,
	ML_Silt,
	ML_Clay,
	ML_Sand,
	ML_Gravel,
	ML_BrokenRock,
	ML_Bedrock,

	ML_Max,
};


static const SCityGroundLayer	gasMadeLayers[] =
{
	{FK_Topsoil,	0,	GROUND_LAYER_SKIN},
	{FK_Silt,		1,	0},
	{FK_Clay,		2,	0},
	{FK_Sand,		2,	0},
	{FK_Gravel,		2,	0},
	{FK_BrokenRock,	4,	0},
	{FK_Bedrock,	0,	0},
};
static_assert((NUM_ROWS(gasMadeLayers) == ML_Max) && (ML_Max <= GROUND_LAYERS_MOST), "A row for each layer, and no more than a sample has.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::Init(int32 iWidth, int32 iDepth, uint32 uiSeed, int32 iRelief)
{
	CRandom	cRandom;
	size	ui;

	miRelief = Lesser(iRelief, CITY_HEIGHTS_MOST);
	miHillsAcross = iWidth / HILL_SIZE + 2;
	maiHills.Init();
	maiHills.AddNum((size)miHillsAcross * (iDepth / HILL_SIZE + 2));
	macLowest.Init();
	macWater.Init();
	miWater = WATER_DRY;
	muiSeed = uiSeed;
	msSize.Init(iWidth, iDepth);
	cRandom.Init(uiSeed ^ 0x47524f55);
	for (ui = 0; ui < maiHills.NumElements(); ui++)
	{
		*maiHills.Get(ui) = cRandom.Next(0, miRelief * LAND_PARTS);
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::Kill(void)
{
	macWater.Kill();
	macLowest.Kill();
	maiHills.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::AddLowest(CInt32Rect* pcRect) { macLowest.Add(pcRect); }
int32 CCityGround::GetRelief(void) const { return miRelief; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::Flatten(void)
{
	size	ui;

	miRelief = miRelief * 3 / 4;
	for (ui = 0; ui < maiHills.NumElements(); ui++)
	{
		*maiHills.Get(ui) = Lesser(*maiHills.Get(ui) * 3 / 4, miRelief * LAND_PARTS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from a rectangle, along x or y by which is further.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetApart(CInt32Rect* pcRect, int32 x, int32 y)
{
	int32	iX;
	int32	iY;

	iX = Greater(Greater(pcRect->GetLeft() - x, x - pcRect->GetRight()), 0);
	iY = Greater(Greater(pcRect->GetTop() - y, y - pcRect->GetBottom()), 0);
	return Greater(iX, iY);
}


//////////////////////////////////////////////////////////////////////////
//
// Every canal's water is as high as the next one's.
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::AddWater(CInt32Rect* pcRect, int32 iSurface)
{
	macWater.Add(pcRect);
	miWater = iSurface;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a rectangle of corners is on ground that's kept lowest.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGround::IsLowest(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	CInt32Rect*	pcRect;
	size		ui;

	for (ui = 0; ui < macLowest.NumElements(); ui++)
	{
		pcRect = macLowest.Get(ui);
		if ((iLeft <= pcRect->GetRight()) && (iRight >= pcRect->GetLeft()) && (iTop <= pcRect->GetBottom()) && (iBottom >= pcRect->GetTop()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How high the land is before anything is built on it, in sixteenths of a
// fine cell, 0 to the relief.  Between the hills' places it's a smooth
// curve, in whole numbers so it's the same on any machine.  It's no higher
// than it can rise from the nearest of the lowest ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGround::GetLand(int32 x, int32 y)
{
	int32	iX;
	int32	iY;
	int32	iPartX;
	int32	iPartY;
	int32	iNorth;
	int32	iSouth;
	int32	iLand;
	int32	iAway;
	int32*	piHill;
	size	ui;

	iX = x / HILL_SIZE;
	iY = y / HILL_SIZE;
	iPartX = (x % HILL_SIZE) * 256 / HILL_SIZE;
	iPartY = (y % HILL_SIZE) * 256 / HILL_SIZE;
	iPartX = iPartX * iPartX * (3 * 256 - 2 * iPartX) / 65536;
	iPartY = iPartY * iPartY * (3 * 256 - 2 * iPartY) / 65536;
	piHill = maiHills.Get((size)iY * miHillsAcross + iX);
	iNorth = piHill[0] * (256 - iPartX) + piHill[1] * iPartX;
	iSouth = piHill[miHillsAcross] * (256 - iPartX) + piHill[miHillsAcross + 1] * iPartX;
	iLand = (iNorth / 256 * (256 - iPartY) + iSouth / 256 * iPartY) / 256;
	for (ui = 0; ui < macLowest.NumElements(); ui++)
	{
		iAway = GetApart(macLowest.Get(ui), x, y) - VALLEY_FLOOR;
		iLand = Lesser(iLand, Greater(iAway, 0) * LAND_PARTS / VALLEY_CELLS);
	}
	return iLand;
}


//////////////////////////////////////////////////////////////////////////
//
// A layer's own hills and hollows, 0 to SPREAD_FULL.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGround::GetSpread(int32 x, int32 y, uint32 uiOf)
{
	int32	aiCorners[4];
	int32	iPartX;
	int32	iPartY;
	int32	i;

	for (i = 0; i < 4; i++)
	{
		aiCorners[i] = (int32)(MixNumber(MixNumber(MixNumber(muiSeed * 16 + uiOf) + (uint32)(x / SPREAD_SIZE + (i & 1))) + (uint32)(y / SPREAD_SIZE + (i >> 1))) % (SPREAD_FULL + 1));
	}
	iPartX = x % SPREAD_SIZE;
	iPartY = y % SPREAD_SIZE;
	return GetPartWay(GetPartWay(aiCorners[0], aiCorners[1], iPartX, SPREAD_SIZE), GetPartWay(aiCorners[2], aiCorners[3], iPartX, SPREAD_SIZE), iPartY, SPREAD_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of what water leaves there is, 0 to WET_FULL: all of it at a canal, and less further off and higher up.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGround::GetWet(int32 x, int32 y)
{
	size	ui;
	int32	iNearest;

	iNearest = WET_CELLS;
	for (ui = 0; ui < macWater.NumElements(); ui++)
	{
		iNearest = Lesser(iNearest, GetApart(macWater.Get(ui), x, y));
	}
	return Greater(WET_FULL - iNearest * WET_FULL / WET_CELLS - GetLand(x, y) / LAND_PARTS * 8, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGround::GetWater(int32 x, int32 y) { return miWater + GetLand(x, y) / LAND_PARTS / 2; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::SetSample(SCityGround* psDest, int32 x, int32 y, int32 iLowest)
{
	int32	iLand;
	int32	iWet;
	int32	iLow;		//Of SPREAD_FULL: half as much is left of the clay on the highest land as on the lowest.

	iLand = GetLand(x, y);
	iWet = GetWet(x, y);
	iLow = SPREAD_FULL - iLand * SPREAD_FULL / 2 / Greater(miRelief * LAND_PARTS, 1);
	psDest->uiLand = (uint16)(iLowest + iLand / LAND_PARTS);
	psDest->uiWater = (uint16)Greater(iLowest + GetWater(x, y), 0);
	psDest->auiThick[ML_Topsoil] = (uint8)(1 + GetSpread(x, y, ML_Topsoil) * 2 / SPREAD_FULL);
	psDest->auiThick[ML_Silt] = (uint8)((6 + GetSpread(x, y, ML_Silt) * 10 / SPREAD_FULL) * iWet / WET_FULL);
	psDest->auiThick[ML_Clay] = (uint8)((8 + GetSpread(x, y, ML_Clay) * 30 / SPREAD_FULL) * iLow / SPREAD_FULL * (WET_FULL * 4 - iWet * 3) / (WET_FULL * 4));
	psDest->auiThick[ML_Sand] = (uint8)((8 + GetSpread(x, y, ML_Sand) * 14 / SPREAD_FULL) * iWet / WET_FULL);
	psDest->auiThick[ML_Gravel] = (uint8)(GetSpread(x, y, ML_Gravel) * 14 / SPREAD_FULL);
	psDest->auiThick[ML_BrokenRock] = (uint8)(3 + GetSpread(x, y, ML_BrokenRock) * 12 / SPREAD_FULL);
}


//////////////////////////////////////////////////////////////////////////
//
// After the city's been laid out, for the land's final heights and its canal.
//
//////////////////////////////////////////////////////////////////////////
void CCityGround::MakeLayers(CGroundLayers* pcDest, int32 iWidth, int32 iDepth, int32 iLowest)
{
	SInt32Vec2	sSamples;
	int32		x;
	int32		y;

	pcDest->Begin(iWidth, iDepth, gasMadeLayers, NUM_ROWS(gasMadeLayers));
	sSamples = pcDest->GetSampleCounts();
	for (y = 0; y < sSamples.y; y++)
	{
		for (x = 0; x < sSamples.x; x++)
		{
			SetSample(pcDest->GetSample(x, y), Lesser(x * GROUND_SAMPLE_SIZE, msSize.x), Lesser(y * GROUND_SAMPLE_SIZE, msSize.y), iLowest);
		}
	}
}

