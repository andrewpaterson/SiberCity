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
#include "LevelGauge.h"


//////////////////////////////////////////////////////////////////////////
//
// The rows of pixels a level has, *piBottom being the one after its last.
//
//////////////////////////////////////////////////////////////////////////
void GetGaugeLevel(int32 iLevel, int32 iAll, int32 iHeight, int32* piTop, int32* piBottom)
{
	*piTop = iHeight - (iLevel + 1) * iHeight / iAll;
	*piBottom = iHeight - iLevel * iHeight / iAll;
}


//////////////////////////////////////////////////////////////////////////
//
// The level at a row of pixels is the top one that's shown.  Above the gauge
// that's all of them, and below it one.
//
//////////////////////////////////////////////////////////////////////////
int32 GetGaugeLevelsAt(int32 y, int32 iAll, int32 iHeight)
{
	int32	iTop;
	int32	iBottom;
	int32	iLevel;

	for (iLevel = iAll - 1; iLevel > 0; iLevel--)
	{
		GetGaugeLevel(iLevel, iAll, iHeight, &iTop, &iBottom);
		if (y < iBottom)
		{
			break;
		}
	}
	return iLevel + 1;
}

