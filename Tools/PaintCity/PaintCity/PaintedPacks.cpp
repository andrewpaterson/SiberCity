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
#include <string.h>
#include "PaintedPacks.h"
#include "PeopleGuides.h"
#include "PeopleSheets.h"
#include "PersonModel.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define ALL_GOOD		0x3f
#define ROLL_LIFT		6			//How much nearer than the model's they are: painted clothes are thicker.
#define BLANKET_LIFT	12
#define LAID_LEFT		11			//How far a view of somebody lying is moved in its half of a sheet.
#define LAID_UP			14
#define PACK_POSES		3
#define FALL_POSES		(FP_Fallen - FP_FallingHit + 1)
#define FOLD_ROUNDS		3


const SPaintedPack	gasPaintedPacks[PAINTED_PACKS] =
{
	{"radio woman",		"radio pack",		PN_Workwoman,	{74, 82, 88},	AC_Cyan,	0x3b},
	{"radio child",		"radio pack",		PN_Homechild,	{74, 82, 88},	AC_Orange,	0x03},
	{"box woman",		"courier's box",	PN_Homewoman,	{120, 52, 34},	AC_Orange,	ALL_GOOD},
	{"box child",		"courier's box",	PN_Homechild,	{150, 96, 34},	AC_Cyan,	0x03},
	{"roll man",		"tool roll",		PN_Mechanic,	{96, 72, 44},	AC_Amber,	0},
	{"roll child",		"tool roll",		PN_Homechild,	{96, 72, 44},	AC_Amber,	0},
	{"blanket man",		"blanket",			PN_Homeman,		{62, 84, 92},	AC_Cyan,	0},
	{"blanket woman",	"blanket",			PN_Homewoman,	{96, 58, 66},	AC_Amber,	0},
	{"blanket child",	"blanket",			PN_Homechild,	{82, 96, 64},	AC_Orange,	0},
};
static const SPackView	gasPackViews[PACK_VIEWS] = {{FP_Standing, 0, false}, {FP_Standing, 0, true}, {FP_Running, 1, false}, {FP_Running, 1, true}, {FP_CrouchingForward, 0, false}, {FP_CrouchingForward, 0, true}};
static const SPackView	gasLaidViews[LAID_VIEWS] = {{FP_Lying, 0, false}, {FP_Lying, 0, true}};


//A pixel of someone, and how near it is.
struct SWornPaint
{
	SPaint	sPaint;
	int32	iNear;
	bool	bPack;
	SPoint	sPack;
};


//A row of a pack: where each of its pixels is, from the left.
struct SPackRow
{
	int32			y;
	CListOf<int32>	cxs;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SPaintedPack::Is(const char* szGarment) const
{
	return strcmp(szPack, szGarment) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumPackViews(const SPaintedPack* psPack)
{
	return psPack->Is("blanket") ? LAID_VIEWS : PACK_VIEWS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SPackView* GetPackView(const SPaintedPack* psPack, int32 iView)
{
	return psPack->Is("blanket") ? &gasLaidViews[iView] : &gasPackViews[iView];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose GetLegsPose(EFigurePose ePose)
{
	if (((FP_Walking <= ePose) && (ePose <= FP_DawdlingInPockets)) || (ePose == FP_WalkingBowed) || (ePose == FP_WalkingGunLow))
	{
		return FP_Walking;
	}
	return (ePose == FP_RunningForward) ? FP_Running : ePose;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackPainter::Init(const CPaintings* pcPaintings, const SPaintedPack* psPack, SGamePerson (*aasGame)[FIGURE_SIDES])
{
	int32	i;

	mpcPaintings = pcPaintings;
	mpsPack = psPack;
	msWearer = gasPaintedPeople[psPack->eWearer];
	msWearer.szPack = psPack->szPack;
	msWearer.sPack = psPack->sCloth;
	msWearer.eAccent = psPack->eAccent;
	for (i = 0; i < FIGURE_SIDES; i++)
	{
		mapsWearer[i] = &aasGame[psPack->eWearer][i];
		mapsRoller[i] = &aasGame[PN_Workwoman][i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CPackPainter::MakeModel(const SPackView* psView) const
{
	SPaintedPose	sPose;
	SGameJoints		sHips;
	CGamePixels		cModel;
	int32			iFrame;
	int32			iLift;

	iFrame = Greater(0, psView->iStep - 1);
	PosePainted(&sPose, &msWearer, psView->ePose, iFrame);
	sHips = GetPlace(sPose.sLegs.sHips, psView->bBack);
	iLift = mpsPack->Is("tool roll") ? ROLL_LIFT : (mpsPack->Is("blanket") ? BLANKET_LIFT : 0);
	for (const SPixelOf<SNearPaint>& s : MakeModelSlot(&msWearer, WS_Pack, psView->ePose, iFrame, psView->bBack))
	{
		cModel.Set(s.x - FIGURE_FEET_X - sHips.sHips.x, s.y - FIGURE_FEET_Y - sHips.sHips.y, {s.t.sPaint, PW_Own, GetGameNear(s.t.fNear, s.y) - sHips.iHips + iLift});
	}
	return cModel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPackPainter::GetHips(const SPackView* psView) const
{
	return mapsWearer[psView->bBack ? 1 : 0]->Get(psView->ePose, psView->iStep)->sJoints.sHips;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void WearPart(CPixelMap<SWornPaint>* pcWorn, const CGamePixels& cPart, const SPoint& sAt, int32 iNear)
{
	const SWornPaint*	psWas;
	SPoint				s;

	for (const SPixelOf<SGamePaint>& sPaint : cPart)
	{
		s = sPaint.At() + sAt;
		psWas = pcWorn->Get(s);
		if ((psWas == NULL) || (sPaint.t.iNear - PERSON_NEAR_AT_JOINT + iNear >= psWas->iNear))
		{
			pcWorn->Set(s, {sPaint.t.sPaint, sPaint.t.iNear - PERSON_NEAR_AT_JOINT + iNear, false, {0, 0}});
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPackGuide CPackPainter::DrawOn(const SPackView* psView) const
{
	const SGamePerson*		psWearer;
	const SGameFrame*		psFrame;
	const SGameFrame*		psHead;
	const SGameJoints*		psJoints;
	const SWornPaint*		psWas;
	CPixelMap<SWornPaint>	cWorn;
	SPackGuide				sGuide;
	SPoint					sFeet;
	SPoint					sHips;

	psWearer = mapsWearer[psView->bBack ? 1 : 0];
	psFrame = psWearer->Get(psView->ePose, psView->iStep);
	psHead = psWearer->Get((psView->ePose == FP_Lying) ? FP_Lying : FP_Standing);
	psJoints = &psFrame->sJoints;
	sFeet = {FIGURE_FEET_X, FIGURE_FEET_Y};
	sHips = sFeet + psJoints->sHips;
	WearPart(&cWorn, psFrame->ac[CP_Legs], sFeet, 0);
	WearPart(&cWorn, psFrame->ac[CP_Top], sHips, psJoints->iHips);
	WearPart(&cWorn, psHead->ac[CP_Head], sHips + psJoints->sHead, psJoints->iHips + psJoints->iHead);
	for (const SPixelOf<SGamePaint>& s : MakeModel(psView))
	{
		psWas = cWorn.Get(s.At() + sHips);
		if ((psWas == NULL) || (s.t.iNear + psJoints->iHips > psWas->iNear))
		{
			cWorn.Set(s.At() + sHips, {s.t.sPaint, s.t.iNear + psJoints->iHips, true, s.At()});
		}
	}
	for (const SPixelOf<SWornPaint>& s : cWorn)
	{
		sGuide.cPixels.Set(s.At(), s.t.sPaint);
		if (s.t.bPack)
		{
			sGuide.cPack.Set(s.At(), s.t.sPack);
		}
	}
	for (const SPixelOf<SWornPaint>& s : cWorn)
	{
		for (const SPoint& sOff : gasLeftFirst)
		{
			if (!sGuide.cPixels.Has(s.At() + sOff))
			{
				sGuide.cPixels.Set(s.At() + sOff, PAINTED_OUTLINE);
			}
		}
	}
	return sGuide;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPackPainter::TakeView(int32 iView, CPointSet* pcSeen) const
{
	const SPackView*	psView;
	const CPixels*		pcSheet;
	SPackGuide			sGuide;
	SFitted				sFitted;
	CPixels				cView;
	SPoint				sCell;
	SPoint				sFrom;
	SPoint				sHips;
	char				szName[PAINTING_NAME];
	int32				iWide;
	bool				bLaid;

	psView = GetPackView(mpsPack, iView);
	sGuide = DrawOn(psView);
	sFitted = FitCell(sGuide.cPixels);
	for (const SPixelOf<SPoint>& s : sGuide.cPack)
	{
		pcSeen->Add(s.t);
	}
	snprintf(szName, sizeof(szName), "painted/pack %s a", mpsPack->szName);
	pcSheet = &mpcPaintings->Get(szName);
	bLaid = mpsPack->Is("blanket");
	iWide = bLaid ? CELL_HIGH : CELL_WIDE;
	sCell = bLaid ? SPoint{iView * iWide, 0} : SPoint{iView % CELLS_ACROSS * iWide, iView / CELLS_ACROSS * CELL_HIGH};
	sFrom = bLaid ? SPoint{sCell.x + LAID_LEFT, -LAID_UP} : sCell;
	sHips = GetHips(psView) + SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
	for (const SPixelOf<SPaint>& s : *pcSheet)
	{
		if ((sCell.x <= s.x) && (s.x < sCell.x + iWide) && (bLaid || ((sCell.y <= s.y) && (s.y < sCell.y + CELL_HIGH))))
		{
			cView.Set(s.At() - sFrom + SPoint{sFitted.iLeft, sFitted.iUp} - sHips, s.t);
		}
	}
	return cView;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackPainter::SaveGuide(void) const
{
	SCells	sSheet;
	CPixels	cPage;
	char	szName[PAINTING_NAME];
	int32	i;

	snprintf(szName, sizeof(szName), "guides/pack %s x", mpsPack->szName);
	for (i = 0; i < NumPackViews(mpsPack); i++)
	{
		sSheet.ac[i] = FitCell(DrawOn(GetPackView(mpsPack, i)).cPixels).cPixels;
		cPage.SetAll(sSheet.ac[i].Move(i * CELL_HIGH + LAID_LEFT, -LAID_UP));
	}
	return mpsPack->Is("blanket") ? SavePage(cPage, CELL_HIGH * LAID_VIEWS, CELL_HIGH, szName) : SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The model's pack in what was painted: what's hidden is as what's seen beside it.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels FillPack(const CGamePixels& cModel, const CPixels& cView, const CPointSet& cSeen)
{
	CGamePixels		cFilled;
	CPixels			cThere;
	const SPaint*	psPaint;

	for (const SPoint& s : cSeen)
	{
		if (cView.Has(s))
		{
			cThere.Set(s, *cView.Get(s));
		}
	}
	for (const SPixelOf<SGamePaint>& s : cModel)
	{
		psPaint = cThere.Get(s.At());
		psPaint = (psPaint == NULL) ? &FindNearest(cThere, s.At())->t : psPaint;
		cFilled.Set(s.At(), {*psPaint, PW_Own, ClampNear(PERSON_NEAR_AT_JOINT + s.t.iNear)});
	}
	return cFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// In the order that they first come in.
//
//////////////////////////////////////////////////////////////////////////
static CListOf<SPackRow> SplitRows(const CGamePixels& cPack)
{
	CListOf<SPackRow>	cRows;
	size				ui;

	for (const SPixelOf<SGamePaint>& s : cPack)
	{
		for (ui = 0; (ui < cRows.Num()) && (cRows[ui].y != s.y); ui++)
		{
		}
		if (ui == cRows.Num())
		{
			cRows.Add({s.y, {}});
		}
		cRows[ui].cxs.Add(s.x);
	}
	for (SPackRow& sRow : cRows)
	{
		sRow.cxs.Sort([](int32 a, int32 b) { return a < b; });
	}
	return cRows;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SPackRow* FindNearestRow(const CListOf<SPackRow>& cRows, int32 y)
{
	const SPackRow*	psNearest;

	psNearest = &cRows[0];
	for (const SPackRow& s : cRows)
	{
		psNearest = (abs(s.y - y) < abs(psNearest->y - y)) ? &s : psNearest;
	}
	return psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Another pose's pack, with the paint that one has: by how far down it is, and how far across its row. cShape's the model of
// cPainted, or itself.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels CarryPack(const CGamePixels& cModel, const CGamePixels& cShape, const CGamePixels& cPainted)
{
	CListOf<SPackRow>	cRows;
	CListOf<SPackRow>	cFrom;
	const SPackRow*		psRow;
	const SPackRow*		psFrom;
	CGamePixels			cCarried;
	int32				iAcross;
	int32				yTop;
	int32				yFrom;
	int32				y;

	cRows = SplitRows(cModel);
	cFrom = SplitRows(cShape);
	yTop = cModel.GetTop();
	yFrom = cShape.GetTop();
	for (const SPixelOf<SGamePaint>& s : cModel)
	{
		y = yFrom + PyRound((float64)((s.y - yTop) * (cShape.GetLow() - yFrom)) / Greater(1, cModel.GetLow() - yTop));
		psFrom = FindNearestRow(cFrom, y);
		psRow = FindNearestRow(cRows, s.y);
		for (iAcross = 0; psRow->cxs[iAcross] != s.x; iAcross++)
		{
		}
		iAcross = PyRound((float64)(iAcross * ((int32)psFrom->cxs.Num() - 1)) / Greater(1, (int32)psRow->cxs.Num() - 1));
		cCarried.Set(s.At(), {cPainted.Get(psFrom->cxs[iAcross], psFrom->y)->sPaint, PW_Own, ClampNear(PERSON_NEAR_AT_JOINT + s.t.iNear)});
	}
	return cCarried;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindBiggest(const CPointSet& cPoints)
{
	CListOf<CPointSet>	cPieces;
	size				uiMost;
	size				ui;

	cPieces = Pieces(cPoints);
	uiMost = 0;
	for (ui = 1; ui < cPieces.Num(); ui++)
	{
		uiMost = (cPieces[ui].Num() > cPieces[uiMost].Num()) ? ui : uiMost;
	}
	return cPieces[uiMost];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels KeepBiggestPiece(const CGamePixels& cPixels)
{
	CGamePixels	cPiece;

	for (const SPoint& s : FindBiggest(cPixels.GetPoints()))
	{
		cPiece.Set(s, *cPixels.Get(s));
	}
	return cPiece;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHueApart(const SPaint& a, const SPaint& b)
{
	float64	fA;
	float64	fB;

	fA = Greater(1, SumOf(a));
	fB = Greater(1, SumOf(b));
	return fabs(a.r / fA - b.r / fB) + fabs(a.g / fA - b.g / fB) + fabs(a.b / fA - b.b / fB);
}


//////////////////////////////////////////////////////////////////////////
//
// Its folds are darker than the rest of it.
//
//////////////////////////////////////////////////////////////////////////
static CPoints FindFolds(const CPixels& cView, const CPointSet& cBlanket)
{
	CPoints	cFolds;
	int32	iBeside;

	for (const SPixelOf<SPaint>& s : cView)
	{
		if (cBlanket.Has(s.At()) || (MostOf(s.t) <= 12) || (SumOf(s.t) >= 230))
		{
			continue;
		}
		iBeside = 0;
		for (const SPoint& sOff : gasRightFirst)
		{
			iBeside += cBlanket.Has(s.At() + sOff);
		}
		if (iBeside >= 3)
		{
			cFolds.Add(s.At());
		}
	}
	return cFolds;
}


//////////////////////////////////////////////////////////////////////////
//
// By its colour.
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CPackPainter::CutBlanket(int32 iView) const
{
	CGamePixels	cModel;
	CGamePixels	cCut;
	CPixels		cView;
	CPointSet	cSeen;
	CPointSet	cBlanket;
	int32		i;

	cView = TakeView(iView, &cSeen);
	cModel = MakeModel(&gasLaidViews[iView]);
	for (const SPixelOf<SPaint>& s : cView)
	{
		if ((GetHueApart(s.t, mpsPack->sCloth) < .13) && (MostOf(s.t) > 40))
		{
			cBlanket.Add(s.At());
		}
	}
	cBlanket = FindBiggest(cBlanket);
	for (i = 0; i < FOLD_ROUNDS; i++)
	{
		for (const SPoint& s : FindFolds(cView, cBlanket))
		{
			cBlanket.Add(s);
		}
	}
	for (const SPoint& s : cBlanket)
	{
		cCut.Set(s, {*cView.Get(s), PW_Own, ClampNear(PERSON_NEAR_AT_JOINT + FindNearest(cModel, s)->t.iNear)});
	}
	return cCut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CPackPainter::CutView(int32 iView) const
{
	CPixels		cView;
	CPointSet	cSeen;

	cView = TakeView(iView, &cSeen);
	return FillPack(MakeModel(&gasPackViews[iView]), cView, cSeen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackPainter::Cut(SGamePerson* psDest, bool bBack) const
{
	CGamePixels			acPoses[PACK_POSES];		//As gasPackViews has them.
	CGamePixels			acFalls[FALL_POSES];
	SPackView			sFall;
	CGamePixels			cWorn;
	const SPackView*	psView;
	EFigurePose			ePose;
	int32				i;

	for (SGameFrame& sFrame : psDest->as)
	{
		sFrame.sJoints = {};
	}
	if (mpsPack->Is("blanket"))
	{
		psDest->Get(FP_Lying)->ac[CP_Pack] = CutBlanket(bBack ? 1 : 0);
		return;
	}
	for (i = 0; i < PACK_POSES; i++)
	{
		psView = &gasPackViews[i * 2 + (bBack ? 1 : 0)];
		if (mpsPack->Is("tool roll"))
		{
			//The workwoman's, on another's back.
			cWorn = KeepBiggestPiece(mapsRoller[bBack ? 1 : 0]->Get(psView->ePose, psView->iStep)->ac[CP_Pack]);
			acPoses[i] = CarryPack(KeepBiggestPiece(MakeModel(psView)), cWorn, cWorn);
		}
		else if ((i == 0) || ((mpsPack->uiGood & (1 << (psView - gasPackViews))) != 0))
		{
			acPoses[i] = CutView((int32)(psView - gasPackViews));
		}
		else
		{
			acPoses[i] = CarryPack(MakeModel(psView), MakeModel(&gasPackViews[bBack ? 1 : 0]), acPoses[0]);
		}
	}
	for (i = 0; i < FALL_POSES; i++)
	{
		sFall = {(EFigurePose)(FP_FallingHit + i), 0, bBack};
		acFalls[i] = CarryPack(MakeModel(&sFall), acPoses[0], acPoses[0]);
	}
	for (i = 0; i < PERSON_FRAMES; i++)
	{
		ePose = GetFramePose(i);
		if (IsFalling(ePose))
		{
			psDest->as[i].ac[CP_Pack] = acFalls[ePose - FP_FallingHit];
		}
		else if (ePose != FP_Lying)
		{
			psDest->as[i].ac[CP_Pack] = acPoses[((ePose == FP_Running) || (ePose == FP_RunningForward)) ? 1 : (((ePose == FP_CrouchingForward) || (ePose == FP_CrouchingReaching)) ? 2 : 0)];
		}
	}
}

