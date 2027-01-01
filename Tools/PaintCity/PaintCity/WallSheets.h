/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WALL_SHEETS_H__
#define __WALL_SHEETS_H__
#include "Sheet.h"


#define WALL_SHEETS_FOLDER	"scripts/wallsheets/"

#define WALL_CELL_LEFT		8		//Where a sheet's first cell is, and how big each is: a game cell of wall, a storey high.
#define WALL_CELL_TOP		64
#define WALL_CELL_WIDE		40
#define WALL_CELL_HIGH		96
#define WALL_CELLS_ACROSS	6
#define WALL_CELLS			12
#define WALL_PLAIN_CELL		5		//The one with nothing in it but the wall.


//What the frame of a style's band of windows is made of: the same as its wall.
enum EWallBand
{
	BF_None,
	BF_Cast,	//Smooth concrete,
	BF_Slab,	//concrete with the joints and the holes of what it was cast in,
	BF_Tile,	//or a row of tiles.
};


//A style of building's outside walls.
struct SWallStyle
{
	const char*			szName;
	bool				bMore;		//It has sheets of what's less often in a wall, too.
	bool				bWorn;		//Its rust and its paint are left as they were painted, and what's on it has none of the painted wall round it.
	const SFloat64Vec3*	pasTints;	//What each take's wall is by how light it is, or NULL.
	EWallBand			eBand;		//BF_None for a style whose windows aren't in a band.
};


//One painting of a style, 1 to 3.
struct SWallWork
{
	const SWallStyle*	psStyle;
	int32				iTake;
};


//What "PaintCity walls" does: Pictures/Facades, from what PixelLab painted in WALL_SHEETS_FOLDER.
bool	RunWallCommand(int iArguments, char** aszArguments);

void	FindWallCell(int32* px, int32* py, int32 iCell);				//Its upper left on a sheet.
bool	LoadWallSheet(CSheet* pcDest, const char* szFolder, const char* szName, const char* szEnding);	//One of those in WALL_SHEETS_FOLDER.

bool	ComposeWalls(const SWallWork* asWorks, int32 iWorks, const char* szFolder);		//A sheet of each, or two if its style has more.

void	DrawWallBand(CSheet* pcSheet, int32 iCell, EWallBand eBand, bool bPair, const SFloat64Vec3& sWall);		//The frame round a cell's windows, on a wall of that colour.


#endif // __WALL_SHEETS_H__

