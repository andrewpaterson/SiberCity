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
#ifndef __WALL_RUNS_H__
#define __WALL_RUNS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CitySides.h"


class CBuildingFittings;
class CBuildingPlan;
class CPropPlacer;
class CWallFittings;
class CWallHanger;
struct SWallCell;


enum EWallRun
{
	WR_Duct,
	WR_Pipes,
	WR_Cornice,
	WR_Ledge,

	WR_Max
};


//What a cell of a wall has of a run.
enum ERunCell
{
	RC_None,	//It isn't to have any.
	RC_InWay,	//Something's in the way of it.
	RC_Clear,
	RC_Hung,	//A corner's piece has it already.
};


//What goes along the whole of a storey's wall: ducts and pipes of a works, a cornice and ledges.  Where the two walls that are seen meet each goes
//round the corner.  A duct and pipes have nothing in the way of them, or aren't there at all, and each end goes into the wall.
class CWallRuns
{
protected:
	CBuildingFittings*		mpcFittings;	//Whose it is.  It has this.
	CBuildingPlan*			mpcPlan;
	CWallFittings*			mpcWalls;
	CWallHanger*			mpcHanger;
	CArrayTemplate<uint8>	maeCells[2];	//An ERunCell of each game cell of the lot, of its south wall and then its east one.

	EWallRun				meRun;			//What's being hung,
	int32					miStorey;		//and on which storey.

public:
	void	Init(CBuildingFittings* pcFittings);
	void	Kill(void);

	void	HangServices(void);		//Before what else is on the walls,
	void	HangEdges(void);		//and after it.

protected:
	void	HangRun(EWallRun eRun);
	bool	IsWanted(const SWallCell* psWall);
	bool	IsWorksRun(const SWallCell* psWall);

	void	FindCells(void);
	void	KeepLongest(ECitySide eSide, int32 iLine);
	void	TurnInside(int32 x, int32 y);
	void	TurnOutside(int32 x, int32 y);
	void	HangCell(int32 x, int32 y, ECitySide eSide);

	bool	IsRun(int32 x, int32 y, ECitySide eSide);
	bool	IsJoined(int32 x, int32 y);
	uint8*	GetCell(int32 x, int32 y, ECitySide eSide);
};


#endif // __WALL_RUNS_H__

