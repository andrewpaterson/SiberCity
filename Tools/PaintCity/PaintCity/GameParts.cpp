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
#include "PaintingSheets.h"
#include "PersonCutout.h"
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define LYING_REACH		3
#define SURE_SKIN		26		//How unlike a hat's or hair's colours skin beside it has to be.
#define FALLEN_HEAD_FAR		12	//How far from the figure's their head may have been painted as they fall.
#define FALLEN_HEAD_BEHIND	18	//The same from behind.
#define FALLEN_HEAD_COLOURS	.7	//How much of how unlike it is goes by the colours alone, from behind.
#define FALLEN_HEAD_CLOTHES	.71	//Unless this much of their clothes is of them too,
#define FALLEN_HEAD_ALIKE	16	//which is as near as this.
#define FALLEN_HEAD_LEADS	.015	//What each pixel further on is worth once they're down, as a shoulder may be of its colours too.
#define FALLEN_HEAD_NOTHING	1.4	//And how unlike it a place with nothing painted is then: it's 1 otherwise.
#define JACKET_BROWN		3	//How much redder than blue a gang's brown jacket is, and how much bluer their trousers.
#define JACKET_BESIDE		2
#define FALLEN_SHADE		.7	//Cloth that's darker than this much of what's usual isn't carried on.
#define FALLEN_WISP			5	//How far round where their head was painted there may be loose lines of it.
#define FALLEN_ARM_WIDE		3
#define FALLEN_ARM_GAP		7	//The most of an arm that goes with the head in front of it.
#define FALLEN_SCRAP		10	//Pixels.
#define FALLEN_HAIR			9	//How far past a head seen from behind its hair may hang.
#define FALLEN_NECK			3	//The most below the middle of a head that their shoulders are, as its neck isn't seen.
#define FALLEN_SHOULDERS	5	//How many pixels across are more than a neck.
#define FALLEN_CARRIED_ON	8	//How far off what's carried on under it may be.
#define FALLEN_HEAD_BESIDE	3	//How much further than a head some of it may go.
#define FALLEN_HEAD_REACH	7
#define FALLEN_HEAD_NEARER	6
#define FALLEN_CRUMB		3	//A piece of a top or legs of no more than this,
#define FALLEN_CRUMB_APART	2	//with no more of it as near as this, belongs to the other.
#define FALLEN_LINE			48	//What's darker than this is the line round it.


static const ECutPart	gaeLyingOrder[CP_Max] = {CP_Legs, CP_Top, CP_Pack, CP_Head};


//About where the head was painted of whoever has a shoulder more like it than it is, from the figure's.
struct SFallenHead
{
	EPaintedPerson	ePerson;
	EFigurePose		ePose;
	SPoint			sAt;
};


static const SFallenHead	gasFallenHeads[] =
{
	{PN_Courier, FP_Fallen, {-14, 2}}, {PN_Scavenger, FP_FallingKneeling, {-9, 4}},		//From behind.
};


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
bool IsCutWhole(EFigurePose ePose) { return (ePose == FP_Lying) || IsFalling(ePose); }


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
// How unlike their head what was painted at a place is: 0 is the same.  From behind it hangs at a slant, so there fColours of
// it goes by whether it's of the head's colours anywhere.  It's often as dark as their clothes, but there's nothing of them
// beyond it: the way sBeyond is, and with bOver not above it either.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHeadOff(const CPixels& cHead, const CPaints& cHeads, const CPixels& cPainted, const SPoint& sAt, const SPoint& sBeyond, bool bOver, float64 fColours, float64 fNothing)
{
	const SPaint*	psPainted;
	float64			fOff;
	float64			fLike;
	int32			iPast;
	int32			iEdge;

	fOff = 0;
	iPast = 0;
	iEdge = 0;
	for (const SPixelOf<SPaint>& s : cHead)
	{
		for (const SPoint& sPast : {sBeyond, bOver ? SPoint{0, -1} : sBeyond})
		{
			if ((sBeyond.x != 0) && (s.y < cHead.GetTop() + FALLEN_HEAD_REACH) && !cHead.Has(s.At() + sPast))
			{
				iEdge++;
				iPast += cPainted.Has(s.At() + sPast + sPast + sAt) ? 1 : 0;
			}
		}
		psPainted = cPainted.Get(s.At() + sAt);
		if (psPainted == NULL)
		{
			fOff += fNothing;
			continue;
		}
		fLike = PyLesser(1, Off(s.t, *psPainted) / 90.0);
		fOff += fLike * (1 - fColours) + ((fColours > 0) ? (PyLesser(1, Least(*psPainted, cHeads) / 60.0) * fColours) : 0);
	}
	return fOff / Greater(1, (int32)cHead.Num()) + (float64)iPast * .6 / Greater(1, iEdge);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of a part to a place, or NULL if there's none by it.
//
//////////////////////////////////////////////////////////////////////////
static const SNearPaint* FindBeside(const CNearPixels& cPixels, const SPoint& sAt, int32 iReach)
{
	const SNearPaint*	psBeside;
	const SNearPaint*	psBest;
	int32				iBest;
	int32				x;
	int32				y;

	psBest = NULL;
	iBest = 0x7fffffff;
	for (y = -iReach; y <= iReach; y++)
	{
		for (x = -iReach; x <= iReach; x++)
		{
			psBeside = cPixels.Get(sAt + SPoint{x, y});
			if ((psBeside != NULL) && (x * x + y * y < iBest))
			{
				psBest = psBeside;
				iBest = x * x + y * y;
			}
		}
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's some of a part on both sides of a place, or above it and below.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBetween(const CNearPixels& cPixels, const SPoint& sAt)
{
	bool	abThere[4];
	int32	i;
	int32	iFar;

	for (i = 0; i < 4; i++)
	{
		abThere[i] = false;
		for (iFar = 1; iFar <= FALLEN_HEAD_BESIDE; iFar++)
		{
			abThere[i] = abThere[i] || (cPixels.Get(sAt + ((i < 2) ? SPoint{(i * 2 - 1) * iFar, 0} : SPoint{0, (i * 2 - 5) * iFar})) != NULL);
		}
	}
	return (abThere[0] && abThere[1]) || (abThere[2] && abThere[3]);
}


//////////////////////////////////////////////////////////////////////////
//
// False if all that cPixels has there is cPiece itself.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNearPart(const CNearPixels& cPixels, const CPointSet& cPiece)
{
	int32	x;
	int32	y;

	for (const SPoint& s : cPiece)
	{
		for (y = -FALLEN_CRUMB_APART; y <= FALLEN_CRUMB_APART; y++)
		{
			for (x = -FALLEN_CRUMB_APART; x <= FALLEN_CRUMB_APART; x++)
			{
				if (cPixels.Has(s + SPoint{x, y}) && !cPiece.Has(s + SPoint{x, y}))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pieces of a part are more than a scrap.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountLimbs(const CNearPixels& cPixels)
{
	CPointSet	cPoints;
	int32		iCount;

	for (const SPixelOf<SNearPaint>& s : cPixels)
	{
		cPoints.Add(s.At());
	}
	iCount = 0;
	for (const CPointSet& cPiece : Pieces(cPoints))
	{
		iCount += (cPiece.Num() > FALLEN_SCRAP) ? 1 : 0;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Lines a pixel wide round where their head was, and scraps: a hose or a strap of which the rest went with it.  A thin arm's left whole.
//
//////////////////////////////////////////////////////////////////////////
static void RemoveWisps(SCutPart* psTop, const CNearPixels& cLegs, int32 iLeft, int32 iRight, int32 iTop, int32 iLow)
{
	CPointSet	cWisps;
	CPointSet	cRest;
	CNearPixels	cWas;
	SPoint		sAt;
	bool		bSolid;
	int32		iLimbs;
	int32		x;
	int32		y;

	for (const SPixelOf<SNearPaint>& s : psTop->cPixels)
	{
		if ((s.x < iLeft - FALLEN_WISP) || (s.x > iRight + FALLEN_WISP) || (s.y < iTop - FALLEN_WISP) || (s.y > iLow) || psTop->cSkin.Has(s.At()))
		{
			continue;
		}
		bSolid = false;
		for (y = -1; y <= 0; y++)
		{
			for (x = -1; x <= 0; x++)
			{
				sAt = s.At() + SPoint{x, y};
				bSolid = bSolid || (psTop->cPixels.Has(sAt) && psTop->cPixels.Has(sAt + SPoint{1, 0}) && psTop->cPixels.Has(sAt + SPoint{0, 1}) && psTop->cPixels.Has(sAt + SPoint{1, 1}));
			}
		}
		if (!bSolid)
		{
			cWisps.Add(s.At());
		}
	}
	for (const CPointSet& cWisp : Pieces(cWisps))
	{
		cWas = psTop->cPixels;
		iLimbs = CountLimbs(cWas);
		for (const SPoint& s : cWisp)
		{
			psTop->cPixels.Remove(s);
		}
		if (CountLimbs(psTop->cPixels) > iLimbs)
		{
			psTop->cPixels = cWas;
		}
	}
	for (const SPixelOf<SNearPaint>& s : psTop->cPixels)
	{
		cRest.Add(s.At());
	}
	for (const CPointSet& cPiece : Pieces(cRest))
	{
		if ((cPiece.Num() > FALLEN_SCRAP) || IsNearPart(cLegs, cPiece))
		{
			continue;
		}
		for (const SPoint& s : cPiece)
		{
			psTop->cPixels.Remove(s);
			psTop->cSkin.Remove(s);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much lower than the figure's their shoulders were painted, so that no head's left in the air over them.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHeadDrop(const CNearPixels& cTop, const SPoint& sHead)
{
	int32	iAcross;
	int32	x;
	int32	y;

	for (y = 0; y < FALLEN_HEAD_FAR; y++)
	{
		iAcross = 0;
		for (x = -FALLEN_SHOULDERS; x <= FALLEN_SHOULDERS; x++)
		{
			iAcross += cTop.Has(sHead + SPoint{x, y}) ? 1 : 0;
		}
		if (iAcross >= FALLEN_SHOULDERS)
		{
			break;
		}
	}
	return (y < FALLEN_HEAD_FAR) ? Greater(y - FALLEN_NECK, 0) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of an arm may have gone with a head that was painted in front of it.  What's left of the arm is joined to the rest the shortest way, if
// they were painted there.
//
//////////////////////////////////////////////////////////////////////////
static void JoinArms(SCutPart* psTop, const CNearPixels& cLegs, const CPixels& cPainted, int32 iBelow)
{
	CPointSet			cPoints;
	CListOf<CPointSet>	cPieces;
	CNearPixels			cJoin;
	SPoint				sFrom;
	SPoint				sTo;
	SPoint				sAt;
	bool				bPainted;
	bool				bSkin;
	int32				iFar;
	int32				iBest;
	int32				iAcross;
	int32				i;

	for (const SPixelOf<SNearPaint>& s : psTop->cPixels)
	{
		cPoints.Add(s.At());
	}
	cPieces = SortedPieces(cPoints);
	for (const CPointSet& cArm : cPieces)
	{
		if ((cArm.Num() <= FALLEN_SCRAP) || (cArm.Num() == cPieces[cPieces.Num() - 1].Num()))
		{
			continue;
		}
		iBest = FALLEN_ARM_GAP * FALLEN_ARM_GAP + 1;
		for (const SPoint& sA : cArm)
		{
			for (const SPoint& sB : cPoints)
			{
				iFar = (sA.x - sB.x) * (sA.x - sB.x) + (sA.y - sB.y) * (sA.y - sB.y);
				if ((sB.y > iBelow) && !cArm.Has(sB) && ((iFar < iBest) || ((iFar == iBest) && ((sA.y < sFrom.y) || ((sA.y == sFrom.y) && ((sA.x < sFrom.x) || ((sA.x == sFrom.x) && ((sB.y < sTo.y) || ((sB.y == sTo.y) && (sB.x < sTo.x))))))))))
				{
					iBest = iFar;
					sFrom = sA;
					sTo = sB;
				}
			}
		}
		if (iBest > FALLEN_ARM_GAP * FALLEN_ARM_GAP)
		{
			continue;
		}
		bPainted = true;
		bSkin = psTop->cSkin.Has(sFrom);
		cJoin = CNearPixels();
		iFar = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
		for (i = 1; i < iFar; i++)
		{
			sAt = {sFrom.x + PyRound((sTo.x - sFrom.x) * (float64)i / iFar), sFrom.y + PyRound((sTo.y - sFrom.y) * (float64)i / iFar)};
			bPainted = bPainted && cPainted.Has(sAt) && !cLegs.Has(sAt);
			for (iAcross = 0; iAcross < FALLEN_ARM_WIDE; iAcross++)
			{
				cJoin.Set(sAt + SPoint{iAcross, 0}, *psTop->cPixels.Get(sFrom));
			}
		}
		if (!bPainted)
		{
			continue;
		}
		for (const SPixelOf<SNearPaint>& s : cJoin)
		{
			if (!psTop->cPixels.Has(s.At()))
			{
				psTop->cPixels.Set(s.At(), s.t);
				if (bSkin)
				{
					psTop->cSkin.Add(s.At());
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Hair that hangs further than it does when they stand.  Whoever's clothes are the same colour keeps it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLooseHair(const SPaint& sPaint, const SPoint& sAt, const CPixels& cHead, const CPaints& cHeads, const CPaints& cClothes, const CPaints& cSkins)
{
	return (sAt.x >= cHead.GetLeft() - FALLEN_HAIR) && (sAt.x <= cHead.GetRight() + FALLEN_HAIR) && (sAt.y >= cHead.GetTop() - FALLEN_HAIR) && (sAt.y <= cHead.GetLow() + FALLEN_HAIR) &&
		(Least(sPaint, cHeads) < FALLEN_HEAD_ALIKE) && (Least(sPaint, cClothes) >= SURE_SKIN) && (Least(sPaint, cSkins) >= SURE_SKIN) && (SumOf(sPaint) >= FALLEN_LINE);
}


//////////////////////////////////////////////////////////////////////////
//
// They were painted with their head hung lower, or further on, than the figure's is.  What's of it goes, and their clothes are carried on
// where cTop, which is the figure's, was under it.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::TakeFallenHead(SCutPerson* psDest, const CNearPixels& cTop, EFigurePose ePose, int32 iNeck) const
{
	CPixels				cHead;
	CPixels				cPainted;
	CNearPixels			cKept;
	CNearPixels			cAllCloth;
	CNearPixels			cCloth;
	CPaints				cHeads;
	CPaints				cClothes;
	CPaints				cSkins;
	CPointSet			cUnder;
	CPoints				cGone;
	const SNearPaint*	psBeside;
	SPoint				sAt;
	SPoint				sBest;
	SPoint				sFrom;
	SPoint				sBeyond;
	SPoint				sMiddle;
	CSlotMap			cSlots;
	const uint8*		puiSlot;
	float64				fOff;
	float64				fBest;
	float64				fColours;
	float64				fBright;
	bool				bLying;
	bool				bUnder;
	int32				iFar;
	int32				x;
	int32				y;
	int32				i;

	cHead = RemoveOutline(GetHead(mpcPaintings, mePerson, mbBack));
	cSkins = GetPaints(GetShades(mePerson, WS_Top, BT_Skin));
	for (const SPixelOf<SPaint>& s : cHead)
	{
		cHeads.Add(s.t);
	}
	for (i = 0; i < CP_Max; i++)
	{
		for (const SPixelOf<SNearPaint>& s : psDest->as[i].cPixels)
		{
			if (!cPainted.Has(s.At()) || (i == CP_Head))
			{
				cPainted.Set(s.At(), s.t.sPaint);
			}
		}
	}
	cSlots = DrawPerson(mePerson, FP_Standing, 0, mbBack).cSlots;
	for (const SPixelOf<SPaint>& s : GetStanding(mpcPaintings, mePerson, mbBack))
	{
		puiSlot = cSlots.Get(s.At());
		if ((puiSlot != NULL) && !cHead.Has(s.At() - GetHeadJoint(mePerson, FP_Standing, 0, mbBack)) && ((*puiSlot == WS_Top) || (*puiSlot == WS_Middle)) && (Least(s.t, cSkins) >= SURE_SKIN) && (SumOf(s.t) >= FALLEN_LINE))
		{
			cClothes.Add(s.t);
		}
	}
	fOff = 0;
	for (const SPaint& s : cClothes)
	{
		fOff += (Least(s, cHeads) < FALLEN_HEAD_ALIKE) ? (1.0 / cClothes.Num()) : 0;
	}
	fColours = (mbBack && (fOff < FALLEN_HEAD_CLOTHES)) ? FALLEN_HEAD_COLOURS : 0;
	sFrom = psDest->sHead;
	sBeyond = {mbBack ? -1 : ((ePose == FP_FallingHit) ? 1 : 0), 0};
	fBest = 1e30;
	iFar = mbBack ? FALLEN_HEAD_BEHIND : FALLEN_HEAD_FAR;
	bLying = mbBack && (ePose == FP_Fallen);
	sMiddle = {0, 0};
	for (const SFallenHead& s : gasFallenHeads)
	{
		if (mbBack && (s.ePerson == mePerson) && (s.ePose == ePose))
		{
			sMiddle = s.sAt;
			iFar = FALLEN_HEAD_BESIDE;
		}
	}
	for (y = sMiddle.y - iFar; y <= sMiddle.y + iFar; y++)
	{
		for (x = sMiddle.x - iFar; x <= sMiddle.x + iFar; x++)
		{
			fOff = GetHeadOff(cHead, cHeads, cPainted, sFrom + SPoint{x, y}, sBeyond, mbBack, fColours, bLying ? FALLEN_HEAD_NOTHING : 1) + (abs(x) + abs(y)) * (bLying ? .0005 : (mbBack ? .003 : .006)) + (bLying ? (x * FALLEN_HEAD_LEADS) : 0);
			if (fOff < fBest)
			{
				fBest = fOff;
				sBest = SPoint{x, y};
			}
		}
	}
	psDest->sHead = sFrom + sBest;
	fBright = 0;
	for (const SPixelOf<SPaint>& s : cHead)
	{
		cUnder.Add(s.At() + psDest->sHead);
	}
	for (const SPixelOf<SNearPaint>& s : psDest->as[CP_Top].cPixels)
	{
		sAt = s.At() - psDest->sHead;
		if (cUnder.Has(s.At()) || ((sAt.x >= cHead.GetLeft() - FALLEN_HEAD_BESIDE) && (sAt.x <= cHead.GetRight() + FALLEN_HEAD_BESIDE) && (sAt.y >= cHead.GetTop() - FALLEN_HEAD_BESIDE) && (sAt.y <= cHead.GetLow() + 1) && ((SumOf(s.t.sPaint) < FALLEN_LINE) || (Least(s.t.sPaint, cHeads) < Least(s.t.sPaint, cClothes)))) || (mbBack && IsLooseHair(s.t.sPaint, sAt, cHead, cHeads, cClothes, cSkins)))
		{
			cGone.Add(s.At());
			continue;
		}
		cKept.Set(s.At(), s.t);
		if ((SumOf(s.t.sPaint) >= FALLEN_LINE) && !psDest->as[CP_Top].cSkin.Has(s.At()) && !IsGangMark(s.t.sPaint))
		{
			cAllCloth.Set(s.At(), s.t);
			fBright += SumOf(s.t.sPaint);
		}
	}
	for (const SPixelOf<SNearPaint>& s : cAllCloth)
	{
		if (SumOf(s.t.sPaint) >= fBright / cAllCloth.Num() * FALLEN_SHADE)
		{
			cCloth.Set(s.At(), s.t);
		}
	}
	psDest->as[CP_Top].cPixels = cKept;
	for (const SPoint& s : cGone)
	{
		psDest->as[CP_Top].cSkin.Remove(s);
		psBeside = FindBeside(cCloth.IsEmpty() ? cKept : cCloth, s, FALLEN_CARRIED_ON);
		bUnder = cTop.Has(s - psDest->sMoved) && (mbBack || (ePose != FP_FallingHit) || (s.x <= iNeck));
		if ((psBeside != NULL) && (bUnder || (IsBetween(cKept, s) && (FindBeside(cTop, s - psDest->sMoved, 1) != NULL))))
		{
			psDest->as[CP_Top].cPixels.Set(s, *psBeside);
		}
	}
	JoinArms(&psDest->as[CP_Top], psDest->as[CP_Legs].cPixels, cPainted, psDest->sHead.y);
	RemoveWisps(&psDest->as[CP_Top], psDest->as[CP_Legs].cPixels, cHead.GetLeft() + psDest->sHead.x, cHead.GetRight() + psDest->sHead.x, cHead.GetTop() + psDest->sHead.y, cHead.GetLow() + psDest->sHead.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A bit of a boot that's taken for their top would float beside whoever has the top and other legs.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::MoveCrumbs(SCutPerson* psDest) const
{
	SCutPart*	psPart;
	SCutPart*	psOther;
	CPointSet	cAll;
	bool		bMove;

	for (ECutPart ePart : {CP_Legs, CP_Top})
	{
		psPart = &psDest->as[ePart];
		psOther = &psDest->as[(ePart == CP_Legs) ? CP_Top : CP_Legs];
		cAll = CPointSet();
		for (const SPixelOf<SNearPaint>& s : psPart->cPixels)
		{
			cAll.Add(s.At());
		}
		for (const CPointSet& cPiece : SortedPieces(cAll))
		{
			if ((cPiece.Num() > FALLEN_CRUMB) || IsNearPart(psPart->cPixels, cPiece))
			{
				continue;
			}
			bMove = IsNearPart(psOther->cPixels, cPiece);
			for (const SPoint& s : cPiece)
			{
				if (bMove && !psOther->cPixels.Has(s))
				{
					psOther->cPixels.Set(s, *psPart->cPixels.Get(s));
					if (psPart->cSkin.Has(s))
					{
						psOther->cSkin.Add(s);
					}
				}
				psPart->cPixels.Remove(s);
				psPart->cSkin.Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBeside(const CNearPixels& cPixels, const SPoint& sAt)
{
	int32	iCount;
	int32	x;
	int32	y;

	iCount = 0;
	for (y = -JACKET_BESIDE; y <= JACKET_BESIDE; y++)
	{
		for (x = -JACKET_BESIDE; x <= JACKET_BESIDE; x++)
		{
			iCount += cPixels.Has(sAt + SPoint{x, y}) ? 1 : 0;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The gang's colour is only put on a top, so what's of their jacket has to be in it and what's of their trousers mustn't.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::PartJacket(SCutPerson* psDest) const
{
	CNearPixels	acWas[CP_Pack];
	SPaint		sPaint;
	bool		bBrown;
	bool		bMove;
	int32		iTo;
	int32		i;

	bBrown = (mePerson == PN_Gangman2) || (mePerson == PN_Gangwoman2);
	for (i = 0; i < CP_Pack; i++)
	{
		acWas[i] = psDest->as[i].cPixels;
	}
	for (i = 0; i < CP_Pack; i++)
	{
		iTo = (i == CP_Legs) ? CP_Top : CP_Legs;
		for (const SPixelOf<SNearPaint>& s : acWas[i])
		{
			sPaint = s.t.sPaint;
			if (acWas[iTo].Has(s.At()) || psDest->as[i].cSkin.Has(s.At()) || (SumOf(sPaint) < FALLEN_LINE))
			{
				continue;
			}
			bMove = (i == CP_Legs) ? (IsGangMark(sPaint) || (bBrown && (sPaint.r > sPaint.b + JACKET_BROWN))) :
				(bBrown && (sPaint.b > sPaint.r + JACKET_BROWN) && !IsGangMark(sPaint) && (CountBeside(acWas[CP_Legs], s.At()) > CountBeside(acWas[CP_Top], s.At())));
			if (bMove && (CountBeside(acWas[iTo], s.At()) > 0))
			{
				psDest->as[iTo].cPixels.Set(s.At(), s.t);
				psDest->as[i].cPixels.Remove(s.At());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They were painted whole, so they're matched whole.
//
//////////////////////////////////////////////////////////////////////////
void CGameParts::CutWhole(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose) const
{
	SPaintedPerson	sBare;
	SPaintedPose	sPose;
	SPoint			sNeck;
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
	if (ePose == FP_Lying)
	{
		sBare.szPack = NULL;
		sBare.uiWorn &= ~(WN_Bag | WN_BackBox);
	}
	sModel = MakeModel(&sBare, ePose, 0, mbBack);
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
	psDest->sHead = GetHeadJoint(mePerson, ePose, 0, mbBack) + psDest->sMoved;
	if (IsFalling(ePose))
	{
		if (IsGang())
		{
			PartJacket(psDest);
		}
		PosePainted(&sPose, &gasPaintedPeople[mePerson], ePose, 0);
		sNeck = SPoint{FIGURE_FEET_X, FIGURE_FEET_Y} + GetPlace(sPose.sArms.sOverNeck, mbBack, 0).sHips + psDest->sMoved;
		TakeFallenHead(psDest, sModel.ac[CP_Top], ePose, sNeck.x + 1);
		psDest->sHead = sNeck + SPoint{0, GetHeadDrop(psDest->as[CP_Top].cPixels, sNeck)};
	}
	MoveCrumbs(psDest);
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
	if (mbBack && (ePart == CP_Top) && !IsCutWhole(ePose))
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
	sHead = GetPlace(sPose.sArms.sOverNeck, mbBack, mfTurn);
	asAt[CP_Legs] = {FIGURE_FEET_X, FIGURE_FEET_Y};
	asAt[CP_Top] = asAt[CP_Legs] + sHips.sHips + psCut->sMoved;
	asAt[CP_Pack] = asAt[CP_Top];
	asAt[CP_Head] = psCut->sHead;
	aiNear[CP_Legs] = 0;
	aiNear[CP_Top] = sHips.iHips;
	aiNear[CP_Pack] = sHips.iHips;
	aiNear[CP_Head] = sHead.iHips;
	psDest->sJoints = {sHips.sHips + psCut->sMoved, sHips.iHips, asAt[CP_Head] - asAt[CP_Top], sHead.iHips - sHips.iHips};
	if (mbBack && ((mePerson == PN_Gangman) || (mePerson == PN_Gangman2)) && !IsCutWhole(ePose))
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
	cFront = FindInFront(psCut, IsCutWhole(ePose));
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
	if (IsFalling(ePose))
	{
		//It hangs over whatever's behind it, from either side.
		for (const SPixelOf<SGamePaint>& s : psDest->ac[CP_Top])
		{
			if ((abs(s.x - psDest->sJoints.sHead.x) <= FALLEN_HEAD_REACH) && (abs(s.y - psDest->sJoints.sHead.y) <= FALLEN_HEAD_REACH))
			{
				psDest->sJoints.iHead = Greater(psDest->sJoints.iHead, s.t.iNear - 128 + FALLEN_HEAD_NEARER);
			}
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

