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
#ifndef __PROP_SHEETS_H__
#define __PROP_SHEETS_H__
#include "DrawnModels.h"
#include "PropPaintings.h"


//Where one turn of a prop is on its sheet, and where that picture's upper left is in the prop's view.
struct SSheetTurn
{
	int32	iTurn;
	int32	iLeft;
	int32	iTop;
	int32	iWidth;
	int32	iHeight;
	int32	iViewLeft;
	int32	iViewTop;
};


//A finished sheet, just as CPropPictures::PlanSheet has it in the city: only the turns that differ, or all of them if it's sided.
struct SSheetPlan
{
	int32		iWidth;
	int32		iHeight;
	int32		iTurns;
	SSheetTurn	asTurns[MODEL_TURNS];
};


bool	HasSides(SDrawnModel* psDrawn);																//SDrawnModel's bSided, before anything's painted on its views.
void	PlanPropSheet(SSheetPlan* psDest, SDrawnModel* psDrawn, int32 iPart);

void	OutlineView(CModelView* pcView);															//Darkens its edge, but for what's lit, wires and banks.
void	PaintView(CModelView* pcView, const char* szName, int32 iTurn, CPropPaintings* pcPaintings);	//What it is in the end, its outline too.
void	PaintProp(SDrawnModel* psDrawn, CPropPaintings* pcPaintings, CSheet* pcBlades);			//All its views, or the pictures of a plant. A bank's blades of grass go on pcBlades, if it isn't NULL.

bool	FinishProps(CDrawnModels* pcDrawn, CPropPaintings* pcPaintings);							//Pictures/Props.
bool	DrawPropGuides(CDrawnModels* pcDrawn, const char* szTag, const char* szStrip, int32 iNames, char** aszNames);	//PAINTED_FOLDER.


#endif // __PROP_SHEETS_H__

