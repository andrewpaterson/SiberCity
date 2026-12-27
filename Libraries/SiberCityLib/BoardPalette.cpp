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
#include "BoardPalette.h"


#define COUNTED_BITS		6
#define COUNTED_COLOURS		(1 << (COUNTED_BITS * 3))
#define PALETTE_TINT_WEIGHT	5		//As the weaver weighs a difference in tint.


//What the SFT65's resistors make of red's and green's three bits and blue's two, of 255.
static const uint8	gauiBoardRedGreen[8] = {0, 36, 71, 107, 148, 184, 219, 255};
static const uint8	gauiBoardBlue[4] = {0, 86, 169, 255};


//A colour the palette is chosen for.
struct SPaletteWanted
{
	SEyeColour	sEye;
	ARGB32		sColour;
	int64		iPixels;
	int64		iWeight;		//The more there is of it the more, but not by as much.
	int64		iOff;			//How far it is from the nearest chosen.
};


//////////////////////////////////////////////////////////////////////////
//
// The SFT65's.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetBoardColour(uint8 uiColour)
{
	return Set32BitColour(gauiBoardRedGreen[uiColour & 7], gauiBoardRedGreen[(uiColour >> 3) & 7], gauiBoardBlue[uiColour >> 6]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetSFT65Palette(SBoardPalette* psDest)
{
	int32	i;

	for (i = 0; i < BOARD_COLOURS; i++)
	{
		psDest->asColours[i] = GetBoardColour((uint8)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The SFT65's as a GIMP palette (.gpl), which Aseprite loads.
//
//////////////////////////////////////////////////////////////////////////
void WriteBoardPalette(CChars* pszDest)
{
	ARGB32	sColour;
	int32	i;

	pszDest->Append("GIMP Palette\nName: SiberCity\nColumns: 16\n#\n");
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		sColour = GetBoardColour((uint8)i);
		pszDest->Append((int32)Get8BitRedColour(sColour))->Append(" ")->Append((int32)Get8BitGreenColour(sColour))->Append(" ")->Append((int32)Get8BitBlueColour(sColour));
		pszDest->Append("\tColour ")->Append(i)->Append("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaletteChooser::Init(void)
{
	masColours.Init();
	masColours.AddNum(COUNTED_COLOURS);
	memset(masColours.GetData(), 0, COUNTED_COLOURS * sizeof(SCountedColour));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaletteChooser::Kill(void)
{
	masColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaletteChooser::Add(CColourPicture* pcPicture)
{
	SCountedColour*	psCounted;
	ARGB32			sColour;
	uint32			uiRed;
	uint32			uiGreen;
	uint32			uiBlue;
	int32			x;
	int32			y;

	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			sColour = pcPicture->Get(x, y);
			if (sColour != COLOUR_CLEAR)
			{
				uiRed = Get8BitRedColour(sColour) >> (8 - COUNTED_BITS);
				uiGreen = Get8BitGreenColour(sColour) >> (8 - COUNTED_BITS);
				uiBlue = Get8BitBlueColour(sColour) >> (8 - COUNTED_BITS);
				psCounted = masColours.Get((size)((uiRed << (COUNTED_BITS * 2)) | (uiGreen << COUNTED_BITS) | uiBlue));
				if (psCounted->iPixels == 0)
				{
					psCounted->sColour = sColour;
				}
				psCounted->iPixels++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same on any machine for the same pictures.  With fewer colours than
// the palette has, the rest of it is black.
//
//////////////////////////////////////////////////////////////////////////
void CPaletteChooser::Choose(SBoardPalette* psDest)
{
	CArrayTemplate<SPaletteWanted>	asWanted;
	SPaletteWanted					sWanted;
	SPaletteWanted*					psWanted;
	int64							iOff;
	int64							iWorst;
	size							uiWorst;
	size							ui;
	int32							i;

	asWanted.Init();
	for (ui = 0; ui < masColours.NumElements(); ui++)
	{
		if (masColours.Get(ui)->iPixels != 0)
		{
			sWanted.sColour = masColours.Get(ui)->sColour;
			sWanted.iPixels = masColours.Get(ui)->iPixels;
			sWanted.iWeight = GetCubeRoot(sWanted.iPixels);
			sWanted.iOff = 0;
			GetEyeColour(sWanted.sColour, &sWanted.sEye);
			asWanted.Add(&sWanted);
		}
	}

	for (i = 0; i < BOARD_COLOURS; i++)
	{
		uiWorst = 0;
		iWorst = 0;
		for (ui = 0; ui < asWanted.NumElements(); ui++)
		{
			psWanted = asWanted.Get(ui);
			iOff = (i == 0) ? psWanted->iPixels : psWanted->iOff * psWanted->iWeight;
			if (iOff > iWorst)
			{
				iWorst = iOff;
				uiWorst = ui;
			}
		}
		if (iWorst == 0)
		{
			psDest->asColours[i] = COLOUR_BLACK;
			continue;
		}

		sWanted = *asWanted.Get(uiWorst);
		psDest->asColours[i] = sWanted.sColour;
		for (ui = 0; ui < asWanted.NumElements(); ui++)
		{
			psWanted = asWanted.Get(ui);
			iOff = GetDifference(&psWanted->sEye, &sWanted.sEye, PALETTE_TINT_WEIGHT);
			psWanted->iOff = ((i == 0) || (iOff < psWanted->iOff)) ? iOff : psWanted->iOff;
		}
	}
	asWanted.Kill();
}

