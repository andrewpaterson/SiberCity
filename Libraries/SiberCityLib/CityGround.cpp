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


#define HILL_SIZE			144			//Game cells between the places the land's height is chosen at.
#define VALLEY_FLOOR		8			//Game cells beside a line that are as low as it is,
#define VALLEY_CELLS		3			//and how many more the land takes to rise a fine cell.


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

