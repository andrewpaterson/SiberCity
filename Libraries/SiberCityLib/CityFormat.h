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
#define SLOPE_MASK			0x0f
#define GROUND_LEVEL_SHIFT	4		//The rest of a column's uiSlope: how many of its levels are under the ground.
#define GROUND_LEVELS_MOST	15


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
	uint8		uiBase;			//How high the bottom of its first level is, in fine cells: its ground, but for a foundation.
	uint8		uiSlope;		//SLOPE_... flags, and its foundation's levels (GetGroundLevel).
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


//The file: a header, its sections in this struct's order, and then what's in them, each from a multiple of four bytes.
//A program that doesn't know a section passes over it.
#define CITY_FILE_MAGIC				0x59544353ul	//"SCTY"
#define CITY_FILE_VERSION			1
#define CITY_SECTOR_SHIFT			9				//What's read or written by itself starts on one of the card's sectors.
#define CITY_SECTOR_BYTES			512

#define CITY_SECTION_PATTERNS		1	//SCityPattern, by the numbers the runs have.
#define CITY_SECTION_CLASS_BLOCKS	2	//SClassBlock.
#define CITY_SECTION_PICTURES		3	//SCityPictureEntry, each pattern's together.
#define CITY_SECTION_PIXELS			4	//Bytes: the pictures, packed.
#define CITY_SECTION_REGION_INDEX	5	//SCityRegionEntry, by x + y * the header's uiRegionsAcross.
#define CITY_SECTION_REGIONS		6	//Sectors: each region's SCityRegionColumns and then its runs.


struct SCitySection
{
	uint16		uiSection;		//CITY_SECTION_...
	uint16		uiItemBytes;
	uint32		uiItems;
	uint32		uiOffset;		//From the file's start.
};


struct SCityHeader
{
	uint32		uiMagic;
	uint16		uiVersion;
	uint16		uiSections;
	uint32		uiSeed;
	uint32		uiFileBytes;
	uint16		uiWidth;			//In game cells.
	uint16		uiDepth;
	uint16		uiRegionsAcross;
	uint16		uiRegionsDown;
	uint8		uiLevels;			//The highest column's.
	uint8		uiPad;
	uint16		uiLargestRegion;	//The bytes of the longest region, so a place for any of them can be set aside.
};


#define CITY_CLASS_BLOCK_NONE		0xffff


struct SCityPattern
{
	uint16		uiClassBlock;	//CITY_CLASS_BLOCK_NONE if all its fine cells are of uiOnlyClass.
	uint8		uiOnlyClass;
	uint8		uiPictures;
	uint16		uiFirstPicture;
	uint16		uiPad;
};


//A picture of a pattern, in one turn and on one slope.  It's PICTURE_WIDTH across.  Packed, each row that has anything in
//it, from uiFirstRow, is the number of its spans and then for each how many clear pixels are before it, how many pixels it
//has, and those, a colour of the board's a byte.
struct SCityPictureEntry
{
	uint8		uiTurn;
	uint8		uiSlope;
	uint8		uiFirstRow;
	uint8		uiRows;
	uint8		uiHeight;		//The whole picture's, clear rows and all.
	uint8		uiPad;
	uint16		uiBytes;
	uint32		uiOffset;		//From CITY_SECTION_PIXELS' start.  Two that look the same have one.
};


struct SCityRegionEntry
{
	uint16		uiSector;		//From CITY_SECTION_REGIONS' start.
	uint16		uiRuns;
};


const SCityPictureEntry*	FindCityPicture(const SCityPattern* psPattern, const SCityPictureEntry* pasPictures, uint8 uiTurn, uint8 uiSlope);
const SCityRun*	FindCityRun(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn, uint8 uiLevel);
uint8			GetColumnLevels(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn);
uint8			GetCornerHeight(const SCityColumn* psColumn, uint8 uiCorner);
uint8			GetBlockClass(const SClassBlock* psBlock, uint8 x, uint8 y, uint8 z);
uint8			GetGroundLevel(const SCityColumn* psColumn);
uint8			GetGroundRise(uint8 uiSlope, uint8 uiHalfX, uint8 uiHalfY);


#endif // __CITY_FORMAT_H__

