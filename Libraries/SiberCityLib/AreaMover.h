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
#ifndef __AREA_MOVER_H__
#define __AREA_MOVER_H__
#include "CityArea.h"
#include "MoverOrder.h"
#include "MoverPlaces.h"


class CColourPicture;
class CDepthPicture;


#define MOVER_PAST		48		//Pixels past the area's edges that what moves is found in, for when it's moved before the next tick.
#define MOVER_DEPTH		(2 * DEPTH_UNITS)	//How much nearer than each pixel of someone or of a vehicle something is before it's in front of it.
#define MOVER_HALF		WALK_UNITS			//Half as wide as the room that someone takes, or a plume, or a dish,
#define MOVER_HIGH		(PATTERN_SIZE * WALK_UNITS)	//and how high.


//Someone, a vehicle or a plume in the area, as it's to be drawn.
struct SAreaMover
{
	CColourPicture*	pcPicture;
	CDepthPicture*	pcDepths;	//Someone's or a vehicle's.  NULL for what's all as near as the place that it's drawn at.
	SInt32Vec2		sCorner;	//Where the picture's upper left is on the area.
	int32			iDepth;		//As CAreaDepths'.
	uint32			uiMover;	//As CMoverPlaces number them, and MOVER_NOBODY for what's in something else, which moves as that does.
	SInt32Vec3		sPlace;		//Where it is, in WALK_UNITS,
	SInt32Vec3		sBack;		//and from there back to where it was a tick ago.
	SMoverBox		sBox;		//The room it takes, which says what else that moves is behind it.
	bool			bLong;		//It's longer than it's wide, and its iDepth isn't enough to say.
	uint16			uiWho;		//BEHAVIOUR_NONE for whatever's no person,
	uint16			uiVehicle;	//and for whatever isn't somebody's vehicle, which this is the COwnedVehicles' number of.
	uint16			uiDriver;	//An outsider: which vehicle they drive, as the CCityRides number them, or which of the COutsiderWork they're at, from
								//OUTSIDER_WORK_FIRST.  BEHAVIOUR_NONE for anything else.
	uint16			uiDriven;	//A vehicle that an outsider drives, seen or not: which it is.  BEHAVIOUR_NONE for anything else.
	uint16			uiAtWheel;	//A vehicle that somebody who lives in the city drives, with people in it: who does.  BEHAVIOUR_NONE for anything else.
	CColourPicture*	pcWithin;	//If they're riding, what's seen of the inside of what they're in: they're only drawn there.  NULL for anything else.
	SInt32Vec2		sWithin;	//Where that's upper left is on the area.
	CDepthPicture*	pcSeats;	//How near what's seen of that inside is, from iSeats: none of them is drawn that's further than it.  NULL if it isn't known.
	int32			iSeats;
	bool			bAround;	//They sit on it, and are drawn all round it too.
	CDepthPicture*	pcGlass;	//How near that is, from iGlass, if it's a window of what's in the area's own picture.  NULL if it isn't.
	int32			iGlass;
	bool			bHangs;		//It's a rope: its top stays where it is, and only its iRows go with what it's part of.
	bool			bMark;		//Only the outline of whoever's marked, over what they ride in,
	int32			iRows;		//and only so many rows of it.  0 for all of them.
	uint16			uiLiftCar;	//Whoever's in a lift: which of its cars.  LIFT_CAR_NONE for anything else.
	uint16			uiParts;	//If it's ridden in, how many are drawn in its place, itself among them,
	size			uiFirst;	//and which of masParts is the first.

	void	Init(void);
	void	Init(CColourPicture* pcColours, CDepthPicture* pcNear, SInt32Vec2 sUpperLeft, SInt32Vec3 sAt);
};


SInt32Vec2	GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);


#endif // __AREA_MOVER_H__

