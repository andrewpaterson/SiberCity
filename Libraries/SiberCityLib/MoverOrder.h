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
#ifndef __MOVER_ORDER_H__
#define __MOVER_ORDER_H__
#include "FootPaths.h"
#include "Guide.h"


#define MOVER_FORWARD_ONE	256		//As long as a box's forward is.


//How much room something that moves takes, in WALK_UNITS: a box that stands on the ground and may be turned.
struct SMoverBox
{
	SInt32Vec3	sPlace;			//The middle of its underside.
	SInt32Vec2	sForward;		//Which way its length is, MOVER_FORWARD_ONE long.
	int32		iHalfLong;
	int32		iHalfWide;
	int32		iHigh;

	void	Init(SInt32Vec3 sPlace, int32 iHalf, int32 iHigh);
	void	Init(SInt32Vec3 sPlace, uint8 uiHeading, int32 iLong, int32 iWide, int32 iHigh);
};


SInt32Vec2	GetMoverForward(uint8 uiHeading);		//MOVER_FORWARD_ONE long.
int32		CompareMoverBoxes(const SMoverBox* psBox, const SMoverBox* psOther);


#endif // __MOVER_ORDER_H__

