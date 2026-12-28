/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WALL_DOORS_H__
#define __WALL_DOORS_H__
#include "WallSheets.h"


#define DOOR_PAINTINGS	2		//Of each style's doors.


bool	DrawDoorGuide(CSheet* pcDest, const SWallStyle* psStyle, int32 iTake);		//Doors to paint, on the wall as that one of its finished sheets has it.

bool	FinishDoors(CSheet* pcFirst, const SWallStyle* psStyle, int32 iTake, const char* szFolder);		//Saves the sheet of double doors that goes with a style's first sheet, whose own door has its leaf changed.


#endif // __WALL_DOORS_H__

