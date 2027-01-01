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
#ifndef __STOREY_WAYS_H__
#define __STOREY_WAYS_H__
#include "BaseLib/Int32Vec2.h"


class CRoomPlanner;
class CStoreyPlan;


//The ways of a storey.  They go round the stair, along the building, to the doors at the ground and to whatever goes over the road, and wherever
//else they're needed for no room to be far from one.
class CStoreyWays
{
protected:
	CRoomPlanner*	mpcPlanner;	//Whose it is.  It has this.
	CStoreyPlan*	mpcStorey;

public:
	void	Init(CRoomPlanner* pcPlanner);

	void	Make(void);

protected:
	void	Mark(SInt32Vec2 sPlace);
	void	MakeOver(void);
	void	MakeReception(SInt32Vec2 sDoor);
	void	MakeLobby(SInt32Vec2 sDoor);
	bool	Connect(SInt32Vec2 sTo);
	void	Run(SInt32Vec2 sFrom, SInt32Vec2 sStep, int32 iMost);
	bool	IsNear(int32 x, int32 y, int32 iReach);
	int32	CountNear(SInt32Vec2 sWay, SInt32Vec2 sStep, int32 iReach);
	bool	Add(int32 iReach);
};


#endif // __STOREY_WAYS_H__

