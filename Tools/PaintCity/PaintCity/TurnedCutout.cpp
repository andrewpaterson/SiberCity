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
#include <string.h>
#include "TurnedCutout.h"
#include "PaintedFigure.h"
#include "PartCutter.h"
#include "PersonCutout.h"
#include "PersonModel.h"
#include "PeopleSheets.h"


#define NECK_ROWS	3		//How far under their head's joint their back begins.
#define SIDE_TURN	.55		//How much of their turn whoever's painted nearly from the side is drawn with in a guide.
#define FACE_SKIN	60		//How different from their skin what's painted of a face can be.
#define START_LEFT	((PAIR_WIDE - CELL_WIDE) / 2)		//Of a cell, in the picture that they're animated from.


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
// The skin of it, down to yLow.  The shadow under a jaw can be nearer to a jacket's orange than to any other colour of theirs.
//
//////////////////////////////////////////////////////////////////////////
static CPixels GetFacePixels(EPaintedPerson ePerson, const CPixels& cPixels, int32 yLow)
{
	CPaints	cSkins;
	CPixels	cFace;

	cSkins = GetPaints(GetShades(ePerson, WS_Top, BT_Skin));
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((s.y <= yLow) && (Least(s.t, cSkins) < FACE_SKIN))
		{
			cFace.Set(s.At(), s.t);
		}
	}
	PaintNearest(&cFace, ePerson, cSkins);
	return cFace;
}


//////////////////////////////////////////////////////////////////////////
//
// They may have been painted a pixel or two from their guide.
//
//////////////////////////////////////////////////////////////////////////
static CPixels PlacePainted(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, int32 iFrame, const CPixels& cCell, const SFitted& sFitted)
{
	const STurnedWay*	psWay;
	SPersonModel		sModel;
	CPixels				cPixels;
	CPixels				cFace;
	SPoint				sMoved;

	psWay = &gasTurnedWays[iWay];
	sModel = MakeModel(&gasPaintedPeople[ePerson], ePose, iFrame, psWay->bBack, psWay->fTurn);
	cPixels = cCell.Move(sFitted.iLeft, sFitted.iUp);
	KeepBiggest(&cPixels);
	sMoved = FindMoved(RemoveOutline(cPixels), GetSeen(sModel));
	cPixels = cPixels.Move(-sMoved.x, -sMoved.y);
	cPixels = LevelHead(cPixels, FindPartMoved(cPixels, sModel.ac[CP_Head]).y, GetHeadJoint(ePerson, ePose, iFrame, psWay->bBack, psWay->fTurn).y, FIGURE_FEET_Y + GetHipsPlace(ePerson, ePose, iFrame, psWay->bBack, psWay->fTurn).y);
	if ((ePose == FP_Walking) || (ePose == FP_Running))
	{
		cFace = GetFacePixels(ePerson, cPixels, GetHeadJoint(ePerson, ePose, iFrame, psWay->bBack, psWay->fTurn).y + FACE_LOW);
	}
	PaintNearest(&cPixels, ePerson, GetTurnedPalette(pcPaintings, ePerson));
	cPixels.SetAll(cFace);
	return cPixels;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels GetPaintedTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay)
{
	return PlacePainted(pcPaintings, ePerson, iWay, FP_SittingInLap, 0, SplitCells(*FindPaintedTurned(pcPaintings, ePerson)).ac[iWay], FitTurned(pcPaintings, ePerson, iWay));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels SwapTurnedArms(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, EFigurePose eBase, const CPixels& cBase)
{
	const STurnedWay*	psWay;
	CPersonCutout		cCutout;
	SPersonPoses		sPoses;

	psWay = &gasTurnedWays[iWay];
	cCutout.Init(pcPaintings, ePerson, psWay->bBack, &sPoses);
	return cCutout.PutArmsOver(DrawTurned(ePerson, ePose, psWay->bBack, psWay->fTurn), DrawTurned(ePerson, eBase, psWay->bBack, psWay->fTurn), cBase);
}


//////////////////////////////////////////////////////////////////////////
//
// The head they were painted with sitting, from its joint.
//
//////////////////////////////////////////////////////////////////////////
static CPixels GetTurnedHead(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay)
{
	const STurnedWay*	psWay;
	CPartCutter			cCutter;
	SCutPerson			sCut;
	CPixels				cHead;

	psWay = &gasTurnedWays[iWay];
	cCutter.Init(pcPaintings, ePerson, psWay->bBack, psWay->fTurn);
	cCutter.CutTurned(&sCut, GetPaintedTurned(pcPaintings, ePerson, iWay), FP_SittingInLap);
	for (const SPixelOf<SNearPaint>& s : sCut.as[CP_Head].cPixels)
	{
		cHead.Set(s.At() - sCut.sHead, s.t.sPaint);
	}
	return cHead;
}


//////////////////////////////////////////////////////////////////////////
//
// The figure in the colours that they were painted in, with their own head on.  At bGuide those from the side are turned less, so that some of
// their chest or of their back's seen: turned all the way they were painted square on from the side, and the two looked the same.
//
//////////////////////////////////////////////////////////////////////////
static SFitted FitTurnedStep(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, int32 iFrame, bool bGuide)
{
	const STurnedWay*	psWay;
	CPersonCutout		cCutout;
	SPersonPoses		sPoses;
	SDrawnPerson		sDrawn;
	float64				fTurn;

	psWay = &gasTurnedWays[iWay];
	cCutout.Init(pcPaintings, ePerson, psWay->bBack, &sPoses);
	fTurn = psWay->fTurn * ((bGuide && ((iWay == gauiTurnedCells[0]) || (iWay == gauiTurnedCells[2]))) ? SIDE_TURN : 1);
	sDrawn = DrawTurned(ePerson, ePose, psWay->bBack, fTurn, iFrame);
	sDrawn.cPixels = cCutout.PaintLike(sDrawn.cSlots, sDrawn.cPixels);
	return FitCell(PutHeadOn(sDrawn, ePerson, ePose, iFrame, psWay->bBack, fTurn, GetTurnedHead(pcPaintings, ePerson, iWay)).cPixels);
}


//////////////////////////////////////////////////////////////////////////
//
// How they were painted standing from in front and from behind, and then the ways between.
//
//////////////////////////////////////////////////////////////////////////
bool MakeTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	SCells	sSheet;
	char	szName[PAINTING_NAME];
	int32	i;

	for (i = 0; i < GUIDE_CELLS; i++)
	{
		sSheet.ac[i] = ((i < FIGURE_SIDES) ? FitCell(GetStanding(pcPaintings, ePerson, i != 0)) : FitTurnedStep(pcPaintings, ePerson, i, FP_Standing, 0, true)).cPixels;
	}
	snprintf(szName, PAINTING_NAME, "guides/%s standing turned x", gasPaintedPeople[ePerson].szName);
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const CPixels* FindTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	char	szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "painted/%s standing turned", gasPaintedPeople[ePerson].szName);
	return pcPaintings->Find(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const char* GetGaitName(EFigurePose ePose)
{
	return (ePose == FP_Walking) ? "walk" : "run";
}


//////////////////////////////////////////////////////////////////////////
//
// How they were painted standing from in front and from behind, and then the first step of each of the ways between.
//
//////////////////////////////////////////////////////////////////////////
static bool MakeTurnedFirst(const CPaintings* pcPaintings, EPaintedPerson ePerson, EFigurePose ePose)
{
	const CPixels*	pcStanding;
	SCells			sSheet;
	char			szName[PAINTING_NAME];
	int32			i;

	pcStanding = FindTurnedStanding(pcPaintings, ePerson);
	if (pcStanding == NULL)
	{
		return false;
	}
	sSheet = SplitCells(*pcStanding);
	for (i = FIGURE_SIDES; i < GUIDE_CELLS; i++)
	{
		sSheet.ac[i] = FitTurnedStep(pcPaintings, ePerson, i, ePose, 0, true).cPixels;
	}
	snprintf(szName, PAINTING_NAME, "guides/%s %s turned x", gasPaintedPeople[ePerson].szName, GetGaitName(ePose));
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeTurnedSteps(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	return MakeTurnedFirst(pcPaintings, ePerson, FP_Walking) && MakeTurnedFirst(pcPaintings, ePerson, FP_Running);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetTurnedName(char* szDest, EPaintedPerson ePerson, int32 iFace, EFigurePose ePose)
{
	snprintf(szDest, PAINTING_NAME, "walks/%s %s turned %d", gasPaintedPeople[ePerson].szName, gasPosePairs[ePose].szName, (int)iFace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeTurnedStarts(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	static const EFigurePose	aePoses[] = {FP_Walking, FP_Running};
	const CPixels*				pcPainted;
	SCells						sSheet;
	char						szName[PAINTING_NAME];
	int32						iFace;

	for (EFigurePose ePose : aePoses)
	{
		snprintf(szName, PAINTING_NAME, "painted/%s %s turned", gasPaintedPeople[ePerson].szName, GetGaitName(ePose));
		pcPainted = pcPaintings->Find(szName);
		if (pcPainted == NULL)
		{
			return false;
		}
		sSheet = SplitCells(*pcPainted);
		for (iFace = 0; iFace < TURNED_FACES; iFace++)
		{
			GetTurnedName(szName, ePerson, iFace, ePose);
			strcat(szName, " x");
			if (!SavePage(sSheet.ac[gauiTurnedCells[iFace]].Move(START_LEFT, 0), PAIR_WIDE, PAIR_WIDE, szName))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	return FindTurnedStanding(pcPaintings, ePerson) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels GetTurnedStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace)
{
	int32	iWay;

	iWay = gauiTurnedCells[iFace];
	return PlacePainted(pcPaintings, ePerson, iWay, FP_Standing, 0, SplitCells(*FindTurnedStanding(pcPaintings, ePerson)).ac[iWay], FitTurnedStep(pcPaintings, ePerson, iWay, FP_Standing, 0, false));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsTurnedGait(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace, EFigurePose ePose)
{
	char	szName[PAINTING_NAME];

	GetTurnedName(szName, ePerson, iFace, ePose);
	strcat(szName, " frame1");
	return pcPaintings->Find(szName) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// They were animated from their first step, so they're all where that was.
//
//////////////////////////////////////////////////////////////////////////
CPixels GetTurnedStep(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iFace, EFigurePose ePose, int32 iStep)
{
	char	szName[PAINTING_NAME];
	CPixels	cPixels;
	int32	iWay;

	iWay = gauiTurnedCells[iFace];
	GetTurnedName(szName, ePerson, iFace, ePose);
	snprintf(&szName[strlen(szName)], PAINTING_NAME - strlen(szName), " frame%d", (int)iStep);
	cPixels = pcPaintings->Get(szName);
	return PlacePainted(pcPaintings, ePerson, iWay, ePose, iStep - 1, cPixels.Move(-START_LEFT, 0), FitTurnedStep(pcPaintings, ePerson, iWay, ePose, 0, false));
}

