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
#include <string.h>
#include "BoardWeaver.h"


#define LIGHT_ONE			65535		//Full light in one of red, green and blue.
#define WEAVE_BAND			369			//How far off a solid colour may be, of WEAVE_LIGHTEST.  Wider, more is solid.
#define WEAVE_MOST_SHOWS	2000000		//Of no use whatever it looks like: a solid colour is always nearer.


//How much light a level of 0 to 255 gives, of LIGHT_ONE: l / 12.92 up to 10 of 255, and ((l + 0.055) / 1.055) to the power 2.4 over
//that.  Written out, as the last bit of a power is the C library's own.
static const uint16	gauiLight[256] =
{
	0, 20, 40, 60, 80, 99, 119, 139, 159, 179, 199, 219, 241, 264, 288, 313,
	340, 367, 396, 427, 458, 491, 526, 562, 599, 637, 677, 718, 761, 805, 851, 898,
	947, 997, 1048, 1101, 1156, 1212, 1270, 1330, 1391, 1453, 1517, 1583, 1651, 1720, 1790, 1863,
	1937, 2013, 2090, 2170, 2250, 2333, 2418, 2504, 2592, 2681, 2773, 2866, 2961, 3058, 3157, 3258,
	3360, 3464, 3570, 3678, 3788, 3900, 4014, 4129, 4247, 4366, 4488, 4611, 4736, 4864, 4993, 5124,
	5257, 5392, 5530, 5669, 5810, 5953, 6099, 6246, 6395, 6547, 6700, 6856, 7014, 7174, 7335, 7500,
	7666, 7834, 8004, 8177, 8352, 8528, 8708, 8889, 9072, 9258, 9445, 9635, 9828, 10022, 10219, 10417,
	10619, 10822, 11028, 11235, 11446, 11658, 11873, 12090, 12309, 12530, 12754, 12980, 13209, 13440, 13673, 13909,
	14146, 14387, 14629, 14874, 15122, 15371, 15623, 15878, 16135, 16394, 16656, 16920, 17187, 17456, 17727, 18001,
	18277, 18556, 18837, 19121, 19407, 19696, 19987, 20281, 20577, 20876, 21177, 21481, 21787, 22096, 22407, 22721,
	23038, 23357, 23678, 24002, 24329, 24658, 24990, 25325, 25662, 26001, 26344, 26688, 27036, 27386, 27739, 28094,
	28452, 28813, 29176, 29542, 29911, 30282, 30656, 31033, 31412, 31794, 32179, 32567, 32957, 33350, 33745, 34143,
	34544, 34948, 35355, 35764, 36176, 36591, 37008, 37429, 37852, 38278, 38706, 39138, 39572, 40009, 40449, 40891,
	41337, 41785, 42236, 42690, 43147, 43606, 44069, 44534, 45002, 45473, 45947, 46423, 46903, 47385, 47871, 48359,
	48850, 49344, 49841, 50341, 50844, 51349, 51858, 52369, 52884, 53401, 53921, 54445, 54971, 55500, 56032, 56567,
	57105, 57646, 58190, 58737, 59287, 59840, 60396, 60955, 61517, 62082, 62650, 63221, 63795, 64372, 64952, 65535,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 GetLight(int32 iLevel) { return gauiLight[iLevel]; }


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
	GetEyeColour(GetLight(Get8BitRedColour(sColour)), GetLight(Get8BitGreenColour(sColour)), GetLight(Get8BitBlueColour(sColour)), psDest);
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
// By how light they look.
//
//////////////////////////////////////////////////////////////////////////
static int CompareChoiceLights(const void* pv1, const void* pv2)
{
	return ((const SWeaveChoice*)pv1)->sColour.iLight - ((const SWeaveChoice*)pv2)->sColour.iLight;
}


//////////////////////////////////////////////////////////////////////////
//
// Every weave that might be of use: any two colours, a quarter or half of
// the second.  The colours are the SFT65's if psPalette is NULL.
//
//////////////////////////////////////////////////////////////////////////
void CBoardWeaver::Init(const SBoardPalette* psPalette)
{
	SBoardPalette	sSFT65;
	SWeaveChoice	sChoice;
	SEyeColour		sLightOnly;
	int64			aaiLight[BOARD_COLOURS][3];
	int64			iMain;
	ARGB32			sColour;
	int32			i;
	int32			j;
	int32			iQuarters;

	if (psPalette == NULL)
	{
		GetSFT65Palette(&sSFT65);
		psPalette = &sSFT65;
	}
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		sColour = psPalette->asColours[i];
		aaiLight[i][0] = GetLight(Get8BitRedColour(sColour));
		aaiLight[i][1] = GetLight(Get8BitGreenColour(sColour));
		aaiLight[i][2] = GetLight(Get8BitBlueColour(sColour));
		GetEyeColour(aaiLight[i][0], aaiLight[i][1], aaiLight[i][2], &masBoard[i]);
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
				sChoice.uiOrder = (uint32)masChoices.NumElements();
				masChoices.Add(&sChoice);
			}
		}
	}

	masChoices.QuickSort(CompareChoiceLights);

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
// The first of the choices that's no darker, or as many as there are.
//
//////////////////////////////////////////////////////////////////////////
size CBoardWeaver::FindLight(int32 iLight)
{
	size	uiLow;
	size	uiHigh;
	size	uiMiddle;

	uiLow = 0;
	uiHigh = masChoices.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		if (masChoices.Get(uiMiddle)->sColour.iLight < iLight)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	return uiLow;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest, and of those that are as near as each other the first that
// was made.  The choices are looked at from the lightness that's wanted
// outwards, until that alone is further off than the nearest is.
//
//////////////////////////////////////////////////////////////////////////
void CBoardWeaver::Find(ARGB32 sColour, SBoardWeave* psDest)
{
	SEyeColour		sWanted;
	SWeaveChoice*	psChoice;
	SWeaveChoice*	psNearest;
	int64			iLeast;
	int64			iOff;
	int64			iFar;
	int32			iStep;
	int32			i;
	size			uiFrom;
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

	psNearest = NULL;
	uiFrom = FindLight(sWanted.iLight);
	for (iStep = -1; iStep <= 1; iStep += 2)
	{
		//Below the first there's no more to look at: the index comes round to more than there are.
		for (ui = (iStep > 0) ? uiFrom : uiFrom - 1; ui < masChoices.NumElements(); ui += iStep)
		{
			psChoice = masChoices.Get(ui);
			iFar = psChoice->sColour.iLight - sWanted.iLight;
			if (iFar * iFar * 2 > iLeast)
			{
				break;
			}
			iOff = GetDifference(&psChoice->sColour, &sWanted, WEAVE_TINT_WEIGHT) + psChoice->iShows;
			if ((iOff < iLeast) || ((iOff == iLeast) && (psNearest != NULL) && (psChoice->uiOrder < psNearest->uiOrder)))
			{
				iLeast = iOff;
				psNearest = psChoice;
			}
		}
	}
	if (psNearest != NULL)
	{
		psDest->uiMain = psNearest->uiMain;
		psDest->uiOther = psNearest->uiOther;
		psDest->uiQuarters = psNearest->uiQuarters;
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

	psKept = masKept.Get((sColour & 0xffffff) * 2654435761u >> (32 - WEAVES_KEPT_BITS));
	if (psKept->sColour != sColour)
	{
		Find(sColour, &psKept->sWeave);
		psKept->sColour = sColour;
	}
	return &psKept->sWeave;
}

