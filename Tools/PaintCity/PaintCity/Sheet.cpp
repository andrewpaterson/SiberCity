/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileSystem.h"
#include "BaseLib/FileUtil.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/PNGReader.h"
#include "Sheet.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSheet::LoadWhole(const char* szFileName)
{
	CFileUtil		cFileUtil;
	Ptr<CImage>		pImage;
	CImageAccessor*	pcColour;
	CImageAccessor*	pcOpacity;
	uint8*			puiColour;
	int32			x;
	int32			y;

	if (cFileUtil.Exists(szFileName))
	{
		pImage = LoadPNG(LT_Transient, szFileName);
	}
	if (pImage.IsNull() || pImage->HasChannel(IMAGE_DIFFUSE_GREY))
	{
		printf("%s: can't be read\n", szFileName);
		Init();
		return false;
	}
	Init((int32)pImage->GetWidth(), (int32)pImage->GetHeight());
	pcColour = CreateColourAccessor(pImage);
	pcOpacity = pImage->HasChannel(IMAGE_OPACITY) ? CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP) : NULL;
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			puiColour = (uint8*)pcColour->Get(x, y);
			Set(x, y, Set32BitColour(puiColour[0], puiColour[1], puiColour[2], (pcOpacity != NULL) ? *(uint8*)pcOpacity->Get(x, y) : (uint8)255));
		}
	}
	pcColour->Kill();
	if (pcOpacity != NULL)
	{
		pcOpacity->Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSheet::StartGuide(const char* szStrip)
{
	CSheet	cStrip;
	int32	x;
	int32	y;

	Init(GUIDE_SIZE, GUIDE_SIZE);
	Fill(Set32BitColour((uint8)24, (uint8)30, (uint8)34));
	if (!cStrip.LoadWhole(szStrip))
	{
		return false;
	}
	for (y = 0; y < GUIDE_STRIP; y++)
	{
		for (x = 0; x < GUIDE_SIZE; x++)
		{
			SetPaint(x, y, cStrip.GetPaint(x % cStrip.GetWidth(), y));
		}
	}
	cStrip.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSheet::IsSame(CSheet* pcSheet)
{
	return (miWidth == pcSheet->miWidth) && (miHeight == pcSheet->miHeight) && (memcmp(maPixels.GetData(), pcSheet->maPixels.GetData(), maPixels.NumElements() * sizeof(ARGB32)) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSheet::SaveChanged(const char* szFileName)
{
	CFileUtil	cFileUtil;
	CSheet		cOld;
	bool		bSame;

	if (cFileUtil.Exists(szFileName) && cOld.LoadWhole(szFileName))
	{
		bSame = IsSame(&cOld);
		cOld.Kill();
		if (bSame)
		{
			return true;
		}
	}
	if (!Save(szFileName))
	{
		printf("%s: can't be written\n", szFileName);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CSheet::GetPaint(int32 x, int32 y)
{
	ARGB32	sColour;

	sColour = Get(x, y);
	return Rgb(Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSheet::IsClear(int32 x, int32 y)
{
	return Get8BitAlphaColour(Get(x, y)) < 128;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSheet::SetPaint(int32 x, int32 y, const SPaint& sPaint)
{
	Set(x, y, Set32BitColour((uint8)sPaint.r, (uint8)sPaint.g, (uint8)sPaint.b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSheet::FillSquare(int32 xFrom, int32 yFrom, int32 iWide, int32 iHigh, const SPaint& sPaint)
{
	int32	x;
	int32	y;

	for (y = yFrom; y < yFrom + iHigh; y++)
	{
		for (x = xFrom; x < xFrom + iWide; x++)
		{
			SetPaint(x, y, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 ClampByte(int32 i)
{
	if (i < 0)
	{
		return 0;
	}
	return (i > 255) ? 255 : i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetLuminance(const SPaint& sPaint)
{
	return sPaint.r * .3 + sPaint.g * .59 + sPaint.b * .11;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint Truncate(float64 r, float64 g, float64 b)
{
	return Rgb((int32)r, (int32)g, (int32)b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FindFileNames(CArrayChars* paszDest, const char* szFolder, const char* szExtension)
{
	CFileSystem				cFiles;
	CArraySystemFilePtr		apcFiles;
	size					ui;

	paszDest->Init();
	cFiles.Init(szFolder);
	apcFiles.Init();
	cFiles.GetFiles(&apcFiles, szExtension);
	for (ui = 0; ui < apcFiles.NumElements(); ui++)
	{
		paszDest->Add(apcFiles.GetPtr(ui)->GetName());
	}
	apcFiles.Kill();
	cFiles.Kill();
	paszDest->QuickSort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSheetRows::Init(void)
{
	iAcross = 0;
	iDown = 0;
	iHighest = 0;
	iRow = 1;
	iInRow = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSheetRows::StartNext(int32 iWide, int32 iPageWide, int32 iGap)
{
	if ((iInRow > 0) && (iAcross + iWide > iPageWide))
	{
		iAcross = 0;
		iDown += iHighest + iGap;
		iHighest = 0;
		iRow++;
		iInRow = 0;
	}
	iInRow++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSheetRows::Add(int32 iWide, int32 iHigh)
{
	iAcross += iWide;
	iHighest = Greater(iHighest, iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SSheetRows::GetHigh(void) const
{
	return iDown + iHighest;
}

