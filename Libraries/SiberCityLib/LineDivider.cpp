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
#include "CityNumbers.h"
#include "SlipRoads.h"
#include "LineDivider.h"


#define ARCH_LENGTH			8		//About this, and a bay under the motorway.
#define BAY_LENGTH			20
#define FOOTBRIDGE_WIDTH	2
#define FOOTBRIDGE_LEAST	50		//A length of canal as long as this has one half way, where it's the furthest round by the streets at its ends,
#define FOOTBRIDGE_APART	90		//and another for each this many game cells more, as far from each other as from the ends.
#define DOCK_NECK			3		//How far past the road the canal goes before the basin.


//////////////////////////////////////////////////////////////////////////
//
// Before the blocks beside it, whose alleys end at its lanes.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::Divide(uint16 uiBlock)
{
	SLayoutBlock*	psBlock;
	int32			iLength;
	int32			iDepth;

	psBlock = mpcLayout->GetBlocks()->Get(uiBlock);
	Start(uiBlock, mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX);
	iLength = GetLength(&mcBlock, mbAlongX);
	iDepth = GetBreadth(&mcBlock, mbAlongX);
	switch (psBlock->eLine)
	{
	case LK_Canal:		DivideCanal(iLength, iDepth);	break;
	case LK_Railway:	DivideRailway(iLength);			break;
	default:			DivideMotorway(iLength);		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Paved quays on both sides, and a footbridge where the next road is far.
// At the corner the outer quay goes round it and the water is wider, with
// what joins it to the next leg.  It's no wider by the road that it comes in
// under than it is on the other side of that, so there's paving beside it.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::DivideCanal(int32 iLength, int32 iDepth)
{
	int32	iBridge;
	int32	iBridges;
	int32	iAside;
	int32	iWater;
	int32	iNeck;
	int32	iFrom;
	int32	i;

	iWater = iDepth - QUAY_WIDTH;
	AddAlley(true, 0, iLength, 0, QUAY_WIDTH, true);
	if (mpcLayout->GetBlocks()->Get(muiBlock)->bDocks)
	{
		AddAlley(false, iLength - QUAY_WIDTH, iLength, QUAY_WIDTH, iDepth, true);
		iBridge = iLength - gasLineKinds[LK_Canal].iWidth + QUAY_WIDTH;
		iNeck = gasLineKinds[LK_Canal].iWidth - QUAY_WIDTH;
		AddAlley(true, 0, DOCK_NECK, iNeck, iDepth, true);
		AddAlley(true, DOCK_NECK, iBridge, iWater, iDepth, true);
		AddLot(0, DOCK_NECK, QUAY_WIDTH, iNeck, LU_Canal);
		AddLot(DOCK_NECK, iLength - QUAY_WIDTH, QUAY_WIDTH, iWater, LU_Canal);
		AddLot(iBridge, iLength - QUAY_WIDTH, iWater, iDepth, LU_Canal);
		return;
	}

	AddAlley(true, 0, iLength, iWater, iDepth, true);
	if (iLength < FOOTBRIDGE_LEAST)
	{
		AddLot(0, iLength, QUAY_WIDTH, iWater, LU_Canal);
		return;
	}
	iBridges = 1 + (iLength - FOOTBRIDGE_LEAST) / FOOTBRIDGE_APART;
	iAside = mpcRandom->Next(-2, 2);
	iFrom = 0;
	for (i = 1; i <= iBridges; i++)
	{
		iBridge = iLength * i / (iBridges + 1) + iAside;
		AddFootbridge(iBridge, iWater);
		AddLot(iFrom, iBridge, QUAY_WIDTH, iWater, LU_Canal);
		iFrom = iBridge + FOOTBRIDGE_WIDTH;
	}
	AddLot(iFrom, iLength, QUAY_WIDTH, iWater, LU_Canal);
}


//////////////////////////////////////////////////////////////////////////
//
// From one quay to the other over the water.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::AddFootbridge(int32 iBridge, int32 iWater)
{
	SLayoutCell*	psCell;
	CInt32Rect		cRect;
	int32			x;
	int32			y;

	AddAlley(false, iBridge, iBridge + FOOTBRIDGE_WIDTH, QUAY_WIDTH, iWater, true);
	Turn(&cRect, iBridge, iBridge + FOOTBRIDGE_WIDTH, QUAY_WIDTH, iWater);
	for (y = cRect.GetTop(); y < cRect.GetBottom(); y++)
	{
		for (x = cRect.GetLeft(); x < cRect.GetRight(); x++)
		{
			psCell = mpcLayout->GetCell(x, y);
			psCell->uiMarks |= LAYOUT_WATER | LAYOUT_LINE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arch at a time, with a lane on each side of them.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::DivideRailway(int32 iLength)
{
	uint16	uiLot;
	int32	iWidth;
	int32	iArches;
	int32	i;

	iWidth = gasLineKinds[LK_Railway].iWidth;
	AddAlley(true, 0, iLength, 0, LINE_LANE_WIDTH, false);
	AddAlley(true, 0, iLength, iWidth - LINE_LANE_WIDTH, iWidth, false);
	iArches = Greater((iLength + ARCH_LENGTH / 2) / ARCH_LENGTH, 1);
	for (i = 0; i < iArches; i++)
	{
		uiLot = AddLot(iLength * i / iArches, iLength * (i + 1) / iArches, LINE_LANE_WIDTH, iWidth - LINE_LANE_WIDTH, LU_Arch);
		mpcLayout->GetLots()->Get(uiLot)->iStoreys = 1;
		mpcLayout->GetLots()->Get(uiLot)->eKind = BK_Block;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lanes as well, and from each side of an arterial two slip roads, one on
// each side of what they go up to.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::DivideMotorway(int32 iLength)
{
	SLayoutRoad*	psRoad;
	CInt32Rect		cRect;
	int32			iWidth;
	int32			iLow;
	int32			iHigh;
	int32			iBays;
	int32			iPlace;
	int32			iEnd;
	int32			iBay;
	int32			i;

	iWidth = gasLineKinds[LK_Motorway].iWidth;
	AddAlley(true, 0, iLength, 0, LINE_LANE_WIDTH, false);
	AddAlley(true, 0, iLength, iWidth - LINE_LANE_WIDTH, iWidth, false);

	Turn(&cRect, 0, iLength, iWidth / 2, iWidth / 2 + 1);
	psRoad = mpcLayout->GetRoadAt(cRect.GetLeft() - (mbAlongX ? 1 : 0), cRect.GetTop() - (mbAlongX ? 0 : 1));
	iLow = ((iLength >= SLIP_LENGTH) && (psRoad != NULL) && (psRoad->eKind == CG_Arterial)) ? SLIP_LENGTH : 0;
	psRoad = mpcLayout->GetRoadAt(mbAlongX ? cRect.GetRight() : cRect.GetLeft(), mbAlongX ? cRect.GetTop() : cRect.GetBottom());
	iHigh = iLength;
	if ((iLength >= SLIP_LENGTH + iLow) && (psRoad != NULL) && (psRoad->eKind == CG_Arterial))
	{
		iHigh -= SLIP_LENGTH;
	}

	for (i = 0; i < 2; i++)
	{
		iPlace = (i == 0) ? LINE_LANE_WIDTH : iWidth - LINE_LANE_WIDTH - SLIP_WIDTH;
		if (iLow > 0)
		{
			AddLot(0, iLow, iPlace, iPlace + SLIP_WIDTH, LU_Slip);
			OpenSlip(-1, iPlace);
		}
		if (iHigh < iLength)
		{
			AddLot(iHigh, iLength, iPlace, iPlace + SLIP_WIDTH, LU_Slip);
			OpenSlip(iLength, iPlace);
		}
	}

	//Under it, and as wide as it all where there's no slip road.
	for (i = 0; i < 3; i++)
	{
		iPlace = (i == 0) ? 0 : ((i == 1) ? iLow : iHigh);
		iEnd = (i == 0) ? iLow : ((i == 1) ? iHigh : iLength);
		if (iEnd == iPlace)
		{
			continue;
		}
		iWidth = LINE_LANE_WIDTH + ((i == 1) ? 0 : SLIP_WIDTH);
		iBays = Greater((iEnd - iPlace + BAY_LENGTH / 2) / BAY_LENGTH, 1);
		for (iBay = 0; iBay < iBays; iBay++)
		{
			AddLot(iPlace + (iEnd - iPlace) * iBay / iBays, iPlace + (iEnd - iPlace) * (iBay + 1) / iBays, iWidth, gasLineKinds[LK_Motorway].iWidth - iWidth, LU_Undercroft);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its foot goes on over the pavement of the arterial, which people cross it
// by.  iAlong is the pavement's first game cell.
//
//////////////////////////////////////////////////////////////////////////
void CLineDivider::OpenSlip(int32 iAlong, int32 iAcross)
{
	SLayoutCell*	psCell;
	CInt32Rect		cRect;
	int32			iPavement;
	int32			x;
	int32			y;

	iPavement = gasRoadKinds[CG_Arterial].iPavement;
	Turn(&cRect, (iAlong < 0) ? -iPavement : iAlong, (iAlong < 0) ? 0 : iAlong + iPavement, iAcross, iAcross + SLIP_WIDTH);
	for (y = cRect.GetTop(); y < cRect.GetBottom(); y++)
	{
		for (x = cRect.GetLeft(); x < cRect.GetRight(); x++)
		{
			psCell = mpcLayout->GetCell(x, y);
			psCell->uiGround = CG_Arterial;
			psCell->uiMarks = (uint8)(LAYOUT_LINE | LAYOUT_CROSSING | (mbAlongX ? LAYOUT_ALONG_X : LAYOUT_ALONG_Y));
		}
	}
}
