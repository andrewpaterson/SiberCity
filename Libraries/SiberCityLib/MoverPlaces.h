/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MOVER_PLACES_H__
#define __MOVER_PLACES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"


#define MOVER_NOBODY	0		//The number of what doesn't move, or nobody knows as the same from one tick to the next.


//What it is that moves, as people, vehicles and lifts have numbers of their own.
enum EMoverSort
{
	MVS_Person = 1,
	MVS_Bag,			//That somebody has with them, by who.
	MVS_Stretcher,		//By who brings it.
	MVS_Vehicle,		//As SCarried numbers them, with a train's parts each for itself.
	MVS_Lift,			//A glass one.
	MVS_Cradle,			//That windows are cleaned from.
	MVS_Trolley,		//By who shops with it.
};


//Where something was.
struct SMoverPlace
{
	uint32		uiMover;
	SInt32Vec3	sPlace;		//In WALK_UNITS.
};


//Where whatever moves was at the last two moments of the city that were drawn, so that it can be drawn between them.
class CMoverPlaces
{
protected:
	CArrayTemplate<SMoverPlace>	masBefore;		//By uiMover, as the others are.
	CArrayTemplate<SMoverPlace>	masNow;
	int32						miTicks;		//The city's, of masNow, or -1 before there's any.
	int32						miGone;			//How many of them there were from masBefore to it.

public:
	void		Init(void);
	void		Kill(void);

	void		Begin(int32 iTicks);		//It's this late in the city.  At the same moment as the last time what was before stays, as only the view has moved.
	void		Keep(uint32 uiMover, SInt32Vec3 sPlace);
	SInt32Vec3	GetBack(uint32 uiMover, SInt32Vec3 sPlace);	//How far it is from where it is now back to where it was, or 0 if it wasn't about or has been put somewhere else.
};


uint32	MakeMover(EMoverSort eSort, uint32 uiNumber);


#endif // __MOVER_PLACES_H__

