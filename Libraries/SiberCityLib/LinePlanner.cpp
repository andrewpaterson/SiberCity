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


#define LINE_CANAL_IN		0		//Which of the lines the canal's two legs are, as AddLines adds them: to where it turns,
#define LINE_CANAL_ON		1		//and on from there.


//////////////////////////////////////////////////////////////////////////
//
// It outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CLinePlanner::Init(CCityLayout* pcLayout) { mpcLayout = pcLayout; }
void CLinePlanner::Kill(void) { mpcLayout = NULL; }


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
