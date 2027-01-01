/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __PARKED_PICTURES_H__
#define __PARKED_PICTURES_H__
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/VehiclePictures.h"
#include "Sheet.h"


//The vehicles as they're painted, with nothing to be seen through their glass.
class CParkedPictures
{
protected:
	CPropTable			mcProps;
	CPropPictures		mcPictures;
	CVehiclePictures	mcVehicles;

public:
	void	Init(void);
	void	Kill(void);

	void	Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iHeading);
};


#endif // __PARKED_PICTURES_H__
