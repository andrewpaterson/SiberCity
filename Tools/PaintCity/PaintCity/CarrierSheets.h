/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CARRIER_SHEETS_H__
#define __CARRIER_SHEETS_H__
#include "BaseLib/Float64Vec3.h"
#include "Sheet.h"


class CSolids;


//A line that's looked along, in fine cells along a vehicle, across it and up.
struct SCarrierLine
{
	SFloat64Vec3	o;
	SFloat64Vec3	d;
};


void	FindCarrierLine(int32 x, int32 y, uint8 uiHeading, SCarrierLine* psLine);				//Through a pixel of a sheet's box to the eye.
SPaint	PaintInside(CSolids* pcInside, const SCarrierLine* psLine, uint8 uiHeading, const SPaint& sNothing, SPaint* psNear);	//The nearest of what's in it, or sNothing, and how near that is.
bool	SaveCarrierSheet(CSheet* pcSheet, const char* szVehicle, const char* szWhich);

bool	DrawCarrierSheets(int iArguments, char** aszArguments);	//The insides of what people ride in, and its outsides with their windows cut out, in Pictures/Vehicles.


#endif // __CARRIER_SHEETS_H__

