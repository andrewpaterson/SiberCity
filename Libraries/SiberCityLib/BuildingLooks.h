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
#ifndef __BUILDING_LOOKS_H__
#define __BUILDING_LOOKS_H__
#include "ColourPicture.h"


//How a building's outside walls differ from others of its style: which of the style's painted sheets they're from, and the
//dull colour that they're turned to.  It's one number, kept with the building's runs in the city, so that it's no more
//patterns.  0 is as the style was first painted.
#define LOOK_NONE		0
#define LOOK_SHEETS		3		//Painted sheets for a style.  One that isn't painted is as the first is.
#define LOOK_TINTS		8
#define BUILDING_LOOKS	(1 + LOOK_SHEETS * LOOK_TINTS)


struct SWallTint
{
	const char*		szName;
	uint8			uiRed;
	uint8			uiGreen;
	uint8			uiBlue;
};


uint8	MakeLook(int32 iSheet, int32 iTint);
int32	GetLookSheet(uint8 uiLook);
int32	GetLookTint(uint8 uiLook);
ARGB32	TintWall(ARGB32 sColour, uint8 uiLook);


extern const SWallTint	gasWallTints[LOOK_TINTS];


#endif // __BUILDING_LOOKS_H__

