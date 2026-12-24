/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VEHICLE_PICTURES_H__
#define __VEHICLE_PICTURES_H__
#include "CityTraffic.h"
#include "Guide.h"
#include "PropPictures.h"


//One kind of vehicle pointing one way.
struct SVehiclePicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//From its middle, and VEHICLE_DEPTH_MIDDLE more so that they're never less than 0.
	SInt32Vec2		sCorner;	//Where its upper left is from the vehicle's middle on the road.
};


#define VEHICLE_DEPTH_MIDDLE	0x4000


//Pictures of whole vehicles, for those that are driving.  A vehicle that's parked is two props, its nose and its tail; the
//pictures of those are put together here for the four ways along the roads.
class CVehiclePictures
{
protected:
	SVehiclePicture		maasPictures[VK_Max][VEHICLE_HEADINGS];

public:
	void				Init(CPropTable* pcProps, CPropPictures* pcPictures);
	void				Kill(void);

	SVehiclePicture*	Get(uint8 uiKind, uint8 uiHeading);

protected:
	void				JoinHalves(CPropTable* pcProps, CPropPictures* pcPictures, uint8 uiKind, ECitySide eSide);
	void				DrawDepths(SVehiclePicture* psPicture, CPropTable* pcProps, uint8 uiKind, uint8 uiHeading);
};


#endif // __VEHICLE_PICTURES_H__

