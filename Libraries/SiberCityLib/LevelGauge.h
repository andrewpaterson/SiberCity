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
#ifndef __LEVEL_GAUGE_H__
#define __LEVEL_GAUGE_H__
#include "BaseLib/PrimitiveTypes.h"


//Where the levels of a city are on a gauge that stands beside its map, the lowest at the bottom and each an equal share
//of the gauge's height, and how many are shown when it's pressed.  Two levels are a storey, and the top one is the roof
//of the tallest building.  The ground's is level 0, those under it are less, and iAll is how many there are from the ground's up.  As
//many are shown as are over the ground with the top one that is, so that -1 is the storey under it.


void	GetGaugeLevel(int32 iLevel, int32 iLowest, int32 iAll, int32 iHeight, int32* piTop, int32* piBottom);
int32	GetGaugeLevelsAt(int32 y, int32 iLowest, int32 iAll, int32 iHeight);


#endif // __LEVEL_GAUGE_H__

