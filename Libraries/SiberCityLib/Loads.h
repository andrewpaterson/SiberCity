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
#ifndef __LOADS_H__
#define __LOADS_H__
#include "BaseLib/PrimitiveTypes.h"


//How big what's carried is, and what there's room for: 1 is a meal's shopping.
#define LOAD_HANDS		28		//Two bags of shopping, or a crate, for as far as they've to go.
#define LOAD_TROLLEY	56
#define LOAD_FOOD_BOX	6		//A courier's.


int32	GetBulk(uint8 uiKind, uint8 uiState);		//An EPersonItem.
int32	GetBulkOfThing(uint8 uiThing);				//An EValuable.
int32	GetRoomIn(uint8 uiVehicleKind);
int32	CountFitting(int32 iBulk, int32 iRoom);
bool	IsForGoods(uint8 uiVehicleKind);			//Whoever works with one brings things in it.


#endif // __LOADS_H__

