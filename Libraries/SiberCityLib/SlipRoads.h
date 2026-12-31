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
#ifndef __SLIP_ROADS_H__
#define __SLIP_ROADS_H__
#include "CityLayout.h"


#define SLIP_LENGTH			54		//A slip road's: level at both ends, and as steep between as a road may be.
#define SLIP_FOOT			2
#define SLIP_MERGE			12		//How far its lane goes on beside the motorway past its top, over whatever's under that,
#define SLIP_TAPER			8		//and how long it then takes to narrow to nothing.  Something driven moves over in 6.
#define SLIP_PAST			(SLIP_TAPER * PATTERN_SIZE)		//GetMergePast's where there's no such lane.


//The shape of the roads that go up to the motorway, and of the lane that each ends in beside it.  A slip road's lot faces its foot.
int32	GetSlipClimb(const SLayoutLot* psLot, int32 x, int32 y, int32 iCell);
int32	GetSlipRise(const SLayoutLot* psLot, int32 x, int32 y);
bool	IsSlipTop(CCityLayout* pcLayout, SInt32Vec2 sCell);
int32	GetMergeWidth(CCityLayout* pcLayout, SInt32Vec2 sCell, bool bAlongX, int32 iFine);
int32	GetMergePast(CCityLayout* pcLayout, SInt32Vec2 sCell, bool bAlongX, int32 iFine);


#endif // __SLIP_ROADS_H__

