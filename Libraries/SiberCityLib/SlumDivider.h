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
#ifndef __SLUM_DIVIDER_H__
#define __SLUM_DIVIDER_H__
#include "LayoutDivider.h"


//Divides a block of the slum into alleys and lots that are as small as a stack of homes round a stair can be.
//
//Alleys across the block cut it into sections.  Along each section there are pairs of rows of lots, back to back with a yard between
//them, and an alley between one pair and the next.  No section has its alleys where the one beside it has them, so nothing goes
//straight through.  Between lots there's a gap here and there.  Every other section has a square and about half of the other pairs have
//a court: ground that's a yard, with room for what everybody shares, and on a square for stalls as well.
class CSlumDivider : public CLayoutDivider
{
public:
	void	Divide(uint16 uiBlock);

protected:
	void	DivideSection(int32 iFrom, int32 iTo, int32 iDepth, bool bLowRoad, bool bHighRoad, bool bSquare, int32 iCourts);
	void	DividePair(int32 iFrom, int32 iTo, int32 iLow, int32 iHigh, int32 iOpen);
	void	DivideShallow(int32 iFrom, int32 iTo, int32 iFront, int32 iBack);
	void	DivideRow(int32 iFrom, int32 iTo, int32 iFront, int32 iBack);
};


#endif // __SLUM_DIVIDER_H__

