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
#ifndef __ROOM_DIVIDER_H__
#define __ROOM_DIVIDER_H__
#include "BaseLib/Int32Vec2.h"
#include "CityRooms.h"
#include "StoreyPlan.h"


class CRoomPlanner;


#define DIVIDER_PARTS_MOST	16		//That one room is divided into.


//Divides the rooms of a storey that have come out far bigger than what's put in a room of their kind fills, once all of them are cut: a squat
//that's a whole office floor, a turbine hall, a bathhouse's baths.  Each part is a room of the same kind, and of the same home or firm,
//so that there's a door from one to the next and whatever is counted by the firm still is.
//
//A studio that's far bigger than its furniture has a bedroom cut from it in the same way, and the rest is where it's lived in by day.
//
//A room is cut straight across its longer side, into as many parts of about the same size as bring each down to its kind's most.  Where
//the stair or another room is in the way, what's on either side of that is a part of its own.
class CRoomDivider
{
protected:
	CRoomPlanner*	mpcPlanner;	//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;
	int16			maiParts[PLAN_SIDE * PLAN_SIDE];	//Which part of the room being divided each game cell is of, or -1.
	int32			maiCells[PLAN_SIDE * PLAN_SIDE];	//How many game cells each part has.
	int32			miParts;
	SInt32Vec2		msFirst;		//The north west of the room being divided,
	bool			mbAlongX;		//whether it's longer from west to east,
	int32			miLength;		//how long that way,
	int32			miFullFrom;		//the first line of it that's no narrow end, and the line after the last,
	int32			miFullTo;
	int32			miCells;
	int32			maiAlong[PLAN_SIDE];	//and how many game cells of it there are in each line across that.

public:
	void	Init(CRoomPlanner* pcPlanner);

	void	Divide(void);

protected:
	bool	DivideRoom(uint16 uiCell, int32 iMost);
	bool	IsBigStudio(uint16 uiCell);
	void	CutBedroom(uint16 uiCell);
	int32	FindBedroom(uint16 uiCell);
	int32	GetBedroomWorth(uint16 uiCell, int32 iPart);
	bool	IsRestJoined(int32 iPart);
	void	CutAcross(uint16 uiCell, int32 iSlabs);
	void	Measure(uint16 uiCell);
	void	FindCuts(int32* paiCuts, int32 iSlabs);
	bool	IsCut(int32 iCut, int32 iLast, int32 iSlabsLeft);
	void	JoinSlivers(void);
	void	FindParts(void);
	void	FillPart(int32 x, int32 y, int16 iSlab, int16 iPart);
	bool	JoinSmallest(int32 iLeast);
	int32	FindFirstPart(uint16 uiCell);
	int16	GetPart(int32 x, int32 y);
};


int32	GetRoomMost(uint8 uiKind);


#endif // __ROOM_DIVIDER_H__

