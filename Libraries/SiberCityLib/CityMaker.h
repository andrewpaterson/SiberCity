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
#ifndef __CITY_MAKER_H__
#define __CITY_MAKER_H__
#include "City.h"
#include "CityTrees.h"
#include "GroundMaker.h"


//Makes a whole city from a seed, in place of whatever was in pcCity, which has been inited.  iWidth and iDepth are in game cells, and iRelief is
//as high as the ground may rise, in fine cells.  iPlace is one of PlantPlaces.h, whose trees it has.
//
//The same seed, size and place always make the same city, however many threads make it.
void	MakeCity(CCity* pcCity, uint32 uiSeed, int32 iWidth = CITY_CELLS_ACROSS, int32 iDepth = CITY_CELLS_ACROSS, int32 iRelief = CITY_RELIEF,
				int32 iThreads = 1, int32 iPlace = CITY_NO_PLACE);
void	RemakeCity(CCity* pcCity, const SCityRecipe* psRecipe, int32 iThreads = 1);		//The one that it's the recipe of (CCity::GetRecipe).
void	MakeCityOfKinds(CCity* pcCity, uint32 uiSeed);		//Every kind of building there is, twice.


#endif // __CITY_MAKER_H__

