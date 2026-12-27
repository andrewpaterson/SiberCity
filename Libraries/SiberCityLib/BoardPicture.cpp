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
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "BoardPicture.h"


#define THIN_LIKE		3		//A pixel is solid with fewer than this like it, of itself and the 8 round it.
#define THIN_LIGHT		410		//How near in lightness is like it, of WEAVE_LIGHTEST.


//////////////////////////////////////////////////////////////////////////
//
// As a GIMP palette (.gpl), which Aseprite loads.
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
// A picture in full colour made into the board's colours, woven where they
// haven't got one near enough.  A thin line or a speck is solid, as there's
// not enough of it to show a pattern.
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::SetFromColours(CColourPicture* pcColours, CBoardWeaver* pcWeaver)
{
	CArrayTemplate<SBoardWeave>	asWeaves;
	SBoardWeave*				psWeave;
	SBoardWeave*				psNear;
	bool						bThin;
	int32						iLike;
	int32						iLight;
	int32						i;
	int32						x;
	int32						y;
	int32						iX;
	int32						iY;

	Kill();
	Init(pcColours->GetWidth(), pcColours->GetHeight());
	asWeaves.Init();
	asWeaves.AddNum((size)miWidth * miHeight);
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			if (pcColours->Get(x, y) != COLOUR_CLEAR)
			{
				*asWeaves.Get((size)y * miWidth + x) = *pcWeaver->Get(pcColours->Get(x, y));
			}
		}
	}

	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			if (pcColours->Get(x, y) == COLOUR_CLEAR)
			{
				continue;
			}
			psWeave = asWeaves.Get((size)y * miWidth + x);
			bThin = false;
			if (psWeave->uiQuarters != 0)
			{
				iLike = 0;
				for (i = 0; i < 9; i++)
				{
					iX = x + i % 3 - 1;
					iY = y + i / 3 - 1;
					if (pcColours->Get(iX, iY) != COLOUR_CLEAR)
					{
						psNear = asWeaves.Get((size)iY * miWidth + iX);
						iLight = psNear->iLight - psWeave->iLight;
						iLike += ((iLight < THIN_LIGHT) && (iLight > -THIN_LIGHT)) ? 1 : 0;
					}
				}
				bThin = iLike < THIN_LIKE;
			}
			if (bThin)
			{
				Set(x, y, psWeave->uiSolid);
			}
			else
			{
				Set(x, y, IsWovenPixel(psWeave, x, y) ? psWeave->uiOther : psWeave->uiMain);
			}
		}
	}
	asWeaves.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With opacity, none where it's clear.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CBoardPicture::MakeImage(ELifetime eLifetime, const SBoardPalette* psPalette)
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
		psPixels[ui] = (uiPixel == PICTURE_CLEAR) ? 0 : ((psPalette != NULL) ? psPalette->asColours[uiPixel] : GetBoardColour((uint8)uiPixel));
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

