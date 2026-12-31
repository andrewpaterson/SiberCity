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
#include "PersonLegs.h"
#include "PersonModel.h"
#include "PaintedGarments.h"
#include "PeopleSheets.h"
#include "SiberCityLib/CityNumbers.h"


#define NUM_WAISTS		4
#define SEAM_THICK		.07
#define NUM_SEAMED		3


//Whose trousers were painted as more jacket from behind.
struct SPaintedWaist
{
	EPaintedPerson	ePerson;
	bool			bSits;		//Whether they were sitting too.
	int32			yWaist;		//Running, what's under this is trousers, when the feet are at 61.
	int32			iBelt;		//And how high the belt is.
};


//Trousers and the like that the executive's seam goes down.
struct SSeamed
{
	EWardrobeSlot	eSlot;
	const char*		szGarment;
};


static const SPaintedWaist	gasWaists[NUM_WAISTS] = {{PN_Scavenger, true, 33, 3}, {PN_Loader, true, 37, 0}, {PN_Drifter, false, 35, 1}, {PN_Child, true, 43, 0}};
static const EFigurePose	gaeSitting[] = {FP_Sitting, FP_SittingForward, FP_SittingToHead, FP_SittingReaching};
static const EFigurePose	gaeRunning[] = {FP_Running, FP_RunningForward};
static const SSeamed		gasSeamed[NUM_SEAMED] = {{WS_Legs, "shoes"}, {WS_Middle, "suit trousers"}, {WS_Top, "suit jacket"}};
static const SPaint			gsSeamDark = {150, 84, 24};
static const SPaint			gsSeam = {222, 134, 30};
static const SPaint			gsSuit = {34, 40, 54};
static const SPaint			gsBelt = {42, 49, 62};
static const SPaint			gsStud = {118, 136, 156};


//////////////////////////////////////////////////////////////////////////
//
// The colours that someone's trousers should have, dark to light, from the first step of their walk.
//
//////////////////////////////////////////////////////////////////////////
static CPaints GetTrousers(EPaintedPerson ePerson, const SPersonPoses& sPoses)
{
	const CPixels*		pcWalking;
	const SSeenPaint*	psSeen;
	CSeenPixels			cSeen;
	CPaints				cPaints;
	int32				yLow;

	pcWalking = &sPoses.ac[FP_Walking];
	cSeen = GetSeen(MakeModel(&gasPaintedPeople[ePerson], FP_Walking, 0, true));
	yLow = pcWalking->GetLow();
	for (const SPixelOf<SPaint>& s : *pcWalking)
	{
		psSeen = cSeen.Get(s.At());
		if ((psSeen != NULL) && (psSeen->uiPart == CP_Legs) && (Spread(s.t) <= 26) && (14 < MostOf(s.t)) && (MostOf(s.t) < 110) && (s.y < yLow - 10))
		{
			cPaints.Add(s.t);
		}
	}
	SortByLight(&cPaints);
	return cPaints.Slice(cPaints.Num() / 10, cPaints.Num() * 9 / 10);
}


//////////////////////////////////////////////////////////////////////////
//
// The colours of a part, each once.
//
//////////////////////////////////////////////////////////////////////////
static CPaints GetPartPaints(const CNearPixels& cPixels)
{
	CPaints	cPaints;

	for (const SPixelOf<SNearPaint>& s : cPixels)
	{
		AddNew(&cPaints, s.t.sPaint);
	}
	return cPaints;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of cPoints in the one of cLike that's as far from the darkest.
//
//////////////////////////////////////////////////////////////////////////
static void PaintLikeThose(CPixels* pcPixels, const CPoints& cPoints, const CPixels& cWas, const CPaints& cLike)
{
	CPoints	cSorted;
	size	ui;
	size	uiLike;

	cSorted = ByLight(cPoints, cWas);
	for (ui = 0; ui < cSorted.Num(); ui++)
	{
		uiLike = ui * cLike.Num() / cSorted.Num();
		pcPixels->Set(cSorted[ui], cLike[(uiLike < cLike.Num()) ? uiLike : cLike.Num() - 1]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And the belt, where the jacket was painted on over it.
//
//////////////////////////////////////////////////////////////////////////
static void MendSitting(EPaintedPerson ePerson, CPixels* pcPixels, const SPersonModel& sModel, const CPaints& cLike, const CPaints& cPalette)
{
	const SSeenPaint*	psSeen;
	CSeenPixels			cSeen;
	CPaints				cTop;
	CPaints				cLegs;
	CPixels				cWas;
	CPoints				cTrousers;
	int32				yHips;
	bool				bScavenger;

	bScavenger = ePerson == PN_Scavenger;
	cSeen = GetSeen(sModel);
	cTop = GetPartPaints(sModel.ac[CP_Top]);
	cLegs = GetPartPaints(sModel.ac[CP_Legs]);
	yHips = 0x7fffffff;
	for (const SPixelOf<SSeenPaint>& s : cSeen)
	{
		yHips = (s.t.uiPart == CP_Legs) ? Lesser(yHips, s.y) : yHips;
	}
	cWas = *pcPixels;
	for (const SPixelOf<SPaint>& s : cWas)
	{
		psSeen = cSeen.Get(s.At());
		if (psSeen == NULL)
		{
			continue;
		}
		if ((psSeen->uiPart == CP_Legs) && (MostOf(s.t) > 24) && (Spread(s.t) > (bScavenger ? 12 : 26)) && (Least(s.t, cTop) < Least(s.t, cLegs) + (bScavenger ? 60 : 20)))
		{
			cTrousers.Add(s.At());
		}
		if ((psSeen->uiPart == CP_Top) && (s.y >= yHips - 1) && (Spread(psSeen->sPaint) < 26) && (Spread(s.t) > 40) && (MostOf(s.t) > 40) && (s.t.b <= s.t.r + 90))
		{
			pcPixels->Set(s.At(), Nearest(psSeen->sPaint, cPalette));
		}
	}
	PaintLikeThose(pcPixels, cTrousers, cWas, cLike);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MendRunning(const SPaintedWaist* psWaist, CPixels* pcPixels, const CPaints& cLike)
{
	CPixels	cWas;
	CPoints	cTrousers;
	int32	yFrom;
	bool	bLoader;

	bLoader = psWaist->ePerson == PN_Loader;
	yFrom = psWaist->yWaist + pcPixels->GetLow() - 61;
	cWas = *pcPixels;
	for (const SPixelOf<SPaint>& s : cWas)
	{
		if ((s.y >= yFrom) && (MostOf(s.t) > 26) && (Spread(s.t) > 20) && ((s.t.b <= s.t.r + 8) || bLoader) && (!bLoader || (Spread(s.t) >= 34)))
		{
			cTrousers.Add(s.At());
		}
	}
	PaintLikeThose(pcPixels, cTrousers, cWas, cLike);
	for (const SPoint& s : cTrousers)
	{
		if (s.y < yFrom + ((psWaist->iBelt != 0) ? 2 : 0))
		{
			pcPixels->Set(s, ((s.x + s.y) % 4 != 0) ? gsBelt : gsStud);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MendTrousers(const CPaintings* pcPaintings, EPaintedPerson ePerson, SPersonPoses* psPoses)
{
	CPaints	cLike;
	CPaints	cPalette;

	for (const SPaintedWaist& sWaist : gasWaists)
	{
		if (sWaist.ePerson != ePerson)
		{
			continue;
		}
		cPalette = GetPalette(pcPaintings, ePerson);
		cLike = GetTrousers(ePerson, *psPoses);
		for (EFigurePose ePose : gaeSitting)
		{
			if (sWaist.bSits)
			{
				MendSitting(ePerson, &psPoses->ac[ePose], MakeModel(&gasPaintedPeople[ePerson], ePose, 0, true), cLike, cPalette);
				psPoses->ac[ePose] = psPoses->ac[ePose].InRows(PAINTED_WIDE, PAINTED_HIGH);
			}
		}
		for (EFigurePose ePose : gaeRunning)
		{
			MendRunning(&sWaist, &psPoses->ac[ePose], cLike);
			psPoses->ac[ePose] = psPoses->ac[ePose].InRows(PAINTED_WIDE, PAINTED_HIGH);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a to b, moved sideways by fA and by fB.
//
//////////////////////////////////////////////////////////////////////////
static void AddSeam(CFigure* pcFigure, const SFloat64Vec3& a, float64 fA, const SFloat64Vec3& b, float64 fB)
{
	pcFigure->Limb(Sum(a, Vec(0, fA, 0)), Sum(b, Vec(0, fB, 0)), SEAM_THICK, SEAM_THICK, BT_Light, WORN_BONE | WB_Seam);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSeams(CFigure* pcFigure, EWardrobeSlot eSlot, const SPaintedPose* psPose)
{
	const SLegJoints*	psLeg;
	const SArmJoints*	psArm;
	int32				i;

	for (i = 0; i < FIGURE_SIDES; i++)
	{
		psLeg = &psPose->sLegs.asSides[i];
		psArm = &psPose->sArms.asSides[i];
		if (eSlot == WS_Middle)
		{
			AddSeam(pcFigure, Mix(psLeg->sHip, psLeg->sKnee, .1), gaiSides[i] * .40, psLeg->sKnee, gaiSides[i] * .40);
			AddSeam(pcFigure, psLeg->sKnee, gaiSides[i] * .40, Mix(psLeg->sKnee, psLeg->sAnkle, .9), gaiSides[i] * .33);
		}
		else if (eSlot == WS_Top)
		{
			AddSeam(pcFigure, psArm->sShoulder, gaiSides[i] * .36, psArm->sElbow, gaiSides[i] * .36);
			AddSeam(pcFigure, psArm->sElbow, gaiSides[i] * .36, Mix(psArm->sElbow, psArm->sHand, .8), gaiSides[i] * .30);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the seams show from behind, on the model.
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindSeams(EFigurePose ePose, int32 iFrame)
{
	SPaintedPose	sPose;
	CFigurePicture	cPicture;
	CFigurePicture	cSlot;
	CFigure			cFigure;
	CPointSet		cSeams;
	const SGarment*	psGarment;
	SFigurePixel*	psPixel;
	int32			x;
	int32			y;
	size			ui;

	PosePainted(&sPose, &gasPaintedPeople[PN_Executive], ePose, iFrame);
	cPicture.Init(PAINTED_WIDE, PAINTED_HIGH);
	for (const SSeamed& sSeamed : gasSeamed)
	{
		psGarment = FindPaintedGarment(sSeamed.eSlot, sSeamed.szGarment);
		cFigure.Init();
		psGarment->fMake(&cFigure, &sPose.sWearer);
		AddSeams(&cFigure, sSeamed.eSlot, &sPose);
		DrawPaintedFigure(&cSlot, &cFigure, psGarment, &sPose.sWearer, Vec(0, 0, 0), true);
		cPicture.PutOver(&cSlot, (uint8)sSeamed.eSlot);
		cSlot.Kill();
		cFigure.Kill();
	}
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		if ((psPixel->uiTag == BT_Light) && (psPixel->uiBone == (WORN_BONE | WB_Seam)))
		{
			cSeams.Add(x, y);
		}
	}
	cPicture.Kill();
	return cSeams;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAmber(const SPaint& s)
{
	return (s.r > s.b * 2 + 20) && (s.r > 90) && (s.r > s.g * 1.25) && (s.b < 70);
}


//////////////////////////////////////////////////////////////////////////
//
// What was painted of the seam, in the cloth that's round it.
//
//////////////////////////////////////////////////////////////////////////
static CPixels RemoveAmber(const CPixels& cPixels)
{
	CPixels			cPlain;
	CPaints			cBeside;
	const SPaint*	psPaint;
	int32			i;

	cPlain = cPixels;
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if (!IsAmber(s.t))
		{
			continue;
		}
		cBeside.Empty();
		for (i = 0; i < 9; i++)
		{
			psPaint = cPixels.Get(s.x + i / 3 - 1, s.y + i % 3 - 1);
			if ((psPaint != NULL) && !IsAmber(*psPaint) && (MostOf(*psPaint) < 90) && (MostOf(*psPaint) > 16))
			{
				cBeside.Add(*psPaint);
			}
		}
		cBeside.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
		cPlain.Set(s.At(), cBeside.IsEmpty() ? gsSuit : cBeside[cBeside.Num() / 2]);
	}
	return cPlain;
}


//////////////////////////////////////////////////////////////////////////
//
// Not on a hand, nor off them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSeamless(const SPaint* psPaint)
{
	return (psPaint == NULL) || (psPaint->r > psPaint->b + 20);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MendSeam(CPixels* pcPixels, EFigurePose ePose, int32 iStep)
{
	CPixels		cPixels;
	CPointSet	cSeams;
	SPoint		sMoved;
	int32		iFrame;
	int32		x;

	iFrame = Greater(0, iStep - 1);
	sMoved = {0, 0};
	if (iStep != 0)
	{
		sMoved = FindMoved(RemoveOutline(*pcPixels), GetSeen(MakeModel(&gasPaintedPeople[PN_Executive], ePose, iFrame, true)));
	}
	cPixels = RemoveAmber(*pcPixels);
	for (const SPoint& s : FindSeams(ePose, iFrame))
	{
		cSeams.Add(s + sMoved);
	}
	for (const SPoint& s : cSeams)
	{
		x = s.x;
		if (IsSeamless(cPixels.Get(x, s.y)))
		{
			continue;
		}
		if (!cPixels.Has(x - 1, s.y) || !cPixels.Has(x + 1, s.y) || !cPixels.Has(x, s.y + 1))
		{
			x += cPixels.Has(x - 1, s.y) ? -1 : 1;
			if (IsSeamless(cPixels.Get(x, s.y)))
			{
				continue;
			}
		}
		cPixels.Set(x, s.y, (!cSeams.Has(x, s.y - 1) || (s.y % 4 != 0)) ? gsSeam : gsSeamDark);
	}
	*pcPixels = cPixels.InRows(PAINTED_WIDE, PAINTED_HIGH);
}

