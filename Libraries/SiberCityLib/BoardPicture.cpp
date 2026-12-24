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
#include <stdlib.h>
#include <string.h>
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "BoardPicture.h"


#define BOARD_COLOURS_KEPT	256		//Of the colours lately turned into the board's.


//A colour and what it was turned into.
struct SKeptColour
{
	ARGB32	sColour;
	uint8	uiBoard;
	uint8	uiGrey;		//Whether only a grey would do.
	uint16	uiPad;
};


//What the SFT65's resistors make of red's and green's three bits and blue's two, of 255.
static const uint8	gauiBoardRedGreen[8] = {0, 36, 71, 107, 148, 184, 219, 255};
static const uint8	gauiBoardBlue[4] = {0, 86, 169, 255};

//The colour nearest to grey at each level of red and green.  Blue's levels fall between theirs, so they're a little blue or
//a little olive.
static const uint8	gauiBoardGreys[8] = {0x00, 0x09, 0x52, 0x5b, 0xa4, 0xad, 0xf6, 0xff};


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
// Nearest in brightness and then in tint, so a dark grey stays grey: the
// nearest red, green and blue each by itself may be a blue or a yellow,
// blue having only four levels.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetNearestBoardColour(int32 iRed, int32 iGreen, int32 iBlue)
{
	int32	iBright;
	int32	iReddish;
	int32	iBluish;
	int32	iOff;
	int32	iLeast;
	int32	iNearest;
	int32	i;

	iLeast = 0x7fffffff;
	iNearest = 0;
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		iReddish = gauiBoardRedGreen[i & 7] - iRed;
		iBluish = gauiBoardBlue[i >> 6] - iBlue;
		iBright = (iReddish * 5 + (gauiBoardRedGreen[(i >> 3) & 7] - iGreen) * 9 + iBluish * 2) / 16;
		iReddish -= iBright;
		iBluish -= iBright;
		iOff = iBright * iBright * 4 + iReddish * iReddish * 2 + iBluish * iBluish;
		if (iOff < iLeast)
		{
			iLeast = iOff;
			iNearest = i;
		}
	}
	return (uint8)iNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Nearest in brightness of the 8 that are nearly grey.  What's grey itself
// is given these, as among all the colours greys come out pink and lilac.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetNearestBoardGrey(int32 iRed, int32 iGreen, int32 iBlue)
{
	int32	iOff;
	int32	iLeast;
	int32	iNearest;
	int32	i;

	iLeast = 0x7fffffff;
	iNearest = 0;
	for (i = 0; i < 8; i++)
	{
		iOff = abs((gauiBoardRedGreen[i] - iRed) * 5 + (gauiBoardRedGreen[i] - iGreen) * 9 + (gauiBoardBlue[gauiBoardGreys[i] >> 6] - iBlue) * 2);
		if (iOff < iLeast)
		{
			iLeast = iOff;
			iNearest = i;
		}
	}
	return gauiBoardGreys[iNearest];
}


//////////////////////////////////////////////////////////////////////////
//
// As a GIMP palette (.gpl), which Aseprite loads.
//
//////////////////////////////////////////////////////////////////////////
void WriteBoardPalette(CChars* pszDest)
{
	int32	i;

	pszDest->Append("GIMP Palette\nName: SiberCity\nColumns: 16\n#\n");
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		pszDest->Append((int32)gauiBoardRedGreen[i & 7])->Append(" ")->Append((int32)gauiBoardRedGreen[(i >> 3) & 7])->Append(" ")->Append((int32)gauiBoardBlue[i >> 6]);
		pszDest->Append("\tColour ")->Append(i)->Append("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture in full colour made into the board's colours.  Where pcKinds
// has a kind that's grey only the greys are used; it may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::SetFromColours(CColourPicture* pcColours, CKindPicture* pcKinds)
{
	SKeptColour		asKept[BOARD_COLOURS_KEPT];
	SKeptColour*	psKept;
	ARGB32			sColour;
	uint8			uiGrey;
	int32			iRed;
	int32			iGreen;
	int32			iBlue;
	int32			x;
	int32			y;

	Kill();
	Init(pcColours->GetWidth(), pcColours->GetHeight());
	memset(asKept, 0, sizeof(asKept));	//COLOUR_CLEAR, which is never looked for.
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			sColour = pcColours->Get(x, y);
			if (sColour != COLOUR_CLEAR)
			{
				uiGrey = ((pcKinds != NULL) && IsFineKindGrey(pcKinds->Get(x, y))) ? 1 : 0;
				iRed = (int32)(sColour & 0xff);
				iGreen = (int32)((sColour >> 8) & 0xff);
				iBlue = (int32)((sColour >> 16) & 0xff);
				psKept = &asKept[(iRed * 7 + iGreen * 31 + iBlue * 73 + uiGrey) % BOARD_COLOURS_KEPT];
				if ((psKept->sColour != sColour) || (psKept->uiGrey != uiGrey))
				{
					psKept->sColour = sColour;
					psKept->uiGrey = uiGrey;
					psKept->uiBoard = (uiGrey != 0) ? GetNearestBoardGrey(iRed, iGreen, iBlue) : GetNearestBoardColour(iRed, iGreen, iBlue);
				}
				Set(x, y, psKept->uiBoard);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With opacity, none where it's clear.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CBoardPicture::MakeImage(ELifetime eLifetime)
{
	Ptr<CImage>	pImage;
	ARGB32*		psPixels;
	uint16		uiPixel;
	size		ui;

	pImage = OLMalloc<CImage>(eLifetime, (uint32)miWidth, (uint32)miHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	psPixels = (ARGB32*)pImage->GetData();
	for (ui = 0; ui < maPixels.NumElements(); ui++)
	{
		uiPixel = *maPixels.Get(ui);
		psPixels[ui] = (uiPixel == PICTURE_CLEAR) ? 0 : GetBoardColour((uint8)uiPixel);
	}
	pImage->Changed();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// A PNG.
//
//////////////////////////////////////////////////////////////////////////
bool CBoardPicture::Save(const char* szFileName)
{
	return SavePNG(MakeImage(LT_Transient), (char*)szFileName);
}

