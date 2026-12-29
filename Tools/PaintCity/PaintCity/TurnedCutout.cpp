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
#include <stdio.h>
#include "TurnedCutout.h"
#include "PaintedFigure.h"
#include "PersonCutout.h"
#include "PersonModel.h"


#define NECK_ROWS	3		//How far under their head's joint their back begins.


const STurnedWay	gasTurnedWays[GUIDE_CELLS] = {{3, false, 0}, {9, true, 0}, {4, false, 30}, {2, false, -30}, {8, true, -30}, {10, true, 30}};
const uint8			gauiTurnedCells[TURNED_FACES] = {3, 2, 4, 5};


//////////////////////////////////////////////////////////////////////////
//
// The figure with its hands in its lap, as an arm that hung down would hide from behind that the legs are theirs, in the colours they were
// painted in.  The two ways that they've been painted sitting already are that with other arms.
//
//////////////////////////////////////////////////////////////////////////
static SFitted FitTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay)
{
	const STurnedWay*	psWay;
	CPersonCutout		cCutout;
	SPersonPoses		sPoses;
	SDrawnPerson		sDrawn;

	psWay = &gasTurnedWays[iWay];
	cCutout.Init(pcPaintings, ePerson, psWay->bBack, &sPoses);
	if ((iWay < FIGURE_SIDES) && !IsOnlyHead(ePerson))
	{
		cCutout.Cut(false);
		return FitCell(cCutout.SwapArms(FP_SittingInLap, FP_Sitting));
	}
	sDrawn = (iWay < FIGURE_SIDES) ? DrawHeaded(ePerson, FP_SittingInLap, 0, psWay->bBack, GetHead(pcPaintings, ePerson, psWay->bBack)) : DrawTurned(ePerson, FP_SittingInLap, psWay->bBack, psWay->fTurn);
	return FitCell(cCutout.PaintLike(sDrawn.cSlots, sDrawn.cPixels));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeTurnedGuide(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	SCells	sSheet;
	char	szName[PAINTING_NAME];
	int32	i;

	for (i = 0; i < GUIDE_CELLS; i++)
	{
		sSheet.ac[i] = FitTurned(pcPaintings, ePerson, i).cPixels;
	}
	snprintf(szName, PAINTING_NAME, "guides/%s turned x", gasPaintedPeople[ePerson].szName);
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const CPixels* FindPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	char	szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "painted/%s turned", gasPaintedPeople[ePerson].szName);
	return pcPaintings->Find(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	return FindPaintedTurned(pcPaintings, ePerson) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows are taken out of their back, or added, evenly, so that their head's as high as the figure's.  Every head goes on every top, and
// nobody bobs as what they're in turns.
//
//////////////////////////////////////////////////////////////////////////
static CPixels LevelHead(const CPixels& cPixels, int32 iMoved, int32 yHead, int32 yHips)
{
	CPixels	cLevel;
	int32	yNeck;
	int32	yFrom;
	int32	y;

	yNeck = yHead + NECK_ROWS;
	for (y = cPixels.GetTop() - iMoved; y <= cPixels.GetLow(); y++)
	{
		yFrom = y;
		if (y < yNeck)
		{
			yFrom = y + iMoved;
		}
		else if (y < yHips)
		{
			yFrom = yNeck + iMoved + (y - yNeck) * (yHips - yNeck - iMoved) / (yHips - yNeck);
		}
		for (const SPixelOf<SPaint>& s : cPixels)
		{
			if (s.y == yFrom)
			{
				cLevel.Set(s.x, y, s.t);
			}
		}
	}
	return cLevel;
}


//////////////////////////////////////////////////////////////////////////
//
// The worker's face was put on after his colours were counted, and without a skin among them it's painted in his helmet's yellow.
//
//////////////////////////////////////////////////////////////////////////
static CPaints GetTurnedPalette(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	CPaints	cPalette;

	cPalette = GetPalette(pcPaintings, ePerson);
	if (ePerson == PN_Worker)
	{
		for (const SPaint& s : GetPaints(GetShades(ePerson, WS_Top, BT_Skin)))
		{
			cPalette.Add(s);
		}
	}
	return cPalette;
}


//////////////////////////////////////////////////////////////////////////
//
// They may have been painted a pixel or two from their guide.
//
//////////////////////////////////////////////////////////////////////////
CPixels GetPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay)
{
	const STurnedWay*	psWay;
	SFitted				sFitted;
	SPersonModel		sModel;
	CPixels				cPixels;
	SPoint				sMoved;

	psWay = &gasTurnedWays[iWay];
	sModel = MakeModel(&gasPaintedPeople[ePerson], FP_SittingInLap, 0, psWay->bBack, psWay->fTurn);
	sFitted = FitTurned(pcPaintings, ePerson, iWay);
	cPixels = SplitCells(*FindPaintedTurned(pcPaintings, ePerson)).ac[iWay].Move(sFitted.iLeft, sFitted.iUp);
	KeepBiggest(&cPixels);
	sMoved = FindMoved(RemoveOutline(cPixels), GetSeen(sModel));
	cPixels = cPixels.Move(-sMoved.x, -sMoved.y);
	cPixels = LevelHead(cPixels, FindPartMoved(cPixels, sModel.ac[CP_Head]).y, GetHeadJoint(ePerson, FP_SittingInLap, 0, psWay->bBack, psWay->fTurn).y, FIGURE_FEET_Y + GetHipsPlace(ePerson, FP_SittingInLap, 0, psWay->bBack, psWay->fTurn).y);
	PaintNearest(&cPixels, ePerson, GetTurnedPalette(pcPaintings, ePerson));
	return cPixels;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels GetTurnedForward(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay, const CPixels& cSitting)
{
	const STurnedWay*	psWay;
	CPersonCutout		cCutout;
	SPersonPoses		sPoses;

	psWay = &gasTurnedWays[iWay];
	cCutout.Init(pcPaintings, ePerson, psWay->bBack, &sPoses);
	return cCutout.PutArmsOver(DrawTurned(ePerson, FP_SittingForward, psWay->bBack, psWay->fTurn), DrawTurned(ePerson, FP_SittingInLap, psWay->bBack, psWay->fTurn), cSitting);
}

