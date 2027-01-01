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
#ifndef __LINE_DIVIDER_H__
#define __LINE_DIVIDER_H__
#include "LayoutDivider.h"


//Divides a block of the canal's, the railway's or the motorway's between two roads: into quays and water, or into lanes and the ground
//under what runs above.  CLinePlanner says where those are.
class CLineDivider : public CLayoutDivider
{
public:
	void	Divide(uint16 uiBlock);

protected:
	void	DivideCanal(int32 iLength, int32 iDepth);
	void	AddFootbridge(int32 iBridge, int32 iWater);
	void	DivideRailway(int32 iLength);
	void	DivideMotorway(int32 iLength);
	void	OpenSlip(int32 iAlong, int32 iAcross);
};


#endif // __LINE_DIVIDER_H__

