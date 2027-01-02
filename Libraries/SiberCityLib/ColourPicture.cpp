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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/PNGReader.h"
#include "SupportLib/PNGWriter.h"
#include "ColourPicture.h"


#define LAMP_RED		205		//A lamp's bulb or its tube is as bright as this, and
#define LAMP_GREEN		165		//no more orange than this.


//////////////////////////////////////////////////////////////////////////
//
// Of red, green, blue and opacity, whose pixels are ARGB32s.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> MakeColourImage(ELifetime eLifetime, int32 iWidth, int32 iHeight, bool bBlueFirst)
{
	return OLMalloc<CImage>(eLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, bBlueFirst ? IMAGE_DIFFUSE_BLUE : IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, bBlueFirst ? IMAGE_DIFFUSE_RED : IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
}


//////////////////////////////////////////////////////////////////////////
//
// Gets and sets the red, green and blue of an ARGB32, whatever order the
// image has them in, and leaves the rest of it as it was.
//
//////////////////////////////////////////////////////////////////////////
CImageAccessor* CreateColourAccessor(Ptr<CImage> pImage)
{
	return CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
}


//////////////////////////////////////////////////////////////////////////
//
// With opacity, none where it's clear.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CColourPicture::MakeImage(ELifetime eLifetime)
{
	Ptr<CImage>	pImage;

	pImage = MakeColourImage(eLifetime, miWidth, miHeight);
	memcpy(pImage->GetData(), maPixels.GetData(), maPixels.NumElements() * sizeof(ARGB32));
	pImage->Changed();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the image's size and pixels, less than half opaque being clear and
// the others wholly opaque.
//
//////////////////////////////////////////////////////////////////////////
void CColourPicture::SetFromImage(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	CImageAccessor*	pcOpacity;
	uint8*			puiColour;
	int32			iGreen;
	int32			iBlue;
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
		pcColour = CreateColourAccessor(pImage);
	}
	pcOpacity = pImage->HasChannel(IMAGE_OPACITY) ? CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP) : NULL;

	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			if ((pcOpacity == NULL) || (*(uint8*)pcOpacity->Get(x, y) >= 128))
			{
				puiColour = (uint8*)pcColour->Get(x, y);
				Set(x, y, Set32BitColour(puiColour[0], puiColour[iGreen], puiColour[iBlue]));
			}
		}
	}

	pcColour->Kill();
	if (pcOpacity != NULL)
	{
		pcOpacity->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A PNG.
//
//////////////////////////////////////////////////////////////////////////
bool CColourPicture::Save(const char* szFileName)
{
	return SavePNG(MakeImage(LT_Transient), (char*)szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CColourPicture::Load(const char* szFileName)
{
	Ptr<CImage>	pImage;

	pImage = LoadPNG(LT_Transient, szFileName);
	if (pImage.IsNull())
	{
		return false;
	}
	SetFromImage(pImage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Only one that's that size: nothing is in it otherwise, and what's wrong
// is added to pszProblems, if it isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CColourPicture::LoadSized(const char* szFileName, int32 iWidth, int32 iHeight, CChars* pszProblems)
{
	CFileUtil	cFileUtil;

	return KeepSized(cFileUtil.Exists(szFileName) && Load(szFileName), szFileName, iWidth, iHeight, pszProblems);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for one that's been read already if bRead.
//
//////////////////////////////////////////////////////////////////////////
bool CColourPicture::KeepSized(bool bRead, const char* szFileName, int32 iWidth, int32 iHeight, CChars* pszProblems)
{
	bool	bSized;

	bSized = bRead && (miWidth == iWidth) && (miHeight == iHeight);
	if (!bSized)
	{
		Kill();
		Init();
		if (pszProblems != NULL)
		{
			pszProblems->Append(szFileName);
			if (bRead)
			{
				pszProblems->Append(": isn't the size it should be, ")->Append(iWidth)->Append(" by ")->Append(iHeight)->Append("\n");
			}
			else
			{
				pszProblems->Append(": can't be read\n");
			}
		}
	}
	return bSized;
}


//////////////////////////////////////////////////////////////////////////
//
// Where one of a sheet's boxes is, that are all of a size and iAcross in a row.
//
//////////////////////////////////////////////////////////////////////////
void GetSheetBox(CInt32Rect* pcDest, int32 iBox, int32 iAcross, int32 iWidth, int32 iHeight)
{
	int32	iLeft;
	int32	iTop;

	iLeft = iBox % iAcross * iWidth;
	iTop = iBox / iAcross * iHeight;
	pcDest->Init(iLeft, iTop, iLeft + iWidth, iTop + iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Of a sheet in one of the folders in the folder of pictures.  It's named
// for what's on it: a style of building, a kind of ground, a vehicle.
//
//////////////////////////////////////////////////////////////////////////
void GetPaintedFileName(CChars* pszDest, const char* szDirectory, const char* szFolder, const char* szName)
{
	pszDest->Init(szDirectory);
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_)->Append(szName)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SColourHue GetColourHue(ARGB32 sColour)
{
	SColourHue	sHue;
	int32		iRed;
	int32		iGreen;
	int32		iBlue;
	int32		iRange;

	iRed = Get8BitRedColour(sColour);
	iGreen = Get8BitGreenColour(sColour);
	iBlue = Get8BitBlueColour(sColour);
	sHue.iHue = 0;
	sHue.iStrength = 0;
	sHue.iBrightness = GetBrightest(sColour);
	iRange = GetSpread(sColour);
	if (iRange == 0)
	{
		return sHue;
	}
	if (sHue.iBrightness == iRed)
	{
		sHue.iHue = (360 * iRange + 60 * (iGreen - iBlue)) / iRange % 360;
	}
	else if (sHue.iBrightness == iGreen)
	{
		sHue.iHue = (120 * iRange + 60 * (iBlue - iRed)) / iRange;
	}
	else
	{
		sHue.iHue = (240 * iRange + 60 * (iRed - iGreen)) / iRange;
	}
	sHue.iStrength = iRange * 100 / sHue.iBrightness;
	return sHue;
}


//////////////////////////////////////////////////////////////////////////
//
// An opaque colour from one that's written with red highest, as 0xff0000.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetColour(uint32 uiRGB)
{
	return COLOUR_OPAQUE | ((uiRGB & 0xff) << RGBA32_BLUE_SHIFT) | (uiRGB & 0xff00) | ((uiRGB >> 16) & 0xff);
}


//////////////////////////////////////////////////////////////////////////
//
// Of its red, green and blue, how much there is of the most.
//
//////////////////////////////////////////////////////////////////////////
int32 GetBrightest(ARGB32 sColour)
{
	return Greater((int32)Get8BitRedColour(sColour), Greater((int32)Get8BitGreenColour(sColour), (int32)Get8BitBlueColour(sColour)));
}


//////////////////////////////////////////////////////////////////////////
//
// How much more there is of the most of them than of the least: 0 for a grey.
//
//////////////////////////////////////////////////////////////////////////
int32 GetSpread(ARGB32 sColour)
{
	return GetBrightest(sColour) - Lesser((int32)Get8BitRedColour(sColour), Lesser((int32)Get8BitGreenColour(sColour), (int32)Get8BitBlueColour(sColour)));
}


//////////////////////////////////////////////////////////////////////////
//
// All of them together: 0 to 765.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLightness(ARGB32 sColour) { return (int32)Get8BitRedColour(sColour) + (int32)Get8BitGreenColour(sColour) + (int32)Get8BitBlueColour(sColour); }


//////////////////////////////////////////////////////////////////////////
//
// How far apart two colours are, in each of them and all told.
//
//////////////////////////////////////////////////////////////////////////
int32 GetUnlikeness(ARGB32 sColour, ARGB32 sOther)
{
	return abs((int32)Get8BitRedColour(sColour) - (int32)Get8BitRedColour(sOther)) + abs((int32)Get8BitGreenColour(sColour) - (int32)Get8BitGreenColour(sOther)) +
		abs((int32)Get8BitBlueColour(sColour) - (int32)Get8BitBlueColour(sOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel is of something that gives light, by being so bright and
// so far from grey.
//
//////////////////////////////////////////////////////////////////////////
bool IsLitColour(ARGB32 sColour, int32 iBright, int32 iColoured)
{
	return (sColour != COLOUR_CLEAR) && (GetBrightest(sColour) >= iBright) && (GetSpread(sColour) >= iColoured);
}


//////////////////////////////////////////////////////////////////////////
//
// A lamp's bulb, or its tube, that may be as good as white.
//
//////////////////////////////////////////////////////////////////////////
bool IsLampLight(ARGB32 sColour) { return (sColour != COLOUR_CLEAR) && (Get8BitRedColour(sColour) >= LAMP_RED) && (Get8BitGreenColour(sColour) >= LAMP_GREEN); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 SetAlpha(ARGB32 sColour, int32 iAlpha) { return Set32BitColour(Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour), iAlpha); }


//////////////////////////////////////////////////////////////////////////
//
// Made darker or lighter by as much as iBrightness is than iOf, and opaque.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 ScaleColour(ARGB32 sColour, int32 iBrightness, int32 iOf)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;

	iRed = Lesser(Get8BitRedColour(sColour) * iBrightness / iOf, 255);
	iGreen = Lesser(Get8BitGreenColour(sColour) * iBrightness / iOf, 255);
	iBlue = Lesser(Get8BitBlueColour(sColour) * iBrightness / iOf, 255);
	return Set32BitColour((uint32)iRed, (uint32)iGreen, (uint32)iBlue);
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen where one that can be partly seen through is over another,
// which can't.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 MixColour(ARGB32 sOver, ARGB32 sUnder)
{
	uint32	uiThick;
	uint32	uiThin;

	uiThick = Get8BitAlphaColour(sOver);
	uiThin = 255 - uiThick;
	return Set32BitColour((Get8BitRedColour(sOver) * uiThick + Get8BitRedColour(sUnder) * uiThin) / 255,
		(Get8BitGreenColour(sOver) * uiThick + Get8BitGreenColour(sUnder) * uiThin) / 255,
		(Get8BitBlueColour(sOver) * uiThick + Get8BitBlueColour(sUnder) * uiThin) / 255);
}

