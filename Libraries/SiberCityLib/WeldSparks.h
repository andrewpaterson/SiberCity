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
#ifndef __WELD_SPARKS_H__
#define __WELD_SPARKS_H__
#include "ColourPicture.h"


#define WELD_WIDTH		60		//Of the picture of an arc and its sparks,
#define WELD_HEIGHT		40
#define WELD_OVER		6		//which has this many rows over the arc.
#define WELD_NEARER		2.0f	//Fine cells: they fall in front of the bench.


//How a welder's arc is, which is a frame of its picture too.
enum EWeldArc
{
	WA_Lit,			//As it's painted.
	WA_Out,
	WA_Bright,

	WA_Max,
};


EWeldArc	GetWeldArc(uint16 uiWelder, uint32 uiTick);		//uiWelder is STANDING_NOBODY if there isn't one.
void		DrawWeldSparks(CColourPicture* pcDest, uint16 uiWelder, uint32 uiTick);


#endif // __WELD_SPARKS_H__

