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
#include "PartMender.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define SKIRT_SHADES	4
#define NUM_SKIRTS		4
#define LEAST_HIPS		12


//Its cloth from dark to light, how many pleats go across it, its hem, and whether what's under it is their own legs in shoes.
struct SSkirt
{
	EPaintedPerson	ePerson;
	SPaint			asCloth[SKIRT_SHADES];
	int32			iPleats;
	bool			bHem;
	SPaint			sHem;
	bool			bShoes;
};


static const SSkirt	gasSkirts[NUM_SKIRTS] =
{
	{PN_Teenager,		{{14, 15, 22}, {29, 31, 43}, {44, 47, 62}, {62, 66, 84}},	5, false,	{},				false},
	{PN_Operator,		{{15, 15, 28}, {27, 27, 46}, {38, 38, 64}, {52, 55, 82}},	0, false,	{},				true},
	{PN_Grandmother,	{{18, 26, 32}, {33, 43, 49}, {51, 62, 66}, {70, 83, 85}},	4, false,	{},				true},
	{PN_Singer,			{{38, 10, 28}, {66, 20, 46}, {98, 34, 66}, {126, 50, 84}},	3, true,	{66, 72, 88},	true},
};
static const SPaint	gasShoe[SKIRT_SHADES] = {{8, 9, 14}, {20, 21, 32}, {34, 37, 54}, {52, 57, 78}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose GetMendedGait(int32 iGait)
{
	return (iGait == 0) ? FP_Walking : FP_Running;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsWhole(EPaintedPerson ePerson)
{
	return (PN_Suitwoman <= ePerson) && (ePerson <= PN_Gangman2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SSkirt* FindSkirt(EPaintedPerson ePerson)
{
	for (const SSkirt& s : gasSkirts)
	{
		if (s.ePerson == ePerson)
		{
			return &s;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool HasSkirt(EPaintedPerson ePerson)
{
	return FindSkirt(ePerson) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CListOf<CPointSet> GetBits(const CPointSet& cPoints)
{
	CPointSet	cSet;

	cSet.AddAll(cPoints);
	return SortedPieces(cSet);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void RemoveBits(CGamePixels* pcPixels, size uiLeast)
{
	CListOf<CPointSet>	cBits;
	size				ui;

	cBits = GetBits(pcPixels->GetPoints());
	for (ui = 0; ui + 1 < cBits.Num(); ui++)
	{
		if (cBits[ui].Num() < uiLeast)
		{
			for (const SPoint& s : cBits[ui])
			{
				pcPixels->Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsAnyNear(const CLimbPixels& cPixels, const SPoint& sAt, int32 iMost, uint32 uiLimbs)
{
	const SLimbPixel*	psPixel;

	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > iMost)
		{
			return false;
		}
		psPixel = cPixels.Get(sAt + s.sOff);
		if ((psPixel != NULL) && ((LIMB_BIT(psPixel->uiLimb) & uiLimbs) != 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::Init(EPaintedPerson ePerson, SGamePerson* psFront, SGamePerson* psBack)
{
	int32	i;

	mePerson = ePerson;
	mapsGame[0] = psFront;
	mapsGame[1] = psBack;
	mbBack = false;
	mpsGame = psFront;
	mpsPainted = new SLimbSteps[FIGURE_SIDES * GAITS];
	mpsLowered = new SLimbSteps;
	for (i = 0; i < FIGURE_SIDES * GAITS; i++)
	{
		DrawLimbSteps(&mpsPainted[i], ePerson, GetMendedGait(i % GAITS), i / GAITS != 0, false);
	}
	DrawLimbSteps(mpsLowered, ePerson, FP_Walking, true, true);
	mbBareHands = IsMostlyBare(&mpsPainted[0], &mpsPainted[1]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::Kill(void)
{
	delete mpsLowered;
	delete[] mpsPainted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SLimbSteps* CPartMender::GetPainted(int32 iGait) const
{
	return &mpsPainted[(mbBack ? GAITS : 0) + iGait];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SLimbSteps* CPartMender::GetShown(int32 iGait) const
{
	return (mbBack && (iGait == 0)) ? mpsLowered : GetPainted(iGait);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels* CPartMender::GetPart(int32 iGait, int32 iStep, ECutPart ePart) const
{
	return &mpsGame->Get(GetMendedGait(iGait), iStep)->ac[ePart];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPartMender::GetTopAt(int32 iGait, int32 iStep) const
{
	return mpsGame->Get(GetMendedGait(iGait), iStep)->sJoints.sHips + SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPartMender::GetTopNear(int32 iGait, int32 iStep) const
{
	return mpsGame->Get(GetMendedGait(iGait), iStep)->sJoints.iHips;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPartMender::FindBareArms(void) const
{
	int32	aiAll[LB_Max];
	int32	aiBare[LB_Max];
	uint32	uiBare;
	int32	iGait;
	int32	i;

	memset(aiAll, 0, sizeof(aiAll));
	memset(aiBare, 0, sizeof(aiBare));
	for (iGait = 0; iGait < GAITS; iGait++)
	{
		for (const SLimbFigure& sFigure : GetPainted(iGait)->as)
		{
			for (const SPixelOf<SLimbPixel>& s : sFigure.ac[CP_Top])
			{
				aiAll[s.t.uiLimb]++;
				aiBare[s.t.uiLimb] += IsBare(s.t.uiTag);
			}
		}
	}
	uiBare = 0;
	for (i = 0; i < LB_Max; i++)
	{
		if ((IsArm((uint8)i) || IsHand((uint8)i)) && (aiBare[i] > .8 * aiAll[i]))
		{
			uiBare |= LIMB_BIT(i);
		}
	}
	return uiBare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint ToneOf(const SPaint* asTones, int32 iTones, float64 fBright)
{
	return asTones[Greater(0, Lesser(iTones - 1, (int32)(fBright * iTones * 1.02)))];
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of the cloth, that's from xLeft to xRight on its row.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetSkirtPaint(const SSkirt* psSkirt, const SPixelOf<SLimbPixel>& s, int32 xLeft, int32 xRight, bool bLowest)
{
	SPaint	sHem;
	float64	fAcross;
	int32	i;

	if ((s.t.uiTag == BT_Trim) && psSkirt->bHem)
	{
		sHem = psSkirt->sHem;
		return (s.t.fBright > .45) ? sHem : Rgb(sHem.r * 6 / 10, sHem.g * 6 / 10, sHem.b * 6 / 10);
	}
	fAcross = (s.x - xLeft + .5) / (xRight - xLeft + 1);
	i = Greater(0, Lesser(3, (int32)(s.t.fBright * 4.1)));
	if ((psSkirt->iPleats != 0) && (PyMod(fAcross * psSkirt->iPleats, 1) < .34) && (s.t.uiLimb == LB_Skirt))
	{
		i--;
	}
	if ((s.x == xRight) || (bLowest && !psSkirt->bHem))
	{
		i = Lesser(i, 1) - (s.x == xRight);
	}
	return psSkirt->asCloth[(s.t.uiTag == BT_Dark) ? 0 : Greater(0, i)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MakeSkirtStep(const SSkirt* psSkirt, const SLimbFigure* psFigure, const SLimbSamples& sSamples, CGamePixels* pcLegs)
{
	static const float64	afLights[] = {.52, .72, .88, .98};
	const CLimbPixels*		pcFigure;
	int32					aaiRows[PAINTED_HIGH][2];
	CGamePixels				cLegs;
	CPointSet				cCloth;
	SLimbColour				sColour;
	SPaint					sPaint;
	SPoint					sAt;
	uint8					uiWhose;
	int32					i;

	pcFigure = &psFigure->ac[CP_Legs];
	for (i = 0; i < PAINTED_HIGH; i++)
	{
		aaiRows[i][0] = PAINTED_WIDE;
		aaiRows[i][1] = -1;
	}
	for (const SPixelOf<SLimbPixel>& s : *pcFigure)
	{
		if (((s.t.uiLimb == LB_Skirt) || (s.t.uiLimb == LB_Seat)) && (s.t.uiTag != BT_Skin))
		{
			cCloth.Add(s.x - FIGURE_FEET_X, s.y - FIGURE_FEET_Y);
			aaiRows[s.y][0] = Lesser(aaiRows[s.y][0], s.x);
			aaiRows[s.y][1] = Greater(aaiRows[s.y][1], s.x);
		}
	}
	for (const SPixelOf<SLimbPixel>& s : *pcFigure)
	{
		sAt = s.At() - SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
		uiWhose = PW_Own;
		if (cCloth.Has(sAt))
		{
			sPaint = GetSkirtPaint(psSkirt, s, aaiRows[s.y][0], aaiRows[s.y][1], !pcFigure->Has(s.x, s.y + 1));
		}
		else if (psSkirt->bShoes && ((s.t.uiTag == BT_Skin) || (s.t.uiTag == BT_Shin)))
		{
			sPaint = Darken(gasSkins[gasPaintedPeople[mePerson].eSkin], afLights[Greater(0, Lesser(3, (int32)(s.t.fBright * 4.1)))]);
			uiWhose = PW_Skin;
		}
		else
		{
			sPaint = ToneOf(gasShoe, SKIRT_SHADES, s.t.fBright);
			if (!psSkirt->bShoes)
			{
				sColour = FindPainted(sSamples.ac[s.t.uiLimb], GetOnLimb(s.t, psFigure));
				if (sColour.bFound && (sColour.uiWhose != PW_Skin) && (sColour.sPaint.r <= sColour.sPaint.b + 30))
				{
					sPaint = sColour.sPaint;
				}
			}
		}
		cLegs.Set(sAt, {sPaint, uiWhose, ClampNear(128 + GetGameNear(s.t.fNear, s.y))});
	}
	Settle(&cLegs, cCloth);
	*pcLegs = cLegs;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MakeSkirt(const SSkirt* psSkirt)
{
	SLimbSamples	sSamples;
	int32			iGait;
	int32			iStep;

	for (iGait = 0; iGait < GAITS; iGait++)
	{
		if (!psSkirt->bShoes)
		{
			sSamples = TakeSamples(mePerson, mpsGame, GetPainted(iGait), GetMendedGait(iGait), CP_Legs);
		}
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			MakeSkirtStep(psSkirt, GetPainted(iGait)->Get(iStep), sSamples, GetPart(iGait, iStep, CP_Legs));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::FillHipsStep(int32 iGait, int32 iStep)
{
	const CLimbPixels*	pcFigure;
	const CGamePixels*	pcTop;
	CGamePixels*		pcLegs;
	const SGamePaint*	psTop;
	const SLimbPixel*	psFigure;
	CPoints				cHidden;
	CPaints				cCloth;
	SPaint				sPaint;
	SPoint				sFeet;
	SPoint				sTopAt;
	size				uiFrom;
	size				uiTo;

	sFeet = {FIGURE_FEET_X, FIGURE_FEET_Y};
	sTopAt = GetTopAt(iGait, iStep) - sFeet;
	pcFigure = &GetPainted(iGait)->Get(iStep)->ac[CP_Legs];
	pcLegs = GetPart(iGait, iStep, CP_Legs);
	pcTop = GetPart(iGait, iStep, CP_Top);
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		psTop = pcTop->Get(s.At() - sTopAt);
		psFigure = pcFigure->Get(s.At() + sFeet);
		if ((psTop != NULL) && (psTop->iNear + GetTopNear(iGait, iStep) > s.t.iNear))
		{
			cHidden.Add(s.At());
		}
		else if ((psFigure != NULL) && ((LIMB_BIT(psFigure->uiLimb) & SEAT_BITS) != 0) && (s.t.uiWhose != PW_Skin) && (Spread(s.t.sPaint) < 70))
		{
			cCloth.Add(s.t.sPaint);
		}
	}
	if (cCloth.Num() < LEAST_HIPS)
	{
		return;
	}
	cCloth.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
	uiFrom = cCloth.Num() / 10;
	uiTo = cCloth.Num() * 9 / 10;
	cCloth = cCloth.Slice(uiFrom, (uiTo > uiFrom + 4) ? uiTo : uiFrom + 4);
	for (const SPoint& s : cHidden)
	{
		psFigure = GetNearest(*pcFigure, s + sFeet, ALL_NEAR);
		if ((psFigure == NULL) || ((LIMB_BIT(psFigure->uiLimb) & SEAT_BITS) == 0) || (psFigure->uiTag == BT_Skin))
		{
			continue;
		}
		sPaint = ToneOf(cCloth.begin(), (int32)cCloth.Num(), PyLesser(.99, psFigure->fBright));
		if (psFigure->uiTag == BT_Dark)
		{
			sPaint = Rgb(sPaint.r * 5 / 10, sPaint.g * 5 / 10, sPaint.b * 5 / 10);
		}
		pcLegs->Set(s, {sPaint, PW_Own, pcLegs->Get(s)->iNear});
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::FillHips(void)
{
	int32	iGait;
	int32	iStep;

	for (iGait = 0; iGait < GAITS; iGait++)
	{
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			FillHipsStep(iGait, iStep);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendSide(void)
{
	static const int32		aiPilotSteps[] = {5, 4, 6};
	static const int32		aiMedicSteps[] = {1, 3, 5, 7};
	const SPaintedPerson*	psPerson;
	bool					bOnePiece;
	bool					bMadeWhole;
	int32					iGait;

	psPerson = &gasPaintedPeople[mePerson];
	bOnePiece = psPerson->Is(PG_Bather) || psPerson->IsOnePiece();
	bMadeWhole = mbBack && IsWhole(mePerson);
	if (HasSkirt(mePerson))
	{
		MakeSkirt(FindSkirt(mePerson));
	}
	else if (!bOnePiece)
	{
		FillHips();
	}
	if (!psPerson->Is(PG_Gang) && !bMadeWhole)
	{
		MakeArms();
	}
	if (bMadeWhole)
	{
		for (iGait = 0; iGait < GAITS; iGait++)
		{
			DressLimbs(mpsGame, mePerson, GetMendedGait(iGait), GetPainted(iGait), GetShown(iGait));
		}
		return;
	}
	if (!psPerson->Is(PG_Bather | PG_Gang) && (mePerson != PN_Meshwoman) && (mePerson != PN_Meshman) && (mePerson != PN_Meshwoman2))
	{
		MendHands();
	}
	//The coatwoman's back is painted that way all the same.
	if ((mePerson == PN_Coatwoman) ? mbBack : !bOnePiece)
	{
		MendTrunk();
	}
	if (mbBack && (mePerson == PN_Pilot))
	{
		MendSame(LB_LeftArm, 1, aiPilotSteps, 3);
	}
	if (mbBack && (mePerson == PN_Medicman))
	{
		MendSame(LB_Body, 0, aiMedicSteps, 4);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::Mend(const CPointSet* acNecks, const CPointSet* acHung, CNearMap* acBacks)
{
	int32	iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		mbBack = iSide != 0;
		mpsGame = mapsGame[iSide];
		MendSide();
		RemoveLoose();
		MendNeck(acNecks[iSide]);
		if (!mbBack)
		{
			MendChest();
		}
		FindBack(&acBacks[iSide], acHung[iSide]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void HangHair(CGamePixels* pcHead, const CNearMap& cBack)
{
	const int32*	piBack;

	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		piBack = cBack.Get(s.At());
		if ((s.t.uiWhose == PW_Hair) && (s.y >= 1) && (piBack != NULL))
		{
			s.t.iNear = Greater(s.t.iNear, Lesser(255, *piBack + 1));
		}
	}
}

