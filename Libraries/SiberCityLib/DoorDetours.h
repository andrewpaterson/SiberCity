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


#define DETOUR_INSIDES	16384	//Ways indoors that are kept.
#define DETOUR_NO_WAY	0x20000000


//How much longer a way indoors to a door is than the straight line, in fine cells, or DETOUR_NO_WAY.
struct SInsideDetour
{
	uint32	uiFrom;			//The game cell on the ground storey, or DETOUR_STAIRS and the stair that they come down.
	uint32	uiDoor;
	int32	iLonger;
};


//How far it is indoors to a building's doors, by the way that's walked: in a building with wings, or behind a wall, that's far round.  It's found when it's
//asked for, of which the last answers are kept, each where its hash puts it.
class CDoorDetours
{
protected:
	CIndoorWays*					mpcWays;		//Outlives it.
	CArrayTemplate<SInsideDetour>	masInsides;		//DETOUR_INSIDES of them.
	CArrayTemplate<SIndoorStep>		masSteps;

public:
	void	Init(void);
	void	Kill(void);

	void	Make(CIndoorWays* pcWays);
	int32	GetLeastTo(SPlace sPlace, uint16 uiDoor, int32 iAlong);
	int32	GetLonger(SPlace sPlace, uint16 uiDoor);
	int32	GetLeast(SPlace sFrom, SPlace sTo);
	int32	GetWalked(SPlace sFrom, SPlace sTo);

protected:
	uint16	GetCoreDown(SPlace sPlace);
	int32	FindLonger(SPlace sFrom, uint16 uiDoor);
};


#define LINE_PARTS		16


int32	GetLineFar(SInt32Vec2 sOne, SInt32Vec2 sOther);


#endif // __DOOR_DETOURS_H__

