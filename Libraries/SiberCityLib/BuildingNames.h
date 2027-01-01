/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __BUILDING_NAMES_H__
#define __BUILDING_NAMES_H__
#include "BaseLib/Chars.h"
#include "CityFormat.h"


#define NAMED_STOREYS	4	//Flats, offices and hotels that are as high have a name.  The rest are only what they are.


bool	HasBuildingName(uint8 uiUse, int32 iStoreys);
void	AppendBuildingName(CChars* pszDest, uint32 uiSeed, uint16 uiLot, uint8 uiUse, int32 iStoreys);
void	AppendBuildingKind(CChars* pszDest, uint8 uiUse, int32 iStoreys);
void	AppendStorey(CChars* pszDest, int32 iStorey, int32 iStoreys);


#endif // __BUILDING_NAMES_H__

