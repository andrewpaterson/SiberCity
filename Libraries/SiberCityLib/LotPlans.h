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
#ifndef __LOT_PLANS_H__
#define __LOT_PLANS_H__
#include "BuildingPatterns.h"
#include "CityFormat.h"


//How a use's lots are built on.
struct SLotPlan
{
	uint8			auiStyles[4];	//One of them, by chance.
	int32			iFrontYard;		//Game cells left open at the front, sides and back.
	int32			iSideYard;
	int32			iBackYard;
	EYardKind		eYard;
	bool			bFence;
	int32			iPodium;		//The storeys a tower stands on that fill the lot.  0: it has no tower.
	EWallOpening	eFront;			//The ground storey's, beside the door.
	uint8			auiIndoor[2];	//EIndoorThing.
	ERoofThing		eRoof;			//As well as what's on any roof.
	int32			iPitched;		//Of 100 low buildings, how many have a roof that isn't flat,
	int32			iGlass;			//and of 100 of those, how many have one of glass.
};


extern const SLotPlan	gasLotPlans[];


inline bool	IsLivedIn(int32 iUse) { return (iUse == LU_Apartments) || (iUse == LU_Hotel) || (iUse == LU_Stack); }


#endif // __LOT_PLANS_H__

