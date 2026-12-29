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
#include "GameParts.h"
#include "PersonCutout.h"
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define LYING_REACH		3
#define SURE_SKIN		26		//How unlike a hat's or hair's colours skin beside it has to be.


static const ECutPart	gaeLyingOrder[CP_Max] = {CP_Legs, CP_Top, CP_Pack, CP_Head};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetGameNear(float64 fNear, int32 y)
{
	return PyRound((fNear + .08333 * (y + .5 - FIGURE_FEET_Y)) / .82073 * PERSON_NEAR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 ClampNear(int32 iNear)
{
	return Greater(1, Lesser(255, iNear));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGameJoints GetPlace(const SFloat64Vec3& sFrom, bool bBack, float64 fTurn)
{
	SFloat64Vec3	sAt;
	SFloat64Vec3	sSeen;

	sAt = TurnRound(sFrom, fTurn);
	sSeen = GetOnScreen(sAt, bBack);
	return {{PyRound(sSeen.x), PyRound(sSeen.y)}, PyRound((bBack ? -1 : 1) * (sAt.x + sAt.y) * PERSON_NEAR), {0, 0}, 0};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose GetFramePose(int32 iFrame)
{
	int32	iPose;

	if (iFrame >= FP_Max - 2)
	{
		return (iFrame >= FP_Max - 2 + FIGURE_STEPS) ? FP_Running : FP_Walking;
	}
	iPose = iFrame;
	iPose += iPose >= FP_Walking;
	iPose += iPose >= FP_Running;
	return (EFigurePose)iPose;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetFrameStep(int32 iFrame)
{
	return (iFrame < FP_Max - 2) ? 0 : (iFrame - (FP_Max - 2)) % FIGURE_STEPS + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindFrame(EFigurePose ePose, int32 iStep)
{
	if (iStep != 0)
	{
		return FP_Max - 2 + ((ePose == FP_Running) ? FIGURE_STEPS : 0) + iStep - 1;
	}
	return ePose - (ePose > FP_Walking) - (ePose > FP_Running);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGameFrame* SGamePerson::Get(EFigurePose ePose, int32 iStep)
{
	return &as[FindFrame(ePose, iStep)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGameFrame* SGamePerson::Get(EFigurePose ePose, int32 iStep) const
{
	return &as[FindFrame(ePose, iStep)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, float64 fTurn)
{
	mfTurn = fTurn;
	mpcPaintings = pcPaintings;
	mePerson = ePerson;
	mbBack = bBack;
	msSkin = gasSkins[gasPaintedPeople[ePerson].eSkin];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGameParts::IsGang(void) const
{
	return gasPaintedPeople[mePerson].Is(PG_Gang);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of two that are as like it as each other goes first.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSeenBefore(const SSeenPaint* psA, const SSeenPaint* psB)
{
	static const int32	aiByName[CP_Max] = {1, 3, 2, 0};

	if (psA->uiPart != psB->uiPart)
	{
		return aiByName[psA->uiPart] < aiByName[psB->uiPart];
	}
	if (!IsSame(psA->sPaint, psB->sPaint))
	{
		return (psA->sPaint.r != psB->sPaint.r) ? (psA->sPaint.r < psB->sPaint.r) : (psA->sPaint.g != psB->sPaint.g) ? (psA->sPaint.g < psB->sPaint.g) : (psA->sPaint.b < psB->sPaint.b);
	}
	return psA->fNear < psB->fNear;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SSeenPaint FindSeen(const CSeenPixels& cSeen, const SPoint& sAt, const SPaint& sPaint)
{
	const SSeenPaint*	psSeen;
	const SSeenPaint*	psBest;
	float64				fBest;
	float64				f;
	int32				x;
	int32				y;

	psBest = NULL;
	fBest = 0;
	for (x = -LYING_REACH; x <= LYING_REACH; x++)
	{
		for (y = -LYING_REACH; y <= LYING_REACH; y++)
		{
			psSeen = cSeen.Get(sAt.x + x, sAt.y + y);
			if (psSeen == NULL)
			{
				continue;
			}
			f = Far(psSeen->sPaint, sPaint) * .4 + (x * x + y * y) * 14;
			if ((psBest == NULL) || (f < fBest) || ((f == fBest) && IsSeenBefore(psSeen, psBest)))
			{
				psBest = psSeen;
				fBest = f;
			}
		}
	}
	return (psBest == NULL) ? SSeenPaint{CP_Top, {}, 0} : *psBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBesideSkin(const CNearPixels& cModel, const SPoint& sAt, const CPaints& cSkins)
{
	const SNearPaint*	psNear;
	int32				i;

	for (i = 0; i < 9; i++)
	{
		psNear = cModel.Get(sAt.x + i / 3 - 1, sAt.y + i % 3 - 1);
		if ((psNear != NULL) && HasPaint(cSkins, psNear->sPaint))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They were painted whole, so they're matched whole.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::CutLying(SCutPerson* psDest, const CPixels& cPixels) const
{
	SPaintedPerson	sBare;
	SPersonModel	sModel;
	CSeenPixels		cSeen;
	CPixels			cBare;
	CSlotMap		cParts;
	CPaints			cSkins;
	CPaints			cPalette;
	SSeenPaint		sSeen;
	SCutPart*		psPart;
	SPoint			sAt;
	const uint8*	puiPart;
	float64			fNear;
	int32			i;

	sBare = gasPaintedPeople[mePerson];
	sBare.szPack = NULL;
	sBare.uiWorn &= ~(WN_Bag | WN_BackBox);
	sModel = MakeModel(&sBare, FP_Lying, 0, mbBack);
	cSeen = GetSeen(sModel);
	cBare = RemoveOutline(cPixels);
	psDest->sMoved = FindMoved(cBare, cSeen);
	cSkins = GetPaints(GetShades(mePerson, WS_Top, BT_Skin));
	for (const SPixelOf<SPaint>& s : cBare)
	{
		sSeen = FindSeen(cSeen, s.At() - psDest->sMoved, s.t);
		cParts.Set(s.At(), sSeen.uiPart);
		psPart = &psDest->as[sSeen.uiPart];
		psPart->cPixels.Set(s.At(), {s.t, sSeen.fNear});
		if ((sSeen.uiPart <= CP_Top) && (s.t.r > s.t.g + 14) && (s.t.g >= s.t.b - 4) && !IsShirt(mePerson, s.t) && IsBesideSkin(sModel.ac[sSeen.uiPart], s.At() - psDest->sMoved, cSkins))
		{
			psPart->cSkin.Add(s.At());
		}
	}
	cPalette = GetPalette(mpcPaintings, mePerson);
	for (i = 0; i < CP_Max; i++)
	{
		for (const SPixelOf<SNearPaint>& s : sModel.ac[i])
		{
			sAt = s.At() + psDest->sMoved;
			puiPart = cParts.Get(sAt);
			if ((puiPart != NULL) && (*puiPart != i))
			{
				fNear = psDest->as[*puiPart].cPixels.Get(sAt)->fNear - .05;
				psDest->as[i].cPixels.Set(sAt, {Nearest(s.t.sPaint, cPalette), PyLesser(s.t.fNear, fNear)});
				if (HasPaint(cSkins, s.t.sPaint))
				{
					psDest->as[i].cSkin.Add(sAt);
				}
			}
		}
	}
	psDest->sHead = GetHeadJoint(mePerson, FP_Lying, 0, mbBack) + psDest->sMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint Relight(const SPaint& sPaint, const SPaint& sTo, const SPaint& sOf)
{
	return Rgb(Lesser(255, PyRound((float64)(sPaint.r * sTo.r) / sOf.r)), Lesser(255, PyRound((float64)(sPaint.g * sTo.g) / sOf.g)), Lesser(255, PyRound((float64)(sPaint.b * sTo.b) / sOf.b)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::PutShavedHeadOn(SCutPerson* psCut, const CNearPixels& cCollar) const
{
	SCutPart*			psHead;
	const SNearPaint*	psWas;
	const SNearPaint*	psCollar;
	CPixels				cShaved;
	SPaint				sPaint;
	SPaint				sOf;
	SPoint				sAt;
	int32				yChin;

	psHead = &psCut->as[CP_Head];
	sOf = gasSkins[gasPaintedPeople[PN_Bruiser].eSkin];
	cShaved = GetHead(mpcPaintings, PN_Bruiser, mbBack);
	yChin = cShaved.GetLow() - 3;
	for (const SPixelOf<SPaint>& s : cShaved)
	{
		//Theirs are held a little to the left of it.
		sAt = psCut->sHead + s.At() - SPoint{(s.y <= yChin) ? 2 : 1, 0};
		if (SumOf(s.t) < 60)
		{
			continue;
		}
		sPaint = Relight(s.t, msSkin, sOf);
		psWas = psHead->cPixels.Get(sAt);
		if (psWas != NULL)
		{
			if (SumOf(psWas->sPaint) < 60)
			{
				psHead->cPixels.Set(sAt, {sPaint, psWas->fNear});
				psHead->cSkin.Add(sAt);
			}
		}
		else if (psCut->as[CP_Top].cPixels.Has(sAt))
		{
			psCollar = cCollar.Get(sAt);
			psHead->cPixels.Set(sAt, {sPaint, (psCollar != NULL) ? psCollar->fNear : psCut->as[CP_Top].cPixels.Get(sAt)->fNear - .3});
			psHead->cSkin.Add(sAt);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::OpenCollar(SCutPerson* psCut) const
{
	CNearPixels	cCollar;

	for (const SPixelOf<SNearPaint>& s : psCut->as[CP_Head].cPixels)
	{
		if ((s.y - psCut->sHead.y > -2) && (s.t.sPaint.r <= s.t.sPaint.b * 1.6))
		{
			cCollar.Set(s.At(), s.t);
		}
	}
	for (const SPixelOf<SNearPaint>& s : cCollar)
	{
		psCut->as[CP_Head].cPixels.Remove(s.At());
		psCut->as[CP_Top].cPixels.Set(s.At(), {s.t.sPaint, s.t.fNear + .3});
	}
	PutShavedHeadOn(psCut, cCollar);
	//It stands up behind the neck and not over the head, or there's hardly any of the head to be seen.
	for (SPixelOf<SNearPaint>& s : psCut->as[CP_Top].cPixels)
	{
		if ((s.y - psCut->sHead.y < 4) && (abs(s.x - psCut->sHead.x) < 10))
		{
			s.t.fNear -= 1.6;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::FillFists(const SCutPart* psTop, CNearPixels* pcHands, CPointSet* pcFists) const
{
	CPoints	cGaps;
	bool	bGaps;

	bGaps = true;
	while (bGaps)
	{
		cGaps.Empty();
		for (const SPixelOf<SNearPaint>& s : psTop->cPixels)
		{
			if (!pcFists->Has(s.At()) && (SumOf(s.t.sPaint) < 50) && ((pcFists->Has(s.x + 1, s.y) && pcFists->Has(s.x - 1, s.y)) || (pcFists->Has(s.x, s.y + 1) && pcFists->Has(s.x, s.y - 1))))
			{
				cGaps.Add(s.At());
			}
		}
		for (const SPoint& s : cGaps)
		{
			pcHands->Set(s, {Rgb(PyRound(msSkin.r * .72), PyRound(msSkin.g * .72), PyRound(msSkin.b * .72)), psTop->cPixels.Get(s)->fNear});
			pcFists->Add(s);
		}
		bGaps = !cGaps.IsEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::BrightenHands(SCutPart* psTop) const
{
	CNearPixels	cHands;
	CPointSet	cFists;
	SPaint		s;
	float64		f;
	float64		fBlue;
	bool		bSkin;

	for (const SPixelOf<SNearPaint>& sPixel : psTop->cPixels)
	{
		if (psTop->cSkin.Has(sPixel.At()))
		{
			cFists.Add(sPixel.At());
		}
	}
	for (const SPixelOf<SNearPaint>& sPixel : psTop->cPixels)
	{
		s = sPixel.t.sPaint;
		bSkin = psTop->cSkin.Has(sPixel.At());
		if ((SumOf(s) <= 115) || (fabs((float64)s.g / s.r - (float64)msSkin.g / msSkin.r) >= .13))
		{
			continue;
		}
		fBlue = (float64)s.b / s.r - (float64)msSkin.b / msSkin.r;
		if ((-.25 >= fBlue) || (fBlue >= .13) || (s.r <= s.b * 1.3) || (s.b >= s.g))
		{
			continue;
		}
		f = 1;
		if ((s.r > s.b * 1.45) || ((mePerson != PN_Gangman) && (mePerson != PN_Gangman2) && (mePerson != PN_Gangwoman2)))
		{
			f = PyGreater(1, .72 * SumOf(msSkin) / SumOf(s));
		}
		if (s.r > s.b * 1.6)
		{
			cFists.Add(sPixel.At());
		}
		if ((f > 1) || bSkin)
		{
			cHands.Set(sPixel.At(), {Rgb(Lesser(255, PyRound(s.r * f)), Lesser(255, PyRound(s.g * f)), Lesser(255, PyRound(s.b * f))), sPixel.t.fNear});
			cFists.Add(sPixel.At());
		}
	}
	if (IsGang())
	{
		FillFists(psTop, &cHands, &cFists);
	}
	for (const SPixelOf<SNearPaint>& sPixel : cHands)
	{
		psTop->cPixels.Set(sPixel.At(), sPixel.t);
		psTop->cSkin.Add(sPixel.At());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart the hues of two colours are.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHueApart(const SPaint& a, const SPaint& b)
{
	int32	iA;
	int32	iB;

	iA = Greater(1, SumOf(a));
	iB = Greater(1, SumOf(b));
	return fabs((float64)a.r / iA - (float64)b.r / iB) + fabs((float64)a.g / iA - (float64)b.g / iB) + fabs((float64)a.b / iA - (float64)b.b / iB);
}


//A pixel of the model's head.
struct SHeadPaint
{
	uint8	uiTag;		//EBodyTag.
	SPaint	sPaint;
};


//////////////////////////////////////////////////////////////////////////
//
// By the name of what it is, which is what goes first of two that are as like it as each other.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTagBefore(uint8 uiA, uint8 uiB)
{
	static const uint8	auiByName[] = {BT_Bag, BT_Cloth, BT_Dark, BT_Gap, BT_Gun, BT_Hair, BT_Light, BT_Mesh, BT_Metal, BT_Net, BT_Shin, BT_Skin, BT_Steel, BT_Trim, BT_Under};

	for (uint8 uiTag : auiByName)
	{
		if ((uiTag == uiA) || (uiTag == uiB))
		{
			return (uiTag == uiA) && (uiA != uiB);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPixelMap<SHeadPaint> DrawModelHead(EPaintedPerson ePerson, EFigurePose ePose, bool bBack, float64 fTurn)
{
	CPixelMap<SHeadPaint>	cHead;
	SPaintedPose			sPose;
	CFigurePicture			cPicture;
	SFigurePixel*			psPixel;
	int32					x;
	int32					y;
	size					ui;

	PosePainted(&sPose, &gasPaintedPeople[ePerson], ePose, 0);
	DrawPaintedSlot(&cPicture, &gasPaintedPeople[ePerson], WS_Head, &sPose, bBack, fTurn);
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		cHead.Set(x, y, {psPixel->uiTag, ShadeOf(GetShades(ePerson, WS_Head, psPixel->uiTag), psPixel->fBright)});
	}
	cPicture.Kill();
	return cHead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 FindHeadTag(const CPixelMap<SHeadPaint>& cModel, const SPoint& sAt, const SPaint& sPaint)
{
	const SHeadPaint*	psHead;
	float64				fBest;
	float64				f;
	uint8				uiTag;

	uiTag = BT_None;
	fBest = 0;
	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar >= 6)
		{
			break;
		}
		psHead = cModel.Get(sAt + s.sOff);
		if (psHead == NULL)
		{
			continue;
		}
		f = Far(psHead->sPaint, sPaint) * .5 + s.iFar * 12;
		if ((uiTag == BT_None) || (f < fBest) || ((f == fBest) && IsTagBefore(psHead->uiTag, uiTag)))
		{
			uiTag = psHead->uiTag;
			fBest = f;
		}
	}
	return uiTag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWhose(const CSlotMap& cWhose, const SPoint& sAt, EPaintWhose eWhose)
{
	const uint8*	puiWhose;

	puiWhose = cWhose.Get(sAt);
	return (puiWhose != NULL) && (*puiWhose == eWhose);
}


//////////////////////////////////////////////////////////////////////////
//
// It's beside skin, in its colours, and not in the hat's, the hair's or a lamp's.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::SpreadFace(const CNearPixels& cHead, CSlotMap* pcWhose) const
{
	static const uint8	auiTags[] = {BT_Cloth, BT_Light, BT_Hair};
	CPaints				cFace;
	CPaints				cNot;
	CPoints				cNew;
	bool				bNew;

	for (const SPixelOf<uint8>& s : *pcWhose)
	{
		if ((s.t == PW_Skin) && (SumOf(cHead.Get(s.At())->sPaint) > 200))
		{
			AddNew(&cFace, cHead.Get(s.At())->sPaint);
		}
	}
	for (uint8 uiTag : auiTags)
	{
		cNot.AddAll(GetPaints(GetShades(mePerson, WS_Head, uiTag)));
	}
	bNew = !cFace.IsEmpty();
	while (bNew)
	{
		cNew.Empty();
		for (const SPixelOf<SNearPaint>& s : cHead)
		{
			if (IsWhose(*pcWhose, s.At(), PW_Skin) || (SumOf(s.t.sPaint) <= 200) || (s.t.sPaint.r <= s.t.sPaint.b + 25) || (Least(s.t.sPaint, cFace) >= 12) || (Least(s.t.sPaint, cNot) <= SURE_SKIN))
			{
				continue;
			}
			for (const SPoint& sBeside : gasRightFirst)
			{
				if (IsWhose(*pcWhose, s.At() + sBeside, PW_Skin))
				{
					cNew.Add(s.At());
					break;
				}
			}
		}
		for (const SPoint& s : cNew)
		{
			pcWhose->Set(s, PW_Skin);
		}
		bNew = !cNew.IsEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSlotMap CGameParts::FindHeadPaints(const CNearPixels& cHead, const SPoint& sHead, EFigurePose ePose) const
{
	CPixelMap<SHeadPaint>	cModel;
	CSlotMap				cWhose;
	CPaints					cHair;
	SPaint					sPaint;
	SPoint					sOff;
	uint8					uiTag;

	cModel = DrawModelHead(mePerson, ePose, mbBack, mfTurn);
	sOff = GetHeadJoint(mePerson, ePose, 0, mbBack, mfTurn) - sHead;
	cHair = GetPaints(GetShades(mePerson, WS_Top, BT_Hair));
	for (const SPixelOf<SNearPaint>& s : cHead)
	{
		sPaint = s.t.sPaint;
		uiTag = FindHeadTag(cModel, s.At() + sOff, sPaint);
		if ((uiTag == BT_Skin) && (sPaint.r > sPaint.b + 8) && (!mbBack || ((mePerson != PN_Gangman2) && (mePerson != PN_Gangwoman2)) || (sPaint.r > sPaint.b * 1.6)))
		{
			cWhose.Set(s.At(), PW_Skin);
		}
		else if ((uiTag == BT_Skin) && (SumOf(sPaint) < 150) && !(mbBack && IsGang()))
		{
			cWhose.Set(s.At(), PW_Skin);
		}
		else if ((uiTag == BT_Hair) && ((Least(sPaint, cHair) < 90) || (GetHueApart(sPaint, cHair[3]) < .16)))
		{
			cWhose.Set(s.At(), PW_Hair);
		}
	}
	SpreadFace(cHead, &cWhose);
	return cWhose;
}


//////////////////////////////////////////////////////////////////////////
//
// In the skin's hue, bright, and unlike anything they've on. Darker skin beside skin is too.
//
//////////////////////////////////////////////////////////////////////////
CPointSet CGameParts::FindMissed(const CNearPixels& cPixels, bool bHead, const CPointSet& cSkin) const
{
	static const uint8	auiTags[] = {BT_Cloth, BT_Light, BT_Hair};
	CPointSet			cAll;
	CPointSet			cNone;
	CPaints				cNot;
	CPoints				cMaybe;
	CPoints				cNew;
	SPaint				sPaint;
	float64				fSum;
	int32				iLeast;

	if (gasPaintedPeople[mePerson].Is(PG_Bather) && !bHead)
	{
		for (const SPixelOf<SNearPaint>& s : cPixels)
		{
			if ((s.t.sPaint.r > s.t.sPaint.b + 6) && (SumOf(s.t.sPaint) > 60) && !cSkin.Has(s.At()))
			{
				cNone.Add(s.At());
			}
		}
		return cNone;
	}
	//Those whose straps, trousers or lit edges are too like their skin to be told from it.
	if (gasPaintedPeople[mePerson].Is(PG_Leather))
	{
		return cNone;
	}
	for (uint8 uiTag : auiTags)
	{
		cNot.AddAll(GetPaints(GetShades(mePerson, bHead ? WS_Head : WS_Top, uiTag)));
		cNot.AddAll(GetPaints(GetShades(mePerson, bHead ? WS_Head : WS_Legs, uiTag)));
	}
	cAll = cSkin;
	fSum = SumOf(msSkin);
	for (const SPixelOf<SNearPaint>& s : cPixels)
	{
		sPaint = s.t.sPaint;
		if ((SumOf(sPaint) <= fSum * .4) || IsShirt(mePerson, sPaint) || (fabs((float64)sPaint.g / sPaint.r - (float64)msSkin.g / msSkin.r) >= .12) || (fabs((float64)sPaint.b / sPaint.r - (float64)msSkin.b / msSkin.r) >= .15))
		{
			continue;
		}
		iLeast = Least(sPaint, cNot);
		if ((SumOf(sPaint) > fSum * .7) && (iLeast > 60))
		{
			cAll.Add(s.At());
		}
		else if (iLeast > 35)
		{
			cMaybe.Add(s.At());
		}
	}
	do
	{
		cNew.Empty();
		for (const SPoint& s : cMaybe)
		{
			if (!cAll.Has(s) && (cAll.Has(s.x + 1, s.y) || cAll.Has(s.x - 1, s.y) || cAll.Has(s.x, s.y + 1) || cAll.Has(s.x, s.y - 1)))
			{
				cNew.Add(s);
			}
		}
		for (const SPoint& s : cNew)
		{
			cAll.Add(s);
		}
	}
	while (!cNew.IsEmpty());
	return cAll.Without(cSkin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGameParts::IsHanging(const SPaint& s) const
{
	switch (mePerson)
	{
	case PN_Gangwoman:	return (s.r > s.b * 1.45) && (s.r > 45) && (s.g >= s.b);
	case PN_Gangwoman2:	return (s.b > s.r * 1.6) && (s.b > 60);
	case PN_Suitwoman2:	return (s.r - s.g < 11) && (s.b > s.g + 7) && (s.b < 100);
	default:			return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hair is under a hat that they were painted in: above the lowest of its yellow, nothing's hair or skin.
//
//////////////////////////////////////////////////////////////////////////
static void KeepHat(CSlotMap* pcWhose, const CNearPixels& cHead)
{
	int32	iBrim;

	iBrim = -0x7fffffff;
	for (const SPixelOf<SNearPaint>& s : cHead)
	{
		if ((s.t.sPaint.r > 140) && (s.t.sPaint.g > 80) && (s.t.sPaint.b < 60))
		{
			iBrim = Greater(iBrim, s.y);
		}
	}
	for (const SPixelOf<SNearPaint>& s : cHead)
	{
		if ((s.y < iBrim) || ((s.y == iBrim) && (s.t.sPaint.r > s.t.sPaint.b + 80)))
		{
			pcWhose->Set(s.At(), PW_Own);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSlotMap CGameParts::FindWhose(const SCutPerson* psCut, ECutPart ePart, EFigurePose ePose) const
{
	const SCutPart*	psPart;
	CSlotMap		cWhose;
	CPointSet		cSkin;
	const uint8*	puiWhose;

	psPart = &psCut->as[ePart];
	if (ePart == CP_Head)
	{
		cWhose = FindHeadPaints(psPart->cPixels, psCut->sHead, ePose);
	}
	if (mbBack && (ePart == CP_Top) && (ePose != FP_Lying))
	{
		for (const SPixelOf<SNearPaint>& s : psPart->cPixels)
		{
			if (IsHanging(s.t.sPaint) && (-1 <= s.y - psCut->sHead.y) && (s.y - psCut->sHead.y < 17) && (abs(s.x - psCut->sHead.x) < 9))
			{
				cWhose.Set(s.At(), PW_Hair);
			}
		}
	}
	for (const SPixelOf<SNearPaint>& s : psPart->cPixels)
	{
		puiWhose = cWhose.Get(s.At());
		if ((puiWhose != NULL) ? (*puiWhose == PW_Skin) : psPart->cSkin.Has(s.At()))
		{
			cSkin.Add(s.At());
		}
	}
	if (ePart != CP_Pack)
	{
		for (const SPoint& s : FindMissed(psPart->cPixels, ePart == CP_Head, cSkin))
		{
			if ((ePart != CP_Head) || !IsWhose(cWhose, s, PW_Hair))
			{
				cWhose.Set(s, PW_Skin);
			}
		}
	}
	for (const SPixelOf<SNearPaint>& s : psPart->cPixels)
	{
		if (!cWhose.Has(s.At()))
		{
			cWhose.Set(s.At(), psPart->cSkin.Has(s.At()) ? PW_Skin : PW_Own);
		}
	}
	if ((ePart == CP_Head) && (mePerson == PN_Boilerwoman))
	{
		KeepHat(&cWhose, psPart->cPixels);
	}
	return cWhose;
}


//////////////////////////////////////////////////////////////////////////
//
// What's in front at each place, and how near.
//
//////////////////////////////////////////////////////////////////////////
static CSeenPixels FindInFront(const SCutPerson* psCut, bool bLying)
{
	CSeenPixels			cFront;
	const SSeenPaint*	psFront;
	ECutPart			ePart;
	int32				i;

	for (i = 0; i < CP_Max; i++)
	{
		ePart = bLying ? gaeLyingOrder[i] : gaeCutOrder[i];
		for (const SPixelOf<SNearPaint>& s : psCut->as[ePart].cPixels)
		{
			psFront = cFront.Get(s.At());
			if ((psFront == NULL) || (s.t.fNear > psFront->fNear))
			{
				cFront.Set(s.At(), {(uint8)ePart, s.t.sPaint, s.t.fNear});
			}
		}
	}
	return cFront;
}


//////////////////////////////////////////////////////////////////////////
//
// The stub of an arm that was left by the meshwoman's shoulder.
//
//////////////////////////////////////////////////////////////////////////
static void RemoveStub(SCutPerson* psCut, const SPoint& sHips)
{
	psCut->as[CP_Top].cPixels.RemoveIf([&](const SPixelOf<SNearPaint>& s)
	{
		return (s.x - sHips.x < -4) && (s.y - sHips.y < -12) && (Spread(s.t.sPaint) < 45) && (SumOf(s.t.sPaint) > 150);
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::MakeFrame(SGameFrame* psDest, SCutPerson* psCut, EFigurePose ePose, int32 iStep, bool bHead) const
{
	SPaintedPose		sPose;
	SGameJoints			sHips;
	SGameJoints			sHead;
	CSeenPixels			cFront;
	CSlotMap			cWhose;
	const SSeenPaint*	psFront;
	SPoint				asAt[CP_Max];
	int32				aiNear[CP_Max];
	int32				iPart;
	int32				iNear;
	uint8				uiWhose;

	PosePainted(&sPose, &gasPaintedPeople[mePerson], ePose, Greater(0, iStep - 1));
	sHips = GetPlace(sPose.sLegs.sHips, mbBack, mfTurn);
	sHead = GetPlace(sPose.sArms.sHead, mbBack, mfTurn);
	asAt[CP_Legs] = {FIGURE_FEET_X, FIGURE_FEET_Y};
	asAt[CP_Top] = asAt[CP_Legs] + sHips.sHips + psCut->sMoved;
	asAt[CP_Pack] = asAt[CP_Top];
	asAt[CP_Head] = psCut->sHead;
	aiNear[CP_Legs] = 0;
	aiNear[CP_Top] = sHips.iHips;
	aiNear[CP_Pack] = sHips.iHips;
	aiNear[CP_Head] = sHead.iHips;
	psDest->sJoints = {sHips.sHips + psCut->sMoved, sHips.iHips, asAt[CP_Head] - asAt[CP_Top], sHead.iHips - sHips.iHips};
	if (mbBack && ((mePerson == PN_Gangman) || (mePerson == PN_Gangman2)) && (ePose != FP_Lying))
	{
		OpenCollar(psCut);
	}
	if ((mePerson == PN_Meshwoman) && !mbBack)
	{
		RemoveStub(psCut, asAt[CP_Top]);
	}
	if (IsGang() || (mePerson == PN_Meshwoman) || (mePerson == PN_Meshman) || (mePerson == PN_Meshwoman2))
	{
		BrightenHands(&psCut->as[CP_Top]);
	}
	cFront = FindInFront(psCut, ePose == FP_Lying);
	for (iPart = 0; iPart < (bHead ? CP_Max : CP_Head); iPart++)
	{
		cWhose = FindWhose(psCut, (ECutPart)iPart, ePose);
		for (const SPixelOf<SNearPaint>& s : psCut->as[iPart].cPixels)
		{
			uiWhose = *cWhose.Get(s.At());
			if ((iPart == CP_Legs) && ((mePerson == PN_Gangwoman2) || (mePerson == PN_Suitman) || (mePerson == PN_Meshman)))
			{
				//Straps and scuffs: they've no skin there.
				uiWhose = PW_Own;
			}
			iNear = GetGameNear(s.t.fNear, s.y - psCut->sMoved.y);
			psFront = cFront.Get(s.At());
			if (psFront->uiPart != iPart)
			{
				iNear = Lesser(iNear, GetGameNear(psFront->fNear, s.y - psCut->sMoved.y) - 1);
			}
			psDest->ac[iPart].Set(s.At() - asAt[iPart], {s.t.sPaint, uiWhose, ClampNear(128 + iNear - aiNear[iPart])});
		}
	}
}


#define LENT_LEGS	0x1
#define LENT_FRONT	0x2
#define LENT_BACK	0x4


//Someone's pose that has the top or the legs of another of theirs.
struct SLentPose
{
	EPaintedPerson	ePerson;
	EFigurePose		ePose;
	EFigurePose		eFrom;
	uint32			uiFlags;	//LENT_...
};


static const SLentPose	gasLentPoses[] =
{
	{PN_Mechanic, FP_StandingToHead, FP_LeaningToHead, LENT_FRONT}, {PN_Mechanic, FP_StandingToHead, FP_Standing, LENT_FRONT | LENT_LEGS},
	{PN_Mechanic, FP_StandingInPockets, FP_LeaningInPockets, LENT_FRONT}, {PN_Mechanic, FP_StandingInPockets, FP_Standing, LENT_FRONT | LENT_LEGS},
	{PN_Bruiser, FP_StandingToHead, FP_LeaningToHead, LENT_FRONT}, {PN_Bruiser, FP_StandingToHead, FP_Standing, LENT_FRONT | LENT_LEGS},
	{PN_Singer, FP_StandingInPockets, FP_LeaningInPockets, LENT_FRONT}, {PN_Singer, FP_StandingInPockets, FP_Standing, LENT_FRONT | LENT_LEGS},
	{PN_Child, FP_CrouchingForward, FP_CrouchingReaching, LENT_FRONT},
	{PN_Suitman, FP_Sitting, FP_Standing, LENT_BACK}, {PN_Suitman, FP_SittingToHead, FP_StandingToHead, LENT_BACK}, {PN_Suitman, FP_SittingReaching, FP_StandingReaching, LENT_BACK},
	{PN_Suitman, FP_Sitting, FP_SittingForward, LENT_BACK | LENT_LEGS}, {PN_Suitman, FP_SittingToHead, FP_SittingForward, LENT_BACK | LENT_LEGS},
	{PN_Suitman, FP_SittingReaching, FP_SittingForward, LENT_BACK | LENT_LEGS},
	{PN_Suitman, FP_SittingTypingRight, FP_StandingHolding, LENT_BACK}, {PN_Suitman, FP_SittingTypingLeft, FP_StandingWritingOut, LENT_BACK},
	{PN_Suitman, FP_SittingTypingRight, FP_SittingForward, LENT_BACK | LENT_LEGS}, {PN_Suitman, FP_SittingTypingLeft, FP_SittingForward, LENT_BACK | LENT_LEGS},
	{PN_Gangwoman, FP_SittingForward, FP_StandingForward, LENT_BACK}, {PN_Gangwoman2, FP_SittingForward, FP_StandingForward, LENT_BACK},
	{PN_Gangman2, FP_SittingForward, FP_StandingForward, LENT_FRONT}, {PN_Coatwoman, FP_SittingForward, FP_StandingForward, LENT_FRONT},
	{PN_Mechanic, FP_WalkingToHead, FP_LeaningToHead, LENT_FRONT}, {PN_Mechanic, FP_SittingToHead, FP_LeaningToHead, LENT_FRONT}, {PN_Runner, FP_SittingForward, FP_Sitting, LENT_FRONT | LENT_LEGS},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LendPose(SGamePerson* psPerson, EFigurePose ePose, EFigurePose eFrom, bool bLegs)
{
	SGameFrame*			psTo;
	const SGameFrame*	psFrom;
	int32				i;

	psTo = psPerson->Get(ePose);
	psFrom = psPerson->Get(eFrom);
	for (i = bLegs ? CP_Legs : CP_Top; i <= (bLegs ? CP_Legs : CP_Pack); i++)
	{
		if (!psFrom->ac[i].IsEmpty())
		{
			psTo->ac[i] = psFrom->ac[i];
		}
	}
	if (bLegs)
	{
		psTo->sJoints.sHips = psFrom->sJoints.sHips;
		psTo->sJoints.iHips = psFrom->sJoints.iHips;
	}
	else
	{
		psTo->sJoints.sHead = psFrom->sJoints.sHead;
		psTo->sJoints.iHead = psFrom->sJoints.iHead;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle between someone's feet.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetFoot(EPaintedPerson ePerson, EFigurePose ePose, bool bBack)
{
	SPaintedPose	sPose;
	SGameJoints		sRight;
	SGameJoints		sLeft;

	PosePainted(&sPose, &gasPaintedPeople[ePerson], ePose, 0);
	sRight = GetPlace(sPose.sLegs.asSides[0].sAnkle, bBack);
	sLeft = GetPlace(sPose.sLegs.asSides[1].sAnkle, bBack);
	return Vec((sRight.sHips.x + sLeft.sHips.x) / 2.0, (sRight.sHips.y + sLeft.sHips.y) / 2.0, (sRight.iHips + sLeft.iHips) / 2.0);
}


//////////////////////////////////////////////////////////////////////////
//
// The legs that someone stands on, as those of a pose that they lean in.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels SlantLegs(EPaintedPerson ePerson, bool bBack, const CGamePixels& cLegs, const SGameJoints& sFrom, const SGameJoints& sTo)
{
	CGamePixels		cSlanted;
	SFloat64Vec3	f;
	SFloat64Vec3	g;
	float64			t;
	float64			fNear;
	int32			dx;
	int32			yFrom;
	int32			yTo;
	int32			y;

	f = GetFoot(ePerson, FP_Standing, bBack);
	g = GetFoot(ePerson, FP_Leaning, bBack);
	yTo = cLegs.GetLow() + 4;
	for (y = cLegs.GetTop() - 2; y < yTo; y++)
	{
		t = (y - g.y) / (sTo.sHips.y - g.y);
		yFrom = PyRound(f.y + t * (sFrom.sHips.y - f.y));
		t = PyGreater(0, PyLesser(1.2, t));
		dx = PyRound((1 - t) * (g.x - f.x) + t * (sTo.sHips.x - sFrom.sHips.x));
		fNear = (1 - t) * (g.z - f.z) + t * (sTo.iHips - sFrom.iHips) - sTo.iHips + sFrom.iHips;
		for (const SPixelOf<SGamePaint>& s : cLegs)
		{
			if (s.y == yFrom)
			{
				cSlanted.Set(s.x + dx, y, {s.t.sPaint, s.t.uiWhose, ClampNear(PyRound(s.t.iNear + fNear))});
			}
		}
	}
	return cSlanted;
}


//////////////////////////////////////////////////////////////////////////
//
// The gangs, and those in coats, suits and mesh, spread their arms when they should have reached in front of them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSpread(EPaintedPerson ePerson)
{
	return (PN_Coatman <= ePerson) && (ePerson <= PN_Gangman2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LendPoses(SGamePerson* psPerson, EPaintedPerson ePerson, bool bBack, bool bLap)
{
	static const EFigurePose	aeLeaning[] = {FP_Leaning, FP_LeaningToHead, FP_LeaningInPockets};
	SGameFrame*					psStanding;
	SGameFrame*					psLeaning;

	if (IsSpread(ePerson))
	{
		LendPose(psPerson, FP_WalkingForward, FP_StandingForward, false);
		if (!bBack)
		{
			LendPose(psPerson, FP_RunningForward, FP_StandingForward, false);
		}
	}
	for (const SLentPose& s : gasLentPoses)
	{
		if (bLap && bBack && (gasPosePairs[s.ePose].eLegs == LP_Sitting))
		{
			continue;
		}
		if ((s.ePerson == ePerson) && ((s.uiFlags & (bBack ? LENT_BACK : LENT_FRONT)) != 0))
		{
			LendPose(psPerson, s.ePose, s.eFrom, (s.uiFlags & LENT_LEGS) != 0);
		}
	}
	if (!bBack && ((ePerson == PN_Suitwoman2) || (ePerson == PN_Meshman) || (ePerson == PN_Meshwoman2) || (ePerson == PN_Gangman2)))
	{
		//Who leans with a foot up behind them that can't be seen: they've the legs they stand on, slanted.
		psStanding = psPerson->Get(FP_Standing);
		for (EFigurePose ePose : aeLeaning)
		{
			psLeaning = psPerson->Get(ePose);
			psLeaning->ac[CP_Legs] = SlantLegs(ePerson, bBack, psStanding->ac[CP_Legs], psStanding->sJoints, psLeaning->sJoints);
		}
	}
	if ((ePerson == PN_Coatwoman) && !bBack)
	{
		//The end of the arm that was there before the lent one.
		psPerson->Get(FP_SittingForward)->ac[CP_Legs].RemoveIf([](const SPixelOf<SGamePaint>& s) { return (s.x < -5) && (-13 < s.y) && (s.y < -7); });
	}
}

