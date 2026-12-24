/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BoardWeaver.h"


#define LIGHT_ONE			65535		//Full light in one of red, green and blue.
#define WEAVE_TINT_WEIGHT	5			//A difference in tint counts for this many halves of one in lightness.
#define WEAVE_BAND			369			//How far off a solid colour may be, of WEAVE_LIGHTEST.  Wider, more is solid.
#define WEAVE_MOST_SHOWS	2000000		//Of no use whatever it looks like: a solid colour is always nearer.


//What the SFT65's resistors make of red's and green's three bits and blue's two, of 255.
static const uint8	gauiBoardRedGreen[8] = {0, 36, 71, 107, 148, 184, 219, 255};
static const uint8	gauiBoardBlue[4] = {0, 86, 169, 255};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetBoardColour(uint8 uiColour)
{
	return Set32BitColour((uint32)gauiBoardRedGreen[uiColour & 7], (uint32)gauiBoardRedGreen[(uiColour >> 3) & 7], (uint32)gauiBoardBlue[uiColour >> 6], (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// How much light a level of 0 to 255 gives, of LIGHT_ONE.
//
//////////////////////////////////////////////////////////////////////////
int64 GetLight(int32 iLevel)
{
	double	fLevel;

	fLevel = iLevel / 255.0;
	fLevel = (iLevel <= 10) ? fLevel / 12.92 : pow((fLevel + 0.055) / 1.055, 2.4);
	return (int64)(fLevel * LIGHT_ONE + 0.5);
}


//////////////////////////////////////////////////////////////////////////
//
// The largest whole number whose cube is no more than i.
//
//////////////////////////////////////////////////////////////////////////
int64 GetCubeRoot(int64 i)
{
	int64	iRoot;
	int64	iBit;

	iRoot = 0;
	for (iBit = WEAVE_LIGHTEST; iBit > 0; iBit >>= 1)
	{
		if ((iRoot + iBit) * (iRoot + iBit) * (iRoot + iBit) <= i)
		{
			iRoot += iBit;
		}
	}
	return iRoot;
}


//////////////////////////////////////////////////////////////////////////
//
// Oklab's numbers, in 65536ths.
//
//////////////////////////////////////////////////////////////////////////
void GetEyeColour(int64 iRed, int64 iGreen, int64 iBlue, SEyeColour* psDest)
{
	int64	iLong;
	int64	iMiddle;
	int64	iShort;

	//Each sum is of 2 to the 32nd, and 2 to the 39th is WEAVE_LIGHTEST's cube.
	iLong = GetCubeRoot((iRed * 27015 + iGreen * 35149 + iBlue * 3372) << 7);
	iMiddle = GetCubeRoot((iRed * 13887 + iGreen * 44610 + iBlue * 7039) << 7);
	iShort = GetCubeRoot((iRed * 5787 + iGreen * 18463 + iBlue * 41286) << 7);
	psDest->iLight = (int32)((iLong * 13792 + iMiddle * 52011 - iShort * 267) / 65536);
	psDest->iRedGreen = (int32)((iLong * 129630 - iMiddle * 159160 + iShort * 29530) / 65536);
	psDest->iYellowBlue = (int32)((iLong * 1698 + iMiddle * 51300 - iShort * 52998) / 65536);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetEyeColour(ARGB32 sColour, SEyeColour* psDest)
{
	GetEyeColour(GetLight((int32)(sColour & 0xff)), GetLight((int32)((sColour >> 8) & 0xff)), GetLight((int32)((sColour >> 16) & 0xff)), psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// How different two colours look, squared and doubled.
//
//////////////////////////////////////////////////////////////////////////
int64 GetDifference(const SEyeColour* ps1, const SEyeColour* ps2, int32 iTintWeight)
{
	int64	iLight;
	int64	iRedGreen;
	int64	iYellowBlue;

	iLight = ps1->iLight - ps2->iLight;
	iRedGreen = ps1->iRedGreen - ps2->iRedGreen;
	iYellowBlue = ps1->iYellowBlue - ps2->iYellowBlue;
	return iLight * iLight * 2 + (iRedGreen * iRedGreen + iYellowBlue * iYellowBlue) * iTintWeight;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel is the weave's other colour.  The pattern is on the
// picture's even pixels, and game cells are an even number of pixels apart
// every way, so it runs on from one's picture to the next's.
//
//////////////////////////////////////////////////////////////////////////
bool IsWovenPixel(const SBoardWeave* psWeave, int32 x, int32 y)
{
	static const uint8	auiOrder[4] = {0, 2, 3, 1};

	return auiOrder[(y & 1) * 2 + (x & 1)] < psWeave->uiQuarters;
}


//////////////////////////////////////////////////////////////////////////
//
// Every weave that might be of use: any two colours, a quarter or half of
// the second.
//
//////////////////////////////////////////////////////////////////////////
void CBoardWeaver::Init(void)
{
	SWeaveChoice	sChoice;
	SEyeColour		sLightOnly;
	int64			aaiLight[BOARD_COLOURS][3];
	int64			iMain;
	ARGB32			sColour;
	int32			i;
	int32			j;
	int32			iQuarters;

	for (i = 0; i < BOARD_COLOURS; i++)
	{
		sColour = GetBoardColour((uint8)i);
		aaiLight[i][0] = GetLight((int32)(sColour & 0xff));
		aaiLight[i][1] = GetLight((int32)((sColour >> 8) & 0xff));
		aaiLight[i][2] = GetLight((int32)((sColour >> 16) & 0xff));
		GetEyeColour(sColour, &masBoard[i]);
	}

	masChoices.Init();
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		for (j = 0; j < BOARD_COLOURS; j++)
		{
			//Of the difference between the two, 15 hundredths of what's in lightness and 5 of what's in tint.
			sLightOnly = masBoard[i];
			sLightOnly.iLight = masBoard[j].iLight;
			sChoice.iShows = (GetDifference(&masBoard[i], &sLightOnly, 0) * 15 + GetDifference(&sLightOnly, &masBoard[j], 2) * 5) / 100;
			if ((i == j) || (sChoice.iShows > WEAVE_MOST_SHOWS))
			{
				continue;
			}
			sChoice.uiMain = (uint8)i;
			sChoice.uiOther = (uint8)j;
			for (iQuarters = 1; iQuarters <= ((i < j) ? 2 : 1); iQuarters++)
			{
				iMain = 4 - iQuarters;
				GetEyeColour((aaiLight[i][0] * iMain + aaiLight[j][0] * iQuarters) / 4, (aaiLight[i][1] * iMain + aaiLight[j][1] * iQuarters) / 4,
					(aaiLight[i][2] * iMain + aaiLight[j][2] * iQuarters) / 4, &sChoice.sColour);
				sChoice.uiQuarters = (uint8)iQuarters;
				masChoices.Add(&sChoice);
			}
		}
	}

	masKept.Init();
	masKept.AddNum(WEAVES_KEPT);
	memset(masKept.GetData(), 0, WEAVES_KEPT * sizeof(SKeptWeave));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBoardWeaver::Kill(void)
{
	masKept.Kill();
	masChoices.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBoardWeaver::Find(ARGB32 sColour, SBoardWeave* psDest)
{
	SEyeColour		sWanted;
	SWeaveChoice*	psChoice;
	int64			iLeast;
	int64			iOff;
	int32			i;
	size			ui;

	GetEyeColour(sColour, &sWanted);
	memset(psDest, 0, sizeof(SBoardWeave));
	psDest->iLight = sWanted.iLight;
	iLeast = 0x7fffffffffffffffll;
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		iOff = GetDifference(&masBoard[i], &sWanted, WEAVE_TINT_WEIGHT);
		if (iOff < iLeast)
		{
			iLeast = iOff;
			psDest->uiMain = (uint8)i;
		}
	}
	psDest->uiOther = psDest->uiMain;
	psDest->uiSolid = psDest->uiMain;
	if (iLeast < (int64)WEAVE_BAND * WEAVE_BAND * 2)
	{
		return;
	}

	for (ui = 0; ui < masChoices.NumElements(); ui++)
	{
		psChoice = masChoices.Get(ui);
		iOff = GetDifference(&psChoice->sColour, &sWanted, WEAVE_TINT_WEIGHT) + psChoice->iShows;
		if (iOff < iLeast)
		{
			iLeast = iOff;
			psDest->uiMain = psChoice->uiMain;
			psDest->uiOther = psChoice->uiOther;
			psDest->uiQuarters = psChoice->uiQuarters;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Until the next is asked for.
//
//////////////////////////////////////////////////////////////////////////
const SBoardWeave* CBoardWeaver::Get(ARGB32 sColour)
{
	SKeptWeave*	psKept;

	psKept = masKept.Get(((sColour & 0xffffff) * 2654435761u >> 16) % WEAVES_KEPT);
	if (psKept->sColour != sColour)
	{
		Find(sColour, &psKept->sWeave);
		psKept->sColour = sColour;
	}
	return &psKept->sWeave;
}

