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
#ifndef __TREE_SHAPER_H__
#define __TREE_SHAPER_H__
#include "PythonMath.h"
#include "TreeGrids.h"


//Gives the leaves of a painted tree some shape, as it's seen from one side: they're gathered into round clumps, each light above and dark below, with a black line
//where a dark one hangs over a light one.  The thicker branches among the leaves have a black line round them.
class CTreeShaper
{
protected:
	const STreePaint*	mpsPaint;
	int32				miHealth;
	const CTreeSeen*	mpcSeen;
	const CPixels*		mpcMarks;		//Where a leaf's a little lighter or darker than its tone.
	const CLights*		mpcDrawn;		//How light it is in TreeBuilder's drawing.
	CPythonRandom		mcRandom;
	int32				miWidth;
	int32				miHeight;
	CMarks				mcLeaf;
	CPoints				mcLeaves;		//The same, a row at a time.
	CLights				mcLit;			//How light a leaf's painted, from 0 for the darkest tone to 1 for the lightest.
	CLights				mcOff;			//How much lighter than its tone it is.
	CTones				mcClumps;		//Which clump each leaf's in.  A higher one hangs over those before it.
	int32				miNumClumps;
	CLights				mcDown;			//How far down its clump it is, and to the side.
	CTones				mcTones;

public:
	void	Shape(CPixels* pcLeaves, CPixels* pcLines, const CTreeSeen& cSeen, const CPixels& cMarks, const CLights& cDrawn, const STreePaint* psPaint, int32 iHealth, int32 iTurn);

protected:
	void	ReadLeaves(void);
	SPaint	GetTone(int32 x, int32 y, int32 iTone);
	float64	GetToneLight(int32 x, int32 y, int32 iTone);

	void	ShapeClumps(void);
	CPoints	FindMiddles(void);
	void	GatherClumps(const CPoints& cMiddles);
	void	GatherClump(int32 iClump, const SPoint& sMiddle);
	void	SettleClumps(void);
	void	MeasureClumps(void);
	void	LightClumps(void);
	void	AddDrawnLeaves(CLights* pcLights);
	void	SettleTones(void);


	void	SetTones(const CLights& cLights, const float64* afShares);
	void	PaintLeaves(CPixels* pcLeaves);
	void	LineClumps(CPixels* pcLines);
	void	LineBranches(CPixels* pcLines);
};


#endif // __TREE_SHAPER_H__

