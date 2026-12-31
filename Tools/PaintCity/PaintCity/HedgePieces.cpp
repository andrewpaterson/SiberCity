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
#include <stdio.h>
#include <stdlib.h>
#include "HedgePieces.h"
#include "LayerSheets.h"
#include "LeafShadows.h"
#include "PlantPictures.h"
#include "PythonMath.h"


#define HEDGE_RAYS		8
#define HEDGE_ROW		9		//How many plants there are in the row,
#define HEDGE_SHORT		5		//and in a short one that's only measured, at its own scale and rays.
#define SHORT_SCALE		1
#define SHORT_RAYS		2
#define HEDGE_CELLS		8.0		//Fine cells to a game cell.
#define CELL_ACROSS		5.0		//Pixels to a fine cell.
#define CELL_DOWN		2.5
#define CELL_UP			6.0
#define PIECE_ACROSS	40		//From one piece to the next, in pixels.
#define PIECE_DOWN		20
#define PIECE_WIDE		88		//A turn in the file.
#define PIECE_HIGH		120
#define HEDGE_EDGE		.4		//Fine cells between a hedge and the edge that it's along.
#define CUT_BAND		6		//How far from straight the cut goes, in pixels.
#define CUT_JUMP		40		//What it costs a cut to go a pixel aside from one row to the next, as where a hedge stops would be ragged.
#define CUT_ASIDE		3		//And to be a pixel from straight.
#define CUT_CLEAR		700		//How unlike what's painted something clear is, where the most that two colours can be is 765.
#define END_LIP			2		//How many rows further out than its cell a row's end is, to go as far as the cut does.
#define FIT_ROOM		4		//Pixels round a row that's been made smaller.
#define HEDGE_TWIGS		.30


//Where a piece begins in each row of the picture.
struct SHedgeCut
{
	int32			iFirst;		//The first of the rows that it's known of.  Beyond them it's as at the nearest.
	CListOf<int32>	cBegins;

	int32	Begins(int32 y) const { return cBegins[Greater(0, Lesser((int32)cBegins.Num() - 1, y - iFirst))]; }
	int32	Ends(int32 y) const { return Begins(y - PIECE_DOWN) + PIECE_ACROSS; }
};


//One row of the picture as the cut's found, and the least it costs to have come down to each of its places.
struct SCutRow
{
	int32	iFrom;
	int32	aiCosts[CUT_BAND * 2 + 1];
	int32	aiSteps[CUT_BAND * 2 + 1];		//Which place of the row before that's from.

	int32	Get(int32 x) const { return aiCosts[x - iFrom]; }
	bool	Has(int32 x) const { return (x >= iFrom) && (x <= iFrom + CUT_BAND * 2); }
};


struct SHedgeJob
{
	CHedgePieces*	pcPieces;
	int32			iStage;
	bool			bDone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHedgeJob(void* pvJob)
{
	SHedgeJob*	psJob;

	psJob = (SHedgeJob*)pvJob;
	psJob->bDone = psJob->pcPieces->MakeStage(psJob->iStage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetRowName(CChars* pszDest, const char* szWork, const char* szHedge, int32 iStage, int32 iPlants)
{
	pszDest->Init(szWork);
	pszDest->Append("/")->Append(szHedge)->Append(" hedge ")->Append(GetPlantStageName(iStage))->Append(" ")->Append(iPlants);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddRowDrawing(CArrayTemplate<SPlantDrawing>* pasDrawings, const SGrownHedge* psHedge, const char* szBuilder, const char* szWork, int32 iStage, int32 iPlants)
{
	SPlantDrawing*	psDrawing;

	psDrawing = pasDrawings->Add();
	psDrawing->szBuilder = szBuilder;
	psDrawing->szOptions.Init(psHedge->szOptions);
	psDrawing->szOptions.Append(" --stage ")->Append(GetPlantStageName(iStage))->Append(" --trees ")->Append(iPlants);
	GetRowName(&psDrawing->szTo, szWork, psHedge->szName, iStage, iPlants);
	psDrawing->iScale = (iPlants == HEDGE_ROW) ? DRAWN_SCALE : SHORT_SCALE;
	psDrawing->iRays = (iPlants == HEDGE_ROW) ? HEDGE_RAYS : SHORT_RAYS;
	psDrawing->iLayers = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddHedgeDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SGrownHedge* psHedge, const char* szBuilder, const char* szWork)
{
	int32	i;

	for (i = 0; i < PLANT_STAGES; i++)
	{
		AddRowDrawing(pasDrawings, psHedge, szBuilder, szWork, i, HEDGE_ROW);
	}
	AddRowDrawing(pasDrawings, psHedge, szBuilder, szWork, 0, HEDGE_SHORT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHedgePieces::Init(const SGrownHedge* psHedge, const char* szWork)
{
	mpsHedge = psHedge;
	mszWork = szWork;
	mfFactor = 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHedgePieces::LoadRow(CSheet* pcDest, int32 iStage, int32 iPlants)
{
	CChars	szFile;
	bool	bResult;

	GetRowName(&szFile, mszWork, mpsHedge->szName, iStage, iPlants);
	szFile.Append(".png");
	bResult = pcDest->LoadWhole(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHedgePieces::MeasureRow(float64* pfWide, int32 iPlants, int32 iScale)
{
	CSheet	cRow;
	SPoint	sFrom;
	SPoint	sTo;
	bool	bResult;

	if (!LoadRow(&cRow, 0, iPlants))
	{
		return false;
	}
	bResult = FindDrawn(&cRow, 0, &sFrom, &sTo);
	*pfWide = (sTo.x - sFrom.x) / (float64)iScale;
	cRow.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its plants are as far apart in a row of any length.
//
//////////////////////////////////////////////////////////////////////////
bool CHedgePieces::Fit(void)
{
	float64	fLong;
	float64	fShort;

	if (!MeasureRow(&fLong, HEDGE_ROW, DRAWN_SCALE) || !MeasureRow(&fShort, HEDGE_SHORT, SHORT_SCALE) || (fLong <= fShort))
	{
		printf("%s hedge: there's no telling how far apart its plants are\n", mpsHedge->szName);
		return false;
	}
	mfFactor = HEDGE_CELLS / mpsHedge->iPlants / ((fLong - fShort) / (HEDGE_ROW - HEDGE_SHORT) / CELL_ACROSS);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A turn in the game's pixels, from the ground at its middle.  TreeBuilder puts the ground there, in CTreeTracer::FitView.
//
//////////////////////////////////////////////////////////////////////////
void CHedgePieces::Shrink(CPlantPixels* pcRow, CSheet* pcDrawing, int32 iStage, int32 iTurn)
{
	SPlantCut	sCut;
	int32		iWide;
	int32		iHigh;
	int32		iMiddle;

	iWide = pcDrawing->GetWidth() / DRAWN_TURNS / DRAWN_SCALE;
	iHigh = pcDrawing->GetHeight() / DRAWN_SCALE;
	sCut.iTurnWide = iWide;
	sCut.fFootAcross = iWide / 2.0;
	sCut.iFootDown = iHigh - Greater((int32)ceil((iWide / 2.0 - 2) / 2) + 2, 46);
	sCut.fFactor = mfFactor;
	sCut.iUp = 0;
	iMiddle = (int32)(iWide * mfFactor / 2) + FIT_ROOM;
	sCut.sSize.iWide = iMiddle * 2;
	sCut.sSize.iFoot = (int32)(sCut.iFootDown * mfFactor) + FIT_ROOM;
	sCut.sSize.iHigh = sCut.sSize.iFoot + (int32)((iHigh - sCut.iFootDown) * mfFactor) + FIT_ROOM;
	sCut.sSize.iLayers = 1;
	*pcRow = ShrinkPlant(&mpsHedge->sLook, HEDGE_TWIGS, iStage, pcDrawing, iTurn, sCut).Move(-iMiddle, -sCut.sSize.iFoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
static CPixelMap<V> TurnOver(const CPixelMap<V>& cPixels)
{
	CPixelMap<V>	cOver;

	for (const SPixelOf<V>& s : cPixels)
	{
		cOver.Set(-1 - s.x, s.y, s.t);
	}
	return cOver;
}


//////////////////////////////////////////////////////////////////////////
//
// With the dark edge, and the dark lines under its clumps.
//
//////////////////////////////////////////////////////////////////////////
static CPixels ColourRow(const SPlantLook* psLook, int32 iStage, const CPlantPixels& cRow, SPlantShades sShades)
{
	CListOf<int32>	cCrown;
	CPointSet		cLines;
	CPixels			cColoured;
	CPixels			cEdged;
	int32			i;

	for (const CPlantPixels::SPixel& s : cRow)
	{
		if (s.t.eKind != PK_Wood)
		{
			cCrown.Add(s.y - PyFloor(s.x, 2));
		}
	}
	if (cCrown.IsEmpty())
	{
		cCrown.Add(0);
	}
	cCrown.Sort([](int32 i1, int32 i2) { return i1 < i2; });
	sShades.iTop = cCrown[cCrown.Num() / 50];
	sShades.iBottom = cCrown[cCrown.Num() - 1 - cCrown.Num() / 50] + 1;

	cLines = FindUndersides(cRow);
	cColoured = ColourPlant(psLook, iStage, HangOver(cRow, cLines, sShades), sShades, true);
	cEdged = cColoured;
	for (const CPixels::SPixel& s : cColoured)
	{
		for (i = 0; i < NEIGHBOURS; i++)
		{
			if (!cColoured.Has(s.At() + gasRightFirst[i]))
			{
				cEdged.Set(s.At() + gasRightFirst[i], PLANT_INK);
			}
		}
	}
	for (const SPoint& s : cLines)
	{
		cEdged.Set(s, PLANT_INK);
	}
	return cEdged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetUnlike(const SPaint* psOne, const SPaint* psOther)
{
	if ((psOne == NULL) || (psOther == NULL))
	{
		return (psOne == psOther) ? 0 : CUT_CLEAR;
	}
	return Off(*psOne, *psOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddCutRow(CListOf<SCutRow>* pcRows, const CPixels& cRow, int32 y, int32 iStraight)
{
	SCutRow			sCut;
	const SCutRow*	psBefore;
	int32			iLeast;
	int32			iCost;
	int32			i;
	int32			j;
	int32			x;

	psBefore = pcRows->IsEmpty() ? NULL : &pcRows->Tail();
	sCut.iFrom = iStraight - CUT_BAND;
	for (i = 0; i <= CUT_BAND * 2; i++)
	{
		x = sCut.iFrom + i;
		iLeast = 0x7fffffff;
		sCut.aiSteps[i] = x;
		for (j = -CUT_BAND * 2; (j <= CUT_BAND * 2) && (psBefore != NULL); j++)
		{
			if (psBefore->Has(x + j))
			{
				iCost = psBefore->Get(x + j) + CUT_JUMP * Greater(0, abs(j) - 1);
				if (iCost < iLeast)
				{
					iLeast = iCost;
					sCut.aiSteps[i] = x + j;
				}
			}
		}
		sCut.aiCosts[i] = ((iLeast == 0x7fffffff) ? 0 : iLeast) + CUT_ASIDE * abs(x - iStraight) +
			GetUnlike(cRow.Get(x - 1, y), cRow.Get(x - 1 + PIECE_ACROSS, y + PIECE_DOWN)) + GetUnlike(cRow.Get(x, y), cRow.Get(x + PIECE_ACROSS, y + PIECE_DOWN));
	}
	pcRows->Add(sCut);
}


//////////////////////////////////////////////////////////////////////////
//
// Up the hedge's side and back over its top, wherever the leaves there are most like those a piece further on.  fHalf is half of how wide it is and fHigh how
// high, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
static SHedgeCut FindCut(const CPixels& cRow, float64 fHalf, float64 fHigh)
{
	CListOf<SCutRow>	cRows;
	SHedgeCut			sCut;
	SCutRow*			psRow;
	float64				fOver;
	int32				iFront;
	int32				iLast;
	int32				x;
	int32				y;
	int32				i;

	sCut.iFirst = cRow.GetTop() - PIECE_DOWN;
	iLast = cRow.GetLow() + PIECE_DOWN;
	iFront = PyRound((-HEDGE_CELLS / 2 - fHalf) * CELL_ACROSS);
	for (y = sCut.iFirst; y <= iLast; y++)
	{
		fOver = (fHalf - HEDGE_CELLS / 2) * CELL_DOWN - y - fHigh * CELL_UP * .8;
		AddCutRow(&cRows, cRow, y, iFront + PyRound(PyLesser(PyGreater(0, fOver * 2), fHalf * 2 * CELL_ACROSS + CUT_BAND * 2)));
		sCut.cBegins.Add(0);
	}
	psRow = &cRows.Tail();
	x = psRow->iFrom;
	for (i = 1; i <= CUT_BAND * 2; i++)
	{
		x = (psRow->aiCosts[i] < psRow->Get(x)) ? psRow->iFrom + i : x;
	}
	for (y = iLast; y >= sCut.iFirst; y--)
	{
		sCut.cBegins[y - sCut.iFirst] = x;
		psRow = &cRows[y - sCut.iFirst];
		x = psRow->aiSteps[x - psRow->iFrom];
	}
	return sCut;
}


//////////////////////////////////////////////////////////////////////////
//
// Its end's rounder than what's beside it, so there'd be slits between them.
//
//////////////////////////////////////////////////////////////////////////
static void FillSlits(CPixels* pcPiece, const SHedgeCut& sCut)
{
	CPixels	cFilled;
	bool	bSlit;
	int32	i;
	int32	y;

	cFilled = *pcPiece;
	for (const CPixels::SPixel& s : *pcPiece)
	{
		if (s.x >= sCut.Ends(s.y) - 2)
		{
			bSlit = false;
			for (i = 1; (i <= CUT_BAND) && !bSlit; i++)
			{
				bSlit = pcPiece->Has(s.x, s.y - i);
			}
			for (y = s.y - i + 2; bSlit && (y < s.y); y++)
			{
				cFilled.Set(s.x, y, s.t);
			}
		}
	}
	*pcPiece = cFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle game cell of a row.  Beyond it is how the row ends, which the next piece hides if there is one.  fEnd is how far the row goes from its middle.
//
//////////////////////////////////////////////////////////////////////////
static CPixels CutPiece(const CPixels& cRow, float64 fHalf, float64 fHigh, float64 fEnd)
{
	SHedgeCut	sCut;
	CPixels		cPiece;
	int32		iAlong;

	sCut = FindCut(cRow, fHalf, fHigh);
	iAlong = PyRound((HEDGE_CELLS / 2 - fEnd) * CELL_DOWN) + END_LIP;
	for (const CPixels::SPixel& s : cRow)
	{
		if (s.x + iAlong * 2 >= sCut.Ends(s.y + iAlong))
		{
			cPiece.Set(s.x + iAlong * 2, s.y + iAlong, s.t);
		}
	}
	for (const CPixels::SPixel& s : cRow)
	{
		if ((s.x >= sCut.Begins(s.y)) && (s.x < sCut.Ends(s.y)))
		{
			cPiece.Set(s.x, s.y, s.t);
		}
	}
	FillSlits(&cPiece, sCut);
	return cPiece;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its pixels there was no room for.  psSize becomes how wide and high the hedge is, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
int32 CHedgePieces::PutPiece(CSheet* pcDest, const CPixels& cRow, int32 iTurn, SFloat64Vec2* psSize)
{
	CPixels	cPiece;
	float64	fLowest;
	float64	fHighest;
	float64	fHalf;
	float64	fAside;
	bool	bOver;
	int32	iOutside;
	int32	x;
	int32	y;

	bOver = (iTurn % 2) != 0;
	fLowest = -1e9;
	fHighest = 1e9;
	for (const CPixels::SPixel& s : cRow)
	{
		fLowest = PyGreater(fLowest, s.y - s.x / 2.0);
		fHighest = PyLesser(fHighest, s.y - s.x / 2.0);
	}
	fHalf = fLowest / CELL_DOWN / 2;
	psSize->x = fHalf * 2;
	psSize->y = -(fHighest + fHalf * 2 * CELL_DOWN) / CELL_UP;
	cPiece = CutPiece(cRow, fHalf, psSize->y, cRow.GetRight() / CELL_ACROSS - fHalf);
	if (bOver)
	{
		cPiece = TurnOver(cPiece);
	}

	//Which side of the cell it's along, nearer us or farther.
	fAside = (HEDGE_CELLS / 2 - HEDGE_EDGE - fHalf) * (((iTurn == 0) || (iTurn == 3)) ? -1 : 1);
	iOutside = 0;
	for (const CPixels::SPixel& s : cPiece)
	{
		x = s.x + PyRound((bOver ? fAside : -fAside) * CELL_ACROSS) + PIECE_WIDE / 2;
		y = s.y + PyRound(fAside * CELL_DOWN) + HEDGE_MIDDLE;
		if ((x >= 0) && (x < PIECE_WIDE) && (y >= 0) && (y < PIECE_HIGH))
		{
			pcDest->SetPaint(iTurn * PIECE_WIDE + x, y, s.t);
		}
		else
		{
			iOutside++;
		}
	}
	return iOutside;
}


//////////////////////////////////////////////////////////////////////////
//
// From a thread of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CHedgePieces::MakeStage(int32 iStage)
{
	CPlantPixels	acRows[DRAWN_TURNS];
	SPlantShades	sShades;
	SFloat64Vec2	sSize;
	CSheet			cDrawing;
	CSheet			cPieces;
	CChars			szFile;
	bool			bResult;
	int32			iOutside;
	int32			i;

	if (!LoadRow(&cDrawing, iStage, HEDGE_ROW))
	{
		return false;
	}
	for (i = 0; i < DRAWN_TURNS; i++)
	{
		Shrink(&acRows[i], &cDrawing, iStage, i);
	}
	cDrawing.Kill();
	sShades = GetPlantShades(acRows);

	cPieces.Init(PIECE_WIDE * DRAWN_TURNS, PIECE_HIGH);
	cPieces.Fill(COLOUR_CLEAR);
	iOutside = 0;
	for (i = 0; i < DRAWN_TURNS; i++)
	{
		if (acRows[i].IsEmpty())
		{
			printf("%s hedge %s: there's nothing in one of its turns\n", mpsHedge->szName, GetPlantStageName(iStage));
			cPieces.Kill();
			return false;
		}
		iOutside += PutPiece(&cPieces, ColourRow(&mpsHedge->sLook, iStage, ((i % 2) != 0) ? TurnOver(acRows[i]) : acRows[i], sShades), i, &sSize);
	}
	szFile.Init(PLANTS_FOLDER);
	szFile.Append(mpsHedge->szName)->Append(" hedge ")->Append(GetPlantStageName(iStage))->Append(".png");
	bResult = cPieces.SaveChanged(szFile.Text());
	szFile.Kill();
	cPieces.Kill();
	printf("%s hedge %s: %.1f fine cells wide and %.1f high, with no room for %d of its pixels\n", mpsHedge->szName, GetPlantStageName(iStage), sSize.x, sSize.y, (int)iOutside);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHedgePieces::Make(void)
{
	SHedgeJob	asJobs[PLANT_STAGES];
	bool		bResult;
	int32		i;

	if (!Fit())
	{
		return false;
	}
	for (i = 0; i < PLANT_STAGES; i++)
	{
		asJobs[i] = {this, i, false};
	}
	RunPictureJobs(MakeHedgeJob, asJobs, sizeof(SHedgeJob), PLANT_STAGES);
	bResult = true;
	for (i = 0; i < PLANT_STAGES; i++)
	{
		bResult = bResult && asJobs[i].bDone;
	}
	return bResult;
}

