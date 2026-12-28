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
#ifndef __CITY_FILE_SECTIONS_H__
#define __CITY_FILE_SECTIONS_H__
#include "CityFormat.h"


#define CITY_HEADER_SECTORS	2		//The header and the sections are in these.
#define CITY_SECTIONS_MOST	80		//More than any version has.
#define CITY_ITEMS_ALIGNED	4		//Bytes.  Every section starts at a multiple of this at least.


uint32	GetItemsStart(void);
size	NumSectionKinds(void);
uint16	GetSectionKind(size ui);
uint16	GetSectionItemBytes(uint16 uiSection);


#endif // __CITY_FILE_SECTIONS_H__

