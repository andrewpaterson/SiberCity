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
#ifndef __CITY_MAP_H__
#define __CITY_MAP_H__
#include "StandardLib/Pointer.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "CityLayout.h"


enum ECityMapColours
{
	CMC_District,
	CMC_Use,
};


//The layout seen from above, iScale pixels to a game cell and north at the top.  Roads are greys, people's crossings
//lighter; a lot has the colour of its district or its use, brighter the higher it's built, and a darker line round it.
Ptr<CImage>	DrawCityMap(CCityLayout* pcLayout, ECityMapColours eColours, int32 iScale, ELifetime eLifetime);
ARGB32		GetCityMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours);


#endif // __CITY_MAP_H__

