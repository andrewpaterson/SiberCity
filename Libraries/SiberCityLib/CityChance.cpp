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
#include "BaseLib/PointerRemapper.h"
#include "CityChance.h"


//////////////////////////////////////////////////////////////////////////
//
// 0 to 99, always the same for the same place and iWhat, so that anything
// can be asked about any cell in any order.
//
//////////////////////////////////////////////////////////////////////////
int32 GetChance(int32 x, int32 y, int32 iWhat)
{
	uint32	ui;

	ui = (uint32)x * 0x9e3779b1u ^ (uint32)y * 0x85ebca77u ^ (uint32)iWhat * 0xc2b2ae3du;
	ui ^= ui >> 15;
	ui *= 0x2c1b3c6du;
	ui ^= ui >> 12;
	ui *= 0x297a2d39u;
	ui ^= ui >> 15;
	return (int32)(ui % 100);
}


//////////////////////////////////////////////////////////////////////////
//
// All of uiCount weights added up, each uiStride bytes after the one before
// it, so that they may be a field of a table's rows.
//
//////////////////////////////////////////////////////////////////////////
int32 SumWeights(const int32* piWeight, size uiStride, size uiCount)
{
	size	ui;
	int32	iAll;

	iAll = 0;
	for (ui = 0; ui < uiCount; ui++)
	{
		iAll += *piWeight;
		piWeight = (const int32*)RemapSinglePointer(piWeight, uiStride);
	}
	return iAll;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the weights iChance falls to.  It may be anything from 0 up.
// uiCount if they're all 0.
//
//////////////////////////////////////////////////////////////////////////
size PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance)
{
	size	ui;
	int32	iAll;

	iAll = SumWeights(piWeight, uiStride, uiCount);
	if (iAll == 0)
	{
		return uiCount;
	}
	iChance %= iAll;
	for (ui = 0; iChance >= *piWeight; ui++)
	{
		iChance -= *piWeight;
		piWeight = (const int32*)RemapSinglePointer(piWeight, uiStride);
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of an array that's nothing but weights.
//
//////////////////////////////////////////////////////////////////////////
int32 SumWeights(const int32* paiWeights, size uiCount) { return SumWeights(paiWeights, sizeof(int32), uiCount); }
size PickWeighted(const int32* paiWeights, size uiCount, int32 iChance) { return PickWeighted(paiWeights, sizeof(int32), uiCount, iChance); }
