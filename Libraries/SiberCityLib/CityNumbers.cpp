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
#include "CityNumbers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Lesser(int32 i1, int32 i2) { return (i1 < i2) ? i1 : i2; }
int32 Greater(int32 i1, int32 i2) { return (i1 > i2) ? i1 : i2; }


//////////////////////////////////////////////////////////////////////////
//
// So many of a hundred of it, for as much as there may be of it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPercent(int32 iOf, int32 iPercent) { return iOf / 100 * iPercent + iOf % 100 * iPercent / 100; }


//////////////////////////////////////////////////////////////////////////
//
// The nearest to so many of iParts of the way from one to the other, whichever's the greater.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPartWay(int32 iFrom, int32 iTo, int32 iPart, int32 iParts)
{
	int32	iFar;

	iFar = (iTo - iFrom) * iPart * 2;
	return iFrom + (iFar + ((iFar < 0) ? -iParts : iParts)) / (iParts * 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A number that has nothing to do with it to look at, but is always the
// same one.
//
//////////////////////////////////////////////////////////////////////////
uint32 MixNumber(uint32 uiNumber)
{
	uiNumber ^= uiNumber >> 16;
	uiNumber *= 0x7feb352d;
	uiNumber ^= uiNumber >> 15;
	uiNumber *= 0x846ca68b;
	return uiNumber ^ (uiNumber >> 16);
}


//////////////////////////////////////////////////////////////////////////
//
// So many times in a hundred.
//
//////////////////////////////////////////////////////////////////////////
bool IsLikely(CRandom* pcRandom, int32 iPercent) { return pcRandom->Next(0, 99) < iPercent; }

