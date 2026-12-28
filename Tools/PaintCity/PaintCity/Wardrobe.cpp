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
#include "PythonMath.h"
#include "Wardrobe.h"


#define COLLAR_BALLS	20
#define SKIRT_ROWS		22
#define SKIRT_ACROSS	8


static const SWardrobe* const	gapsWardrobes[WS_Max] = {&gsLegsWorn, &gsMiddles, &gsTops, &gsPacks, &gsHeads};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SWardrobe* GetWardrobe(EWardrobeSlot eSlot)
{
	return gapsWardrobes[eSlot];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGarment* FindGarment(EWardrobeSlot eSlot, const char* szName)
{
	const SWardrobe*	psWardrobe;
	int32				i;

	psWardrobe = GetWardrobe(eSlot);
	for (i = 0; i < psWardrobe->iGarments; i++)
	{
		if (strcmp(psWardrobe->asGarments[i].szName, szName) == 0)
		{
			return &psWardrobe->asGarments[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeBody(CFigure* pcFigure, const SWearer* psWearer, const SBodyCut& sCut)
{
	const SFigureArms*	psArms;
	float64				w;
	float64				h;
	float64				fBust;
	float64				a;
	int32				i;

	psArms = psWearer->psArms;
	w = psWearer->psBuild->fShoulders;
	h = psWearer->psBuild->fHips + .20;
	fBust = psWearer->psBuild->bWoman ? .07 : 0;
	const SSlab	asSlabs[] =
	{
		{psArms->GetTrunk(sCut.fLow), h + sCut.fWide, .44 + sCut.fDeep},
		{psArms->GetTrunk(.22), (h - .04) * sCut.fWaist + sCut.fWide, .40 * sCut.fWaist + .02 + sCut.fDeep},
		{psArms->GetTrunk(.56), w * .80 + sCut.fWide, .46 + sCut.fDeep + fBust},
		{psArms->GetTrunk(.70), w * .84 + sCut.fWide, .47 + sCut.fDeep + fBust},
		{psArms->GetTrunk(.86), w * .90 + sCut.fWide, .45 + sCut.fDeep},
		{psArms->GetTrunk(sCut.fHigh), w * .62 + sCut.fWide * .5, .36 + sCut.fDeep * .5},
	};
	pcFigure->Slabs(asSlabs, 6, sCut.uiTag, BB_Trunk);
	if (sCut.fCollar != 0)
	{
		for (i = 0; i < COLLAR_BALLS; i++)
		{
			a = i * FIGURE_PI / 10;
			pcFigure->Ball(Sum(psArms->GetTrunk(1.02), Vec(cos(a) * .40 - .04, sin(a) * .46, .06 * cos(a) * -1)), sCut.fCollar, sCut.uiTag, BB_Collar);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeSleeves(CFigure* pcFigure, const SWearer* psWearer, const SSleeveCut& sCut)
{
	const SArmJoints*	psArm;
	uint16				uiSide;
	int32				iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psArm = &psWearer->psArms->asSides[iSide];
		uiSide = gauiSideBones[iSide];
		if (sCut.fTo < 0)
		{
			pcFigure->Limb(psArm->sShoulder, psArm->sElbow, .27, .24, BT_Skin, uiSide | BB_Upper);
			pcFigure->Limb(psArm->sShoulder, Mix(psArm->sShoulder, psArm->sElbow, 1 + sCut.fTo), sCut.fShoulder, sCut.fShoulder * .94, sCut.uiTag, uiSide | BB_Sleeve);
			pcFigure->Limb(psArm->sElbow, psArm->sHand, .24, .19, BT_Skin, uiSide | BB_Fore);
		}
		else
		{
			pcFigure->Limb(psArm->sShoulder, psArm->sElbow, sCut.fShoulder, sCut.fElbow, sCut.uiTag, uiSide | BB_Upper);
			pcFigure->Limb(psArm->sElbow, psArm->sHand, .25, .19, BT_Skin, uiSide | BB_Fore);
			if (sCut.fTo > 0)
			{
				pcFigure->Limb(psArm->sElbow, Mix(psArm->sElbow, psArm->sHand, sCut.fTo * .96), sCut.fElbow, sCut.fWrist, sCut.uiTag, uiSide | BB_Fore);
			}
		}
		pcFigure->Ball(Sum(psArm->sHand, Scale(Less(psArm->sHand, psArm->sElbow), .10)), sCut.fHand, sCut.uiHand, uiSide | BB_Hand);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeSeat(CFigure* pcFigure, const SWearer* psWearer, uint8 uiTag, float64 fWide, float64 fDeep, float64 fHigh)
{
	const SFigureLegs*	psLegs;
	SFloat64Vec3		sUp;
	float64				a;

	psLegs = psWearer->psLegs;
	a = PyRadians(psLegs->fLean);
	sUp = Vec(sin(a), 0, cos(a));
	const SSlab	asSlabs[] =
	{
		{Sum(psLegs->sHips, Scale(sUp, -.14)), psWearer->psBuild->fHips + .30 + fWide, .46 + fDeep},
		{Sum(psLegs->sHips, Scale(sUp, fHigh)), psWearer->psBuild->fHips + .20 + fWide, .42 + fDeep},
	};
	pcFigure->Slabs(asSlabs, 2, uiTag, BB_Seat);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeThighs(CFigure* pcFigure, const SWearer* psWearer, float64 fHip, float64 fKnee, uint8 uiTag, float64 fTo, uint8 uiBare)
{
	const SLegJoints*	psLeg;
	uint16				uiSide;
	int32				iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		uiSide = gauiSideBones[iSide];
		if (fTo < 1)
		{
			pcFigure->Limb(psLeg->sHip, psLeg->sKnee, .36, .29, uiBare, uiSide | BB_Thigh);
		}
		pcFigure->Limb(psLeg->sHip, Mix(psLeg->sHip, psLeg->sKnee, fTo), fHip, fKnee, uiTag, uiSide | BB_Leg);
		if (fTo > 1)
		{
			pcFigure->Limb(psLeg->sKnee, Mix(psLeg->sKnee, psLeg->sAnkle, .16), fKnee, fKnee * .97, uiTag, uiSide | BB_Knee);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Under a skirt.
//
//////////////////////////////////////////////////////////////////////////
void MakeBareThighs(CFigure* pcFigure, const SWearer* psWearer)
{
	const SLegJoints*	psLeg;
	int32				iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		pcFigure->Limb(psLeg->sHip, psLeg->sKnee, .34, .29, BT_Skin, gauiSideBones[iSide] | BB_Thigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetDownLeg(const SLegJoints* psLeg, float64 t)
{
	return (t <= 1) ? Mix(psLeg->sHip, psLeg->sKnee, t) : Mix(psLeg->sKnee, psLeg->sAnkle, t - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeSkirt(CFigure* pcFigure, const SWearer* psWearer, float64 fRadius, float64 fLow, float64 fFlare, float64 fWaist)
{
	SFloat64Vec3	sLeft;
	SFloat64Vec3	sRight;
	float64			t;
	float64			fAcross;
	float64			fThick;
	int32			i;
	int32			j;

	for (i = 0; i <= SKIRT_ROWS; i++)
	{
		t = fLow * i / SKIRT_ROWS;
		sLeft = GetDownLeg(&psWearer->psLegs->asSides[1], t);
		sRight = GetDownLeg(&psWearer->psLegs->asSides[0], t);
		fThick = fRadius + fFlare * t * .4;
		//Cloth is as long wherever it is, so what's between the legs isn't as far forward as they are.
		for (j = 0; j <= SKIRT_ACROSS; j++)
		{
			fAcross = (float64)j / SKIRT_ACROSS;
			pcFigure->Ball(Sum(Mix(sLeft, sRight, .06 + fAcross * .88), Vec(0, (fAcross - .5) * fFlare * t, 0)), fThick * .86, BT_Cloth, BB_Skirt, t / fLow);
		}
	}
	MakeSeat(pcFigure, psWearer, BT_Cloth, fWaist, fWaist * .5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetUpTrunk(const SWearer* psWearer, const SFloat64Vec3& p)
{
	float64	fFrom;
	float64	fTo;

	fFrom = psWearer->psArms->GetTrunk(0).z;
	fTo = psWearer->psArms->GetTrunk(1).z;
	return (fabs(fTo - fFrom) > .5) ? (p.z - fFrom) / PyGreater(.2, fTo - fFrom) : .5;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsInFront(const SFigurePoint* psPoint, float64 fHalf)
{
	return (psPoint->n.x > .25) && (fabs(psPoint->p.y) < fHalf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsBelt(const SWearer* psWearer, const SFloat64Vec3& p)
{
	return (p.z > psWearer->psLegs->sHips.z + .16) && (fabs(psWearer->psLegs->fLean) < 40);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 MarkMesh(const SFloat64Vec3& p)
{
	return (PyRemainder((int32)floor(p.z * 6) + (int32)floor((p.x - p.y) * 6), 2) != 0) ? BT_Skin : BT_Dark;
}

