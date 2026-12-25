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


#define QUAY_WIDTH			3
#define ARCH_LENGTH			8		//About this, and a bay under the motorway.
#define BAY_LENGTH			20
#define FOOTBRIDGE_WIDTH	2
#define FOOTBRIDGE_LEAST	50		//A length of canal as long as this has one half way.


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
void CLinePlanner::Init(CCityLayout* pcLayout, CRandom* pcRandom)
{
	mpcLayout = pcLayout;
	mpcRandom = pcRandom;
	muiBlock = CITY_NONE;
	mcPiece.Init(0, 0, 0, 0);
	mbAlongX = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::Kill(void)
{
	mpcRandom = NULL;
	mpcLayout = NULL;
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
	psLine = mpcLayout->GetLines()->Get(0);
	*pcFirst = psLine->cRect;
	*pcSecond = mpcLayout->GetLines()->Get(1)->cRect;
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
		if ((psLine->bAlongX == bAlongX) && (psLine->cRect.GetLeft() < pcSuperblock->GetRight()) && (psLine->cRect.GetRight() > pcSuperblock->GetLeft()) &&
			(psLine->cRect.GetTop() < pcSuperblock->GetBottom()) && (psLine->cRect.GetBottom() > pcSuperblock->GetTop()))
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
	CInt32Rect*		pcOther;
	uint16			ui;
	int32			x;
	int32			y;

	psLine = mpcLayout->GetLines()->Get(uiLine);
	x = psLine->bAlongX ? iAlong : (psLine->cRect.GetLeft() + psLine->cRect.GetRight()) / 2;
	y = psLine->bAlongX ? (psLine->cRect.GetTop() + psLine->cRect.GetBottom()) / 2 : iAlong;
	for (ui = 0; ui < uiLine; ui++)
	{
		pcOther = &mpcLayout->GetLines()->Get(ui)->cRect;
		if ((x >= pcOther->GetLeft()) && (x < pcOther->GetRight()) && (y >= pcOther->GetTop()) && (y < pcOther->GetBottom()))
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
	SLayoutBlock*	psBlock;
	SLayoutCell*	psCell;
	int32			iEnd;
	int32			iAcross;
	int32			iWidth;
	int32			iFrom;
	int32			iTo;
	int32			iDeeper;
	int32			x;
	int32			y;

	sLine = *mpcLayout->GetLines()->Get(uiLine);
	iFrom = sLine.bAlongX ? sLine.cRect.GetLeft() : sLine.cRect.GetTop();
	iEnd = sLine.bAlongX ? sLine.cRect.GetRight() : sLine.cRect.GetBottom();
	iWidth = gasLineKinds[sLine.eKind].iWidth;
	while (iFrom < iEnd)
	{
		for (iTo = iFrom; (iTo < iEnd) && !IsTaken(uiLine, iTo); iTo++)
		{
		}
		if (iTo > iFrom)
		{
			iDeeper = ((uiLine == 0) && (iTo == iEnd)) ? DOCK_DEPTH : 0;
			psBlock = mpcLayout->GetBlocks()->Add();
			memset(psBlock, 0, sizeof(SLayoutBlock));
			if (sLine.bAlongX)
			{
				psBlock->cRect.Init(iFrom, sLine.cRect.GetTop(), iTo, sLine.cRect.GetBottom() + iDeeper);
			}
			else
			{
				psBlock->cRect.Init(sLine.cRect.GetLeft(), iFrom, sLine.cRect.GetRight() + iDeeper, iTo);
			}
			psBlock->eDistrict = CD_Max;
			psBlock->uiDistrict = CITY_NONE;
			psBlock->bEdge = (iFrom == 0) || (iTo == (sLine.bAlongX ? mpcLayout->GetWidth() : mpcLayout->GetDepth()));
			psBlock->bDocks = iDeeper > 0;
			psBlock->eLine = sLine.eKind;
			psBlock->uiLine = uiLine;
			iFrom = iTo;
			continue;
		}

		for (iAcross = 0; iAcross < iWidth; iAcross++)
		{
			x = sLine.cRect.GetLeft() + (sLine.bAlongX ? iFrom - sLine.cRect.GetLeft() : iAcross);
			y = sLine.cRect.GetTop() + (sLine.bAlongX ? iAcross : iFrom - sLine.cRect.GetTop());
			psCell = mpcLayout->GetCell(x, y);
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
			iLength = psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight();
			iMiddle = psLine->bAlongX ? (psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()) / 2 : (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()) / 2;
			iAway = iLength * (2 * iStation + 1) / (2 * STATIONS_MOST) - iMiddle;
			iAway = (iAway < 0) ? -iAway : iAway;
			if (((psLine->bAlongX ? psBlock->cRect.GetWidth() : psBlock->cRect.GetHeight()) >= PLATFORM_LENGTH + 2 * STATION_STAIRS + 2) && ((uiBest == CITY_NONE) || (iAway < iBest)))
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
	muiBlock = uiBlock;
	mcPiece = psBlock->cRect;
	mbAlongX = mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX;
	iLength = mbAlongX ? mcPiece.GetWidth() : mcPiece.GetHeight();
	iDepth = mbAlongX ? mcPiece.GetHeight() : mcPiece.GetWidth();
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
	AddLane(true, 0, iLength, 0, QUAY_WIDTH, true);
	if (mpcLayout->GetBlocks()->Get(muiBlock)->bDocks)
	{
		AddLane(false, iLength - QUAY_WIDTH, iLength, QUAY_WIDTH, iDepth, true);
		iBridge = iLength - gasLineKinds[LK_Canal].iWidth + QUAY_WIDTH;
		AddLane(true, 0, iBridge, iWater, iDepth, true);
		AddLot(0, iLength - QUAY_WIDTH, QUAY_WIDTH, iWater, LU_Canal);
		AddLot(iBridge, iLength - QUAY_WIDTH, iWater, iDepth, LU_Canal);
		return;
	}

	AddLane(true, 0, iLength, iWater, iDepth, true);
	if (iLength < FOOTBRIDGE_LEAST)
	{
		AddLot(0, iLength, QUAY_WIDTH, iWater, LU_Canal);
		return;
	}
	iBridge = iLength * mpcRandom->Next(40, 60) / 100;
	AddLane(false, iBridge, iBridge + FOOTBRIDGE_WIDTH, QUAY_WIDTH, iWater, true);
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
	AddLane(true, 0, iLength, 0, LINE_LANE_WIDTH, false);
	AddLane(true, 0, iLength, iWidth - LINE_LANE_WIDTH, iWidth, false);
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
	SLayoutCell*	psCell;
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
	AddLane(true, 0, iLength, 0, LINE_LANE_WIDTH, false);
	AddLane(true, 0, iLength, iWidth - LINE_LANE_WIDTH, iWidth, false);

	Turn(&cRect, 0, iLength, iWidth / 2, iWidth / 2 + 1);
	psCell = mpcLayout->GetCell(cRect.GetLeft() - (mbAlongX ? 1 : 0), cRect.GetTop() - (mbAlongX ? 0 : 1));
	iLow = ((iLength >= SLIP_LENGTH) && (psCell != NULL) && (psCell->uiRoad != CITY_NONE) && (mpcLayout->GetRoads()->Get(psCell->uiRoad)->eKind == CG_Arterial)) ? SLIP_LENGTH : 0;
	psCell = mpcLayout->GetCell(mbAlongX ? cRect.GetRight() : cRect.GetLeft(), mbAlongX ? cRect.GetTop() : cRect.GetBottom());
	iHigh = iLength;
	if ((iLength >= SLIP_LENGTH + iLow) && (psCell != NULL) && (psCell->uiRoad != CITY_NONE) && (mpcLayout->GetRoads()->Get(psCell->uiRoad)->eKind == CG_Arterial))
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
// A place in the piece, from along it and across it to the city's cells.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2)
{
	if (mbAlongX)
	{
		pcDest->Init(mcPiece.GetLeft() + iFrom, mcPiece.GetTop() + iAcross1, mcPiece.GetLeft() + iTo, mcPiece.GetTop() + iAcross2);
	}
	else
	{
		pcDest->Init(mcPiece.GetLeft() + iAcross1, mcPiece.GetTop() + iFrom, mcPiece.GetLeft() + iAcross2, mcPiece.GetTop() + iTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::AddLane(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bPaved)
{
	CInt32Rect	cRect;
	uint16		uiRoad;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiRoad = mpcLayout->AddRoad(CG_Alley, bAlong == mbAlongX, &cRect);
	mpcLayout->GetRoads()->Get(uiRoad)->bArcade = bPaved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CLinePlanner::AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse)
{
	CInt32Rect	cRect;
	uint16		uiLot;

	Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
	uiLot = mpcLayout->AddLot(&cRect, muiBlock);
	mpcLayout->GetLots()->Get(uiLot)->eUse = eUse;
	return uiLot;
}

