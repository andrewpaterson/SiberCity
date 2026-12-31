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
#ifndef __HEDGE_PIECES_H__
#define __HEDGE_PIECES_H__
#include "BaseLib/Float64Vec2.h"
#include "PlantDrawings.h"
#include "PlantPixels.h"


//Makes a hedge's pictures from TreeBuilder's drawing of a long row of its plants: a piece one game cell long, so that pieces next to each other are one hedge.
//Its four turns are side by side in "<hedge> hedge <stage>.png", with the plants' pictures.
//
//All hedges go to the right and down in the picture here.  Those that go to the left are turned over first, and back at the end.
class CHedgePieces
{
protected:
	const SGrownHedge*	mpsHedge;
	const char*			mszWork;
	float64				mfFactor;	//How much smaller the row's made, for its plants to be a whole number to a game cell.

public:
	void	Init(const SGrownHedge* psHedge, const char* szWork);

	bool	Make(void);				//False if it couldn't be, and it says why.
	bool	MakeStage(int32 iStage);

protected:
	bool	LoadRow(CSheet* pcDest, int32 iStage, int32 iPlants);
	bool	MeasureRow(float64* pfWide, int32 iPlants, int32 iScale);
	bool	Fit(void);
	void	Shrink(CPlantPixels* pcRow, CSheet* pcDrawing, int32 iStage, int32 iTurn);
	int32	PutPiece(CSheet* pcDest, const CPixels& cRow, int32 iTurn, SFloat64Vec2* psSize);
};


void	AddHedgeDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SGrownHedge* psHedge, const char* szBuilder, const char* szWork);


#endif // __HEDGE_PIECES_H__

