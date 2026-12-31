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
#include <string.h>
#include "BaseLib/StdRandom.h"
#include "TableRows.h"
#include "CityLayout.h"
#include "FinePattern.h"


#define LAYOUT_STOREY_HIDES		24	//Tenths of the game cells diagonally behind a storey that it hides: 96 pixels, at 40 to a cell.


const SRoadKind	gasRoadKinds[] =
{
	{14,	3},		//Four lanes of 3.5 m, and room beside them to walk, to queue for a bus and to leave a scooter.
	{6,		1},		//Two.
	{2,		0},
};


const SLineKind	gasLineKinds[] =
{
	{"none",		0,	0,								0},
	{"canal",		14,	QUAY_WIDTH,						-16},
	{"railway",		8,	LINE_LANE_WIDTH,				24},
	{"motorway",	16,	LINE_LANE_WIDTH + SLIP_WIDTH,	48},
};
static_assert(NUM_ROWS(gasLineKinds) == LK_Max, "A row for each kind of line.");


static const char* const	gaszGroundNames[] =
{
	"arterial",
	"street",
	"alley",
	"pavement",
	"lot",
};
static_assert(NUM_ROWS(gaszGroundNames) == CG_Max, "A name for each kind of ground.");


const char* const	gaszDistrictNames[] =
{
	"dense commerce",
	"light commerce",
	"dense housing",
	"light housing",
	"light industry",
	"industry",
	"slum",
};
static_assert(NUM_ROWS(gaszDistrictNames) == CD_Max, "A row for each district.");


const char* const	gaszLotUseNames[] =
{
	"vacant",
	"park",
	"car park",
	"offices",
	"data hall",
	"hotel",
	"shops",
	"apartments",
	"school",
	"clinic",
	"police",
	"factory",
	"warehouse",
	"power station",
	"yard",
	"stack",
	"prison",
	"canal",
	"railway arch",
	"under the motorway",
	"slip road",
};
static_assert(NUM_ROWS(gaszLotUseNames) == LU_Max, "A row for each use.");


//////////////////////////////////////////////////////////////////////////
//
// Whether a lot is part of a line's strip.
//
//////////////////////////////////////////////////////////////////////////
bool IsLineUse(ELotUse eUse)
{
	return eUse >= LU_Canal;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether goods are made or kept there.
//
//////////////////////////////////////////////////////////////////////////
bool IsGoodsUse(ELotUse eUse)
{
	return (eUse == LU_Factory) || (eUse == LU_Warehouse);
}


//////////////////////////////////////////////////////////////////////////
//
// How wide a line itself is, between what's along it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetDeckWidth(ELineKind eKind)
{
	return gasLineKinds[eKind].iWidth - 2 * gasLineKinds[eKind].iMargin;
}


//////////////////////////////////////////////////////////////////////////
//
// The height of what runs on it, or of its water, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLineHeight(ELineKind eKind)
{
	return GROUND_LOWEST + gasLineKinds[eKind].iHeight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsCarriageway(ECityGround eGround)
{
	return eGround <= CG_Alley;
}


//////////////////////////////////////////////////////////////////////////
//
// The length of the first of iPieces that iLength is cut into, with
// iGap between one and the next: at random, but within the limits and
// leaving the others a length that is within theirs.  Where no such
// length exists it is as near to the limits as the others allow.
//
//////////////////////////////////////////////////////////////////////////
int32 GetRandomCut(CRandom* pcRandom, int32 iLength, int32 iPieces, int32 iGap, int32 iMinimum, int32 iMaximum)
{
	int32	iOthers;
	int32	iLeast;
	int32	iMost;

	if (iPieces <= 1)
	{
		return iLength;
	}

	iOthers = iPieces - 1;
	iLeast = iLength - iOthers * (iGap + iMaximum);
	iMost = iLength - iOthers * (iGap + iMinimum);
	iLeast = (iLeast < iMinimum) ? iMinimum : iLeast;
	iMost = (iMost > iMaximum) ? iMaximum : iMost;
	return (iLeast < iMost) ? pcRandom->Next(iLeast, iMost) : iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it one empty lot, belonging to nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::Init(int32 iWidth, int32 iDepth)
{
	SLayoutCell*	psCell;
	size			ui;

	msSize.Init(iWidth, iDepth);
	masCells.Init();
	masCells.AddNum((size)iWidth * iDepth);
	for (ui = 0; ui < masCells.NumElements(); ui++)
	{
		psCell = masCells.Get(ui);
		psCell->uiGround = CG_Lot;
		psCell->uiMarks = 0;
		psCell->uiRoad = CITY_NONE;
		psCell->uiLot = CITY_NONE;
		psCell->uiDistrict = CITY_NONE;
	}
	masRoads.Init();
	masBlocks.Init();
	masLots.Init();
	masDistricts.Init();
	masLines.Init();
	masStations.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::Kill(void)
{
	masStations.Kill();
	masLines.Kill();
	masDistricts.Kill();
	masLots.Kill();
	masBlocks.Kill();
	masRoads.Kill();
	masCells.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityLayout::GetWidth(void) const { return msSize.x; }
int32 CCityLayout::GetDepth(void) const { return msSize.y; }
CArrayLayoutRoad* CCityLayout::GetRoads(void) { return &masRoads; }
CArrayLayoutBlock* CCityLayout::GetBlocks(void) { return &masBlocks; }
CArrayLayoutLot* CCityLayout::GetLots(void) { return &masLots; }
CArrayLayoutDistrict* CCityLayout::GetDistricts(void) { return &masDistricts; }
CArrayLayoutLine* CCityLayout::GetLines(void) { return &masLines; }
CArrayLayoutStation* CCityLayout::GetStations(void) { return &masStations; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayout::IsInside(int32 x, int32 y) const
{
	return (x >= 0) && (y >= 0) && (x < msSize.x) && (y < msSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL outside the city.
//
//////////////////////////////////////////////////////////////////////////
SLayoutCell* CCityLayout::GetCell(int32 x, int32 y)
{
	return IsInside(x, y) ? masCells.Get(GetCellIndex(x, y)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a cell inside the city is in an array with one of something for each of
// them, row by row.
//
//////////////////////////////////////////////////////////////////////////
size CCityLayout::GetCellIndex(int32 x, int32 y) { return (size)y * msSize.x + x; }


//////////////////////////////////////////////////////////////////////////
//
// CG_Max outside the city.
//
//////////////////////////////////////////////////////////////////////////
ECityGround CCityLayout::GetGround(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = GetCell(x, y);
	return (psCell != NULL) ? (ECityGround)psCell->uiGround : CG_Max;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLayoutLot* CCityLayout::GetLotAt(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = GetCell(x, y);
	return ((psCell != NULL) && (psCell->uiLot != CITY_NONE)) ? masLots.Get(psCell->uiLot) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLayoutRoad* CCityLayout::GetRoadAt(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = GetCell(x, y);
	return ((psCell != NULL) && (psCell->uiRoad != CITY_NONE)) ? masRoads.Get(psCell->uiRoad) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// eNone outside the city, and on a road between districts.
//
//////////////////////////////////////////////////////////////////////////
ECityDistrict CCityLayout::GetDistrictAt(int32 x, int32 y, ECityDistrict eNone)
{
	SLayoutCell*	psCell;

	psCell = GetCell(x, y);
	return ((psCell != NULL) && (psCell->uiDistrict != CITY_NONE)) ? masDistricts.Get(psCell->uiDistrict)->eKind : eNone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLayoutBlock* CCityLayout::GetBlockOf(const SLayoutLot* psLot) { return masBlocks.Get(psLot->uiBlock); }
ECityDistrict CCityLayout::GetDistrictOf(const SLayoutLot* psLot) { return GetBlockOf(psLot)->eDistrict; }


//////////////////////////////////////////////////////////////////////////
//
// Adds a road that fills pcRect, which ends at the edges of roads added
// before it (or crosses them), and marks its cells.  Returns its index.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityLayout::AddRoad(ECityGround eKind, bool bAlongX, CInt32Rect* pcRect)
{
	SLayoutRoad*	psRoad;
	uint16			uiRoad;

	uiRoad = (uint16)masRoads.NumElements();
	psRoad = masRoads.Add();
	psRoad->eKind = eKind;
	psRoad->bAlongX = bAlongX;
	psRoad->bArcade = false;
	psRoad->cRect = *pcRect;

	StampPavement(uiRoad);
	StampCarriageway(uiRoad);
	return uiRoad;
}


//////////////////////////////////////////////////////////////////////////
//
// Pavement never covers a road that is already there.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::StampPavement(uint16 uiRoad)
{
	SLayoutRoad*	psRoad;
	SLayoutCell*	psCell;
	int32			iPavement;
	int32			iAcross;
	int32			iWidth;
	int32			x;
	int32			y;

	psRoad = masRoads.Get(uiRoad);
	iPavement = gasRoadKinds[psRoad->eKind].iPavement;
	iWidth = GetBreadth(&psRoad->cRect, psRoad->bAlongX);
	for (y = psRoad->cRect.GetTop(); y < psRoad->cRect.GetBottom(); y++)
	{
		for (x = psRoad->cRect.GetLeft(); x < psRoad->cRect.GetRight(); x++)
		{
			iAcross = GetAcross(&psRoad->cRect, psRoad->bAlongX, x, y);
			psCell = GetCell(x, y);
			if (((iAcross < iPavement) || (iAcross >= iWidth - iPavement)) && (psCell->uiGround == CG_Lot))
			{
				psCell->uiGround = CG_Pavement;
				psCell->uiRoad = uiRoad;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The carriageway runs on through the pavement of the road it meets, so
// the two join; an alley's stops at the pavement, which it's level with.
// A cell two carriageways share stays the larger road's.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::StampCarriageway(uint16 uiRoad)
{
	SLayoutRoad*	psRoad;
	SLayoutCell*	psCell;
	CInt32Rect		cRect;
	int32			iPavement;
	int32			iStart;
	int32			iEnd;
	int32			x;
	int32			y;

	psRoad = masRoads.Get(uiRoad);
	iPavement = gasRoadKinds[psRoad->eKind].iPavement;
	cRect = psRoad->cRect;
	if (psRoad->eKind == CG_Alley)
	{
		iStart = 0;
		iEnd = 0;
	}
	else if (psRoad->bAlongX)
	{
		iStart = PavementBeyond(cRect.GetLeft() - 1, cRect.GetTop() + iPavement, -1, 0);
		iEnd = PavementBeyond(cRect.GetRight(), cRect.GetTop() + iPavement, 1, 0);
	}
	else
	{
		iStart = PavementBeyond(cRect.GetLeft() + iPavement, cRect.GetTop() - 1, 0, -1);
		iEnd = PavementBeyond(cRect.GetLeft() + iPavement, cRect.GetBottom(), 0, 1);
	}

	if (psRoad->bAlongX)
	{
		cRect.Init(cRect.GetLeft() - iStart, cRect.GetTop() + iPavement, cRect.GetRight() + iEnd, cRect.GetBottom() - iPavement);
	}
	else
	{
		cRect.Init(cRect.GetLeft() + iPavement, cRect.GetTop() - iStart, cRect.GetRight() - iPavement, cRect.GetBottom() + iEnd);
	}

	for (y = cRect.GetTop(); y < cRect.GetBottom(); y++)
	{
		for (x = cRect.GetLeft(); x < cRect.GetRight(); x++)
		{
			psCell = GetCell(x, y);
			if (psCell->uiGround > psRoad->eKind)
			{
				psCell->uiGround = (uint8)psRoad->eKind;
				psCell->uiRoad = uiRoad;
			}
			psCell->uiMarks |= psRoad->bAlongX ? LAYOUT_ALONG_X : LAYOUT_ALONG_Y;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many cells of pavement there are from (x, y) on in one direction.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityLayout::PavementBeyond(int32 x, int32 y, int32 iStepX, int32 iStepY)
{
	int32	iCells;

	iCells = 0;
	while (GetGround(x + iCells * iStepX, y + iCells * iStepY) == CG_Pavement)
	{
		iCells++;
	}
	return iCells;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether (x, y) is pavement of a road at right angles to one along x
// (or y).
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayout::IsPavementOfCrossingRoad(int32 x, int32 y, bool bAlongX)
{
	SLayoutCell*	psCell;

	psCell = GetCell(x, y);
	return (psCell != NULL) && (psCell->uiGround == CG_Pavement) && (masRoads.Get(psCell->uiRoad)->bAlongX != bAlongX);
}


//////////////////////////////////////////////////////////////////////////
//
// Marks where people cross: the cells of a carriageway in line with the
// pavement of a road that meets or crosses it.  Once all the roads are
// added.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::MarkCrossings(void)
{
	SLayoutCell*	psCell;
	bool			bAlongX;
	bool			bCrossing;
	int32			iStepX;
	int32			iStepY;
	int32			iPavement;
	int32			iBack;
	int32			iOn;
	int32			x;
	int32			y;

	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			psCell = GetCell(x, y);
			if ((psCell->uiGround > CG_Street) || ((psCell->uiMarks != LAYOUT_ALONG_X) && (psCell->uiMarks != LAYOUT_ALONG_Y)))
			{
				continue;
			}

			//Out across the road both ways, to the first cell past its pavements.
			bAlongX = psCell->uiMarks == LAYOUT_ALONG_X;
			iStepX = bAlongX ? 0 : 1;
			iStepY = bAlongX ? 1 : 0;
			iPavement = gasRoadKinds[psCell->uiGround].iPavement;
			for (iBack = 1; IsCarriageway(GetGround(x - iBack * iStepX, y - iBack * iStepY)); iBack++);
			for (iOn = 1; IsCarriageway(GetGround(x + iOn * iStepX, y + iOn * iStepY)); iOn++);
			iBack += iPavement;
			iOn += iPavement;
			bCrossing = IsPavementOfCrossingRoad(x - iBack * iStepX, y - iBack * iStepY, bAlongX);
			bCrossing = bCrossing || IsPavementOfCrossingRoad(x + iOn * iStepX, y + iOn * iStepY, bAlongX);
			if (bCrossing)
			{
				psCell->uiMarks |= LAYOUT_CROSSING;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its district isn't known yet, nor what's beside it but the city's edge.
//
//////////////////////////////////////////////////////////////////////////
SLayoutBlock* CCityLayout::AddBlock(const CInt32Rect* pcRect, ELineKind eLine, uint16 uiLine)
{
	SLayoutBlock*	psBlock;

	psBlock = masBlocks.Add();
	psBlock->cRect = *pcRect;
	psBlock->eDistrict = CD_Max;
	psBlock->uiDistrict = CITY_NONE;
	psBlock->bArterial = false;
	psBlock->bEdge = IsOnEdge(pcRect);
	psBlock->bDocks = false;
	psBlock->eLine = eLine;
	psBlock->uiLine = uiLine;
	return psBlock;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some ground has one of the city's edges along it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayout::IsOnEdge(const CInt32Rect* pcRect) const
{
	return (pcRect->GetLeft() == 0) || (pcRect->GetTop() == 0) || (pcRect->GetRight() == msSize.x) || (pcRect->GetBottom() == msSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes one end of a block, along its length, to be a block of its own, with
// an alley between it and the rest.  Returns which it is: the block itself if
// iLength is all of it.
//
//////////////////////////////////////////////////////////////////////////
size CCityLayout::CutBlock(size uiBlock, int32 iLength, bool bFar, int32 iAlley)
{
	SLayoutBlock*	psRest;
	SLayoutBlock*	psCut;
	CInt32Rect		cBlock;
	CInt32Rect		cPart;
	bool			bAlongX;
	int32			iFrom;
	int32			iTo;
	int32			iSide1;
	int32			iSide2;
	int32			iCut;

	cBlock = masBlocks.Get(uiBlock)->cRect;
	bAlongX = IsLongAlongX(&cBlock);
	iFrom = GetStart(&cBlock, bAlongX);
	iTo = GetEnd(&cBlock, bAlongX);
	iSide1 = GetStart(&cBlock, !bAlongX);
	iSide2 = GetEnd(&cBlock, !bAlongX);
	if (iLength >= iTo - iFrom)
	{
		return uiBlock;
	}

	iCut = bFar ? iTo - iLength - iAlley : iFrom + iLength;		//Where the alley starts.
	InitAlong(&cPart, bAlongX, iCut, iCut + iAlley, iSide1, iSide2);
	AddRoad(CG_Alley, !bAlongX, &cPart);
	InitAlong(&cPart, bAlongX, bFar ? iCut + iAlley : iFrom, bFar ? iTo : iCut, iSide1, iSide2);
	psCut = AddBlock(&cPart, LK_None, CITY_NONE);
	psRest = masBlocks.Get(uiBlock);
	psCut->bArterial = psRest->bArterial;
	psCut->eDistrict = psRest->eDistrict;
	InitAlong(&psRest->cRect, bAlongX, bFar ? iFrom : iCut + iAlley, bFar ? iCut : iTo, iSide1, iSide2);
	psRest->bEdge = IsOnEdge(&psRest->cRect);
	return masBlocks.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The front is the side on the largest road, the longer of two alike.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayout::FindFront(const CInt32Rect* pcRect, int32 iSides, ECitySide* peSide, ECityGround* peRoad)
{
	SLayoutRoad*	psRoad;
	ECityGround		eRoad;
	int32			iSide;
	int32			iLength;
	int32			iLongest;
	int32			x;
	int32			y;

	*peSide = CS_North;
	*peRoad = CG_Max;
	iLongest = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (((1 << iSide) & iSides) == 0)
		{
			continue;
		}
		x = (pcRect->GetLeft() + pcRect->GetRight()) / 2;
		y = (pcRect->GetTop() + pcRect->GetBottom()) / 2;
		switch (iSide)
		{
		case CS_North:	y = pcRect->GetTop() - 1;	break;
		case CS_East:	x = pcRect->GetRight();		break;
		case CS_South:	y = pcRect->GetBottom();	break;
		case CS_West:	x = pcRect->GetLeft() - 1;	break;
		}
		iLength = !IsAlongX(iSide) ? pcRect->GetWidth() : pcRect->GetHeight();

		psRoad = GetRoadAt(x, y);
		eRoad = (psRoad != NULL) ? psRoad->eKind : CG_Max;
		if ((eRoad < *peRoad) || ((eRoad == *peRoad) && (eRoad != CG_Max) && (iLength > iLongest)))
		{
			*peSide = (ECitySide)iSide;
			*peRoad = eRoad;
			iLongest = iLength;
		}
	}
	return *peRoad != CG_Max;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityLayout::AddLot(CInt32Rect* pcRect, uint16 uiBlock)
{
	SLayoutLot*		psLot;
	uint16			uiLot;
	int32			x;
	int32			y;

	uiLot = (uint16)masLots.NumElements();
	psLot = masLots.Add();
	psLot->cRect = *pcRect;
	psLot->uiBlock = uiBlock;
	psLot->uiDistrict = masBlocks.Get(uiBlock)->uiDistrict;
	psLot->eUse = LU_Vacant;
	psLot->eKind = BK_Any;
	psLot->iStoreys = 0;
	psLot->eDealer = DL_None;
	FindFront(pcRect, (1 << CS_Max) - 1, &psLot->eFront, &psLot->eFrontRoad);

	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			GetCell(x, y)->uiLot = uiLot;
		}
	}
	return uiLot;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives every cell of a block its block's district, and counts what each
// district has.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::SetDistricts(void)
{
	SLayoutBlock*		psBlock;
	SLayoutLot*			psLot;
	SLayoutDistrict*	psDistrict;
	size				ui;
	int32				x;
	int32				y;

	for (ui = 0; ui < masDistricts.NumElements(); ui++)
	{
		psDistrict = masDistricts.Get(ui);
		psDistrict->iBlocks = 0;
		psDistrict->iLots = 0;
		psDistrict->iLotCells = 0;
		psDistrict->iStoreys = 0;
	}

	for (ui = 0; ui < masBlocks.NumElements(); ui++)
	{
		psBlock = masBlocks.Get(ui);
		if (psBlock->uiDistrict == CITY_NONE)
		{
			continue;
		}
		masDistricts.Get(psBlock->uiDistrict)->iBlocks++;
		for (y = psBlock->cRect.GetTop(); y < psBlock->cRect.GetBottom(); y++)
		{
			for (x = psBlock->cRect.GetLeft(); x < psBlock->cRect.GetRight(); x++)
			{
				GetCell(x, y)->uiDistrict = psBlock->uiDistrict;
			}
		}
	}

	for (ui = 0; ui < masLots.NumElements(); ui++)
	{
		psLot = masLots.Get(ui);
		if (psLot->uiDistrict != CITY_NONE)
		{
			psDistrict = masDistricts.Get(psLot->uiDistrict);
			psDistrict->iLots++;
			psDistrict->iLotCells += (int32)psLot->cRect.GetArea();
			psDistrict->iStoreys += psLot->iStoreys;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ground there can be seen by someone looking at the city, from
// the south east and above, over the storeys that are in front of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayout::IsSeen(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	int32		i;

	for (i = 1;; i++)
	{
		if (!IsInside(x + i, y + i))
		{
			return true;
		}
		psLot = GetLotAt(x + i, y + i);
		if ((psLot != NULL) && (psLot->iStoreys * LAYOUT_STOREY_HIDES > i * 10))
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the roads, alleys and yards can be seen.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityLayout::GetSeenPercent(void)
{
	SLayoutLot*	psLot;
	int32		iCells;
	int32		iSeen;
	int32		x;
	int32		y;

	iCells = 0;
	iSeen = 0;
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			psLot = GetLotAt(x, y);
			if ((psLot == NULL) || (psLot->eUse == LU_Yard))
			{
				iCells++;
				iSeen += IsSeen(x, y) ? 1 : 0;
			}
		}
	}
	return (iCells > 0) ? iSeen * 100 / iCells : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The counts as text: the ground by kind, the districts and the lots by
// use.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayout::Report(CChars* pszDest)
{
	int32				aiGround[CG_Max];
	int32				aiLots[LU_Max];
	int32				aiHighest[LU_Max];
	SLayoutDistrict*	psDistrict;
	SLayoutLot*			psLot;
	size				ui;
	int32				iTotal;

	memset(aiGround, 0, sizeof(aiGround));
	memset(aiLots, 0, sizeof(aiLots));
	memset(aiHighest, 0, sizeof(aiHighest));
	for (ui = 0; ui < masCells.NumElements(); ui++)
	{
		aiGround[masCells.Get(ui)->uiGround]++;
	}
	for (ui = 0; ui < masLots.NumElements(); ui++)
	{
		psLot = masLots.Get(ui);
		aiLots[psLot->eUse]++;
		aiHighest[psLot->eUse] = (psLot->iStoreys > aiHighest[psLot->eUse]) ? psLot->iStoreys : aiHighest[psLot->eUse];
	}

	iTotal = msSize.x * msSize.y;
	pszDest->Append(msSize.x)->Append(" by ")->Append(msSize.y)->Append(" game cells: ");
	pszDest->Append((uint32)masRoads.NumElements())->Append(" roads, ");
	pszDest->Append((uint32)masBlocks.NumElements())->Append(" blocks, ");
	pszDest->Append((uint32)masLots.NumElements())->Append(" lots, ");
	pszDest->Append((uint32)masDistricts.NumElements())->Append(" districts\n");
	for (ui = 0; ui < CG_Max; ui++)
	{
		pszDest->Append("  ")->Append(gaszGroundNames[ui])->Append(": ")->Append(aiGround[ui])->Append(" cells, ");
		pszDest->Append((int32)((int64)aiGround[ui] * 100 / iTotal))->Append("%\n");
	}
	pszDest->Append("  ")->Append(GetSeenPercent())->Append("% of the roads, alleys and yards can be seen\n");
	for (ui = 0; ui < masDistricts.NumElements(); ui++)
	{
		psDistrict = masDistricts.Get(ui);
		pszDest->Append("  district ")->Append((uint32)ui)->Append(", ")->Append(gaszDistrictNames[psDistrict->eKind])->Append(": ");
		pszDest->Append(psDistrict->iBlocks)->Append(" blocks, ")->Append(psDistrict->iLots)->Append(" lots, ");
		pszDest->Append(psDistrict->iLotCells)->Append(" cells of lots, ")->Append(psDistrict->iStoreys)->Append(" storeys\n");
	}
	for (ui = 0; ui < LU_Max; ui++)
	{
		pszDest->Append("  ")->Append(gaszLotUseNames[ui])->Append(": ")->Append(aiLots[ui])->Append(" lots, up to ");
		pszDest->Append(aiHighest[ui])->Append(" storeys\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lot's size along its front, and back from it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLotLength(const SLayoutLot* psLot) { return GetLength(&psLot->cRect, !IsAlongX(psLot->eFront)); }
int32 GetLotDepth(const SLayoutLot* psLot) { return GetBreadth(&psLot->cRect, !IsAlongX(psLot->eFront)); }


//////////////////////////////////////////////////////////////////////////
//
// How far along the lot's front the cell is and how far back from it, and the
// cell that's there.
//
//////////////////////////////////////////////////////////////////////////
void GetPlaceInLot(const SLayoutLot* psLot, int32 x, int32 y, int32* piAlong, int32* piBack)
{
	*piAlong = GetAlong(&psLot->cRect, !IsAlongX(psLot->eFront), x, y);
	*piBack = GetInFrom(&psLot->cRect, psLot->eFront, x, y);
}


SInt32Vec2 GetLotPlace(const SLayoutLot* psLot, int32 iAlong, int32 iBack) { return GetCellInFrom(&psLot->cRect, psLot->eFront, iAlong, iBack); }


//////////////////////////////////////////////////////////////////////////
//
// In game cells, from the north west corner of one to that of the other, along x and then along y.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLotsApart(const SLayoutLot* psFirst, const SLayoutLot* psSecond)
{
	return abs(psFirst->cRect.GetLeft() - psSecond->cRect.GetLeft()) + abs(psFirst->cRect.GetTop() - psSecond->cRect.GetTop());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether shops and offices are most of what a district has.
//
//////////////////////////////////////////////////////////////////////////
bool IsCommerce(ECityDistrict eDistrict) { return (eDistrict == CD_DenseCommerce) || (eDistrict == CD_LightCommerce); }

