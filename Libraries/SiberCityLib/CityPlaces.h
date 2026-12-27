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
#ifndef __CITY_PLACES_H__
#define __CITY_PLACES_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/Int32Vec2.h"
#include "CityFormat.h"


//How behaviour's places are the city's: a fine cell, and a storey over the ground's.  Behaviour never looks into one.
#define CITY_PLACE_BITS		13
#define CITY_PLACE_INSIDE	63		//The storey of whoever's somewhere that can't be gone into yet, by its door.


SPlace		MakeCityPlace(SInt32Vec2 sFine, int32 iStorey);
SPlace		MakeCellPlace(SInt32Vec2 sCell, int32 iStorey = 0);
SInt32Vec2	GetPlaceFine(SPlace sPlace);
SInt32Vec2	GetPlaceCell(SPlace sPlace);
int32		GetPlaceStorey(SPlace sPlace);
int32		GetCellsApart(SInt32Vec2 sOne, SInt32Vec2 sOther);
SPlace		GetInsideOf(const SCityLot* psLot);
uint16		FindLotInside(CArrayTemplate<SCityLot>* pasLots, SPlace sPlace);


#endif // __CITY_PLACES_H__

