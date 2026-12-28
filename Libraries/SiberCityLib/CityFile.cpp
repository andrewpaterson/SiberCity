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
#include "BaseLib/DiskFile.h"
#include "CityFileChecker.h"
#include "CityFileSections.h"
#include "Guide.h"
#include "CityFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Init(void)
{
	mauiBytes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Kill(void)
{
	mauiBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False, with nothing loaded, if it isn't there or isn't a good city:
// nothing in one that's loaded is outside its file.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::Load(const char* szFileName)
{
	CFileBasic	cFile;
	bool		bResult;

	cFile.Init(DiskFile(szFileName));
	bResult = Load(&cFile);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The file isn't open yet, and is closed after.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::Load(CFileBasic* pcFile)
{
	CCityFileChecker	cChecker;
	filePos				iBytes;
	bool				bResult;

	mauiBytes.ReInit();
	bResult = pcFile->Open(EFM_Read);
	if (bResult)
	{
		iBytes = pcFile->Size();
		bResult = (iBytes >= (int64)GetItemsStart()) && (iBytes < 0x7fffffff);
		if (bResult)
		{
			mauiBytes.AddNum((size)iBytes);
			bResult = pcFile->ReadData(mauiBytes.GetData(), (size)iBytes);
		}
		pcFile->Close();
	}

	cChecker.Init(this);
	bResult = bResult && cChecker.IsGood();
	if (!bResult)
	{
		mauiBytes.ReInit();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayTemplate<uint8>* CCityFile::GetBytes(void) { return &mauiBytes; }
const SCityHeader* CCityFile::GetHeader(void) { return (const SCityHeader*)mauiBytes.GetData(); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if the file hasn't one.
//
//////////////////////////////////////////////////////////////////////////
const SCitySection* CCityFile::FindSection(uint16 uiSection)
{
	const SCitySection*	pasSections;
	uint16				ui;

	pasSections = (const SCitySection*)mauiBytes.Get(sizeof(SCityHeader));
	for (ui = 0; ui < GetHeader()->uiSections; ui++)
	{
		if (pasSections[ui].uiSection == uiSection)
		{
			return &pasSections[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const void* CCityFile::GetItems(uint16 uiSection)
{
	return mauiBytes.GetData() + FindSection(uiSection)->uiOffset;
}


//////////////////////////////////////////////////////////////////////////
//
// What a region has of one sort, by where the index says it is.  puiCount is
// how many are there.
//
//////////////////////////////////////////////////////////////////////////
const void* CCityFile::GetRegionBlock(uint16 uiIndex, uint16 uiSection, size uiRegion, uint16* puiCount)
{
	const SCityRegionEntry*	psEntry;

	psEntry = GetItems<SCityRegionEntry>(uiIndex) + uiRegion;
	*puiCount = psEntry->uiRuns;
	return GetItems<uint8>(uiSection) + ((size)psEntry->uiSector << CITY_SECTOR_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityRegionColumns* CCityFile::GetRegionColumns(size uiRegion)
{
	uint16	uiRuns;

	return (const SCityRegionColumns*)GetRegionBlock(CITY_SECTION_REGION_INDEX, CITY_SECTION_REGIONS, uiRegion, &uiRuns);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityRun* CCityFile::GetRegionRuns(size uiRegion)
{
	return (const SCityRun*)(GetRegionColumns(uiRegion) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// puiProps and puiItems are how many there are.
//
//////////////////////////////////////////////////////////////////////////
const SCityProp* CCityFile::GetRegionProps(size uiRegion, uint16* puiProps)
{
	return (const SCityProp*)GetRegionBlock(CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS, uiRegion, puiProps);
}


const SItem* CCityFile::GetRegionItems(size uiRegion, uint16* puiItems)
{
	return (const SItem*)GetRegionBlock(CITY_SECTION_ITEM_INDEX, CITY_SECTION_ITEMS, uiRegion, puiItems);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityPictureEntry* CCityFile::FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	return FindCityPicture(GetItems<SCityPattern>(CITY_SECTION_PATTERNS) + uiPattern, GetItems<SCityPictureEntry>(CITY_SECTION_PICTURES), uiTurn, uiSlope);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Unpack(const SCityPictureEntry* psPicture, CBoardPicture* pcDest)
{
	pcDest->Kill();
	pcDest->Init(PICTURE_WIDTH, psPicture->uiHeight);
	UnpackRows(GetItems<uint8>(CITY_SECTION_PIXELS) + psPicture->uiOffset, psPicture->uiFirstRow, psPicture->uiRows, pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Unpack(const SCityPropPicture* psPicture, CBoardPicture* pcDest)
{
	pcDest->Kill();
	pcDest->Init(psPicture->uiWidth, psPicture->uiHeight);
	UnpackRows(GetItems<uint8>(CITY_SECTION_PIXELS) + psPicture->uiOffset, 0, psPicture->uiHeight, pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::UnpackRows(const uint8* puiPacked, int32 iFirst, int32 iRows, CBoardPicture* pcDest)
{
	int32	iSpans;
	int32	iPixels;
	int32	x;
	int32	y;

	for (y = iFirst; y < iFirst + iRows; y++)
	{
		x = 0;
		for (iSpans = *puiPacked++; iSpans > 0; iSpans--)
		{
			x += *puiPacked++;
			for (iPixels = *puiPacked++; iPixels > 0; iPixels--)
			{
				pcDest->Set(x, y, *puiPacked++);
				x++;
			}
		}
	}
}
