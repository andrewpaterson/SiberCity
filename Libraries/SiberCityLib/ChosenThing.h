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
#ifndef __CHOSEN_THING_H__
#define __CHOSEN_THING_H__
#include "CityArea.h"
#include "CityBehaviour.h"


//What was pressed that isn't a person or a vehicle that drives: a thing that stands in the city, or the room that's there.
struct SChosenThing
{
	bool		bAny;		//Or nothing was.
	bool		bRoom;
	SInt32Vec2	sCell;		//Of the thing,
	SCityProp	sProp;		//which is as it was then.
	SPlace		sPlace;		//Of the room.

	void	Init(void);
};


int32	GetStoreyShown(CCityGrid* pcGrid, const SAreaPicture* psShown);
bool	FindThingAt(CCityArea* pcArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint, SChosenThing* psDest);


#endif // __CHOSEN_THING_H__
