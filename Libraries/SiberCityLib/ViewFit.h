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
#ifndef __VIEW_FIT_H__
#define __VIEW_FIT_H__
#include "BaseLib/Int32Vec2.h"


//How much of a city is shown in however large a space there is for it.


//The area that fills a space, and how many whole times its size it's drawn there: as many as leave at least sLeast of it to
//be seen, or once if there isn't room for that.  It's a little larger than the space where that isn't a whole number of
//times something, or of the eight pixels that an area's width has to be of.
void	GetAreaFit(SInt32Vec2 sSpace, SInt32Vec2 sLeast, SInt32Vec2* psArea, int32* piTimes);

//Which of a map's cells is at the start of the iShown there's room for, along one side of it: iMark is in the middle, but where
//that would show what's past an edge.  A map with room to spare is in the middle, and then it's less than 0.
int32	GetMapScroll(int32 iMark, int32 iMap, int32 iShown);

//The same, but from iScroll it goes no further than it has to for iMark to be seen.
int32	KeepMapScroll(int32 iScroll, int32 iMark, int32 iMap, int32 iShown);

//Where it stays while iMark's in sight from iScroll.  Once it's out of sight it's in the middle again, so the map isn't moved a cell
//at a time.
int32	StayMapScroll(int32 iScroll, int32 iMark, int32 iMap, int32 iShown);

//Where it's pulled to by hand, which is no further than an edge of the map.
int32	PullMapScroll(int32 iScroll, int32 iMap, int32 iShown);

//How far an area reaches on the map from its middle: x along the city's diagonal that goes across the screen, and y along the
//one that goes down it, in steps of a game cell along both its sides.
SInt32Vec2	GetAreaReach(SInt32Vec2 sArea);


#endif // __VIEW_FIT_H__

