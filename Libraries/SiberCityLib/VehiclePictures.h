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
#ifndef __VEHICLE_PICTURES_H__
#define __VEHICLE_PICTURES_H__
#include "CityTraffic.h"
#include "Guide.h"
#include "SupportLib/Int32Rect.h"
#include "PropPictures.h"


//One kind of vehicle pointing one way.
struct SVehiclePicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//From its middle, and VEHICLE_DEPTH_MIDDLE more so that they're never less than 0.
	SInt32Vec2		sCorner;	//Where its upper left is from the vehicle's middle on the road.
};


#define VEHICLE_DEPTH_MIDDLE	0x4000

//A sheet of the ways between the roads': 1, 2, 4 and 5, and under them 7, 8, 10 and 11.
#define VEHICLE_BOX_WIDTH		136
#define VEHICLE_BOX_HEIGHT		136
#define VEHICLE_BOX_X			68		//Where the vehicle's middle on the road is in each.
#define VEHICLE_BOX_Y			92
#define VEHICLE_SHEET_ACROSS	4
#define VEHICLE_SHEET_DOWN		2

//One of a vehicle that doesn't stand parked has all twelve ways, from north.
#define VEHICLE_WHOLE_BOX		176
#define VEHICLE_WHOLE_BOX_X		88
#define VEHICLE_WHOLE_BOX_Y		112
#define VEHICLE_WHOLE_DOWN		3


//Pictures of whole vehicles, for those that are driving.  A vehicle that's parked is two props, its nose and its tail; the
//pictures of those are put together here for the four ways along the roads.  The ways between, as it goes round a corner,
//are on a sheet of its own, <vehicle>.png in the folder Vehicles.  Without the sheet it's shown the nearest of the four.
//A kind that never parks isn't a prop, so all of its ways are on its sheet, and without one it's a plain box.
class CVehiclePictures
{
protected:
	SVehiclePicture		maaasPictures[VK_Max][VEHICLE_COLOURS][VEHICLE_HEADINGS];

public:
	void				Init(CPropTable* pcProps, CPropPictures* pcPictures, const char* szDirectory);
	void				Kill(void);

	SVehiclePicture*	Get(uint8 uiKind, uint8 uiColour, uint8 uiHeading);

protected:
	void				JoinHalves(CPropTable* pcProps, CPropPictures* pcPictures, uint8 uiKind, uint8 uiColour, ECitySide eSide);
	void				LoadTurns(const char* szDirectory, uint8 uiKind);
	void				AddTaxiSign(SVehiclePicture* psPicture, uint8 uiHeading);
	void				CopyColours(uint8 uiKind, uint8 uiColour, uint8 uiHeading);
	void				CopyDepths(uint8 uiKind, uint8 uiColour, uint8 uiHeading);
	void				LoadWhole(const char* szDirectory, uint8 uiKind);
	void				DrawBox(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading);
	void				CutTurn(CColourPicture* pcSheet, SVehiclePicture* psPicture, CInt32Rect* pcBox, SInt32Vec2 sMiddle);
	bool				FindNearest(uint8 uiKind, uint8 uiHeading, int32 iX, int32 iY, int32* piNear);
	void				DrawDepths(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading);
};


#endif // __VEHICLE_PICTURES_H__

