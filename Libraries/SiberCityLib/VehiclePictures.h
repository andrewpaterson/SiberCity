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
#include "Carriers.h"
#include "CityTraffic.h"
#include "Guide.h"
#include "SupportLib/Int32Rect.h"
#include "PropPictures.h"
#include "VehicleDoors.h"


//One kind of vehicle pointing one way.
struct SVehiclePicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//From its middle, and MOVER_DEPTH_MIDDLE more so that they're never less than 0.
	CDepthPicture	cSeats;		//Of an inside, or of what people sit on: how near what's seen of it really is, as cDepths, so that whoever's in it is behind some of it.  0 for what's behind them all.
	SInt32Vec2		sCorner;	//Where its upper left is from the vehicle's middle on the road.

	void	Init(void);
	void	Kill(void);
};


//<vehicle> inside near.png is as grey as each pixel is near.
#define INSIDE_NEAR_UNITS		4		//Greys to a fine cell,
#define INSIDE_NEAR_MIDDLE		128		//from the vehicle's middle on the road.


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

//One of its doors has the four ways along the roads in each row: its side door half open and wide open, and then those at its back if it has any.
#define VEHICLE_DOOR_STAGES		2
#define VEHICLE_DOOR_KINDS		VK_TrainFront	//Those that go on the roads.
#define VEHICLE_DOOR_HALF		3		//Of VEHICLE_DOOR_TICKS, that it's shown half open from,
#define VEHICLE_DOOR_WIDE		6		//and wide.


//How a sheet of the ways a vehicle goes is laid out, VEHICLE_SHEET_ACROSS in a row.
struct SVehicleSheet
{
	int32	iWidth;			//Of the box each is in.
	int32	iHeight;
	int32	iMiddleX;		//Where the vehicle's middle on the road is in it.
	int32	iMiddleY;
	int32	iDown;
	uint8	auiHeadings[VEHICLE_HEADINGS];
};


//Pictures of whole vehicles, for those that are driving.  A vehicle that's parked is two props, its nose and its tail; the
//pictures of those are put together here for the four ways along the roads.  The ways between, as it goes round a corner,
//are on a sheet of its own, <vehicle>.png in the folder Vehicles.  Without the sheet it's shown the nearest of the four.
//A kind that never parks isn't a prop, so all of its ways are on its sheet, and without one it's a plain box.
//
//What people are seen riding in (SCarrier) has its inside on another sheet, <vehicle> inside.png, and holes in its own for windows.  How near
//what's seen of that is, for the seats and poles to be in front of people, is on <vehicle> inside near.png.
//Its <vehicle> doors.png has all of its outside with its doors half open and wide, for the four ways along the roads that it stops in.
//The inside of what isn't walked in, a car or a van, is only what's behind its glass, and the holes are cut there.
//
//What a door that's open changes is on another sheet, <vehicle> doors.png, and is drawn over a vehicle that's parked.
class CVehiclePictures
{
protected:
	SVehiclePicture		maaasPictures[VK_Max][VEHICLE_COLOURS][VEHICLE_HEADINGS];
	SVehiclePicture		maasInsides[VK_Max][VEHICLE_HEADINGS];
	SVehiclePicture		maaaasOpen[VK_Max][VEHICLE_COLOURS][CARRIER_DOOR_STAGES][CS_Max];	//With its doors open, if it's ridden in,
	SVehiclePicture		maaasOpenInsides[VK_Max][CARRIER_DOOR_STAGES][CS_Max];			//and what's seen of its inside then.
	SVehiclePicture		maaaasDoors[VEHICLE_DOOR_KINDS][VEHICLE_COLOURS][VD_Max * VEHICLE_DOOR_STAGES][CS_Max];

public:
	void				Init(CPropTable* pcProps, CPropPictures* pcPictures, const char* szDirectory, bool bSeenInto = true);
	void				Kill(void);

	SVehiclePicture*	Get(uint8 uiKind, uint8 uiColour, uint8 uiHeading, uint8 uiDoors = 0);
	SVehiclePicture*	GetInside(uint8 uiKind, uint8 uiHeading, uint8 uiDoors = 0);
	SVehiclePicture*	GetSatOn(uint8 uiKind, uint8 uiColour, uint8 uiHeading);
	SVehiclePicture*	GetDoor(uint8 uiKind, uint8 uiColour, const SVehicleDoor* psDoor, uint8 uiSide);

protected:
	void				JoinHalves(CPropTable* pcProps, CPropPictures* pcPictures, uint8 uiKind, uint8 uiColour, ECitySide eSide);
	void				LoadSheet(const char* szDirectory, uint8 uiKind, const SVehicleSheet* psSheet);
	void				LoadInside(const char* szDirectory, uint8 uiKind);
	void				LoadNear(const char* szDirectory, uint8 uiKind);
	void				ReadSeats(SVehiclePicture* psInside, CColourPicture* pcNear, uint8 uiHeading);
	void				LoadOpen(const char* szDirectory, uint8 uiKind, CColourPicture* pcInsides, CColourPicture* pcNear);
	void				CutInside(CColourPicture* pcInsides, SVehiclePicture* psInside, SVehiclePicture* psOutside, uint8 uiKind, uint8 uiHeading);
	void				CutWindows(uint8 uiKind, uint8 uiHeading);
	void				LoadDoors(const char* szDirectory, uint8 uiKind);
	void				DrawBoxes(uint8 uiKind);
	void				AddTaxiSign(SVehiclePicture* psPicture, uint8 uiHeading);
	void				DrawBox(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading);
	void				CutTurn(CColourPicture* pcSheet, SVehiclePicture* psPicture, CInt32Rect* pcBox, int32 iMiddleX, int32 iMiddleY);
	bool				FindNearest(uint8 uiKind, float fForwardX, float fForwardY, int32 iX, int32 iY, int32* piNear);
	void				DrawDepths(SVehiclePicture* psPicture, uint8 uiKind, uint8 uiHeading);
};


#endif // __VEHICLE_PICTURES_H__

