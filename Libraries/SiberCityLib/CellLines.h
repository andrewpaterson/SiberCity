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
#ifndef __CELL_LINES_H__
#define __CELL_LINES_H__
#include "CityArea.h"


class CIndoorWays;


#define CELL_MARKS		(PATTERN_SIZE * PATTERN_SIZE)
#define CELL_LINE_BAND	16		//Rows of an area whose lines are kept together.


//What a fine cell of a floor or of a wall is to somebody walking.  An edge between two of them is of whichever's the later.
enum ECellMark
{
	CLM_Tight,		//Nothing's there, but there's no room for anybody, or it isn't somewhere that people walk.
	CLM_Stand,
	CLM_Solid,
	CLM_Door,

	CLM_Max,
	CLM_None = CLM_Max,
};


//A game cell of the floor that's shown.
struct SCellFloor
{
	SInt32Vec2	sCell;
	int32		aiHigh[CELL_MARKS];		//Each of its fine cells', in WALK_UNITS,
	uint8		auiMarks[CELL_MARKS];	//and an ECellMark.
};


//An edge of a fine cell, from one place on the area to another.
struct SCellLine
{
	int16	iFromX;
	int16	iFromY;
	int16	iToX;
	int16	iToY;
	int32	iDepth;		//Of where it's from,
	int16	iNearer;	//and how much nearer where it goes to is.
	uint8	uiMark;
};


//The edges of an area's fine cells: those of the floor of the storey that each of its columns is shown up to, or of the ground, and of the walls that stand on it
//and under it.  They're coloured by whether anybody can stand there, what's solid, and where the doors are.  Only what's seen has any: a line's drawn just where
//what's there is as near as it is.
//
//They're found once after Forget, which comes whenever the area's chosen anew.
class CCellLines : public CAreaOver
{
protected:
	CCityGrid*						mpcGrid;			//Not held.
	CIndoorWays*					mpcWays;			//Nor are they.
	CAreaOver*						mpcUnder;			//What else goes over the area, and is drawn before them.  Not held, and may be NULL.
	CArrayTemplate<SCellFloor>		masFloors;
	CArrayTemplate<uint32>			mauiFloors;			//For each game cell that's within the area's reach, which of those is its, and one more, or 0.
	CArrayTemplate<SCellLine>		masFound;			//The lines as they're found,
	CArrayTemplate<SCellLine>		masLines;			//and by the band of rows that the higher end of each is in.
	CArrayTemplate<uint32>			mauiFirst;			//The first of each band's, and past the last band's last.
	uint32							mauiColours[CLM_Max];
	SInt32Vec2						msCorner;			//Of mauiFloors, a game cell.
	SInt32Vec2						msNorth;			//Where the city's north corner is on the area.
	SInt32Vec2						msSize;				//The area's, in pixels.
	int32							miSide;				//Of mauiFloors, both ways.
	bool							mbFound;

public:
	void		Init(CCityGrid* pcGrid, CIndoorWays* pcWays);
	void		Kill(void);

	void		Forget(void);
	void		Find(CCityArea* pcArea, CAreaOver* pcUnder);
	void		DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	size		NumLines(void) const;
	SCellLine*	GetLine(size uiLine);
	uint8		GetMark(SInt32Vec2 sFine);
	uint32		GetColourOf(uint8 uiMark);

protected:
	int32		GetStoreyShown(CCityArea* pcArea, SInt32Vec2 sCell);
	bool		IsOnArea(CCityArea* pcArea, SInt32Vec2 sCell, int32 iBottom, int32 iTop);
	void		FindFloor(SInt32Vec2 sCell, int32 iStorey);
	uint8		FindMark(SInt32Vec2 sFine, int32 iStorey, int32 iHigh);
	uint8		GetFloorAt(SInt32Vec2 sFine, int32* piHigh);
	void		AddFloorLines(SCellFloor* psFloor);
	void		AddFloorLine(uint8 uiMark, int32 iHigh, SInt32Vec2 sBeside, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bBoth);
	void		FindWalls(SInt32Vec2 sCell, int32 iBottom, int32 iTop);
	uint8		GetWallMark(int32 x, int32 y, int32 z);
	uint8		GetFaceMark(int32 x, int32 y, int32 z, SInt32Vec2 sOut);
	void		AddFace(int32 x, int32 y, int32 z, SInt32Vec2 sOut);
	void		AddLine(SInt32Vec3 sFrom, SInt32Vec3 sTo, uint8 uiMark);
	void		SortLines(void);
	void		DrawLine(const SAreaRows* psRows, SCellLine* psLine);
};


#endif // __CELL_LINES_H__

