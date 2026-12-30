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
#ifndef __PANE_PAINTER_H__
#define __PANE_PAINTER_H__
#include "ColourPicture.h"
#include "WindowGlass.h"


//A pane at the most in each of as many columns and rows.
#define PANE_COLUMNS	4
#define PANE_ROWS		8
#define PANE_KINDS		64		//Of each window, as different places have different panes cracked, patched or replaced, and different adverts.


//Some of a storey, as an SGlassBox is.
struct SPaneBox
{
	int32	iLeft;
	int32	iTop;
	int32	iRight;
	int32	iEnd;
};


//The panes that a big window's divided into, with a bar between each two.
struct SPaneLayout
{
	int32	iColumns;
	int32	iRows;
	int32	aiColumns[PANE_COLUMNS + 1];		//Where each begins, and one past where the next would.
	int32	aiRows[PANE_ROWS + 1];
	int32	iCrossBar;							//How thick the bars across are.  Those that are upright are a pixel.
	int32	iCracked;							//Of 1000 panes, and the others too.
	int32	iPatched;
	int32	iReplaced;
};


//Paints a big window's panes over its glass: the bars between them, wire in the glass of works, and here and there one that's cracked, patched
//or not the glass that the others are.  The same number has the same ones.
class CPanePainter
{
protected:
	ARGB32*		mpasDest;		//A storey, GLASS_WIDTH by GLASS_HEIGHT.
	uint32		muiChance;

public:
	void		Paint(ARGB32* pasDest, EGlazing eGlazing, uint32 uiKind);

protected:
	int32		GetPick(int32 iMost);
	void		SetPixel(const SPaneBox* psBox, int32 x, int32 y, ARGB32 sColour);
	void		Fill(const SPaneBox* psBox, ARGB32 sColour);
	void		PaintBars(const SPaneLayout* psLayout);
	void		PaintWire(const SPaneBox* psPane);
	void		PaintCrack(const SPaneBox* psPane, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	void		PaintCracks(const SPaneBox* psPane);
	void		PaintPatch(const SPaneBox* psPane);
	void		PaintReplaced(const SPaneBox* psPane);
};


const SPaneLayout*	GetPaneLayout(EGlazing eGlazing);
bool				GetTiltingPane(SPaneBox* psDest, EGlazing eGlazing, uint32 uiKind);


#endif // __PANE_PAINTER_H__

