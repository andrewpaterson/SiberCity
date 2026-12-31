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
#include "LimbFigure.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define LOW_UPPER	11			//From behind, an arm that swung ahead went straight out, as they're looked at along it.  It hangs lower: how far each half of it goes.
#define LOW_FORE	15
#define TRUNK_THICK	.45			//Of the shoulders' width.
#define HAND_FROM	.9			//How far down a forearm its hand is.
#define ALONG_SCALE	(7.07 * .87)
#define MOST_UNFIT	3


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsArm(uint8 uiLimb)
{
	return (uiLimb == LB_LeftArm) || (uiLimb == LB_RightArm);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsHand(uint8 uiLimb)
{
	return (uiLimb == LB_LeftHand) || (uiLimb == LB_RightHand);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsBare(uint8 uiTag)
{
	return (uiTag == BT_Skin) || (uiTag == BT_Mesh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void LowerArms(SFigureArms* psArms, const SFigureBuild* psBuild, int32 iFrame, float64 fLean)
{
	SArmJoints*	psArm;
	float64		fWave;
	float64		fSwing;
	float64		fUpper;
	float64		fFore;
	int32		i;
	int32		y;

	fWave = cos(iFrame * FIGURE_PI / 4);
	for (i = 0; i < FIGURE_SIDES; i++)
	{
		y = gaiSides[i];
		fSwing = -y * fWave;
		if (fSwing <= 0)
		{
			continue;
		}
		psArm = &psArms->asSides[i];
		fUpper = fSwing * LOW_UPPER + 2;
		fFore = 16 + (LOW_FORE - 16) * -y * fWave;
		psArm->sElbow = Sum(psArm->sShoulder, HangBone(psBuild->fUpper, fUpper + fLean * .4, 9 * y));
		psArm->sHand = Sum(psArm->sElbow, HangBone(psBuild->fFore, fUpper + fFore + fLean * .4, -5 * y));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The limb a bone's on, or LB_None for what's worn on whichever it's nearest.
//
//////////////////////////////////////////////////////////////////////////
ELimb GetLimb(ECutPart ePart, uint16 uiBone)
{
	uint8	uiBonePart;
	bool	bLeft;

	uiBonePart = GetBonePart(uiBone);
	if (((uiBone & WORN_BONE) != 0) || (uiBone == BB_Pad) || (uiBone == BB_Pocket))
	{
		return LB_None;
	}
	bLeft = (uiBone & LEFT_BONE) != 0;
	if (ePart == CP_Top)
	{
		if ((uiBone & (LEFT_BONE | RIGHT_BONE)) == 0)
		{
			return LB_Body;
		}
		switch (uiBonePart)
		{
		case BB_Fore:
		case BB_Hand:	return bLeft ? LB_LeftHand : LB_RightHand;
		case BB_Upper:
		case BB_Sleeve:	return bLeft ? LB_LeftArm : LB_RightArm;
		default:		return LB_Body;
		}
	}
	if ((uiBone & (LEFT_BONE | RIGHT_BONE)) == 0)
	{
		return (uiBonePart == BB_Skirt) ? LB_Skirt : LB_Seat;
	}
	switch (uiBonePart)
	{
	case BB_Foot:	return bLeft ? LB_LeftFoot : LB_RightFoot;
	case BB_Shin:
	case BB_Boot:	return bLeft ? LB_LeftShin : LB_RightShin;
	default:		return bLeft ? LB_LeftThigh : LB_RightThigh;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetOffBone(const SFloat64Vec3& p, const SLimbEnds& sEnds)
{
	SFloat64Vec3	d;
	float64			t;

	d = Less(sEnds.sTo, sEnds.sFrom);
	t = PyGreater(0, PyLesser(1, Dot(Less(p, sEnds.sFrom), d) / Dot(d, d)));
	return Length(Less(p, Sum(sEnds.sFrom, Scale(d, t))));
}


//////////////////////////////////////////////////////////////////////////
//
// Off the trunk's own thickness it's on whichever limb is nearest.
//
//////////////////////////////////////////////////////////////////////////
static ELimb FindNearestLimb(const SLimbFigure* psFigure, ECutPart ePart, const SFloat64Vec3& p, const SFigureBuild* psBuild)
{
	static const ELimb	aaeLimbs[][6] = {{LB_LeftFoot, LB_LeftShin, LB_LeftThigh, LB_RightFoot, LB_RightShin, LB_RightThigh}, {LB_LeftArm, LB_LeftHand, LB_RightArm, LB_RightHand, LB_None, LB_None}};
	ELimb				eNearest;
	float64				fNearest;
	float64				f;

	eNearest = LB_None;
	fNearest = 1e30;
	if (ePart == CP_Top)
	{
		eNearest = LB_Body;
		fNearest = PyGreater(0, GetOffBone(p, psFigure->as[LB_Body]) - psBuild->fShoulders * TRUNK_THICK);
	}
	for (ELimb eLimb : aaeLimbs[(ePart == CP_Top) ? 1 : 0])
	{
		if (eLimb == LB_None)
		{
			break;
		}
		f = GetOffBone(p, psFigure->as[eLimb]);
		if (f < fNearest)
		{
			fNearest = f;
			eNearest = eLimb;
		}
	}
	return eNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FindEnds(SLimbFigure* psDest, const SPaintedPose* psPose)
{
	const SLegJoints*	psLeg;
	const SArmJoints*	psArm;

	psLeg = &psPose->sLegs.asSides[0];
	psDest->as[LB_RightThigh] = {psLeg->sHip, psLeg->sKnee};
	psDest->as[LB_RightShin] = {psLeg->sKnee, psLeg->sAnkle};
	psDest->as[LB_RightFoot] = {psLeg->sAnkle, psLeg->sToe};
	psLeg = &psPose->sLegs.asSides[1];
	psDest->as[LB_LeftThigh] = {psLeg->sHip, psLeg->sKnee};
	psDest->as[LB_LeftShin] = {psLeg->sKnee, psLeg->sAnkle};
	psDest->as[LB_LeftFoot] = {psLeg->sAnkle, psLeg->sToe};
	psArm = &psPose->sArms.asSides[0];
	psDest->as[LB_RightArm] = {psArm->sShoulder, psArm->sElbow};
	psDest->as[LB_RightHand] = {psArm->sElbow, psArm->sHand};
	psArm = &psPose->sArms.asSides[1];
	psDest->as[LB_LeftArm] = {psArm->sShoulder, psArm->sElbow};
	psDest->as[LB_LeftHand] = {psArm->sElbow, psArm->sHand};
	psDest->as[LB_Body] = {psPose->sLegs.sHips, psPose->sArms.GetTrunk(1.0)};
	psDest->as[LB_Seat] = {psPose->sLegs.sHips, psPose->sLegs.sHips};
	psDest->as[LB_Skirt] = psDest->as[LB_Seat];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawLimbs(SLimbFigure* psDest, EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack, bool bLowered)
{
	const SPaintedPerson*	psPerson;
	const SFigureBuild*		psBuild;
	SPaintedPose			sPose;
	CPlacedPixels			cSlot;
	CLimbPixels*			pcPart;
	const SLimbPixel*		psThere;
	ECutPart				ePart;
	ELimb					eLimb;
	int32					iSlot;

	psPerson = &gasPaintedPeople[ePerson];
	psBuild = psPerson->GetBuild();
	PosePainted(&sPose, psPerson, ePose, iStep - 1);
	if (bLowered && bBack && (ePose == FP_Walking))
	{
		LowerArms(&sPose.sArms, psBuild, iStep - 1, sPose.sLegs.fLean);
	}
	psDest->bBack = bBack;
	FindEnds(psDest, &sPose);
	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		cSlot = CPlacedPixels();
		DrawPlacedSlot(&cSlot, psPerson, (EWardrobeSlot)iSlot, &sPose, bBack);
		ePart = GetPartOf((EWardrobeSlot)iSlot);
		pcPart = &psDest->ac[ePart];
		for (const SPixelOf<SPlacedPixel>& s : cSlot)
		{
			psThere = pcPart->Get(s.At());
			if ((psThere == NULL) || (s.t.fNear > psThere->fNear))
			{
				eLimb = GetLimb(ePart, s.t.uiBone);
				pcPart->Set(s.At(), {(uint8)eLimb, s.t.uiTag, s.t.fBright, s.t.fNear, s.t.sAt});
			}
		}
	}
	for (ECutPart e : {CP_Legs, CP_Top})
	{
		for (SPixelOf<SLimbPixel>& s : psDest->ac[e])
		{
			if (s.t.uiLimb == LB_None)
			{
				s.t.uiLimb = (uint8)FindNearestLimb(psDest, e, s.t.sAt, psBuild);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawLimbSteps(SLimbSteps* psDest, EPaintedPerson ePerson, EFigurePose ePose, bool bBack, bool bLowered)
{
	int32	i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		DrawLimbs(&psDest->as[i], ePerson, ePose, i + 1, bBack, bLowered);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SOnLimb GetOnLimb(const SLimbPixel& sPixel, const SLimbFigure* psFigure)
{
	SLimbEnds		sEnds;
	SFloat64Vec3	d;
	SFloat64Vec3	sSeen;
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sTo;
	float64			t;
	float64			u;
	float64			v;
	float64			fLong;

	sEnds = psFigure->as[sPixel.uiLimb];
	sSeen = GetOnScreen(sPixel.sAt, psFigure->bBack);
	if ((sPixel.uiLimb == LB_Body) || (sPixel.uiLimb == LB_Seat) || (sPixel.uiLimb == LB_Skirt))
	{
		//The trunk hardly turns, so it's as it was, from the neck; and so are the hips.
		sFrom = GetOnScreen(sEnds.sTo, psFigure->bBack);
		return {sSeen.y - sFrom.y, sSeen.x - sFrom.x};
	}
	d = Less(sEnds.sTo, sEnds.sFrom);
	t = Dot(Less(sPixel.sAt, sEnds.sFrom), d) / Length(d);
	sFrom = GetOnScreen(sEnds.sFrom, psFigure->bBack);
	sTo = GetOnScreen(sEnds.sTo, psFigure->bBack);
	u = sTo.x - sFrom.x;
	v = sTo.y - sFrom.y;
	fLong = PyHypot(u, v);
	if (fLong < 1.5)
	{
		u = 0;
		v = 1;
		fLong = 1;
	}
	//From the bone's line, not from where its joint is.
	return {t * 7.07 * .87, ((sSeen.x - sFrom.x) * v - (sSeen.y - sFrom.y) * u) / fLong};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointSet FindHand(const CLimbPixels& cTop, const SLimbFigure* psFigure, ELimb eHand)
{
	CPointSet		cHand;
	SFloat64Vec3	d;
	float64			fLong;

	d = Less(psFigure->as[eHand].sTo, psFigure->as[eHand].sFrom);
	fLong = Dot(d, d);
	for (const SPixelOf<SLimbPixel>& s : cTop)
	{
		if ((s.t.uiLimb == eHand) && (Dot(Less(s.t.sAt, psFigure->as[eHand].sFrom), d) >= HAND_FROM * fLong))
		{
			cHand.Add(s.At());
		}
	}
	return cHand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint FindFit(const CPointSet& a, const CPointSet& b)
{
	SPoint	sBest;
	float64	fBest;
	float64	f;
	int32	iBoth;
	int32	x;
	int32	y;

	sBest = {0, 0};
	fBest = -1e30;
	for (x = -MOST_UNFIT; x <= MOST_UNFIT; x++)
	{
		for (y = -MOST_UNFIT; y <= MOST_UNFIT; y++)
		{
			iBoth = 0;
			for (const SPoint& s : b)
			{
				iBoth += a.Has(s.x + x, s.y + y);
			}
			f = iBoth - .5 * (abs(x) + abs(y));
			if (f >= fBest)
			{
				fBest = f;
				sBest = {x, y};
			}
		}
	}
	return sBest;
}

