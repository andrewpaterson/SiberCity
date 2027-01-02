/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __GROUND_EDGES_H__
#define __GROUND_EDGES_H__
#include "CityGrid.h"


//Where a level of a column is against natural ground, or where it's natural ground itself and it's against a cave, for the view that's under
//the ground.
enum EGroundEdge
{
	GE_None,		//Nowhere, or nothing's been made there.
	GE_FarWall,		//To its north or its west: its other faces are what's seen of it.  A cave's has the cave to its south or its east.
	GE_NearWall,	//To its south or its east: it's in front of whatever it's round.
	GE_Floor,		//Only under it, or the cave only over it.
	GE_FarCorner,	//Only past a corner, where two walls meet, one of which is a far one.
	GE_NearCorner,	//Only past its south east corner.
	GE_Roof,		//A cave's, which hides what's in it.

	GE_Max,
};


//What's drawn of what's under the ground.  Natural ground isn't, and what's been made is only where it's against that, so that it's all
//looked into as a doll's house is: its far walls and its floors, without its near walls.
//
//A cave is air that's in natural ground, and its sides and its floor are drawn just so, in whatever they're of, though nobody made them.
//Whoever puts one there puts the ground that's round it in the columns too, a game cell of it each way, as only what's in a column has a
//picture.  The rest of the ground is never drawn.
//
//It's asked of the grid alone, a game cell's level at a time, whatever's been put there.  A level is as high as its own column has
//it, as its neighbours' may be higher or lower by some of one.
class CGroundEdges
{
protected:
	CCityGrid*	mpcGrid;	//Outlives it.

public:
	void		Init(CCityGrid* pcGrid);
	void		Kill(void);

	bool		IsNatural(int32 x, int32 y, int32 iFineHeight);
	bool		IsMade(int32 x, int32 y, int32 iLevel);
	bool		IsHollow(int32 iFineX, int32 iFineY, int32 iFineZ);
	EGroundEdge	Find(int32 x, int32 y, int32 iLevel);
	bool		IsShown(int32 x, int32 y, int32 iLevel);
	int32		GetSunk(int32 x, int32 y);

protected:
	bool		HasNatural(int32 x, int32 y, int32 iLevel);
	bool		IsDugFromTop(int32 x, int32 y, int32 iLevel);
	EGroundEdge	FindCave(int32 x, int32 y, int32 iLevel);
};


#endif // __GROUND_EDGES_H__
