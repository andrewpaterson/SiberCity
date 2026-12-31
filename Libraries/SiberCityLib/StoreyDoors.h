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
#ifndef __STOREY_DOORS_H__
#define __STOREY_DOORS_H__
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"


class CRoomPlanner;
class CStoreyPlan;


//The walls and the doors of a storey, once its rooms are cut.  There's a way from the stair to each of them.
class CStoreyDoors
{
protected:
	CRoomPlanner*	mpcPlanner;	//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;
	size			muiCutOff;

public:
	void	Init(CRoomPlanner* pcPlanner);

	size	NumCutOff(void) const;
	void	WriteWalls(void);
	void	PutAll(void);
	bool	Find(uint16 uiFrom, uint16 uiTo, SInt32Vec2* psPlace, ECitySide* peSide);
	bool	FindRoofDoor(uint16 uiCell, SInt32Vec2* psPlace, ECitySide* peSide);
	void	PutRoofDoors(void);
	void	LetOutToShacks(void);

protected:
	bool	ReachRooms(size uiFirst, size uiEnd);
	bool	ReachFromWay(size uiFirst, size uiEnd);
	void	ReachFromRoof(size uiFirst, size uiEnd);
	bool	ReachFromRooms(size uiFirst, size uiEnd);
	bool	FindSide(uint16 uiFrom, uint16 uiTo, bool bRoof, SInt32Vec2* psPlace, ECitySide* peSide);
	void	Put(SInt32Vec2 sPlace, ECitySide eSide, bool bDoor);
	void	PutRoofDoor(SInt32Vec2 sPlace, ECitySide eSide);
	bool	IsComeOutOn(uint16 uiRoof, bool bWay);
};


#endif // __STOREY_DOORS_H__

