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
#ifndef __DOOR_DETOURS_H__
#define __DOOR_DETOURS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "IndoorWays.h"


class CCityRooms;
class CFootPaths;


#define DETOUR_WAYS		8		//Ways off from a door: each quarter, with x or with y the farther.
#define DETOUR_INSIDES	16384	//Ways indoors that are kept.
#define DETOUR_NO_WAY	0x20000000


//How much longer the ways along the streets from outside a door are than they look, in fine cells.
struct SDoorDetours
{
	uint16	auiLonger[DETOUR_WAYS];		//By which way off somewhere is.
	bool	bFound;						//They're looked for when they're first asked for.
};


//How much longer a way indoors to a door is than it looks, in fine cells, less than 0 where they can go straight, or DETOUR_NO_WAY.
struct SInsideDetour
{
	uint32	uiFrom;			//The room on the ground storey, or DETOUR_STAIRS and the stair that they come down.
	uint32	uiDoor;
	int32	iLonger;
};


//Doors that the street is far round from, as they're on an alley with one end or by a railway, and which way.  They're found once for each door, by looking
//everywhere near it.  And how far round it is to them indoors, in a building with wings or behind a wall: that's found when it's asked for, of which the last
//answers are kept, each where its hash puts it.
class CDoorDetours
{
protected:
	CFootPaths*						mpcPaths;		//Outlives it.
	CIndoorWays*					mpcWays;
	CCityRooms*						mpcRooms;
	CArrayTemplate<SDoorDetours>	masDetours;		//By door.
	CArrayTemplate<SInsideDetour>	masInsides;		//DETOUR_INSIDES of them.
	CArrayTemplate<SIndoorStep>		masSteps;
	CArrayTemplate<uint32>			mauiSeen;		//By game cell, the last search that came there.
	CArrayTemplate<SInt32Vec2>		masReached;		//The nearest first.
	uint32							muiSearch;

public:
	void	Init(void);
	void	Kill(void);

	void	Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRooms* pcRooms);
	int32	GetLonger(uint16 uiDoor, SInt32Vec2 sTo);
	int32	GetLongerInside(SPlace sPlace, uint16 uiDoor);
	int32	GetWalked(SPlace sFrom, SPlace sTo);

protected:
	void	Find(SDoorDetours* psDetours, SInt32Vec2 sStreet);
	int32	FindInside(SPlace sFrom, uint16 uiDoor);
	void	Come(SInt32Vec2 sCell);
	int32	GetWayOff(SInt32Vec2 sFrom, SInt32Vec2 sTo) const;
};


#define LINE_PARTS		16


int32	GetLineFar(SInt32Vec2 sOne, SInt32Vec2 sOther);


#endif // __DOOR_DETOURS_H__

