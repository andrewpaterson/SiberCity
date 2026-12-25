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
#ifndef __LINE_PLANNER_H__
#define __LINE_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


#define DOCK_DEPTH			14		//How much wider the canal is at its corner, in game cells.
#define DOCK_BLOCK_LEAST	44		//The least depth of the block behind.
#define SLIP_LENGTH			54		//A slip road's: level at both ends, and as steep between as a road may be.
#define SLIP_FOOT			2
#define SLIP_WIDTH			2
#define LINE_LANE_WIDTH		2		//Of the lanes along the railway and the motorway.
#define STATIONS_MOST		4
#define PLATFORM_LENGTH		26		//Three cars and a little.
#define STATION_STAIRS		4		//How long the stairs are at each end of a platform.


//Where the canal, the railway and the motorway go: all three right across the city, through its superblocks and not along
//the arterials, so that they're between buildings.  The canal turns a corner, where it has a basin, and the other two cross
//it, one each side of the corner, and each other:
//
//		      railway
//		---------|----------+
//		         |          |  canal
//		---------+----------|---  motorway
//		         |          |
//
//or that with x and y changed over.  A city of only one superblock has none.
//
//Every road that comes to a line crosses it.  What's left of its strip between them is a block of its own, divided into
//quays and water, or into lanes and the ground under what runs above.
class CLinePlanner
{
protected:
	CCityLayout*	mpcLayout;
	CRandom*		mpcRandom;
	uint16			muiBlock;		//The one that's being divided,
	CInt32Rect		mcPiece;
	bool			mbAlongX;		//and which way its line goes.

public:
	void			Init(CCityLayout* pcLayout, CRandom* pcRandom);
	void			Kill(void);

	void			AddLines(int32 iRailway, SInt32Vec2 sCanal, int32 iMotorway, bool bTurned);
	bool			FindCorner(CInt32Rect* pcSuperblock, CInt32Rect* pcFirst, CInt32Rect* pcSecond);
	SLayoutLine*	FindLine(CInt32Rect* pcSuperblock, bool bAlongX);
	void			AddBlocks(void);
	void			AddStations(void);
	void			Divide(uint16 uiBlock);

protected:
	void			AddLine(ELineKind eKind, bool bAlongX, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, bool bTurned);
	void			AddLineBlocks(uint16 uiLine);
	bool			IsTaken(uint16 uiLine, int32 iAlong);
	void			DivideCanal(int32 iLength, int32 iDepth);
	void			DivideRailway(int32 iLength);
	void			DivideMotorway(int32 iLength);
	void			OpenSlip(int32 iAlong, int32 iAcross);

	void			Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2);
	void			AddLane(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bPaved);
	uint16			AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse);
};


void	TurnRect(CInt32Rect* pcRect);


#endif // __LINE_PLANNER_H__

