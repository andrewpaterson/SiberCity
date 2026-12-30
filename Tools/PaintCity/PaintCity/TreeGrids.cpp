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
#include <math.h>
#include "TreeGrids.h"


const SPoint	gasAround[AROUND] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};


//////////////////////////////////////////////////////////////////////////
//
// How many of the eight round a place are marked.
//
//////////////////////////////////////////////////////////////////////////
int32 CountAround(const CMarks& cMarks, int32 x, int32 y)
{
	int32	i;
	int32	iNum;

	iNum = 0;
	for (i = 0; i < AROUND; i++)
	{
		iNum += cMarks.Get(x + gasAround[i].x, y + gasAround[i].y) ? 1 : 0;
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's in a square of two by two that's all marked, and so isn't in a line a pixel wide.
//
//////////////////////////////////////////////////////////////////////////
bool IsWide(const CMarks& cMarks, int32 x, int32 y)
{
	int32	i;
	int32	j;

	for (j = y - 1; j <= y; j++)
	{
		for (i = x - 1; i <= x; i++)
		{
			if (cMarks.Get(i, j) && cMarks.Get(i + 1, j) && cMarks.Get(i, j + 1) && cMarks.Get(i + 1, j + 1))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that touch at their sides, or at their corners too if iAround is AROUND.
//
//////////////////////////////////////////////////////////////////////////
CListOf<CPoints> FindPatches(const CMarks& cMarks, int32 iAround)
{
	CListOf<CPoints>	cPatches;
	CPoints				cPatch;
	CMarks				cLeft;
	SPoint				sNext;
	size				ui;
	int32				x;
	int32				y;
	int32				i;

	cLeft = cMarks;
	for (y = 0; y < cMarks.GetHeight(); y++)
	{
		for (x = 0; x < cMarks.GetWidth(); x++)
		{
			if (!cLeft.Get(x, y))
			{
				continue;
			}
			cPatch.Empty();
			cPatch.Add({x, y});
			cLeft.Set(x, y, false);
			for (ui = 0; ui < cPatch.Num(); ui++)
			{
				for (i = 0; i < iAround; i++)
				{
					sNext = cPatch[ui] + gasAround[i];
					if (cLeft.IsInside(sNext.x, sNext.y) && cLeft.Get(sNext.x, sNext.y))
					{
						cLeft.Set(sNext.x, sNext.y, false);
						cPatch.Add(sNext);
					}
				}
			}
			cPatches.Add(cPatch);
		}
	}
	return cPatches;
}


//////////////////////////////////////////////////////////////////////////
//
// How light the marked places are with their neighbours' light mixed in, as far as they're marked too.
//
//////////////////////////////////////////////////////////////////////////
CLights Blur(const CLights& cLights, const CMarks& cMarks, float64 fSpread)
{
	CLights	cBlurred;
	float64	fShare;
	float64	fShares;
	float64	fSum;
	int32	iFar;
	int32	x;
	int32	y;
	int32	i;
	int32	j;

	cBlurred.Init(cLights.GetWidth(), cLights.GetHeight(), 0, 0);
	iFar = (int32)(3 * fSpread) + 1;
	for (y = 0; y < cLights.GetHeight(); y++)
	{
		for (x = 0; x < cLights.GetWidth(); x++)
		{
			if (!cMarks.Get(x, y))
			{
				continue;
			}
			fSum = 0;
			fShares = 0;
			for (j = -iFar; j <= iFar; j++)
			{
				for (i = -iFar; i <= iFar; i++)
				{
					if (cMarks.Get(x + i, y + j))
					{
						fShare = exp(-(i * i + j * j) / (2 * fSpread * fSpread));
						fSum += fShare * cLights.Get(x + i, y + j);
						fShares += fShare;
					}
				}
			}
			cBlurred.Set(x, y, fSum / fShares);
		}
	}
	return cBlurred;
}


//////////////////////////////////////////////////////////////////////////
//
// The tone that there's most of.  Of two there's as much of it's the lighter one or the darker.  -1 if there's none of any.
//
//////////////////////////////////////////////////////////////////////////
int32 FindMost(const int32* aiNums, bool bLighter)
{
	int32	iMost;
	int32	i;

	iMost = -1;
	for (i = 0; i < TREE_TONES; i++)
	{
		if ((aiNums[i] > 0) && ((iMost < 0) || (aiNums[i] > aiNums[iMost]) || (bLighter && (aiNums[i] == aiNums[iMost]))))
		{
			iMost = i;
		}
	}
	return iMost;
}

