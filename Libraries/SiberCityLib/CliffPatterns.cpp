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
#include "CityNumbers.h"
#include "CliffPatterns.h"


#define CLIFF_PIECES	6		//One level high, two and then three.


const char*	gaszCliffNames[CK_Max] = {"retaining walls", "rock faces", "canal walls"};


//Each piece's rows from its top, each row its fine cells from the left as seen from outside.  All four sides are the same,
//so a row has the same at both ends.
static const char*	gaaaszCliffs[CK_Max][CLIFF_PIECES][PATTERN_SIZE] =
{
	{
		//Blocks under a coping.
		{"KKKKKKKK", "BBBBBBBB", "BBBBBBBB", "BBBBBBBB", "BBBBBBBB", "BBBBBBBB", "BBBBBBBB", "BBBBBBBB"},

		//Concrete between steel piles, with a beam along them.
		{"KKKKKKKK", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW"},
		{"WWWGGWWW", "WWWGGWWW", "GGGGGGGG", "WWWGGWWW", "WDWGGWWW", "WWWGGWWW", "WWWGGWWW", "WWWGGWWW"},

		//Piers of concrete, with a pipe between them and a drain at the foot.
		{"KKKKKKKK", "PPPPPPPP", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW"},
		{"WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "NNPPPPNN", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW"},
		{"WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WWPPPPWW", "WDPPPPDW", "PPPPPPPP", "PPPPPPPP", "PPPPPPPP"},
	},
	{
		//The broken edge of what's on top, and a little earth and rock.
		{"XXXXXXXX", "EEEEEEEE", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR"},

		//Held at the foot by driven steel sheets.
		{"XXXXXXXX", "EEEEEEEE", "EEEEEEEE", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR"},
		{"RRRRRRRR", "RRRRRRRR", "GGGGGGGG", "UUUUUUUU", "UUUUUUUU", "UUUUUUUU", "UUUUUUUU", "UUUUUUUU"},

		//Bolted through beams, with sprayed concrete below.
		{"XXXXXXXX", "EEEEEEEE", "EEEEEEEE", "EEEEEEEE", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR"},
		{"RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "GGGGGGGG", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "RRRRRRRR"},
		{"RRRRRRRR", "RRRRRRRR", "RRRRRRRR", "GGGGGGGG", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX"},
	},
	{
		//Concrete with a steel fender along it, and what the water has done to its foot.
		{"KKKKKKKK", "XXXXXXXX", "GGGGGGGG", "XXXXXXXX", "CCCCCCCC", "CCCCCCCC", "CCCCCCCC", "CCCCCCCC"},

		{"KKKKKKKK", "XXXXXXXX", "XXXXXXXX", "GGGGGGGG", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX"},
		{"XXXXXXXX", "XXXXXXXX", "GGGGGGGG", "CCCCCCCC", "CCCCCCCC", "CCCCCCCC", "MMMMMMMM", "MMMMMMMM"},

		{"KKKKKKKK", "XXXXXXXX", "GGGGGGGG", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX"},
		{"XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "XXXXXXXX"},
		{"XXXXXXXX", "XXXXXXXX", "XXXXXXXX", "GGGGGGGG", "CCCCCCCC", "CCCCCCCC", "CCCCCCCC", "MMMMMMMM"},
	},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetCliffKind(char c)
{
	switch (c)
	{
	case 'B':	return FK_CinderBlock;
	case 'C':	return FK_CanalWall;
	case 'D':	return FK_Drainpipe;
	case 'E':	return FK_Earth;
	case 'G':	return FK_SteelGirder;
	case 'K':	return FK_CopingStone;
	case 'M':	return FK_Moss;
	case 'N':	return FK_Conduit;
	case 'P':	return FK_ConcreteColumn;
	case 'R':	return FK_RockFace;
	case 'U':	return FK_RustedCorrugatedSteel;
	case 'X':	return FK_CrackedConcrete;
	default:	return FK_RetainingWall;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's under a road over the canal: the top of the water, and a level up
// from it the beams that the road is on.
//
//////////////////////////////////////////////////////////////////////////
void MakeBridgePattern(SFinePattern* psDest, bool bBeams)
{
	if (bBeams)
	{
		FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_SteelGirder);
		FillPattern(psDest, 0, 0, PATTERN_SIZE - 2, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_ConcreteColumn);
		return;
	}
	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Air);
	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, CANAL_SURFACE, FK_Water);
}


//////////////////////////////////////////////////////////////////////////
//
// What's iUnder levels under the one that the top of the canal's water is
// in: more of the water, and its bed.
//
//////////////////////////////////////////////////////////////////////////
void MakeCanalPattern(SFinePattern* psDest, int32 iUnder)
{
	int32	iBed;	//How much of the level is its bed.

	iBed = Lesser(Greater(iUnder * PATTERN_SIZE + CANAL_SURFACE - CANAL_DEEP, 0), PATTERN_SIZE);
	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Water);
	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, iBed, FK_SunkConcrete);
}


//////////////////////////////////////////////////////////////////////////
//
// A level of the canal's wall that's all under the water, or beside its bed.
//
//////////////////////////////////////////////////////////////////////////
void MakeCanalFootPattern(SFinePattern* psDest)
{
	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_SunkConcrete);
}


//////////////////////////////////////////////////////////////////////////
//
// One level of a cliff that's iLevels high, iFromTop levels under its top.
//
//////////////////////////////////////////////////////////////////////////
void MakeCliffPattern(SFinePattern* psDest, ECliffKind eKind, int32 iLevels, int32 iFromTop)
{
	const char**	ppszRows;
	uint16			uiKind;
	int32			iPiece;
	int32			i;
	int32			z;

	switch (iLevels)
	{
	case 1:		iPiece = 0;				break;
	case 2:		iPiece = 1 + iFromTop;	break;
	default:	iPiece = 3 + ((iFromTop == 0) ? 0 : ((iFromTop < iLevels - 1) ? 1 : 2));	break;
	}
	ppszRows = gaaaszCliffs[eKind][iPiece];

	FillPattern(psDest, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, (eKind == CK_Rock) ? FK_RockFace : FK_RetainingWall);
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			uiKind = GetCliffKind(ppszRows[PATTERN_SIZE - 1 - z][i]);
			psDest->auiKinds[GetFineIndex(i, PATTERN_SIZE - 1, z)] = uiKind;
			psDest->auiKinds[GetFineIndex(PATTERN_SIZE - 1, PATTERN_SIZE - 1 - i, z)] = uiKind;
			psDest->auiKinds[GetFineIndex(PATTERN_SIZE - 1 - i, 0, z)] = uiKind;
			psDest->auiKinds[GetFineIndex(0, i, z)] = uiKind;
		}
	}
}

