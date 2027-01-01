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
#ifndef __WORK_MOVEMENTS_H__
#define __WORK_MOVEMENTS_H__
#include "PeopleTables.h"
#include "PersonThings.h"


//What somebody does with their hands for as long as they work, eat or play, whatever it is that's in front of them.  Everybody
//who's painted has the poses for all of them.
enum EWorkMovement
{
	WV_None,
	WV_Typing,			//The only one of the work that's done sitting.
	WV_Serving,			//Something handed over a counter, and then the next.
	WV_ServingDrinks,
	WV_Cooking,
	WV_Hammering,
	WV_Welding,
	WV_PullingLever,	//The lever's the machine's own.
	WV_Assembling,		//Something small, with both hands.
	WV_Writing,			//On a board they hold.
	WV_Wiping,
	WV_Stacking,		//A parcel up onto a shelf, and then the next.
	WV_Tending,			//Bent over somebody who's lying or sitting, or over what grows.

	WV_Eating,			//Not work, from here on.  Sitting, and what they eat is what they carry already.
	WV_Playing,			//Children, on the floor or on the ground.
	WV_Lifting,			//Sitting, one after another, and a rest.
	WV_Pool,			//They look at it, bend over the table and hit the ball.

	WV_Max,
};


//How somebody at it is to be drawn at one moment.
struct SWorkMoment
{
	EPersonPose		ePose;
	EPersonThing	eThing;		//What's in their hands, or TH_None.
};


SWorkMoment		GetWorkMoment(EWorkMovement eMovement, uint16 uiWho, uint32 uiTick);	//Those beside one another aren't in step.
uint32			GetWorkRound(EWorkMovement eMovement);									//Ticks before it's done again.
const char*		GetWorkMovementName(EWorkMovement eMovement);
bool			IsWorkSitting(EWorkMovement eMovement);


#endif // __WORK_MOVEMENTS_H__

