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
#ifndef __PLAYTHINGS_H__
#define __PLAYTHINGS_H__
#include "BaseLib/Int32Vec3.h"
#include "PeopleTables.h"


#define PLAYTHING_PLACES	3		//The most that are at one at once.
#define SWING_FAR			6		//Quarters of a fine cell that a swing goes each way.


//Somewhere on what children play on, in quarters of a fine cell: along it from its left as it faces, out from its back, and up.
struct SPlayPlace
{
	int8	iAlong;
	int8	iOut;
	int8	iHigh;
	int8	iNearAlong;		//Where it's got on to from,
	int8	iNearOut;
	uint8	uiNearSide;		//and which way from there to look for room to stand, in quarters round from the way that it's turned.
	uint8	uiFaces;		//Which way they look, the same.
	uint8	uiUse;			//ESpotUse, SU_Floor if there isn't one.
};


struct SPlaything
{
	uint16		uiProp;		//The first of its parts.
	SPlayPlace	asPlaces[PLAYTHING_PLACES];
};


//How somebody on one is to be drawn at one moment.  Both places are in WALK_UNITS from where they got on: ahead of the way that they looked then, to
//the right of it, and up.
struct SPlayMoment
{
	SInt32Vec3	sFrom;
	EPersonPose	ePose;
	uint8		uiTurn;		//Quarters round from the way that they looked.
	uint32		uiWalked;
	bool		bBall;		//There's a ball,
	SInt32Vec3	sBall;		//here.
};


const SPlaything*	FindPlaything(uint16 uiProp);									//NULL if it isn't one.
SPlayMoment			GetPlayMoment(uint16 uiProp, uint8 uiPlace, uint32 uiTick);
uint32				GetPlayRound(uint16 uiProp);									//Ticks before it's done again.
SInt32Vec3			GetPlayPlace(SInt32Vec3 sBody, uint8 uiFacing, SInt32Vec3 sFrom);


#endif // __PLAYTHINGS_H__

