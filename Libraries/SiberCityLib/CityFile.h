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
#include "PictureStore.h"


bool	WriteCity(CCityMaker* pcMaker, CPictureStore* pcStore, const char* szFileName);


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

	const SCityRegionColumns*	GetRegionColumns(size uiRegion);
	const SCityRun*				GetRegionRuns(size uiRegion);
	const SCityProp*			GetRegionProps(size uiRegion, uint16* puiProps);
	const SCityPictureEntry*	FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	void						Unpack(const SCityPictureEntry* psPicture, CBoardPicture* pcDest);
	void						Unpack(const SCityPropPicture* psPicture, CBoardPicture* pcDest);

protected:
	bool						IsGood(void);
	bool						AreSectionsGood(void);
	bool						ArePicturesGood(void);
	bool						AreRegionsGood(void);
	bool						ArePropsGood(void);
	bool						AreRecordsGood(void);
	bool						ArePixelsGood(uint32 uiOffset, uint16 uiBytes, int32 iRows, int32 iWidth);
	void						UnpackRows(const uint8* puiPacked, int32 iFirst, int32 iRows, CBoardPicture* pcDest);
};


#endif // __CITY_FILE_H__

