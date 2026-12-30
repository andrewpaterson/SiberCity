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
#ifndef __LAW_STAR_H__
#define __LAW_STAR_H__
#include "Sheet.h"


//The star of law enforcement, flat on something upright.  x and y are its middle, fAlongX and fAlongY how many pixels a fine cell along that
//is, and fSize how many fine cells it is from its middle to its points.
void	DrawLawStar(CSheet* pcSheet, float64 x, float64 y, float64 fAlongX, float64 fAlongY, float64 fSize);
SPaint	GetLawStarPaint(float64 fAlong, float64 fHigh, float64 fSize, const SPaint& sBehind);	//What's so far along and up from its middle, on a wall.
bool	DrawPoliceCar(int iArguments, char** aszArguments);		//The police car as it was painted, with a star on each of its front doors.


#endif // __LAW_STAR_H__

