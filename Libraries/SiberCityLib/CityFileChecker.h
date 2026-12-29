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
#ifndef __CITY_FILE_CHECKER_H__
#define __CITY_FILE_CHECKER_H__
#include "CityFile.h"


//Whether a city's file is good all through once it's been read: nothing in it points outside the file, or at what isn't there.
//A machine that trusts its files needn't have this.
class CCityFileChecker
{
protected:
	CCityFile*	mpcFile;

public:
	void	Init(CCityFile* pcFile);

	bool	IsGood(void);

protected:
	bool	AreSectionsGood(void);
	bool	ArePixelsGood(uint32 uiOffset, uint16 uiBytes, int32 iRows, int32 iWidth);
	bool	ArePicturesGood(void);
	bool	AreRegionBlocksGood(uint16 uiIndex, uint16 uiSection, size uiBytesBefore, size uiItemBytes, uint16 uiMost);
	bool	AreRegionsGood(void);
	bool	ArePropsGood(void);
	bool	AreRecordsGood(void);
	bool	AreBusesGood(void);
	bool	IsNumberOf(uint32 uiNumber, uint16 uiSection);
	bool	IsNumberOrNone(uint16 uiNumber, uint16 uiSection);
	bool	IsHolderOrNone(uint32 uiHolder);
	bool	AreHomesGood(void);
	bool	AreHouseholdsGood(void);
	bool	IsHomeRight(const SCityPerson* psPerson);
	bool	ArePeopleGood(void);
	bool	AreVehiclesGood(void);
	bool	AreCodesGood(void);
	bool	AreOwnersGood(void);
	bool	IsCashGood(void);
	bool	AreItemsGood(void);
};


#endif // __CITY_FILE_CHECKER_H__

