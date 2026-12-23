/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CITY_FORMAT_H__
#define __CITY_FORMAT_H__
#include "BaseLib/PrimitiveTypes.h"


//The city as the machine that runs it holds it, and as its file has it: plain structs with nothing in them but whole
//numbers of 8, 16 and 32 bits, the low byte first, so both sides compile this one header and a block read from the file
//is used as it is.  Nothing here allocates, and nothing here is one machine's alone.


#define REGION_SHIFT		4
#define REGION_SIZE			16		//Game cells a side.
#define REGION_COLUMNS		256


#define CLASS_BLOCK_BYTES	256


#define SLOPE_FLAT			0
#define SLOPE_NORTH_WEST	0x01	//The corners raised one step above the column's base, a step being a fine cell.
#define SLOPE_NORTH_EAST	0x02
#define SLOPE_SOUTH_EAST	0x04
#define SLOPE_SOUTH_WEST	0x08
#define SLOPES				16


//The same pattern, in the same turn, for some levels of a column.
struct SCityRun
{
	uint16		uiPattern;
	uint8		uiTurn;
	uint8		uiLevels;
};


//What stands on one square of ground: its runs, from the ground up, are from uiFirstRun to the next column's.  Above the
//last of them is air.
struct SCityColumn
{
	uint16		uiFirstRun;
	uint8		uiBase;			//How high its ground is, in fine cells.
	uint8		uiSlope;		//SLOPE_... flags.
};


//A region is a block of the game grid that is read and held as one: these columns, x first, with one more after them
//that says only where the runs end, and then the runs.
struct SCityRegionColumns
{
	SCityColumn	asColumns[REGION_COLUMNS + 1];
};


//A pattern's fine cells as their classes, two to a byte: x first, the even one in the low half, then y, then z.
struct SClassBlock
{
	uint8		auiClasses[CLASS_BLOCK_BYTES];
};


const SCityRun*	FindCityRun(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn, uint8 uiLevel);
uint8			GetColumnLevels(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn);
uint8			GetCornerHeight(const SCityColumn* psColumn, uint8 uiCorner);
uint8			GetBlockClass(const SClassBlock* psBlock, uint8 x, uint8 y, uint8 z);
uint8			GetGroundRise(uint8 uiSlope, uint8 uiHalfX, uint8 uiHalfY);


#endif // __CITY_FORMAT_H__

