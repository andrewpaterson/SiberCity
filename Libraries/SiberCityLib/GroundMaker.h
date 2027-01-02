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
#ifndef __GROUND_MAKER_H__
#define __GROUND_MAKER_H__
#include "CityGrid.h"
#include "CityLayout.h"
#include "StreetBuilder.h"


#define GROUND_DROP			3	//Fine cells down from one game cell to the next that there's a railing along, and that walls keep away from.


#define CITY_RELIEF			64					//From the lowest ground to the highest, in fine cells: 14 m.
#define GROUND_NONE			0xffff


//How high a road is at each game cell's edge along it.  It's level from side to side.
struct SRoadProfile
{
	int32					iFrom;		//The game cell it starts at.
	CArrayTemplate<uint16>	auiHeights;	//One more than its cells.
};


typedef CArrayTemplate<SRoadProfile>	CArrayRoadProfile;


//Gives the city's ground its height.  The land rises and falls gently, and the roads are graded over it: a road goes up
//or down a step in the length of a game cell, only where it's plain, and it's level where another road meets it and
//where people cross.  So of the slopes a cell can have, only the four that go up towards a side are used, and only on a
//few of the streets' patterns.
//
//The strips that the canal, the railway and the motorway have are all at the lowest height, and the land goes down to
//them.  The canal's foundation is the rest of its water and its bed.  A road over it is a bridge: its foundation is the same,
//with the beams it's on over that.  What's beside the canal has its wall, which goes down as far as the bed does.
//
//A lot is level, at the height of its door.  Where the ground drops from one cell to the next, the higher has foundation
//levels under it that go down past the lower's ground: a retaining wall, or rock under a lot that's open ground, each a
//different thing by how high it is.
class CGroundMaker
{
protected:
	CCityLayout*			mpcLayout;
	CStreetBuilder*			mpcStreets;
	CCityGrid*				mpcGrid;
	int32					miRelief;
	int32					miHillsAcross;
	CArrayTemplate<int32>	maiHills;		//In sixteenths of a fine cell.
	CArrayRoadProfile		masRoads;
	CArrayTemplate<uint16>	mauiCorners;	//The height of the ground at every corner of the roads' cells, or GROUND_NONE.
	CArrayTemplate<uint16>	mauiLots;
	CArrayTemplate<uint16>	mauiCells;		//The height of a lot's cell that isn't as high as the rest, or GROUND_NONE.
	CArrayInt32Rect			macLowest;		//Ground that's kept at the lowest height.

public:
	void	Init(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CCityGrid* pcGrid, uint32 uiSeed, int32 iRelief);
	void	Kill(void);

	void	Plan(void);
	void	Make(void);

	int32	GetLand(int32 x, int32 y);
	int32	GetRelief(void) const;
	uint16	GetRoadHeight(size uiRoad, int32 iAlong);
	uint16	GetLotHeight(size uiLot);
	void	RaiseLot(size uiLot, int32 iUp);
	void	SetCellHeight(int32 x, int32 y, uint16 uiHeight);
	int32	GetHeight(int32 x, int32 y);
	bool	IsLevel(int32 x, int32 y);
	size	NumMismatches(void);

protected:
	void	KillRoads(void);
	void	GetRoadLimits(size uiRoad, CArrayTemplate<uint8>* pauiPlain, CArrayTemplate<uint16>* pauiFixed);
	void	GetEdgeCosts(int32* piLast, bool bPlain, int32 iLand, uint16 uiFixed, int32* piCosts, int8* piSteps);
	bool	PlanRoad(size uiRoad);
	bool	IsPlain(SLayoutRoad* psRoad, int32 iAlong);
	bool	IsLowest(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
	void	SetRoadCorners(size uiRoad);
	void	PlanLot(size uiLot);
	void	LevelYard(size uiLot);
	void	SetCell(int32 x, int32 y);
	void	SetFoundation(int32 x, int32 y);
	void	SetCanal(int32 x, int32 y, bool bBridge);
	uint16	GetCorner(int32 x, int32 y);
	uint16	GetCellHeight(int32 x, int32 y);
};


#endif // __GROUND_MAKER_H__

