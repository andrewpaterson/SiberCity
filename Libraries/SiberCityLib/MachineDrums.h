/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __MACHINE_DRUMS_H__
#define __MACHINE_DRUMS_H__
#include "ColourPicture.h"


#define DRUM_SIZE		24		//A drum's picture, across and down.
#define DRUM_TURNS		6		//How many pictures it goes round in, and the one after those
#define DRUM_STILL		DRUM_TURNS	//of one that isn't going.
#define DRUMS_MOST		2		//That go in one prop, each with somebody's washing in it.
#define DRUM_FRAMES		(2 + ((1 << DRUMS_MOST) - 1) * DRUM_TURNS)	//As it's painted, with none going, and then DRUM_TURNS for each that go together.


//A machine with washing in it, as its model has it: its drums are along its front, and each has somebody stand before it.
struct SDrumKind
{
	uint16	uiProp;
	int32	iDrums;
	float32	afAlong[DRUMS_MOST];	//The middle of each, in fine cells from the prop's corner,
	float32	fHigh;
	float32	fFront;					//and how far its glass is from the prop's back.
	float32	fRadius;
	bool	bWater;					//It washes.  Otherwise it dries, and there's a glow behind what's in it.
};


const SDrumKind*	GetDrumKind(uint16 uiProp);
void				DrawDrum(CColourPicture* pcDest, bool bWater, int32 iTurn);
int32				GetDrumFrame(int32 iGoing, int32 iTurn);


#endif // __MACHINE_DRUMS_H__
