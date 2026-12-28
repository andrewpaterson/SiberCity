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
#ifndef __TURNING_PICTURES_H__
#define __TURNING_PICTURES_H__
#include "ColourPicture.h"


#define TURNING_FRAMES		12
#define TURNING_ACROSS		4
#define RING_FRAMES			24		//For each of the prop's turns.
#define RING_ACROSS			12
#define TURNING_MOST		(RING_FRAMES * PATTERN_TURNS)
#define TURNING_BOX			96
#define TURNING_MIDDLE_X	48		//Where the middle of its game cell is in each frame, at its foot.
#define TURNING_MIDDLE_Y	88


enum ETurningThing
{
	TT_MeshDish,
	TT_BarScanner,
	TT_BrassRings,

	TT_Max,
};


//The parts of props that go round and round, each a sheet of its ways, <prop>.png in the folder Turning.  The prop's own
//picture is only what the part stands on.
class CTurningPictures
{
protected:
	CColourPicture		maacFrames[TT_Max][TURNING_MOST];
	bool				mabLoaded[TT_Max];

public:
	void				Init(const char* szDirectory);
	void				Kill(void);

	CColourPicture*		Get(uint16 uiProp, uint8 uiTurn, int32 iTick);
};


#endif // __TURNING_PICTURES_H__

