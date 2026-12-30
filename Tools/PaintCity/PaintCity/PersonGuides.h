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
#ifndef __PERSON_GUIDES_H__
#define __PERSON_GUIDES_H__
#include "PaintedFigure.h"
#include "PaintingFiles.h"


#define GUIDE_CELLS		6			//On a sheet of 128 by 128, three across.  The first is how they were painted standing.
#define CELL_WIDE		42			//And the last of a row is 2 wider.
#define CELL_HIGH		64
#define CELLS_ACROSS	3


//One of a sheet's cells as it was best painted.
struct SBestCell
{
	bool	bPainted;		//Whether it's been painted at all.
	float64	fScore;
	float64	fOutline;		//How much of its outline's the guide's: 1 is all.
	float64	fHead;			//How much its head has changed: 0 is not at all.
	float64	fHue;			//And the hues of its clothes.
	CPixels	cPixels;
};


struct SBestCells
{
	SBestCell	as[GUIDE_CELLS];
};


//The cells of a sheet, each from its own corner.
struct SCells
{
	CPixels	ac[GUIDE_CELLS];
};


//Where one of the four poses of a fall is on its sheet, under how they were painted standing and beside it.
struct SFallCell
{
	int32	x;
	int32	y;
	int32	iWide;
};


//A pose in the middle of a cell, and how far it was moved to be there.
struct SFitted
{
	CPixels	cPixels;
	int32	iLeft;
	int32	iUp;
};


CPixels			GetStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack);		//As they were painted standing.
CPaints			GetPalette(const CPaintings* pcPaintings, EPaintedPerson ePerson);					//The colours they were painted in, the most used first.
CPixels			GetHead(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack);			//The painted head, from its joint, and a pixel round it, down to the chin.
SDrawnPerson	DrawHeaded(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, const CPixels& cHead);		//The figure in a pose, with the painted head on it.  What each pixel's of is by the figure's own.
SDrawnPerson	PutHeadOn(SDrawnPerson sDrawn, EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn, const CPixels& cHead);		//In place of the figure's own.
bool			IsHandAtHead(EFigurePose ePose);													//Whether a hand's in front of it, or an arm.
SFallCell		GetFallCell(EFigurePose ePose);														//Or for standing.
SCells			SplitCells(const CPixels& cSheet);
SFitted			FitCell(const CPixels& cPixels);
SBestCell		ScoreCell(const CPixels& cGuide, const CPixels& cPainted);							//How well what was painted keeps to its guide.
SBestCells		FindBest(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, int32 iSheet);	//Of every take there is of a sheet.


#endif // __PERSON_GUIDES_H__

