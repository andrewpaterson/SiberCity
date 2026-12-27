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
#include "BoardPicture.h"
#include "CityFormat.h"
#include "CityPeopleFormat.h"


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

	CArrayTemplate<uint8>*		GetBytes(void);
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
	void						UnpackRows(const uint8* puiPacked, int32 iFirst, int32 iRows, CBoardPicture* pcDest);
};


#endif // __CITY_FILE_H__

