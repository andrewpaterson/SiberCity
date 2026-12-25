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
#ifndef __LINE_FITTINGS_H__
#define __LINE_FITTINGS_H__
#include "CityLayout.h"
#include "PropPlacer.h"


//Puts what belongs to a city's lines on them: barges on the canal, most of them at the docks, and cranes over those;
//vehicles parked under the motorway; and signs, benches and machines on the railway's platforms.  The rest of what's under
//the motorway is CPropGroups', round these.
class CLineFittings
{
protected:
	CCityLayout*	mpcLayout;
	CCityGrid*		mpcGrid;
	CPropPlacer		mcPlacer;

public:
	void	Init(CCityLayout* pcLayout, CCityGrid* pcGrid);
	void	Kill(void);

	void	FitAll(void);

protected:
	void	MoorAll(SLayoutLot* psLot, bool bDocks);
	bool	Moor(SInt32Vec2 sCell, ECitySide eBow, int32 iHolds, uint16 uiHold);
	bool	IsOpenWater(int32 x, int32 y);
	void	PutCranes(void);
	void	ParkUnder(SLayoutLot* psLot, bool bAlongX);
	bool	IsClear(int32 x, int32 y, size uiLot);
	void	FitStation(SLayoutStation* psStation);
};


#endif // __LINE_FITTINGS_H__

