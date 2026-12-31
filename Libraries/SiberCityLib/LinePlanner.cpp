/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "LinePlanner.h"
#include "CityNumbers.h"


#define ARCH_LENGTH			8		//About this, and a bay under the motorway.
#define BAY_LENGTH			20
#define FOOTBRIDGE_WIDTH	2
#define FOOTBRIDGE_LEAST	50		//A length of canal as long as this has one half way.
#define LINE_CANAL_IN		0		//Which of the lines the canal's two legs are, as AddLines adds them: to where it turns,
#define LINE_CANAL_ON		1		//and on from there.


//////////////////////////////////////////////////////////////////////////
//
// x for y.
//
//////////////////////////////////////////////////////////////////////////
void TurnRect(CInt32Rect* pcRect)
{
	CInt32Rect	cRect;

	cRect = *pcRect;
	pcRect->Init(cRect.GetTop(), cRect.GetLeft(), cRect.GetBottom(), cRect.GetRight());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddLine(ELineKind eKind, bool bAlongX, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, bool bTurned)
{
	SLayoutLine*	psLine;

	psLine = mpcLayout->GetLines()->Add();
	psLine->eKind = eKind;
	psLine->bAlongX = bAlongX != bTurned;
	psLine->cRect.Init(iLeft, iTop, iRight, iBottom);
	if (bTurned)
	{
		TurnRect(&psLine->cRect);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places are the least x of the railway and of the canal's second leg,
// and the least y of the canal's first and of the motorway, all of them
// turned if the city is.  Where two cross, the ground is the one's that's
// first here.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddLines(int32 iRailway, SInt32Vec2 sCanal, int32 iMotorway, bool bTurned)
{
	int32	iAcross;
	int32	iDown;
	int32	iWidth;

	iAcross = bTurned ? mpcLayout->GetDepth() : mpcLayout->GetWidth();
	iDown = bTurned ? mpcLayout->GetWidth() : mpcLayout->GetDepth();
	iWidth = gasLineKinds[LK_Canal].iWidth;
	AddLine(LK_Canal, true, 0, sCanal.y, sCanal.x + iWidth, sCanal.y + iWidth, bTurned);
	AddLine(LK_Canal, false, sCanal.x, sCanal.y + iWidth + DOCK_DEPTH, sCanal.x + iWidth, iDown, bTurned);
	AddLine(LK_Railway, false, iRailway, 0, iRailway + gasLineKinds[LK_Railway].iWidth, iDown, bTurned);
	AddLine(LK_Motorway, true, 0, iMotorway, iAcross, iMotorway + gasLineKinds[LK_Motorway].iWidth, bTurned);
}


//////////////////////////////////////////////////////////////////////////
//
// The canal's two legs, if it's in this superblock that it turns.
//
//////////////////////////////////////////////////////////////////////////
bool CLinePlanner::FindCorner(CInt32Rect* pcSuperblock, CInt32Rect* pcFirst, CInt32Rect* pcSecond)
{
	SLayoutLine*	psLine;

	if (mpcLayout->GetLines()->NumElements() == 0)
	{
		return false;
	}
	psLine = mpcLayout->GetLines()->Get(LINE_CANAL_IN);
	*pcFirst = psLine->cRect;
	*pcSecond = mpcLayout->GetLines()->Get(LINE_CANAL_ON)->cRect;
	if (psLine->bAlongX)
	{
		return (pcFirst->GetRight() > pcSuperblock->GetLeft()) && (pcFirst->GetRight() < pcSuperblock->GetRight()) && (pcFirst->GetTop() >= pcSuperblock->GetTop()) && (pcFirst->GetTop() < pcSuperblock->GetBottom());
	}
	return (pcFirst->GetBottom() > pcSuperblock->GetTop()) && (pcFirst->GetBottom() < pcSuperblock->GetBottom()) && (pcFirst->GetLeft() >= pcSuperblock->GetLeft()) && (pcFirst->GetLeft() < pcSuperblock->GetRight());
}


//////////////////////////////////////////////////////////////////////////
//
// The line that goes right through a superblock that way, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SLayoutLine* CLinePlanner::FindLine(CInt32Rect* pcSuperblock, bool bAlongX)
{
	SLayoutLine*	psLine;
	size			ui;

	for (ui = 0; ui < mpcLayout->GetLines()->NumElements(); ui++)
	{
		psLine = mpcLayout->GetLines()->Get(ui);
		if ((psLine->bAlongX == bAlongX) && psLine->cRect.Intersect(pcSuperblock))
		{
			return psLine;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether that place along a line is a road's that crosses it, or that of a
// line before it.
//
//////////////////////////////////////////////////////////////////////////
bool CLinePlanner::IsTaken(uint16 uiLine, int32 iAlong)
{
	SLayoutLine*	psLine;
	uint16			ui;
	int32			x;
	int32			y;

	psLine = mpcLayout->GetLines()->Get(uiLine);
	x = psLine->bAlongX ? iAlong : (psLine->cRect.GetLeft() + psLine->cRect.GetRight()) / 2;
	y = psLine->bAlongX ? (psLine->cRect.GetTop() + psLine->cRect.GetBottom()) / 2 : iAlong;
	for (ui = 0; ui < uiLine; ui++)
	{
		if (mpcLayout->GetLines()->Get(ui)->cRect.ContainsPoint(x, y))
		{
			return true;
		}
	}
	return mpcLayout->GetCell(x, y)->uiRoad != CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Once the streets are there.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddBlocks(void)
{
	size	ui;

	for (ui = 0; ui < mpcLayout->GetLines()->NumElements(); ui++)
	{
		AddLineBlocks((uint16)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One for each length between the roads, and what the roads that cross it
// are told.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddLineBlocks(uint16 uiLine)
{
	SLayoutLine		sLine;
	SLayoutCell*	psCell;
	CInt32Rect		cRect;
	SInt32Vec2		sCell;
	int32			iEnd;
	int32			iAcross;
	int32			iWidth;
	int32			iFrom;
	int32			iTo;
	int32			iDeeper;

	sLine = *mpcLayout->GetLines()->Get(uiLine);
	iFrom = GetStart(&sLine.cRect, sLine.bAlongX);
	iEnd = GetEnd(&sLine.cRect, sLine.bAlongX);
	iWidth = gasLineKinds[sLine.eKind].iWidth;
	while (iFrom < iEnd)
	{
		for (iTo = iFrom; (iTo < iEnd) && !IsTaken(uiLine, iTo); iTo++)
		{
		}
		if (iTo > iFrom)
		{
			iDeeper = ((uiLine == LINE_CANAL_IN) && (iTo == iEnd)) ? DOCK_DEPTH : 0;
			InitAlong(&cRect, sLine.bAlongX, iFrom, iTo, GetStart(&sLine.cRect, !sLine.bAlongX), GetEnd(&sLine.cRect, !sLine.bAlongX) + iDeeper);
			mpcLayout->AddBlock(&cRect, sLine.eKind, uiLine)->bDocks = iDeeper > 0;
			iFrom = iTo;
			continue;
		}

		for (iAcross = 0; iAcross < iWidth; iAcross++)
		{
			sCell = GetCellAlong(&sLine.cRect, sLine.bAlongX, iFrom - GetStart(&sLine.cRect, sLine.bAlongX), iAcross);
			psCell = mpcLayout->GetCell(sCell.x, sCell.y);
			psCell->uiMarks |= (psCell->uiRoad != CITY_NONE) ? LAYOUT_LINE : 0;
			psCell->uiMarks |= ((psCell->uiRoad != CITY_NONE) && (sLine.eKind == LK_Canal) && (iAcross >= QUAY_WIDTH) && (iAcross < iWidth - QUAY_WIDTH)) ? LAYOUT_WATER : 0;
		}
		iFrom++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As many as there may be, in the lengths of the railway between roads that
// are nearest to being evenly along it.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddStations(void)
{
	SLayoutBlock*	psBlock;
	SLayoutStation*	psStation;
	SLayoutLine*	psLine;
	uint16			uiLast;
	uint16			uiBest;
	size			ui;
	int32			iStation;
	int32			iLength;
	int32			iMiddle;
	int32			iAway;
	int32			iBest;
	int32			iBestMiddle;

	uiLast = CITY_NONE;
	for (iStation = 0; iStation < STATIONS_MOST; iStation++)
	{
		uiBest = CITY_NONE;
		iBest = 0;
		iBestMiddle = 0;
		for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
		{
			psBlock = mpcLayout->GetBlocks()->Get(ui);
			if (psBlock->eLine != LK_Railway)
			{
				continue;
			}
			psLine = mpcLayout->GetLines()->Get(psBlock->uiLine);
			iLength = GetLength(&psLine->cRect, psLine->bAlongX);
			iMiddle = (GetStart(&psBlock->cRect, psLine->bAlongX) + GetEnd(&psBlock->cRect, psLine->bAlongX)) / 2;
			iAway = iLength * (2 * iStation + 1) / (2 * STATIONS_MOST) - iMiddle;
			iAway = (iAway < 0) ? -iAway : iAway;
			if ((GetLength(&psBlock->cRect, psLine->bAlongX) >= PLATFORM_LENGTH + 2 * STATION_STAIRS + 2) && ((uiBest == CITY_NONE) || (iAway < iBest)))
			{
				uiBest = (uint16)ui;
				iBest = iAway;
				iBestMiddle = iMiddle;
			}
		}
		if ((uiBest == CITY_NONE) || (uiBest == uiLast))
		{
			continue;
		}

		uiLast = uiBest;
		psBlock = mpcLayout->GetBlocks()->Get(uiBest);
		psStation = mpcLayout->GetStations()->Add();
		psStation->uiLine = psBlock->uiLine;
		iBestMiddle -= PLATFORM_LENGTH / 2;
		if (mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX)
		{
			psStation->cRect.Init(iBestMiddle, psBlock->cRect.GetTop(), iBestMiddle + PLATFORM_LENGTH, psBlock->cRect.GetBottom());
		}
		else
		{
			psStation->cRect.Init(psBlock->cRect.GetLeft(), iBestMiddle, psBlock->cRect.GetRight(), iBestMiddle + PLATFORM_LENGTH);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before the blocks beside it, whose alleys end at its lanes.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::Divide(uint16 uiBlock)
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
// what joins it to the next leg.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::DivideCanal(int32 iLength, int32 iDepth)
{
	SLayoutCell*	psCell;
	CInt32Rect		cRect;
	int32			iBridge;
	int32			iWater;
	int32			x;
	int32			y;

	iWater = iDepth - QUAY_WIDTH;
	AddAlley(true, 0, iLength, 0, QUAY_WIDTH, true);
	if (mpcLayout->GetBlocks()->Get(muiBlock)->bDocks)
	{
		AddAlley(false, iLength - QUAY_WIDTH, iLength, QUAY_WIDTH, iDepth, true);
		iBridge = iLength - gasLineKinds[LK_Canal].iWidth + QUAY_WIDTH;
		AddAlley(true, 0, iBridge, iWater, iDepth, true);
		AddLot(0, iLength - QUAY_WIDTH, QUAY_WIDTH, iWater, LU_Canal);
		AddLot(iBridge, iLength - QUAY_WIDTH, iWater, iDepth, LU_Canal);
		return;
	}

	AddAlley(true, 0, iLength, iWater, iDepth, true);
	if (iLength < FOOTBRIDGE_LEAST)
	{
		AddLot(0, iLength, QUAY_WIDTH, iWater, LU_Canal);
		return;
	}
	iBridge = iLength * mpcRandom->Next(40, 60) / 100;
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
	AddLot(0, iBridge, QUAY_WIDTH, iWater, LU_Canal);
	AddLot(iBridge + FOOTBRIDGE_WIDTH, iLength, QUAY_WIDTH, iWater, LU_Canal);
}


//////////////////////////////////////////////////////////////////////////
//
// An arch at a time, with a lane on each side of them.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::DivideRailway(int32 iLength)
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
void CLinePlanner::DivideMotorway(int32 iLength)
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
void CLinePlanner::OpenSlip(int32 iAlong, int32 iAcross)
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


//////////////////////////////////////////////////////////////////////////
//
// How far past its foot a place on a slip road is, and no more than where
// it's as high as the motorway.  All are in parts of which there are iCell
// to a game cell, in which it goes up a fine cell.
//
//////////////////////////////////////////////////////////////////////////
int32 GetSlipClimb(const SLayoutLot* psLot, int32 x, int32 y, int32 iCell)
{
	int32	iAlong;

	switch (psLot->eFront)
	{
	case CS_North:	iAlong = y - psLot->cRect.GetTop() * iCell;		break;
	case CS_East:	iAlong = psLot->cRect.GetRight() * iCell - x;	break;
	case CS_South:	iAlong = psLot->cRect.GetBottom() * iCell - y;	break;
	default:		iAlong = x - psLot->cRect.GetLeft() * iCell;	break;
	}
	return Lesser(Greater(iAlong - SLIP_FOOT * iCell, 0), gasLineKinds[LK_Motorway].iHeight * iCell);
}


//////////////////////////////////////////////////////////////////////////
//
// How high the lower end of a game cell of its road is over the ground, in
// fine cells.
//
//////////////////////////////////////////////////////////////////////////
int32 GetSlipRise(const SLayoutLot* psLot, int32 x, int32 y)
{
	return GetSlipClimb(psLot, 2 * x + 1, 2 * y + 1, 2) / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's of a slip road where that's as high as the motorway beside
// it, with nothing between them.
//
//////////////////////////////////////////////////////////////////////////
bool IsSlipTop(CCityLayout* pcLayout, SInt32Vec2 sCell)
{
	SLayoutLot*	psLot;

	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	return (psLot != NULL) && (psLot->eUse == LU_Slip) && (GetSlipRise(psLot, sCell.x, sCell.y) == gasLineKinds[LK_Motorway].iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// How far out from the motorway's edge the lane goes that a slip road ends
// in, in fine cells, at a fine cell along one of the game cells beside it.
// Two of them can be so near to each other that they're one.
//
//////////////////////////////////////////////////////////////////////////
int32 GetMergeWidth(CCityLayout* pcLayout, SInt32Vec2 sCell, bool bAlongX, int32 iFine)
{
	return SLIP_WIDTH * PATTERN_SIZE - GetMergePast(pcLayout, sCell, bAlongX, iFine) * SLIP_WIDTH / SLIP_TAPER;
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells past the start of its narrowing it is there: 0 where
// it's still whole, and SLIP_PAST where there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 GetMergePast(CCityLayout* pcLayout, SInt32Vec2 sCell, bool bAlongX, int32 iFine)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	ECitySide	eSide;
	int32		iPast;
	int32		iFar;
	int32		iWay;
	int32		i;

	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	if ((psLot != NULL) && (psLot->eUse == LU_Slip))
	{
		return SLIP_PAST;
	}
	iPast = SLIP_PAST;
	for (iWay = 0; iWay < 2; iWay++)
	{
		eSide = bAlongX ? ((iWay == 0) ? CS_West : CS_East) : ((iWay == 0) ? CS_North : CS_South);
		sStep = GetSideStep(eSide);
		for (i = 1; i <= SLIP_MERGE + SLIP_TAPER; i++)
		{
			psLot = pcLayout->GetLotAt(sCell.x + i * sStep.x, sCell.y + i * sStep.y);
			if ((psLot == NULL) || (psLot->eUse != LU_Slip))
			{
				continue;
			}
			if (psLot->eFront == eSide)
			{
				iFar = (i - 1 - SLIP_MERGE) * PATTERN_SIZE + ((iWay == 0) ? iFine : PATTERN_SIZE - 1 - iFine);
				iPast = Lesser(iPast, Greater(iFar, 0));
			}
			break;
		}
	}
	return iPast;
}
