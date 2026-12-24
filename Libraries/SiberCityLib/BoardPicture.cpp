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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/PNGReader.h"
#include "SupportLib/PNGWriter.h"
#include "BoardPicture.h"
#include "CityLayout.h"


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
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Init(void)
{
	mauiPixels.Init();
	miWidth = 0;
	miHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// All clear.
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Init(int32 iWidth, int32 iHeight)
{
	mauiPixels.Init();
	mauiPixels.AddNum((size)iWidth * iHeight);
	miWidth = iWidth;
	miHeight = iHeight;
	Fill(PICTURE_CLEAR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Kill(void)
{
	mauiPixels.Kill();
	miWidth = 0;
	miHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBoardPicture::GetWidth(void) const { return miWidth; }
int32 CBoardPicture::GetHeight(void) const { return miHeight; }
uint16* CBoardPicture::GetRow(int32 y) { return mauiPixels.Get((size)y * miWidth); }


//////////////////////////////////////////////////////////////////////////
//
// Clear outside the picture.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBoardPicture::Get(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= miWidth) || (y >= miHeight))
	{
		return PICTURE_CLEAR;
	}
	return *mauiPixels.Get((size)y * miWidth + x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Set(int32 x, int32 y, uint16 uiPixel)
{
	if ((x >= 0) && (y >= 0) && (x < miWidth) && (y < miHeight))
	{
		*mauiPixels.Get((size)y * miWidth + x) = uiPixel;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Fill(uint16 uiPixel)
{
	uint16*	puiPixels;
	size	ui;

	puiPixels = mauiPixels.GetData();
	for (ui = 0; ui < mauiPixels.NumElements(); ui++)
	{
		puiPixels[ui] = uiPixel;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel but the clear ones.
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Recolour(uint16 uiPixel)
{
	size	ui;

	for (ui = 0; ui < mauiPixels.NumElements(); ui++)
	{
		if (*mauiPixels.Get(ui) != PICTURE_CLEAR)
		{
			*mauiPixels.Get(ui) = uiPixel;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another picture over this one, its clear pixels leaving what's there.
//
//////////////////////////////////////////////////////////////////////////
void CBoardPicture::Draw(CBoardPicture* pcSource, int32 iLeft, int32 iTop)
{
	uint16*	puiSource;
	uint16*	puiDest;
	int32	iFrom;
	int32	iTo;
	int32	x;
	int32	y;

	iFrom = Greater(0, -iLeft);
	iTo = Lesser(pcSource->miWidth, miWidth - iLeft);
	for (y = Greater(0, -iTop); y < Lesser(pcSource->miHeight, miHeight - iTop); y++)
	{
		puiSource = pcSource->GetRow(y);
		puiDest = GetRow(y + iTop);
		for (x = iFrom; x < iTo; x++)
		{
			if (puiSource[x] != PICTURE_CLEAR)
			{
				puiDest[x + iLeft] = puiSource[x];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its pixels aren't clear.
//
//////////////////////////////////////////////////////////////////////////
size CBoardPicture::NumDrawn(void)
{
	size	uiDrawn;
	size	ui;

	uiDrawn = 0;
	for (ui = 0; ui < mauiPixels.NumElements(); ui++)
	{
		uiDrawn += (*mauiPixels.Get(ui) != PICTURE_CLEAR) ? 1 : 0;
	}
	return uiDrawn;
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
	for (ui = 0; ui < mauiPixels.NumElements(); ui++)
	{
		uiPixel = *mauiPixels.Get(ui);
		psPixels[ui] = (uiPixel == PICTURE_CLEAR) ? 0 : GetBoardColour((uint8)uiPixel);
	}
	pImage->Changed();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the image's size and pixels, less than half opaque being clear.
// How many of the others were not one of the board's colours: they are
// given the nearest.
//
//////////////////////////////////////////////////////////////////////////
int32 CBoardPicture::SetFromImage(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	CImageAccessor*	pcOpacity;
	uint8*			puiColour;
	uint8			uiColour;
	ARGB32			sColour;
	int32			iGreen;
	int32			iBlue;
	int32			iOthers;
	int32			x;
	int32			y;

	Kill();
	Init((int32)pImage->GetWidth(), (int32)pImage->GetHeight());
	iGreen = 1;
	iBlue = 2;
	if (pImage->HasChannel(IMAGE_DIFFUSE_GREY))
	{
		pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_GREY, CHANNEL_STOP);
		iGreen = 0;
		iBlue = 0;
	}
	else
	{
		pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	}
	pcOpacity = pImage->HasChannel(IMAGE_OPACITY) ? CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP) : NULL;

	iOthers = 0;
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			if ((pcOpacity != NULL) && (*(uint8*)pcOpacity->Get(x, y) < 128))
			{
				continue;
			}
			puiColour = (uint8*)pcColour->Get(x, y);
			sColour = Set32BitColour((uint32)puiColour[0], (uint32)puiColour[iGreen], (uint32)puiColour[iBlue], (uint32)255);
			uiColour = GetNearestBoardColour(puiColour[0], puiColour[iGreen], puiColour[iBlue]);
			iOthers += (GetBoardColour(uiColour) != sColour) ? 1 : 0;
			Set(x, y, uiColour);
		}
	}

	pcColour->Kill();
	if (pcOpacity != NULL)
	{
		pcOpacity->Kill();
	}
	return iOthers;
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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBoardPicture::Load(const char* szFileName, int32* piOtherColours)
{
	Ptr<CImage>	pImage;

	*piOtherColours = 0;
	pImage = LoadPNG(LT_Transient, szFileName);
	if (pImage.IsNull())
	{
		return false;
	}
	*piOtherColours = SetFromImage(pImage);
	return true;
}

