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
#ifndef __TREE_GRIDS_H__
#define __TREE_GRIDS_H__
#include "BaseLib/Int32Vec2.h"
#include "GridOf.h"
#include "PixelWork.h"
#include "TreePaints.h"


#define AROUND	8		//The places round one: the four sides, and then the corners.
#define SIDES	4

#define TREE_TONE_WOOD	-1		//What a pixel of a tree is, if it isn't one of its leaves' tones,
#define TREE_TONE_CLEAR	-2		//and if nothing's there.


typedef CGridOf<bool>		CMarks;
typedef CGridOf<int32>		CTones;
typedef CGridOf<float64>	CLights;


//Which pixel of the sheet is seen at a place in a turn, with the tree put together.
struct STreeSeen
{
	SInt32Vec2	sSheet;
	int32		iTone;
	bool		bFlower;
};


typedef CGridOf<STreeSeen>	CTreeSeen;


extern const SPoint	gasAround[AROUND];


int32				CountAround(const CMarks& cMarks, int32 x, int32 y);
bool				IsWide(const CMarks& cMarks, int32 x, int32 y);
CListOf<CPoints>	FindPatches(const CMarks& cMarks, int32 iAround = SIDES);
CLights				Blur(const CLights& cLights, const CMarks& cMarks, float64 fSpread);
int32				FindMost(const int32* aiNums, bool bLighter);


#endif // __TREE_GRIDS_H__

