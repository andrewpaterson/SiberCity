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
#ifndef __INDOOR_DOORS_H__
#define __INDOOR_DOORS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "CityPlaces.h"


class CCityThreads;
class CIndoorWays;


//A door between a building and the street, a gap in the fence round it, or a whole side that's open, which can be gone through anywhere.
struct SStreetDoor
{
	SInt32Vec2	sInside;		//The fine cell someone's at when they've come in,
	SInt32Vec2	sOutside;		//and the game cell outside: both in its middle.
	uint16		uiPart;			//The first of the doors that can be walked to from it without going out.
	uint8		uiSide;			//The ECitySide that the street's on,
	uint16		uiBefore;		//and how many more game cells it's as wide as to the north or the west of its middle,
	uint16		uiAfter;		//and to the south or the east.

	int32		GetAlong(SInt32Vec2 sCell) const;
	SInt32Vec2	GetInside(int32 iAlong) const;
	SInt32Vec2	GetOutside(int32 iAlong) const;
};


//How a room is got to.  Either may be CITY_NONE.
struct SRoomWay
{
	uint16		uiCore;			//The city's, of the stair it's got to by, over the ground.
	uint16		uiDoor;			//The one to the street.
};


//The doors to the street of the buildings that are divided into rooms, and which of them, and which stair, each room is got to by, and each roof that
//somebody can come out onto.  It's the same from when it's made.
class CIndoorDoors
{
protected:
	CIndoorWays*				mpcWays;			//Whose it is.  It has this.
	CArrayTemplate<SStreetDoor>	masDoors;
	CArrayTemplate<SRoomWay>	masRooms;			//By the city's rooms.
	CArrayTemplate<uint16>		mauiCoreDoors;		//By its cores.
	CArrayTemplate<uint16>		mauiGroundDoors;	//By game cell, that of the ground of a divided lot where it's in no room.  CITY_NONE for all other ground.
	CArrayTemplate<uint16>		mauiYardDoors;		//For each lot the door of what's on it, if its ground's got to by that as its rooms are: a prison's yard.
	CArrayTemplate<uint16>		mauiRoofCores;		//By game cell, the stair that its roof is come out onto from.  CITY_NONE for a roof that's not, and for what's no roof.
	size						muiNoWay;			//Rooms that can't be got to.

public:
	void			Init(CIndoorWays* pcWays);
	void			Kill(void);

	void			Make(CCityThreads* pcThreads);

	SStreetDoor*	Get(size uiDoor);
	size			NumDoors(void) const;
	SRoomWay*		GetRoomWay(size uiRoom);
	size			NumCores(void) const;
	size			NumNoWay(void) const;

	uint16			GetDoorOf(SPlace sPlace);
	uint16			GetRoofCore(SPlace sPlace);
	SInt32Vec2		GetStreetCell(SPlace sPlace);

protected:
	void			MakeLots(CCityThreads* pcThreads);
	void			MakeYards(void);
	void			CountNoWay(void);
};


#endif // __INDOOR_DOORS_H__

