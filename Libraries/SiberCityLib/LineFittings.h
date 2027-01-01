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
//boats, a lock gate and what's on the quays; vehicles
//parked under the motorway; signals and the motorway's signs; and signs, benches and machines on the railway's platforms.  The rest of what's under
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
	void	PutLockGate(SLayoutLot* psLot);
	void	PutBoats(SLayoutLot* psLot);
	void	PutQuayThings(void);
	void	PutQuayThing(int32 x, int32 y, ECitySide eSide, bool bDocks);
	void	PutCranes(void);
	void	ParkUnder(size uiLot, bool bAlongX);
	bool	IsClear(int32 x, int32 y, size uiLot);
	void	FitStation(SLayoutStation* psStation);
	void	FitRailway(SLayoutLine* psLine);
	void	FitMotorway(SLayoutLine* psLine);
	void	PutGantry(SLayoutLine* psLine, int32 iAlong);
	bool	IsOpenAt(SLayoutLine* psLine, bool bFarSide, int32 iAlong);
	void	LightCrossings(SLayoutLine* psLine);
	uint16	GetCrossingTube(SLayoutLine* psLine, SInt32Vec2 sCell);
	bool	PutOnLine(SLayoutLine* psLine, int32 iAcross, int32 iAlong, int32 iUp, uint16 uiProp, uint8 uiTurn);
};


#endif // __LINE_FITTINGS_H__

