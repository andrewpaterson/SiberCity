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
#include <string.h>
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/PNGReader.h"
#include "SupportLib/PNGWriter.h"
#include "ColourPicture.h"


//////////////////////////////////////////////////////////////////////////
//
// With opacity, none where it's clear.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CColourPicture::MakeImage(ELifetime eLifetime)
{
	Ptr<CImage>	pImage;

	pImage = OLMalloc<CImage>(eLifetime, (uint32)miWidth, (uint32)miHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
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
		pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	}
	pcOpacity = pImage->HasChannel(IMAGE_OPACITY) ? CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP) : NULL;

	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			if ((pcOpacity == NULL) || (*(uint8*)pcOpacity->Get(x, y) >= 128))
			{
				puiColour = (uint8*)pcColour->Get(x, y);
				Set(x, y, Set32BitColour((uint32)puiColour[0], (uint32)puiColour[iGreen], (uint32)puiColour[iBlue], (uint32)255));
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

