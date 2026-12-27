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
#ifndef __CITY_FILE_H__
#define __CITY_FILE_H__
#include "BaseLib/FileBasic.h"
#include "CityFormat.h"
#include "CityMaker.h"
#include "CityPeopleRecords.h"
#include "PictureStore.h"


bool	WriteCity(CCityMaker* pcMaker, CPictureStore* pcStore, CCityBehaviour* pcPeople, const char* szFileName);


//A city's file (CityFormat.h), read whole and checked, and what's in it as the boards see it.
class CCityFile
{
protected:
	CArrayTemplate<uint8>	mauiBytes;

public:
	void						Init(void);
	void						Kill(void);

	bool						Load(const char* szFileName);
	bool						Load(CFileBasic* pcFile);

	const SCityHeader*			GetHeader(void);
	const SCitySection*			FindSection(uint16 uiSection);
	const void*					GetItems(uint16 uiSection);
	template<class M> const M*	GetItems(uint16 uiSection) { return (const M*)GetItems(uiSection); }
	template<class M> const M*	GetItems(uint16 uiSection, uint32* puiItems) { *puiItems = FindSection(uiSection)->uiItems; return (const M*)GetItems(uiSection); }

	const SCityRegionColumns*	GetRegionColumns(size uiRegion);
	const SCityRun*				GetRegionRuns(size uiRegion);
	const SCityProp*			GetRegionProps(size uiRegion, uint16* puiProps);
	const SItem*				GetRegionItems(size uiRegion, uint16* puiItems);
	const SCityPictureEntry*	FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	void						Unpack(const SCityPictureEntry* psPicture, CBoardPicture* pcDest);
	void						Unpack(const SCityPropPicture* psPicture, CBoardPicture* pcDest);

protected:
	const void*					GetRegionBlock(uint16 uiIndex, uint16 uiSection, size uiRegion, uint16* puiCount);
	bool						IsGood(void);
	bool						AreSectionsGood(void);
	bool						ArePicturesGood(void);
	bool						AreRegionBlocksGood(uint16 uiIndex, uint16 uiSection, size uiBytesBefore, size uiItemBytes, uint16 uiMost);
	bool						AreRegionsGood(void);
	bool						ArePropsGood(void);
	bool						AreRecordsGood(void);
	bool						AreBusesGood(void);
	bool						AreHomesGood(void);
	bool						AreHouseholdsGood(void);
	bool						ArePeopleGood(void);
	bool						AreItemsGood(void);
	bool						IsNumberOf(uint32 uiNumber, uint16 uiSection);
	bool						IsNumberOrNone(uint16 uiNumber, uint16 uiSection);
	bool						IsHolderOrNone(uint32 uiHolder);
	bool						ArePixelsGood(uint32 uiOffset, uint16 uiBytes, int32 iRows, int32 iWidth);
	void						UnpackRows(const uint8* puiPacked, int32 iFirst, int32 iRows, CBoardPicture* pcDest);
};


#endif // __CITY_FILE_H__

