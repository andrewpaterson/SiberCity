/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BlockDivider.h"


#define DIVIDER_LOT_DEPTH		12	//The least depth of a lot that's built on,
#define DIVIDER_LOT_DEEPEST		24	//and the most.  What's left of a strip is a yard.
#define DIVIDER_YARD_MIN		6
#define DIVIDER_YARD_MAX		12
#define DIVIDER_BEND_LENGTH		56	//A block at least as long may have an alley that bends or ends.
#define DIVIDER_BEND_LEAST		5	//How far to the side a bend goes.
#define DIVIDER_BEND_MOST		9
#define DIVIDER_ARCADE_WIDTH	3
#define DIVIDER_PASSAGE_WIDTH	3	//The way from an alley past a second row's lot to the yard behind it.


const SBlockKind	gasBlockKinds[] =
{
	{{14,	28},	14,	70},	//Dense commerce.
	{{10,	18},	24,	60},	//Light commerce.
	{{12,	24},	24,	15},	//Dense housing.
	{{10,	18},	34,	0},		//Light housing.
	{{14,	28},	34,	0},		//Light industry.
	{{22,	40},	30,	0},		//Industry.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::Init(CCityLayout* pcLayout, CRandom* pcRandom)
{
	mpcLayout = pcLayout;
	mpcRandom = pcRandom;
	muiBlock = CITY_NONE;
	mcBlock.Init(0, 0, 0, 0);
	mbAlongX = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::Kill(void)
{
	mpcRandom = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Its district is needed first.  A block on the city's edge always has an
// alley, as lots along the edge have no other road.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::Divide(uint16 uiBlock, int32 iAlleyDepth)
{
	SLayoutBlock*	psBlock;
	int32			iLength;
	int32			iDepth;
	bool			bLowRoad;
	bool			bHighRoad;

	psBlock = mpcLayout->GetBlocks()->Get(uiBlock);
	muiBlock = uiBlock;
	mcBlock = psBlock->cRect;
	mbAlongX = mcBlock.GetWidth() >= mcBlock.GetHeight();
	iLength = mbAlongX ? mcBlock.GetWidth() : mcBlock.GetHeight();
	iDepth = mbAlongX ? mcBlock.GetHeight() : mcBlock.GetWidth();
	bLowRoad = (mbAlongX ? mcBlock.GetTop() : mcBlock.GetLeft()) > 0;
	bHighRoad = mbAlongX ? (mcBlock.GetBottom() < mpcLayout->GetDepth()) : (mcBlock.GetRight() < mpcLayout->GetWidth());
	if ((iDepth < iAlleyDepth) && !psBlock->bEdge)
	{
		DivideTwoRows(iLength, iDepth);
	}
	else
	{
		DivideByAlley(iLength, iDepth, bLowRoad, bHighRoad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Back to back, each on its own road.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::DivideTwoRows(int32 iLength, int32 iDepth)
{
	if (iDepth < 2 * DIVIDER_LOT_DEPTH)
	{
		DivideStrip(0, iLength, 0, iDepth, true, true);
		return;
	}
	DivideStrip(0, iLength, 0, iDepth / 2, true, false);
	DivideStrip(0, iLength, iDepth, iDepth / 2, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it bends the two halves are joined across the block, and the
// strips at the bend reach as far as the alley does.  The roads' heights
// are planned in order, so the short piece at the bend comes before the
// second half: between two that were already planned it might be too steep.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::DivideByAlley(int32 iLength, int32 iDepth, bool bLowRoad, bool bHighRoad)
{
	int32	iWidth;
	int32	iFirst;
	int32	iSecond;
	int32	iBend;
	int32	iMove;

	iWidth = mpcRandom->Next(2, 3);
	iFirst = (iDepth - iWidth) / 2 + mpcRandom->Next(-2, 2);
	iSecond = iFirst;
	if ((iLength >= DIVIDER_BEND_LENGTH) && IsLikely(60))
	{
		if (!mpcLayout->GetBlocks()->Get(muiBlock)->bEdge && IsLikely(40))
		{
			DivideRoundCourt(iLength, iDepth, iFirst, iWidth);
			return;
		}
		iMove = mpcRandom->Next(DIVIDER_BEND_LEAST, DIVIDER_BEND_MOST);
		iSecond = IsLikely(50) ? iFirst + iMove : iFirst - iMove;
		iSecond = Lesser(Greater(iSecond, DIVIDER_LOT_DEPTH), iDepth - DIVIDER_LOT_DEPTH - iWidth);
	}
	if (Absolute(iSecond - iFirst) <= iWidth)
	{
		AddAlley(true, 0, iLength, iFirst, iFirst + iWidth, false);
		DivideStrip(0, iLength, 0, iFirst, bLowRoad, true);
		DivideStrip(0, iLength, iDepth, iFirst + iWidth, bHighRoad, true);
		return;
	}

	iBend = iLength * mpcRandom->Next(38, 62) / 100;
	AddAlley(true, 0, iBend + iWidth, iFirst, iFirst + iWidth, false);
	AddAlley(false, iBend, iBend + iWidth, Lesser(iFirst, iSecond) + iWidth, Greater(iFirst, iSecond), false);
	AddAlley(true, iBend, iLength, iSecond, iSecond + iWidth, false);
	if (iFirst < iSecond)
	{
		DivideStrip(0, iBend + iWidth, 0, iFirst, bLowRoad, true);
		DivideStrip(iBend + iWidth, iLength, 0, iSecond, bLowRoad, true);
		DivideStrip(0, iBend, iDepth, iFirst + iWidth, bHighRoad, true);
		DivideStrip(iBend, iLength, iDepth, iSecond + iWidth, bHighRoad, true);
	}
	else
	{
		DivideStrip(0, iBend, 0, iFirst, bLowRoad, true);
		DivideStrip(iBend, iLength, 0, iSecond, bLowRoad, true);
		DivideStrip(0, iBend + iWidth, iDepth, iFirst + iWidth, bHighRoad, true);
		DivideStrip(iBend + iWidth, iLength, iDepth, iSecond + iWidth, bHighRoad, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The alley ends half way, in a yard with lots on its other three sides.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::DivideRoundCourt(int32 iLength, int32 iDepth, int32 iAlley, int32 iWidth)
{
	const SLotLengths*	psLengths;
	int32				iEnd;
	int32				iFar;
	int32				iYard;
	int32				iLow;

	psLengths = &gasBlockKinds[mpcLayout->GetBlocks()->Get(muiBlock)->eDistrict].sLengths;
	iFar = iLength - Greater(DIVIDER_LOT_DEPTH, Lesser(iLength / 5, DIVIDER_LOT_DEEPEST));
	iEnd = iLength * mpcRandom->Next(34, 44) / 100;
	iYard = Lesser(iDepth - 2 * DIVIDER_LOT_DEPTH, mpcRandom->Next(DIVIDER_YARD_MAX, DIVIDER_YARD_MAX + 6));
	iLow = Lesser(Greater(iAlley + iWidth / 2 - iYard / 2, DIVIDER_LOT_DEPTH), iDepth - DIVIDER_LOT_DEPTH - iYard);

	AddAlley(true, 0, iEnd, iAlley, iAlley + iWidth, false);
	AddLot(iEnd, iFar, iLow, iLow + iYard, LU_Yard);
	DivideStrip(0, iEnd, 0, iAlley, true, true);
	DivideStrip(0, iEnd, iDepth, iAlley + iWidth, true, true);
	DivideStrip(iEnd, iFar, 0, iLow, true, false);
	DivideStrip(iEnd, iFar, iDepth, iLow + iYard, true, false);

	//Across the end, on the side street.
	if (iDepth / 2 >= psLengths->iMin)
	{
		AddLot(iFar, iLength, 0, iDepth / 2, LU_Vacant);
		AddLot(iFar, iLength, iDepth / 2, iDepth, LU_Vacant);
	}
	else
	{
		AddLot(iFar, iLength, 0, iDepth, LU_Vacant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Into as many lots as chance gives, of those the district's lengths
// allow, with gaps between some where there's room for one.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::DivideStrip(int32 iFrom, int32 iTo, int32 iOuter, int32 iInner, bool bOuterRoad, bool bInnerRoad)
{
	const SBlockKind*	psKind;
	SBlockStrip			sStrip;
	int32				iLength;
	int32				iFewest;
	int32				iMost;
	int32				iLots;
	int32				iPlace;
	int32				iPiece;
	int32				iGap;
	int32				iFirst;

	sStrip.iFrom = iFrom;
	sStrip.iTo = iTo;
	sStrip.iOuter = iOuter;
	sStrip.iInner = iInner;
	sStrip.bOuterRoad = bOuterRoad;
	sStrip.bInnerRoad = bInnerRoad;
	sStrip.bFront = iOuter > iInner;

	psKind = &gasBlockKinds[mpcLayout->GetBlocks()->Get(muiBlock)->eDistrict];
	iLength = iTo - iFrom;
	iFewest = (iLength + psKind->sLengths.iMax - 1) / psKind->sLengths.iMax;
	iFewest = (iFewest * psKind->sLengths.iMin > iLength) ? Greater(iFewest - 1, 1) : iFewest;	//One a little too long, not two too short.
	iMost = Greater(iLength / psKind->sLengths.iMin, iFewest);
	iFirst = mpcRandom->Next(iFewest, iMost);
	iPlace = iFrom;
	for (iLots = iFirst; iLots > 0; iLots--)
	{
		if ((iLots < iFirst) && IsLikely(sStrip.bFront ? psKind->iGaps * 3 / 2 : psKind->iGaps))
		{
			iGap = AddGap(&sStrip, iPlace, iLength - iLots * psKind->sLengths.iMin);
			iPlace += iGap;
			iLength -= iGap;
		}
		iPiece = GetRandomCut(mpcRandom, iLength, iLots, 0, psKind->sLengths.iMin, psKind->sLengths.iMax);
		AddPiece(&sStrip, iPlace, iPlace + iPiece);
		iPlace += iPiece;
		iLength -= iPiece;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Returns how long it is, 0 if there's no room for one.  Only a strip with
// a road on both sides has arcades, as they go through to it.
//
//////////////////////////////////////////////////////////////////////////
int32 CBlockDivider::AddGap(SBlockStrip* psStrip, int32 iPlace, int32 iMost)
{
	const SBlockKind*	psKind;
	int32				iGap;

	psKind = &gasBlockKinds[mpcLayout->GetBlocks()->Get(muiBlock)->eDistrict];
	if ((iMost >= DIVIDER_ARCADE_WIDTH) && psStrip->bOuterRoad && psStrip->bInnerRoad && IsLikely(psKind->iArcades))
	{
		AddAlley(false, iPlace, iPlace + DIVIDER_ARCADE_WIDTH, psStrip->iOuter, psStrip->iInner, true);
		return DIVIDER_ARCADE_WIDTH;
	}
	if (iMost < DIVIDER_YARD_MIN)
	{
		return 0;
	}
	iGap = mpcRandom->Next(DIVIDER_YARD_MIN, Lesser(iMost, DIVIDER_YARD_MAX - 2));
	AddLot(iPlace, iPlace + iGap, psStrip->iOuter, psStrip->iInner, LU_Yard);
	return iGap;
}


//////////////////////////////////////////////////////////////////////////
//
// The lot on the street, or on the alley if there's no street, and what's
// behind it.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::AddPiece(SBlockStrip* psStrip, int32 iFrom, int32 iTo)
{
	int32	iFront;
	int32	iIn;		//Away from the lot's road.
	int32	iDepth;
	int32	iLot;
	int32	iSecond;
	int32	iYard;

	iFront = psStrip->bOuterRoad ? psStrip->iOuter : psStrip->iInner;
	iIn = ((psStrip->iInner > psStrip->iOuter) == psStrip->bOuterRoad) ? 1 : -1;
	iDepth = Absolute(psStrip->iInner - psStrip->iOuter);
	if ((iDepth < DIVIDER_LOT_DEPTH + DIVIDER_YARD_MIN) || ((iDepth <= DIVIDER_LOT_DEEPEST) && !IsLikely(35)))
	{
		AddLot(iFrom, iTo, iFront, iFront + iIn * iDepth, LU_Vacant);
		return;
	}

	iYard = mpcRandom->Next(DIVIDER_YARD_MIN, DIVIDER_YARD_MAX);
	iSecond = iDepth - DIVIDER_LOT_DEPTH - iYard;
	if (psStrip->bOuterRoad && psStrip->bInnerRoad && (iSecond >= DIVIDER_LOT_DEPTH) && (iTo - iFrom >= DIVIDER_LOT_DEPTH + DIVIDER_PASSAGE_WIDTH) && IsLikely(65))
	{
		//Two rows, the yard between them reached past the end of the second.
		iSecond = mpcRandom->Next(DIVIDER_LOT_DEPTH, iSecond);
		iLot = iDepth - iYard - iSecond;
		AddLot(iFrom, iTo, iFront, iFront + iIn * iLot, LU_Vacant);
		AddLot(iFrom, iTo, iFront + iIn * iLot, iFront + iIn * (iLot + iYard), LU_Yard);
		AddLot(iFrom, iFrom + DIVIDER_PASSAGE_WIDTH, iFront + iIn * (iLot + iYard), iFront + iIn * iDepth, LU_Yard);
		AddLot(iFrom + DIVIDER_PASSAGE_WIDTH, iTo, iFront + iIn * (iLot + iYard), iFront + iIn * iDepth, LU_Vacant);
		return;
	}

	iYard = Lesser(iYard, iDepth - DIVIDER_LOT_DEPTH);
	iLot = Lesser(iDepth - iYard, DIVIDER_LOT_DEEPEST);
	AddLot(iFrom, iTo, iFront, iFront + iIn * iLot, LU_Vacant);
	AddLot(iFrom, iTo, iFront + iIn * iLot, iFront + iIn * iDepth, LU_Yard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBlockDivider::IsLikely(int32 iPercent)
{
	return mpcRandom->Next(0, 99) < iPercent;
}


//////////////////////////////////////////////////////////////////////////
//
// A place in the block, from along it and across it to the city's cells.
// The two edges across may be either way round.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2)
{
	int32	iLow;
	int32	iHigh;

	iLow = Lesser(iAcross1, iAcross2);
	iHigh = Greater(iAcross1, iAcross2);
	if (mbAlongX)
	{
		pcDest->Init(mcBlock.GetLeft() + iFrom, mcBlock.GetTop() + iLow, mcBlock.GetLeft() + iTo, mcBlock.GetTop() + iHigh);
	}
	else
	{
		pcDest->Init(mcBlock.GetLeft() + iLow, mcBlock.GetTop() + iFrom, mcBlock.GetLeft() + iHigh, mcBlock.GetTop() + iTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::AddAlley(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bArcade)
{
	CInt32Rect	cRect;
	uint16		uiRoad;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiRoad = mpcLayout->AddRoad(CG_Alley, bAlong == mbAlongX, &cRect);
	mpcLayout->GetRoads()->Get(uiRoad)->bArcade = bArcade;
}


//////////////////////////////////////////////////////////////////////////
//
// A lot that's to be built on is vacant until its use is picked.
//
//////////////////////////////////////////////////////////////////////////
void CBlockDivider::AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse)
{
	CInt32Rect	cRect;
	uint16		uiLot;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiLot = mpcLayout->AddLot(&cRect, muiBlock);
	mpcLayout->GetLots()->Get(uiLot)->eUse = eUse;
}

