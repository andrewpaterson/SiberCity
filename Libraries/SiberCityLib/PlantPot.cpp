/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CityLayout.h"
#include "PlantPot.h"


#define POT_GREENER		22		//A leaf has this much more green than red,
#define POT_COLOURED	36		//and isn't as grey as this.
#define POT_DARK_RED	12		//Its dark edges have no more red than this, and
#define POT_BLUER		14		//this much more blue.
#define POT_ROUND		6		//What has this many of the plant's pixels round it, of 8, is the plant's too.
#define POT_EARTH		6		//Earth has this much more red than blue.
#define POT_EDGE		3		//The rows that the box's far edge takes up, over the earth.
#define POT_BEHIND		(DEPTH_UNITS * 2)	//How much farther than the plant what it hides is at the least, so that the plant doesn't go behind it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantPot::Init(CColourPicture* pcPicture, CDepthPicture* pcDepths)
{
	bool	bPlant;
	int32	x;
	int32	y;

	mpcPicture = pcPicture;
	mpcDepths = pcDepths;
	mabPlant.Init();
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			bPlant = IsPlantColour(pcPicture->Get(x, y));
			mabPlant.Add(&bPlant);
		}
	}
	KeepLargest();
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			if ((pcPicture->Get(x, y) != COLOUR_CLEAR) && (CountPlant(x, y) >= POT_ROUND))
			{
				*mabPlant.Get((size)y * pcPicture->GetWidth() + x) = true;
			}
		}
	}
	FindMiddle();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantPot::Kill(void) { mabPlant.Kill(); }
bool CPlantPot::IsPlant(int32 x, int32 y)
{
	return (x >= 0) && (y >= 0) && (x < mpcPicture->GetWidth()) && (y < mpcPicture->GetHeight()) && *mabPlant.Get((size)y * mpcPicture->GetWidth() + x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPlantPot::IsPlantColour(ARGB32 sColour)
{
	int32	iRed;
	int32	iBlue;

	if (sColour == COLOUR_CLEAR)
	{
		return false;
	}
	iRed = (int32)Get8BitRedColour(sColour);
	iBlue = (int32)Get8BitBlueColour(sColour);
	return (((int32)Get8BitGreenColour(sColour) - iRed >= POT_GREENER) && (GetSpread(sColour) >= POT_COLOURED)) || ((iRed <= POT_DARK_RED) && (iBlue - iRed >= POT_BLUER));
}


//////////////////////////////////////////////////////////////////////////
//
// Of the 8 pixels round one.
//
//////////////////////////////////////////////////////////////////////////
int32 CPlantPot::CountPlant(int32 x, int32 y)
{
	int32	iPlant;
	int32	i;

	iPlant = 0;
	for (i = 0; i < 9; i++)
	{
		iPlant += ((i != 4) && IsPlant(x + i % 3 - 1, y + i / 3 - 1)) ? 1 : 0;
	}
	return iPlant;
}


//////////////////////////////////////////////////////////////////////////
//
// The plant is one piece, and a speck of its colour somewhere on the box isn't a part of it.
//
//////////////////////////////////////////////////////////////////////////
void CPlantPot::KeepLargest(void)
{
	CArrayTemplate<int32>	aiPiece;
	CArrayTemplate<int32>	aiLargest;
	int32					iWidth;
	int32					iAt;
	int32					iTo;
	int32					i;
	int32					j;
	size					ui;

	iWidth = mpcPicture->GetWidth();
	aiPiece.Init();
	aiLargest.Init();
	for (i = 0; i < (int32)mabPlant.NumElements(); i++)
	{
		if (!*mabPlant.Get(i))
		{
			continue;
		}
		aiPiece.ReInit();
		aiPiece.Add(&i);
		*mabPlant.Get(i) = false;
		for (ui = 0; ui < aiPiece.NumElements(); ui++)
		{
			iAt = *aiPiece.Get(ui);
			for (j = 0; j < 9; j++)
			{
				if (IsPlant(iAt % iWidth + j % 3 - 1, iAt / iWidth + j / 3 - 1))
				{
					iTo = iAt + j % 3 - 1 + (j / 3 - 1) * iWidth;
					aiPiece.Add(&iTo);
					*mabPlant.Get(iTo) = false;
				}
			}
		}
		if (aiPiece.NumElements() > aiLargest.NumElements())
		{
			aiLargest.Copy(&aiPiece);
		}
	}
	for (ui = 0; ui < aiLargest.NumElements(); ui++)
	{
		*mabPlant.Get(*aiLargest.Get(ui)) = true;
	}
	aiLargest.Kill();
	aiPiece.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The far corner is over the near one, halfway along the box.
//
//////////////////////////////////////////////////////////////////////////
void CPlantPot::FindMiddle(void)
{
	int32	iFirst;
	int32	iLast;
	int32	x;
	int32	y;

	iFirst = mpcPicture->GetWidth();
	iLast = 0;
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		for (x = 0; x < mpcPicture->GetWidth(); x++)
		{
			if ((mpcPicture->Get(x, y) != COLOUR_CLEAR) && !IsPlant(x, y))
			{
				iFirst = Lesser(iFirst, x);
				iLast = Greater(iLast, x);
			}
		}
	}
	miMiddle = (iFirst + iLast + 1) / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// How many rows farther down what's hidden here is seen, along the far edge of the box.  -1 if that's not on the box.
//
//////////////////////////////////////////////////////////////////////////
int32 CPlantPot::FindAlong(int32 x, int32 y)
{
	int32	iAlong;
	int32	iDown;

	iAlong = (x < miMiddle) ? -2 : 2;
	for (iDown = 0; IsPlant(x + iAlong * iDown, y + iDown); iDown++)
	{
	}
	return (mpcPicture->Get(x + iAlong * iDown, y + iDown) != COLOUR_CLEAR) ? iDown : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest that's seen in the row, or in the first one farther down that has any.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CPlantPot::GetEarth(int32 x, int32 y)
{
	ARGB32	sColour;
	int32	iAside;
	int32	i;

	for (; y < mpcPicture->GetHeight(); y++)
	{
		for (iAside = 0; iAside < mpcPicture->GetWidth(); iAside++)
		{
			for (i = -1; i <= 1; i += 2)
			{
				sColour = mpcPicture->Get(x + iAside * i, y);
				if ((sColour != COLOUR_CLEAR) && !IsPlant(x + iAside * i, y) && (Get8BitRedColour(sColour) > Get8BitBlueColour(sColour) + POT_EARTH))
				{
					return sColour;
				}
			}
		}
	}
	return COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// How near it is comes with it.  What's farther down the screen on the same level is nearer.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CPlantPot::GetBox(int32 x, int32 y, int32* piDepth)
{
	ARGB32	sEarth;
	int32	iAlong;
	int32	iDown;

	iDown = FindAlong(x, y);
	if (iDown == -1)
	{
		return COLOUR_CLEAR;
	}
	if (iDown == 0)
	{
		*piDepth = mpcDepths->Get(x, y);
		return mpcPicture->Get(x, y);
	}
	iAlong = (x < miMiddle) ? -2 : 2;
	*piDepth = mpcDepths->Get(x + iAlong * iDown, y + iDown) - iDown * DEPTH_UNITS * PATTERN_SIZE / CELL_HALF_HEIGHT;
	*piDepth = Greater(1, Lesser(*piDepth, mpcDepths->Get(x, y) - POT_BEHIND));
	sEarth = (FindAlong(x, y - POT_EDGE) != -1) ? GetEarth(x, y) : COLOUR_CLEAR;
	return (sEarth != COLOUR_CLEAR) ? sEarth : mpcPicture->Get(x + iAlong * iDown, y + iDown);
}

