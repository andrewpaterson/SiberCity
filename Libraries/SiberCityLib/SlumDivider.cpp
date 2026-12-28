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
#include "SlumDivider.h"


#define SLUM_ALLEY			2
#define SLUM_SECTION		24		//Game cells that a section's about as long as.
#define SLUM_PAIR			14		//That two rows and the yard between them take, about.
#define SLUM_PAIRS_MOST		16
#define SLUM_CROOKED		2		//How far an alley's moved from where it would be.
#define SLUM_LOT_LEAST		5
#define SLUM_LOT_MOST		7
#define SLUM_ROW_DEEPEST	6
#define SLUM_GAPS			30		//Of 100 lots, how many have a gap after them,
#define SLUM_GAP			2		//as wide as this.
#define SLUM_SQUARE			9
#define SLUM_COURT			5


//////////////////////////////////////////////////////////////////////////
//
// The alleys across it go from road to road, so they're put down before
// those that end at them.
//
//////////////////////////////////////////////////////////////////////////
void CSlumDivider::Divide(uint16 uiBlock)
{
	SLayoutBlock*	psBlock;
	int32			aiEnds[SLUM_PAIRS_MOST];
	int32			iLength;
	int32			iDepth;
	int32			iSections;
	int32			iFrom;
	int32			iSquare;
	int32			i;
	bool			bLowRoad;
	bool			bHighRoad;

	psBlock = mpcLayout->GetBlocks()->Get(uiBlock);
	Start(uiBlock, psBlock->cRect.GetWidth() >= psBlock->cRect.GetHeight());
	iLength = GetLength(&mcBlock, mbAlongX);
	iDepth = GetBreadth(&mcBlock, mbAlongX);
	bLowRoad = GetStart(&mcBlock, !mbAlongX) > 0;
	bHighRoad = GetEnd(&mcBlock, !mbAlongX) < (mbAlongX ? mpcLayout->GetDepth() : mpcLayout->GetWidth());

	iSections = Lesser(Greater((iLength + SLUM_SECTION / 2) / (SLUM_SECTION + SLUM_ALLEY), 1), SLUM_PAIRS_MOST);
	for (i = 0; i < iSections; i++)
	{
		aiEnds[i] = iLength;
		if (i < iSections - 1)
		{
			aiEnds[i] = iLength * (i + 1) / iSections - SLUM_ALLEY / 2 + mpcRandom->Next(-SLUM_CROOKED, SLUM_CROOKED);
			AddAlley(false, aiEnds[i], aiEnds[i] + SLUM_ALLEY, 0, iDepth, false);
		}
	}

	iFrom = 0;
	iSquare = mpcRandom->Next(0, (iSections > 1) ? 1 : 0);
	for (i = 0; i < iSections; i++)
	{
		DivideSection(iFrom, aiEnds[i], iDepth, bLowRoad, bHighRoad, (i & 1) == iSquare, i & 1);
		iFrom = aiEnds[i] + SLUM_ALLEY;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the city's edge is along the block there's one row, as it only has
// the alley in front of it to be got to by.  If there's no room for that it's
// one row from the road.  Every second pair has a court, from pair iCourts on, but for the one with the square.
//
//////////////////////////////////////////////////////////////////////////
void CSlumDivider::DivideSection(int32 iFrom, int32 iTo, int32 iDepth, bool bLowRoad, bool bHighRoad, bool bSquare, int32 iCourts)
{
	int32	aiPairs[SLUM_PAIRS_MOST + 1];
	int32	iLow;
	int32	iHigh;
	int32	iPairs;
	int32	iSquare;
	int32	iOpen;
	int32	i;

	iLow = bLowRoad ? 0 : SLUM_ROW_DEEPEST + SLUM_ALLEY;
	iHigh = bHighRoad ? iDepth : iDepth - SLUM_ROW_DEEPEST - SLUM_ALLEY;
	if (iHigh - iLow < SLUM_LOT_LEAST)
	{
		DivideShallow(iFrom, iTo, bLowRoad ? 0 : iDepth, bLowRoad ? iDepth : 0);
		return;
	}
	iPairs = Lesser(Greater((iHigh - iLow + SLUM_ALLEY + SLUM_PAIR / 2) / (SLUM_PAIR + SLUM_ALLEY), 1), SLUM_PAIRS_MOST);
	for (i = 0; i <= iPairs; i++)
	{
		//Where each pair starts, as if there were an alley after the last as well.
		aiPairs[i] = iLow + (iHigh - iLow + SLUM_ALLEY) * i / iPairs;
		aiPairs[i] += ((i > 0) && (i < iPairs)) ? mpcRandom->Next(-SLUM_CROOKED / 2, SLUM_CROOKED / 2) : 0;
	}

	if (!bLowRoad)
	{
		AddAlley(true, iFrom, iTo, iLow - SLUM_ALLEY, iLow, false);
	}
	for (i = 1; i < iPairs; i++)
	{
		AddAlley(true, iFrom, iTo, aiPairs[i] - SLUM_ALLEY, aiPairs[i], false);
	}
	if (!bHighRoad)
	{
		AddAlley(true, iFrom, iTo, iHigh, iHigh + SLUM_ALLEY, false);
	}

	if (!bLowRoad)
	{
		DivideRow(iFrom, iTo, iLow - SLUM_ALLEY, 0);
	}
	iSquare = bSquare ? mpcRandom->Next(0, iPairs - 1) : iPairs;
	for (i = 0; i < iPairs; i++)
	{
		iOpen = ((i & 1) == iCourts) ? SLUM_COURT : 0;
		iOpen = (i == iSquare) ? SLUM_SQUARE : iOpen;
		DividePair(iFrom, iTo, aiPairs[i], aiPairs[i + 1] - SLUM_ALLEY, iOpen);
	}
	if (!bHighRoad)
	{
		DivideRow(iFrom, iTo, iHigh + SLUM_ALLEY, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two rows, each with an alley or a street in front of it, or one where it's
// shallow.  A square or a court goes from the one to the other, and is iOpen long.
//
//////////////////////////////////////////////////////////////////////////
void CSlumDivider::DividePair(int32 iFrom, int32 iTo, int32 iLow, int32 iHigh, int32 iOpen)
{
	int32	iFirst;
	int32	iSecond;
	int32	iMost;
	int32	iAt;

	if ((iOpen > 0) && (iTo - iFrom >= iOpen + SLUM_LOT_LEAST))
	{
		iAt = mpcRandom->Next(iFrom, iTo - iOpen);
		iAt = (iAt - iFrom < SLUM_LOT_LEAST) ? iFrom : ((iTo - iOpen - iAt < SLUM_LOT_LEAST) ? iTo - iOpen : iAt);
		AddLot(iAt, iAt + iOpen, iLow, iHigh, LU_Yard);
		if (iAt > iFrom)
		{
			DividePair(iFrom, iAt, iLow, iHigh, 0);
		}
		if (iAt + iOpen < iTo)
		{
			DividePair(iAt + iOpen, iTo, iLow, iHigh, 0);
		}
		return;
	}

	if (iHigh - iLow < SLUM_LOT_LEAST * 2)
	{
		DivideShallow(iFrom, iTo, iLow, iHigh);
		return;
	}
	iMost = Lesser((iHigh - iLow) / 2, SLUM_ROW_DEEPEST);
	iFirst = iLow + mpcRandom->Next(SLUM_LOT_LEAST, iMost);
	iSecond = iHigh - mpcRandom->Next(SLUM_LOT_LEAST, iMost);
	DivideRow(iFrom, iTo, iLow, iFirst);
	DivideRow(iFrom, iTo, iHigh, iSecond);
	if (iSecond > iFirst)
	{
		AddLot(iFrom, iTo, iFirst, iSecond, LU_Yard);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One row, with a yard behind it if there's any more.  iFront is the side that has the road.
//
//////////////////////////////////////////////////////////////////////////
void CSlumDivider::DivideShallow(int32 iFrom, int32 iTo, int32 iFront, int32 iBack)
{
	int32	iDeep;
	int32	iRow;

	iDeep = Absolute(iBack - iFront);
	if (iDeep < SLUM_LOT_LEAST)
	{
		AddLot(iFrom, iTo, iFront, iBack, LU_Yard);
		return;
	}
	iRow = Lesser(iDeep, SLUM_ROW_DEEPEST);
	iRow = iFront + ((iBack > iFront) ? iRow : -iRow);
	DivideRow(iFrom, iTo, iFront, iRow);
	if (iRow != iBack)
	{
		AddLot(iFrom, iTo, iRow, iBack, LU_Yard);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's too narrow for a stack is a yard.
//
//////////////////////////////////////////////////////////////////////////
void CSlumDivider::DivideRow(int32 iFrom, int32 iTo, int32 iFront, int32 iBack)
{
	int32	iWide;

	while (iTo - iFrom >= SLUM_LOT_LEAST)
	{
		iWide = mpcRandom->Next(SLUM_LOT_LEAST, Lesser(SLUM_LOT_MOST, iTo - iFrom));
		iWide = ((iTo - iFrom > SLUM_LOT_MOST) || (iTo - iFrom - iWide >= SLUM_GAP)) ? iWide : iTo - iFrom;
		AddLot(iFrom, iFrom + iWide, iFront, iBack, LU_Stack);
		iFrom += iWide;
		if ((iTo - iFrom >= SLUM_GAP + SLUM_LOT_LEAST) && (mpcRandom->Next(0, 99) < SLUM_GAPS))
		{
			AddLot(iFrom, iFrom + SLUM_GAP, iFront, iBack, LU_Yard);
			iFrom += SLUM_GAP;
		}
	}
	if (iTo > iFrom)
	{
		AddLot(iFrom, iTo, iFront, iBack, LU_Yard);
	}
}

