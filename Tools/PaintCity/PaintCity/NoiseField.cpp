/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "NoiseField.h"
#include "PythonMath.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNoiseField::Init(uint32 uiSeed, float64 fApart)
{
	CPythonRandom	cRandom;
	int32			iPlaces;
	int32			x;
	int32			y;

	mfApart = fApart;
	cRandom.Init(uiSeed);
	iPlaces = (int32)(3 / fApart) + 3;
	for (y = 0; y < iPlaces; y++)
	{
		for (x = 0; x < iPlaces; x++)
		{
			mafPlaces[y][x] = cRandom.Random();
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CNoiseField::Get(float64 x, float64 y) const
{
	float64	u;
	float64	v;
	int32	iX;
	int32	iY;

	u = x / mfApart;
	v = y / mfApart;
	iX = (int32)u;
	iY = (int32)v;
	u -= iX;
	v -= iY;
	u = u * u * (3 - 2 * u);
	v = v * v * (3 - 2 * v);
	return (mafPlaces[iY][iX] * (1 - u) + mafPlaces[iY][iX + 1] * u) * (1 - v) + (mafPlaces[iY + 1][iX] * (1 - u) + mafPlaces[iY + 1][iX + 1] * u) * v;
}

