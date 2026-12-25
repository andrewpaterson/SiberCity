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


#define STEAM_PUFFS		8
#define STEAM_THICKEST	135		//Of 255.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlumePictures::Init(void)
{
	int32	i;

	for (i = 0; i < STEAM_FRAMES; i++)
	{
		macSteam[i].Init(STEAM_WIDTH, STEAM_HEIGHT);
		DrawSteam(&macSteam[i], i);
	}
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
	for (i = 0; i < STEAM_FRAMES; i++)
	{
		macSteam[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPlumePictures::GetSteam(uint32 uiFrame) { return &macSteam[uiFrame % STEAM_FRAMES]; }
CColourPicture* CPlumePictures::GetFlame(uint32 uiFrame) { return &macFlames[uiFrame % FLAME_FRAMES]; }


//////////////////////////////////////////////////////////////////////////
//
// Puffs that rise one after another, wider and thinner as they go, each
// taking all the frames to reach the top.  There are only three
// thicknesses, so that its edges are as crisp as what's painted.
//
//////////////////////////////////////////////////////////////////////////
void CPlumePictures::DrawSteam(CColourPicture* pcDest, int32 iFrame)
{
	float	fAge;
	float	fThick;
	float	fRadius;
	float	fX;
	float	fY;
	float	fFar;
	int32	iThick;
	int32	i;
	int32	x;
	int32	y;

	for (y = 0; y < STEAM_HEIGHT; y++)
	{
		for (x = 0; x < STEAM_WIDTH; x++)
		{
			fThick = 0.0f;
			for (i = 0; i < STEAM_PUFFS; i++)
			{
				fAge = fmodf((float)iFrame / (float)STEAM_FRAMES + (float)i / (float)STEAM_PUFFS, 1.0f);
				fRadius = 3.2f + fAge * 7.0f;
				fX = (float)STEAM_WIDTH * 0.5f + sinf(fAge * 5.0f + (float)i * 2.1f) * fAge * 4.5f + fAge * 2.5f;
				fY = (float)STEAM_HEIGHT - 1.0f - fAge * (float)(STEAM_HEIGHT - 10);
				fFar = (((float)x - fX) * ((float)x - fX) + ((float)y - fY) * ((float)y - fY) * 1.3f) / (fRadius * fRadius);
				if (fFar < 1.0f)
				{
					fThick += (1.0f - fFar) * (1.0f - fAge);
				}
			}
			iThick = Lesser((int32)(fThick * 4.2f + 0.55f), 3);
			if (iThick > 0)
			{
				pcDest->Set(x, y, Set32BitColour((uint32)158, (uint32)178, (uint32)176, (uint32)(STEAM_THICKEST * iThick / 3)));
			}
		}
	}
}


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

	fTurn = (float)iFrame * 6.2831853f / (float)FLAME_FRAMES;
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
				pcDest->Set(x, y, Set32BitColour((uint32)252, (uint32)226, (uint32)142, (uint32)255));
			}
			else if (fHeat > 0.2f)
			{
				pcDest->Set(x, y, Set32BitColour((uint32)243, (uint32)160, (uint32)66, (uint32)255));
			}
			else if (fHeat > 0.0f)
			{
				pcDest->Set(x, y, Set32BitColour((uint32)196, (uint32)80, (uint32)44, (uint32)255));
			}
		}
	}
}
