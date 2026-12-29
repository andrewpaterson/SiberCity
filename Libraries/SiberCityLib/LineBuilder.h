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
#ifndef __LINE_BUILDER_H__
#define __LINE_BUILDER_H__
#include "CityGrid.h"
#include "CityLayout.h"


#define RAILWAY_TRACK_CELLS	2		//A track's width in game cells, as is a lane's of the motorway.
#define PLATFORM_Z			6		//Its top, in the level the rails are in.
#define STATION_BANISTER	5		//How high its stairs' are.


//Builds the railway's viaduct with its stations, and the motorway on its piers with its slip roads, over the ground once
//that has its heights.  A line's top is a whole number of levels over its strip, so under its structure is a level of
//beams and in the next the rails or the road, with what's at their sides.  The arches are built as buildings of one storey
//(BK_Block), and this puts the line where their roofs were.  The canal's sides have a railing, but at the docks there are
//only bollards to tie up to.
//
//Everything's drawn for a line along y, x being across it from the west, and turned for one along x.
class CLineBuilder
{
protected:
	CCityLayout*	mpcLayout;
	CCityGrid*		mpcGrid;
	SLayoutLine*	mpsLine;
	SFinePattern	msPattern;		//The one that's being made,
	bool			mbTurned;		//and whether it's for a line along x.

public:
	void	Init(CCityLayout* pcLayout, CCityGrid* pcGrid);
	void	Kill(void);

	void	Build(void);

protected:
	void	BuildQuays(void);
	bool	HasQuayRailing(SInt32Vec2 sCell, SInt32Vec2 sBeside, SInt32Vec2 sWater);
	void	BuildRailway(int32 iAcross, SInt32Vec2 sCell);
	void	BuildMotorway(int32 iAcross, int32 iAlong, SInt32Vec2 sCell);
	void	BuildMergeLine(SInt32Vec2 sBeside, bool bMirror);
	void	BuildMerge(int32 iOut, int32 iAlong, SInt32Vec2 sCell, bool bMirror);
	void	BuildPier(SInt32Vec2 sCell, int32 iLevels);
	void	BuildSlip(size uiLot);
	void	BuildSlipCell(SLayoutLot* psLot, SInt32Vec2 sCell);
	void	BuildStation(SLayoutStation* psStation);
	void	BuildPlatform(int32 iAcross, int32 iAlong, SInt32Vec2 sCell);
	void	BuildStairs(int32 iAcross, int32 iStep, SInt32Vec2 sCell);

	SInt32Vec2	GetCell(int32 iAcross, int32 iAlong);
	int32	GetLineLevel(SInt32Vec2 sCell, ELineKind eKind);
	void	Read(SInt32Vec2 sCell, int32 iLevel);
	void	Fill(int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind);
	void	Mirror(int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind, bool bMirror);
	void	FillLevel(int32 iLevel, int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind, bool bMirror);
	void	Put(SInt32Vec2 sCell, int32 iLevel);
};


bool	IsCanalWater(CCityLayout* pcLayout, int32 x, int32 y);
bool	IsDockWater(CCityLayout* pcLayout, int32 x, int32 y);	//Of the canal's basin.
bool	IsMotorwayPier(CCityLayout* pcLayout, int32 x, int32 y);
bool	IsMotorwayOpen(CCityLayout* pcLayout, SInt32Vec2 sBeside, bool bAlongX);
bool	IsStationStairs(CCityLayout* pcLayout, int32 x, int32 y);


#endif // __LINE_BUILDER_H__

