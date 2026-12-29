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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "SupportLib/ColourARGB32.h"
#include "PlumePictures.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlumePictures::Init(void)
{
	int32	i;

	for (i = 0; i < FLAME_FRAMES; i++)
	{
		macFlames[i].Init(FLAME_WIDTH, FLAME_HEIGHT);
		DrawFlame(&macFlames[i], i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlumePictures::Kill(void)
{
	int32	i;

	for (i = 0; i < FLAME_FRAMES; i++)
	{
		macFlames[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPlumePictures::GetFlame(uint32 uiFrame) { return &macFlames[uiFrame % FLAME_FRAMES]; }


//////////////////////////////////////////////////////////////////////////
//
// Three tongues of it, each going up and down in its own time, yellow in
// the middle and red at the tips.
//
//////////////////////////////////////////////////////////////////////////
void CPlumePictures::DrawFlame(CColourPicture* pcDest, int32 iFrame)
{
	static const float	afMiddles[3] = {3.6f, 6.8f, 10.0f};
	float				fTurn;
	float				fTall;
	float				fHeat;
	float				fUp;
	float				fAside;
	float				fHere;
	int32				i;
	int32				x;
	int32				y;

	fTurn = (float)iFrame * ONCE_ROUND / (float)FLAME_FRAMES;
	for (y = 0; y < FLAME_HEIGHT; y++)
	{
		for (x = 0; x < FLAME_WIDTH; x++)
		{
			fHeat = 0.0f;
			fUp = (float)(FLAME_HEIGHT - 1 - y);
			for (i = 0; i < 3; i++)
			{
				fTall = ((i == 1) ? 12.5f : 8.0f) + 3.5f * sinf(fTurn * (float)(1 + i % 2) + (float)i * 2.2f);
				fAside = fabsf((float)x + 0.5f - afMiddles[i] - sinf(fTurn + fUp * 0.45f + (float)i) * fUp * 0.09f);
				fHere = 1.0f - fUp / fTall - fAside / ((i == 1) ? 4.6f : 3.4f);
				fHeat = (fHere > fHeat) ? fHere : fHeat;
			}
			if (fHeat > 0.45f)
			{
				pcDest->Set(x, y, GetColour(0xfce28e));
			}
			else if (fHeat > 0.2f)
			{
				pcDest->Set(x, y, GetColour(0xf3a042));
			}
			else if (fHeat > 0.0f)
			{
				pcDest->Set(x, y, GetColour(0xc4502c));
			}
		}
	}
}
