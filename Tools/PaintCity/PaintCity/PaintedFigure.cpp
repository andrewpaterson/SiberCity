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
#include "SiberCityLib/CityNumbers.h"
#include "PaintedFigure.h"
#include "PaintedGarments.h"
#include "PeopleSheets.h"
#include "PythonMath.h"


#define PAINTED_FINER	4			//Points looked at across each pixel, and down it.
#define PAINTED_POINTS	(PAINTED_FINER * PAINTED_FINER)
#define PAINTED_NEARER	.34			//How much nearer what's beside something has to be to darken it.


//What a pixel's points come to.
struct SPointCounts
{
	float64	afWeights[BT_Max];
	float64	afBright[BT_Max];
	int32	aiCounts[BT_Max];
	uint8	auiTags[PAINTED_POINTS];		//In the order that they were first come upon.
	uint16	auiBones[PAINTED_POINTS];
	int32	aiBones[PAINTED_POINTS];
	int32	iTags;
	int32	iBones;
	int32	iPoints;
	float64	fNear;
	float64	fX;								//Of where on the figure they are.
	float64	fY;
	float64	fZ;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PosePainted(SPaintedPose* psDest, const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame)
{
	const SFigureBuild*	psBuild;
	const SArmFrames*	psArms;

	psBuild = psPerson->GetBuild();
	psDest->sWearer = {psBuild, &psDest->sLegs, &psDest->sArms, false};
	if (ePose == FP_SittingInLap)
	{
		PoseLegs(&psDest->sLegs, psBuild, LP_Sitting, 0);
		PoseArms(&psDest->sArms, psBuild, AP_InLap, 0, psDest->sLegs.fLean, psDest->sLegs.sHips);
		return;
	}
	psArms = &gasArmFrames[FindArmFrames(gasPosePairs[ePose].szArms)];
	PoseLegs(&psDest->sLegs, psBuild, gasPosePairs[ePose].eLegs, iFrame);
	PoseArms(&psDest->sArms, psBuild, psArms->ePose, (psArms->iFrames > 1) ? iFrame : 0, psDest->sLegs.fLean, psDest->sLegs.sHips);
}


//////////////////////////////////////////////////////////////////////////
//
// What's lit isn't lost among what it's on.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetWeight(uint8 uiTag)
{
	switch (uiTag)
	{
	case BT_Light:	return 2.2;
	case BT_Gap:	return 1.25;
	case BT_Steel:	return 1.1;
	default:		return 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Metal glints, and has a line of light round it.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetGlint(uint8 uiTag, float64 fBright, float64 fUp)
{
	if ((uiTag == BT_Steel) || (uiTag == BT_Gun) || (uiTag == BT_Metal))
	{
		return fBright * .74 + .40 * pow(fBright, 9) + (((-.15 < fUp) && (fUp < .05)) ? .10 : 0);
	}
	return fBright;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CountPoint(SPointCounts* psCounts, CFigureSamples* pcSamples, SFigureSample* psSample)
{
	uint8	uiTag;
	int32	i;

	uiTag = psSample->sPoint.uiTag;
	if (psCounts->aiCounts[uiTag] == 0)
	{
		psCounts->auiTags[psCounts->iTags] = uiTag;
		psCounts->iTags++;
	}
	psCounts->aiCounts[uiTag]++;
	psCounts->afWeights[uiTag] += GetWeight(uiTag);
	psCounts->afBright[uiTag] += GetGlint(uiTag, pcSamples->GetBrightness(psSample), psSample->sPoint.n.z);
	psCounts->fNear += psSample->fNear;
	psCounts->fX += psSample->sPoint.p.x;
	psCounts->fY += psSample->sPoint.p.y;
	psCounts->fZ += psSample->sPoint.p.z;
	psCounts->iPoints++;
	for (i = 0; (i < psCounts->iBones) && (psCounts->auiBones[i] != psSample->sPoint.uiBone); i++)
	{
	}
	if (i == psCounts->iBones)
	{
		psCounts->auiBones[i] = psSample->sPoint.uiBone;
		psCounts->aiBones[i] = 0;
		psCounts->iBones++;
	}
	psCounts->aiBones[i]++;
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel from the points in it. False if most of them aren't of the figure.
//
//////////////////////////////////////////////////////////////////////////
static bool CountPixel(SPlacedPixel* psDest, CFigureSamples* pcSamples, int32 xPixel, int32 yPixel)
{
	SPointCounts	sCounts;
	SFigureSample*	psSample;
	int32			iMost;
	int32			i;

	memset(&sCounts, 0, sizeof(sCounts));
	for (i = 0; i < PAINTED_POINTS; i++)
	{
		psSample = pcSamples->Get(xPixel, yPixel, i % PAINTED_FINER, i / PAINTED_FINER);
		if (psSample != NULL)
		{
			CountPoint(&sCounts, pcSamples, psSample);
		}
	}
	if (sCounts.iPoints * 2 <= PAINTED_POINTS)
	{
		return false;
	}
	psDest->uiTag = sCounts.auiTags[0];
	for (i = 1; i < sCounts.iTags; i++)
	{
		psDest->uiTag = (sCounts.afWeights[sCounts.auiTags[i]] > sCounts.afWeights[psDest->uiTag]) ? sCounts.auiTags[i] : psDest->uiTag;
	}
	iMost = 0;
	for (i = 1; i < sCounts.iBones; i++)
	{
		iMost = (sCounts.aiBones[i] > sCounts.aiBones[iMost]) ? i : iMost;
	}
	psDest->uiBone = sCounts.auiBones[iMost];
	psDest->fBright = sCounts.afBright[psDest->uiTag] / sCounts.aiCounts[psDest->uiTag];
	psDest->fNear = sCounts.fNear / sCounts.iPoints;
	psDest->sAt = Vec(sCounts.fX / sCounts.iPoints, sCounts.fY / sCounts.iPoints, sCounts.fZ / sCounts.iPoints);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawPixels(CFigurePicture* pcDest, CFigureSamples* pcSamples)
{
	SPlacedPixel	sPlaced;
	SFigurePixel*	psPixel;
	int32			x;
	int32			y;

	for (y = 0; y < PAINTED_HIGH; y++)
	{
		for (x = 0; x < PAINTED_WIDE; x++)
		{
			if (CountPixel(&sPlaced, pcSamples, x, y))
			{
				psPixel = pcDest->Add(x, y);
				psPixel->uiTag = sPlaced.uiTag;
				psPixel->uiBone = sPlaced.uiBone;
				psPixel->fBright = sPlaced.fBright;
				psPixel->fNear = sPlaced.fNear;
				if (psPixel->uiTag == BT_Mesh)
				{
					psPixel->uiTag = ((x + y) % 2 != 0) ? BT_Skin : BT_Net;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void StartSamples(CFigureSamples* pcSamples, const SFloat64Vec3& sAt, bool bBack, float64 fTurn = 0)
{
	SFigureView	sView;

	sView = {bBack, PAINTED_WIDE, PAINTED_HIGH, FIGURE_FEET_X, FIGURE_FEET_Y, sAt, fTurn};
	pcSamples->Init(&sView, PAINTED_FINER);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawPaintedFigure(CFigurePicture* pcDest, CFigure* pcFigure, const SGarment* psGarment, const SWearer* psWearer, const SFloat64Vec3& sAt, bool bBack)
{
	CFigureSamples	cSamples;

	StartSamples(&cSamples, sAt, bBack);
	cSamples.Draw(pcFigure, psGarment, psWearer);
	pcDest->Init(PAINTED_WIDE, PAINTED_HIGH);
	DrawPixels(pcDest, &cSamples);
	cSamples.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They're initialised, and have nothing in them if they've nothing on there.
//
//////////////////////////////////////////////////////////////////////////
static void DrawSlotSamples(CFigureSamples* pcSamples, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack, float64 fTurn = 0)
{
	const SGarment*	psGarment;
	CFigure			cFigure;

	StartSamples(pcSamples, (eSlot == WS_Head) ? psPose->sArms.sHead : Vec(0, 0, 0), bBack, fTurn);
	if (psPerson->GetGarment(eSlot) == NULL)
	{
		return;
	}
	psGarment = FindPaintedGarment(eSlot, psPerson->GetGarment(eSlot));
	cFigure.Init();
	psGarment->fMake(&cFigure, &psPose->sWearer);
	psPose->sWearer.bLaid = (eSlot == WS_Head) && (psPose->sLegs.fLean == LYING_LEAN);
	switch (eSlot)
	{
	case WS_Middle:	MakeWornLow(&cFigure, &psPose->sWearer, psPerson->uiWorn);	break;
	case WS_Top:	MakeWorn(&cFigure, &psPose->sWearer, psPerson->uiWorn);		break;
	default:		break;
	}
	if (psPose->sWearer.bLaid)
	{
		cFigure.LayDown();
	}
	pcSamples->Draw(&cFigure, psGarment, &psPose->sWearer);
	psPose->sWearer.bLaid = false;
	cFigure.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawPaintedSlot(CFigurePicture* pcDest, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack, float64 fTurn)
{
	CFigureSamples	cSamples;

	DrawSlotSamples(&cSamples, psPerson, eSlot, psPose, bBack, fTurn);
	pcDest->Init(PAINTED_WIDE, PAINTED_HIGH);
	DrawPixels(pcDest, &cSamples);
	cSamples.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawPlacedSlot(CPlacedPixels* pcDest, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack)
{
	CFigureSamples			cSamples;
	CArrayTemplate<int32>	aiTouched;
	SPlacedPixel			sPlaced;
	int32					iPlace;
	size					ui;

	DrawSlotSamples(&cSamples, psPerson, eSlot, psPose, bBack);
	aiTouched.Init();
	cSamples.GetTouched(&aiTouched);
	OrderAsSet(&aiTouched);
	for (ui = 0; ui < aiTouched.NumElements(); ui++)
	{
		iPlace = *aiTouched.Get(ui);
		if (CountPixel(&sPlaced, &cSamples, iPlace % PAINTED_WIDE, iPlace / PAINTED_WIDE))
		{
			pcDest->Set(iPlace % PAINTED_WIDE, iPlace / PAINTED_WIDE, sPlaced);
		}
	}
	aiTouched.Kill();
	cSamples.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its shade, and darker beside what's nearer and along its edges.
//
//////////////////////////////////////////////////////////////////////////
static SPaint ShadePainted(const SPaintedPerson* psPerson, CFigurePicture* pcPicture, SFigurePixel* psPixel, int32 x, int32 y)
{
	SFigurePixel*	psNear;
	bool			abEdges[NEIGHBOURS];
	bool			bDeep;
	int32			iShade;
	int32			i;

	iShade = Greater(0, Lesser(PAINTED_SHADES - 1, (int32)(psPixel->fBright * 5.0 + .1)));
	if (psPixel->uiTag != BT_Light)
	{
		bDeep = false;
		for (i = 0; i < NEIGHBOURS; i++)
		{
			psNear = pcPicture->Get(x + gasLeftFirst[i].x, y + gasLeftFirst[i].y);
			abEdges[i] = psNear == NULL;
			bDeep = bDeep || ((psNear != NULL) && (psNear->fNear > psPixel->fNear + PAINTED_NEARER) && (psNear->uiBone != psPixel->uiBone));
		}
		if (bDeep)
		{
			iShade = 0;
		}
		else if (abEdges[1] || abEdges[2])
		{
			iShade = Greater(0, iShade - 1);
		}
	}
	return GetShades(psPerson, (EWardrobeSlot)psPixel->uiSlot, psPixel->uiTag).as[iShade];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SDrawnPerson FinishPerson(const SPaintedPerson* psPerson, CFigurePicture* pcPicture)
{
	SDrawnPerson	sDrawn;
	SFigurePixel*	psPixel;
	int32			x;
	int32			y;
	size			ui;

	for (ui = 0; ui < pcPicture->NumSeen(); ui++)
	{
		psPixel = pcPicture->GetSeen(ui, &x, &y);
		sDrawn.cPixels.Set(x, y, ShadePainted(psPerson, pcPicture, psPixel, x, y));
		sDrawn.cSlots.Set(x, y, psPixel->uiSlot);
	}
	for (const SPixelOf<uint8>& s : sDrawn.cSlots)
	{
		for (const SPoint& sBeside : gasLeftFirst)
		{
			if (!sDrawn.cSlots.Has(s.At() + sBeside))
			{
				sDrawn.cPixels.Set(s.At() + sBeside, PAINTED_OUTLINE);
			}
		}
	}
	return sDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SDrawnPerson DrawSlots(const SPaintedPerson* psPerson, int32 iFrom, int32 iTo, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn = 0)
{
	SDrawnPerson	sDrawn;
	SPaintedPose	sPose;
	CFigurePicture	cPicture;
	CFigurePicture	cSlot;
	int32			iSlot;

	PosePainted(&sPose, psPerson, ePose, iFrame);
	cPicture.Init(PAINTED_WIDE, PAINTED_HIGH);
	for (iSlot = iFrom; iSlot <= iTo; iSlot++)
	{
		DrawPaintedSlot(&cSlot, psPerson, (EWardrobeSlot)iSlot, &sPose, bBack, fTurn);
		cPicture.PutOver(&cSlot, (uint8)iSlot);
		cSlot.Kill();
	}
	sDrawn = FinishPerson(psPerson, &cPicture);
	cPicture.Kill();
	return sDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson DrawPerson(const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame, bool bBack)
{
	return DrawSlots(psPerson, 0, WS_Max - 1, ePose, iFrame, bBack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson DrawPerson(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack)
{
	return DrawSlots(&gasPaintedPeople[ePerson], 0, WS_Max - 1, ePose, iFrame, bBack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson DrawTurned(EPaintedPerson ePerson, EFigurePose ePose, bool bBack, float64 fTurn, int32 iFrame)
{
	return DrawSlots(&gasPaintedPeople[ePerson], 0, WS_Max - 1, ePose, iFrame, bBack, fTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson DrawPersonsSlot(EPaintedPerson ePerson, EWardrobeSlot eSlot, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn)
{
	return DrawSlots(&gasPaintedPeople[ePerson], eSlot, eSlot, ePose, iFrame, bBack, fTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint GetHeadJoint(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn)
{
	SPaintedPose	sPose;
	SFloat64Vec3	sAt;

	PosePainted(&sPose, &gasPaintedPeople[ePerson], ePose, iFrame);
	sAt = GetOnScreen(TurnRound(sPose.sArms.sHead, fTurn), bBack);
	return {PyRound(sAt.x + FIGURE_FEET_X), PyRound(sAt.y + FIGURE_FEET_Y)};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint GetHipsPlace(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn)
{
	SPaintedPose	sPose;
	SFloat64Vec3	sAt;

	PosePainted(&sPose, &gasPaintedPeople[ePerson], ePose, iFrame);
	sAt = GetOnScreen(TurnRound(sPose.sLegs.sHips, fTurn), bBack);
	return {PyRound(sAt.x), PyRound(sAt.y)};
}

