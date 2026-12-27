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
#include "BaseLib/StdRandom.h"
#include "GroundMaker.h"
#include "LinePlanner.h"


#define LAND_PARTS			16			//The land's height is in these parts of a fine cell.
#define ROAD_STEP_COST		100			//Keeps a road from going up and down to follow the land more closely.
#define ROAD_IMPOSSIBLE		0x3fffffff
#define VALLEY_FLOOR		8			//Game cells beside a line that are as low as it is,
#define VALLEY_CELLS		3			//and how many more the land takes to rise a fine cell.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::Init(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CCityGrid* pcGrid, uint32 uiSeed, int32 iRelief)
{
	CRandom	cRandom;
	size	ui;
	int32	iHillsDown;

	mpcLayout = pcLayout;
	mpcStreets = pcStreets;
	mpcGrid = pcGrid;
	miRelief = Lesser(iRelief, CITY_HEIGHTS_MOST);
	miHillSize = 144;
	miHillsAcross = pcLayout->GetWidth() / miHillSize + 2;
	iHillsDown = pcLayout->GetDepth() / miHillSize + 2;

	maiHills.Init();
	maiHills.AddNum((size)miHillsAcross * iHillsDown);
	cRandom.Init(uiSeed ^ 0x47524f55);
	for (ui = 0; ui < maiHills.NumElements(); ui++)
	{
		*maiHills.Get(ui) = cRandom.Next(0, miRelief * LAND_PARTS);
	}
	cRandom.Kill();
	masRoads.Init();
	mauiCorners.Init();
	mauiLots.Init();
	mauiCells.Init();

	macLowest.Init();
	for (ui = 0; ui < pcLayout->GetLines()->NumElements(); ui++)
	{
		macLowest.Add(&pcLayout->GetLines()->Get(ui)->cRect);
	}
	for (ui = 0; ui < pcLayout->GetBlocks()->NumElements(); ui++)
	{
		if ((pcLayout->GetBlocks()->Get(ui)->eLine != LK_None) && pcLayout->GetBlocks()->Get(ui)->bDocks)
		{
			macLowest.Add(&pcLayout->GetBlocks()->Get(ui)->cRect);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masRoads.NumElements(); ui++)
	{
		masRoads.Get(ui)->auiHeights.Kill();
	}
	masRoads.Kill();
	macLowest.Kill();
	mauiCells.Kill();
	mauiLots.Kill();
	mauiCorners.Kill();
	maiHills.Kill();
	mpcGrid = NULL;
	mpcStreets = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from a rectangle, along x or y by which is further.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetApart(CInt32Rect* pcRect, int32 x, int32 y)
{
	int32	iX;
	int32	iY;

	iX = Greater(Greater(pcRect->GetLeft() - x, x - pcRect->GetRight()), 0);
	iY = Greater(Greater(pcRect->GetTop() - y, y - pcRect->GetBottom()), 0);
	return Greater(iX, iY);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a rectangle of corners is on ground that's kept lowest.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundMaker::IsLowest(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	CInt32Rect*	pcRect;
	size		ui;

	for (ui = 0; ui < macLowest.NumElements(); ui++)
	{
		pcRect = macLowest.Get(ui);
		if ((iLeft <= pcRect->GetRight()) && (iRight >= pcRect->GetLeft()) && (iTop <= pcRect->GetBottom()) && (iBottom >= pcRect->GetTop()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How high the land is before anything is built on it, in sixteenths of a
// fine cell, 0 to the relief.  Between the hills' places it's a smooth
// curve, in whole numbers so it's the same on any machine.  It's no higher
// than it can rise from the nearest of the lowest ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundMaker::GetLand(int32 x, int32 y)
{
	int32	iX;
	int32	iY;
	int32	iPartX;
	int32	iPartY;
	int32	iNorth;
	int32	iSouth;
	int32	iLand;
	int32	iAway;
	int32*	piHill;
	size	ui;

	iX = x / miHillSize;
	iY = y / miHillSize;
	iPartX = (x % miHillSize) * 256 / miHillSize;
	iPartY = (y % miHillSize) * 256 / miHillSize;
	iPartX = iPartX * iPartX * (3 * 256 - 2 * iPartX) / 65536;
	iPartY = iPartY * iPartY * (3 * 256 - 2 * iPartY) / 65536;
	piHill = maiHills.Get((size)iY * miHillsAcross + iX);
	iNorth = piHill[0] * (256 - iPartX) + piHill[1] * iPartX;
	iSouth = piHill[miHillsAcross] * (256 - iPartX) + piHill[miHillsAcross + 1] * iPartX;
	iLand = (iNorth / 256 * (256 - iPartY) + iSouth / 256 * iPartY) / 256;
	for (ui = 0; ui < macLowest.NumElements(); ui++)
	{
		iAway = GetApart(macLowest.Get(ui), x, y) - VALLEY_FLOOR;
		iLand = Lesser(iLand, Greater(iAway, 0) * LAND_PARTS / VALLEY_CELLS);
	}
	return iLand;
}


//////////////////////////////////////////////////////////////////////////
//
// The relief the roads could be graded over: what was asked for, or less.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundMaker::GetRelief(void) const
{
	return miRelief;
}


//////////////////////////////////////////////////////////////////////////
//
// The roads in the layout's order, so that each is fitted to the ones it
// ends at.  A short road between two others may have no way up from one
// to the other; then the land is made flatter and it's all done again.
// False if even flat land can't be done.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundMaker::Plan(void)
{
	size	ui;
	size	uiRoads;
	bool	bPlanned;

	uiRoads = mpcLayout->GetRoads()->NumElements();
	for (;;)
	{
		for (ui = 0; ui < masRoads.NumElements(); ui++)
		{
			masRoads.Get(ui)->auiHeights.Kill();
		}
		masRoads.Kill();
		masRoads.Init();
		bPlanned = true;
		for (ui = 0; (ui < uiRoads) && bPlanned; ui++)
		{
			bPlanned = PlanRoad(ui);
		}
		if (bPlanned)
		{
			break;
		}
		if (miRelief == 0)
		{
			return false;
		}
		miRelief = miRelief * 3 / 4;
		for (ui = 0; ui < maiHills.NumElements(); ui++)
		{
			*maiHills.Get(ui) = Lesser(*maiHills.Get(ui) * 3 / 4, miRelief * LAND_PARTS);
		}
	}

	mauiCorners.Kill();
	mauiCorners.Init();
	mauiCorners.AddNum((size)(mpcLayout->GetWidth() + 1) * (mpcLayout->GetDepth() + 1));
	for (ui = 0; ui < mauiCorners.NumElements(); ui++)
	{
		*mauiCorners.Get(ui) = GROUND_NONE;
	}
	for (ui = 0; ui < uiRoads; ui++)
	{
		SetRoadCorners(ui);
	}

	mauiLots.Kill();
	mauiLots.Init();
	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		mauiLots.Add();
		PlanLot(ui);
	}
	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		if (mpcLayout->GetLots()->Get(ui)->eFrontRoad == CG_Max)
		{
			LevelYard(ui);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all the cells across the road there are plain: nothing stands on
// them and nobody crosses.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundMaker::IsPlain(SLayoutRoad* psRoad, int32 iAlong)
{
	SStreetFeatures	sFeatures;
	int32			iAcross;
	int32			iFirst;
	int32			iLast;

	iFirst = psRoad->bAlongX ? psRoad->cRect.GetTop() : psRoad->cRect.GetLeft();
	iLast = psRoad->bAlongX ? psRoad->cRect.GetBottom() : psRoad->cRect.GetRight();
	for (iAcross = iFirst; iAcross < iLast; iAcross++)
	{
		mpcStreets->GetFeatures(psRoad->bAlongX ? iAlong : iAcross, psRoad->bAlongX ? iAcross : iAlong, &sFeatures);
		if ((sFeatures.uiThing != ST_None) || (sFeatures.uiLine == SL_Crossing) || (sFeatures.uiDropped != 0) || (sFeatures.uiCrossings != 0) || (sFeatures.uiCorners != 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The heights along the road that keep nearest to the land in the fewest
// steps, with those where it meets a road already planned the same as that
// road's.  The best way to each height is found for every edge in turn,
// then followed back.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundMaker::PlanRoad(size uiRoad)
{
	SLayoutRoad*			psRoad;
	SLayoutRoad*			psOther;
	SRoadProfile*			psProfile;
	CArrayTemplate<uint8>	auiPlain;	//For each cell along it.
	CArrayTemplate<uint8>	auiFixed;	//For each edge.
	CArrayTemplate<int32>	aiCosts;	//For each height, at each edge.
	CArrayTemplate<int8>	aiSteps;	//The step that came to it.
	size					ui;
	int32					iFrom;
	int32					iLength;
	int32					iFirst;
	int32					iLast;
	int32					iOtherFrom;
	int32					iOtherTo;
	int32					iOtherFirst;
	int32					iOtherLast;
	int32					iHeights;
	int32					i;
	int32					iHeight;
	int32					iStep;
	int32					iCost;
	int32					iBest;
	int32					iMiddle;
	int32					iAway;
	int32*					piCost;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iFrom = psRoad->bAlongX ? psRoad->cRect.GetLeft() : psRoad->cRect.GetTop();
	iLength = (psRoad->bAlongX ? psRoad->cRect.GetRight() : psRoad->cRect.GetBottom()) - iFrom;
	iFirst = psRoad->bAlongX ? psRoad->cRect.GetTop() : psRoad->cRect.GetLeft();
	iLast = psRoad->bAlongX ? psRoad->cRect.GetBottom() : psRoad->cRect.GetRight();
	iMiddle = (iFirst + iLast) / 2;
	iHeights = miRelief + 1;

	auiPlain.Init();
	auiFixed.Init();
	aiCosts.Init();
	aiSteps.Init();
	for (i = 0; i < iLength; i++)
	{
		*auiPlain.Add() = IsPlain(psRoad, iFrom + i) ? 1 : 0;
	}
	for (i = 0; i <= iLength; i++)
	{
		*auiFixed.Add() = (psRoad->bAlongX ? IsLowest(iFrom + i, iFirst, iFrom + i, iLast) : IsLowest(iFirst, iFrom + i, iLast, iFrom + i)) ? GROUND_LOWEST : GROUND_NONE;
	}

	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		psOther = mpcLayout->GetRoads()->Get(ui);
		if (psOther->bAlongX == psRoad->bAlongX)
		{
			continue;
		}

		//What both cover of this road's length and of its width, their edges included.
		iOtherFrom = Greater(iFrom, psRoad->bAlongX ? psOther->cRect.GetLeft() : psOther->cRect.GetTop());
		iOtherTo = Lesser(iFrom + iLength, psRoad->bAlongX ? psOther->cRect.GetRight() : psOther->cRect.GetBottom());
		iOtherFirst = Greater(iFirst, psRoad->bAlongX ? psOther->cRect.GetTop() : psOther->cRect.GetLeft());
		iOtherLast = Lesser(iLast, psRoad->bAlongX ? psOther->cRect.GetBottom() : psOther->cRect.GetRight());
		if ((iOtherFrom > iOtherTo) || (iOtherFirst > iOtherLast))
		{
			continue;
		}
		for (i = iOtherFrom; i < iOtherTo; i++)
		{
			*auiPlain.Get(i - iFrom) = 0;
		}
		if (ui < uiRoad)
		{
			for (i = iOtherFrom; i <= iOtherTo; i++)
			{
				*auiFixed.Get(i - iFrom) = GetRoadHeight(ui, iOtherFirst);
			}
		}
	}

	aiCosts.AddNum((size)(iLength + 1) * iHeights);
	aiSteps.AddNum((size)(iLength + 1) * iHeights);
	for (i = 0; i <= iLength; i++)
	{
		for (iHeight = 0; iHeight < iHeights; iHeight++)
		{
			iBest = (i == 0) ? 0 : ROAD_IMPOSSIBLE;
			iStep = 0;
			if (i > 0)
			{
				piCost = aiCosts.Get((size)(i - 1) * iHeights);
				iBest = piCost[iHeight];
				if (*auiPlain.Get(i - 1) != 0)
				{
					if ((iHeight > 0) && (piCost[iHeight - 1] + ROAD_STEP_COST < iBest))
					{
						iBest = piCost[iHeight - 1] + ROAD_STEP_COST;
						iStep = 1;
					}
					if ((iHeight < iHeights - 1) && (piCost[iHeight + 1] + ROAD_STEP_COST < iBest))
					{
						iBest = piCost[iHeight + 1] + ROAD_STEP_COST;
						iStep = -1;
					}
				}
			}
			iAway = GetLand(psRoad->bAlongX ? iFrom + i : iMiddle, psRoad->bAlongX ? iMiddle : iFrom + i) - iHeight * LAND_PARTS;
			iCost = Lesser(iBest + iAway * iAway / LAND_PARTS, ROAD_IMPOSSIBLE);
			if ((*auiFixed.Get(i) != GROUND_NONE) && (*auiFixed.Get(i) != iHeight + GROUND_LOWEST))
			{
				iCost = ROAD_IMPOSSIBLE;
			}
			*aiCosts.Get((size)i * iHeights + iHeight) = iCost;
			*aiSteps.Get((size)i * iHeights + iHeight) = (int8)iStep;
		}
	}

	piCost = aiCosts.Get((size)iLength * iHeights);
	iBest = 0;
	for (iHeight = 1; iHeight < iHeights; iHeight++)
	{
		iBest = (piCost[iHeight] < piCost[iBest]) ? iHeight : iBest;
	}
	iCost = piCost[iBest];
	if (iCost < ROAD_IMPOSSIBLE)
	{
		psProfile = masRoads.Add();
		psProfile->iFrom = iFrom;
		psProfile->auiHeights.Init();
		psProfile->auiHeights.AddNum(iLength + 1);
		for (i = iLength; i >= 0; i--)
		{
			*psProfile->auiHeights.Get(i) = (uint8)(iBest + GROUND_LOWEST);
			iBest -= *aiSteps.Get((size)i * iHeights + iBest);
		}
	}

	aiSteps.Kill();
	aiCosts.Kill();
	auiFixed.Kill();
	auiPlain.Kill();
	return iCost < ROAD_IMPOSSIBLE;
}


//////////////////////////////////////////////////////////////////////////
//
// iAlong is in game cells from the city's edge.
//
//////////////////////////////////////////////////////////////////////////
uint8 CGroundMaker::GetRoadHeight(size uiRoad, int32 iAlong)
{
	SRoadProfile*	psProfile;

	psProfile = masRoads.Get(uiRoad);
	return *psProfile->auiHeights.Get(iAlong - psProfile->iFrom);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CGroundMaker::GetLotHeight(size uiLot)
{
	return *mauiLots.Get(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// Between Plan and Make.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::RaiseLot(size uiLot, int32 iUp)
{
	*mauiLots.Get(uiLot) = (uint8)(GetLotHeight(uiLot) + iUp);
}


//////////////////////////////////////////////////////////////////////////
//
// A terrace: one cell of a lot at a height of its own.  Between Plan and
// Make.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::SetCellHeight(int32 x, int32 y, uint8 uiHeight)
{
	size	ui;

	for (ui = mauiCells.NumElements(); ui < (size)mpcLayout->GetWidth() * mpcLayout->GetDepth(); ui++)
	{
		*mauiCells.Add() = GROUND_NONE;
	}
	*mauiCells.Get((size)y * mpcLayout->GetWidth() + x) = uiHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a lot's.
//
//////////////////////////////////////////////////////////////////////////
uint8 CGroundMaker::GetCellHeight(int32 x, int32 y)
{
	uint8	uiHeight;

	uiHeight = (mauiCells.NumElements() != 0) ? *mauiCells.Get((size)y * mpcLayout->GetWidth() + x) : (uint8)GROUND_NONE;
	return (uiHeight != GROUND_NONE) ? uiHeight : GetLotHeight(mpcLayout->GetCell(x, y)->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// How high a game cell inside the city will be, its lowest corner if it's
// on a slope.  Once it's planned.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundMaker::GetHeight(int32 x, int32 y)
{
	uint16	uiLot;

	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	return (uiLot != CITY_NONE) ? GetCellHeight(x, y) : Lesser(Lesser(GetCorner(x, y), GetCorner(x + 1, y)), Lesser(GetCorner(x, y + 1), GetCorner(x + 1, y + 1)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundMaker::IsLevel(int32 x, int32 y)
{
	return (mpcLayout->GetCell(x, y)->uiLot != CITY_NONE) || ((GetCorner(x, y) == GetCorner(x + 1, y + 1)) && (GetCorner(x + 1, y) == GetCorner(x, y + 1)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::SetRoadCorners(size uiRoad)
{
	SLayoutRoad*	psRoad;
	int32			x;
	int32			y;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	for (y = psRoad->cRect.GetTop(); y <= psRoad->cRect.GetBottom(); y++)
	{
		for (x = psRoad->cRect.GetLeft(); x <= psRoad->cRect.GetRight(); x++)
		{
			*mauiCorners.Get((size)y * (mpcLayout->GetWidth() + 1) + x) = GetRoadHeight(uiRoad, psRoad->bAlongX ? x : y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many corners two roads share and have at different heights: none, or
// there'd be a step in the road.
//
//////////////////////////////////////////////////////////////////////////
size CGroundMaker::NumMismatches(void)
{
	SLayoutRoad*	psRoad;
	size			ui;
	size			uiWrong;
	int32			x;
	int32			y;

	uiWrong = 0;
	for (ui = 0; ui < masRoads.NumElements(); ui++)
	{
		psRoad = mpcLayout->GetRoads()->Get(ui);
		for (y = psRoad->cRect.GetTop(); y <= psRoad->cRect.GetBottom(); y++)
		{
			for (x = psRoad->cRect.GetLeft(); x <= psRoad->cRect.GetRight(); x++)
			{
				uiWrong += (GetCorner(x, y) == GetRoadHeight(ui, psRoad->bAlongX ? x : y)) ? 0 : 1;
			}
		}
	}
	return uiWrong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CGroundMaker::GetCorner(int32 x, int32 y)
{
	return *mauiCorners.Get((size)y * (mpcLayout->GetWidth() + 1) + x);
}


//////////////////////////////////////////////////////////////////////////
//
// The height of the pavement in the middle of its front, where its door
// is, or the land's if there's no road there.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::PlanLot(size uiLot)
{
	SLayoutLot*	psLot;
	int32		x;
	int32		y;
	uint8		uiHeight;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	if (IsLineUse(psLot->eUse))
	{
		*mauiLots.Get(uiLot) = (uint8)(GROUND_LOWEST + ((psLot->eUse == LU_Canal) ? gasLineKinds[LK_Canal].iHeight : 0));
		return;
	}
	x = psLot->cRect.GetLeft() + psLot->cRect.GetWidth() / 2;
	y = psLot->cRect.GetTop() + psLot->cRect.GetHeight() / 2;
	switch (psLot->eFront)
	{
	case CS_North:	y = psLot->cRect.GetTop();		break;
	case CS_East:	x = psLot->cRect.GetRight();	break;
	case CS_South:	y = psLot->cRect.GetBottom();	break;
	default:		x = psLot->cRect.GetLeft();		break;
	}
	uiHeight = GetCorner(x, y);
	*mauiLots.Get(uiLot) = (uiHeight != GROUND_NONE) ? uiHeight : (uint8)(GetLand(x, y) / LAND_PARTS + GROUND_LOWEST);
}


//////////////////////////////////////////////////////////////////////////
//
// A yard with no road beside it is at the height of the one it's reached
// from, so there's no step between them.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::LevelYard(size uiLot)
{
	SLayoutLot*		psLot;
	SLayoutLot*		psNext;
	SLayoutCell*	psCell;
	int32			x;
	int32			y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	for (y = psLot->cRect.GetTop() - 1; y <= psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft() - 1; x <= psLot->cRect.GetRight(); x++)
		{
			psCell = mpcLayout->GetCell(x, y);
			if ((psCell == NULL) || (psCell->uiLot == CITY_NONE))
			{
				continue;
			}
			psNext = mpcLayout->GetLots()->Get(psCell->uiLot);
			if ((psNext->eUse == LU_Yard) && (psNext->eFrontRoad != CG_Max))
			{
				*mauiLots.Get(uiLot) = *mauiLots.Get(psCell->uiLot);
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The columns have to be there already: they're lifted to the ground's
// height, and the foundations are put in under them.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::Make(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			SetCell(x, y);
		}
	}
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			SetFoundation(x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::SetCell(int32 x, int32 y)
{
	SLayoutCell*	psCell;
	uint8			auiCorners[4];
	uint8			uiBase;
	uint8			uiSlope;
	int32			i;

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psCell->uiLot)->eUse == LU_Slip))
	{
		for (i = 0; i < 4; i++)
		{
			auiCorners[i] = (uint8)GetSlipHeight(mpcLayout->GetLots()->Get(psCell->uiLot), x + (((i == 1) || (i == 2)) ? 1 : 0), y + ((i >= 2) ? 1 : 0));
		}
	}
	else if (psCell->uiLot != CITY_NONE)
	{
		mpcGrid->SetGround(x, y, GetCellHeight(x, y), SLOPE_FLAT);
		return;
	}
	else
	{
		auiCorners[0] = GetCorner(x, y);
		auiCorners[1] = GetCorner(x + 1, y);
		auiCorners[2] = GetCorner(x + 1, y + 1);
		auiCorners[3] = GetCorner(x, y + 1);
	}
	uiBase = (uint8)Lesser(Lesser(auiCorners[0], auiCorners[1]), Lesser(auiCorners[2], auiCorners[3]));
	uiSlope = 0;
	for (i = 0; i < 4; i++)
	{
		uiSlope |= (auiCorners[i] > uiBase) ? 1 << i : 0;
	}
	mpcGrid->SetGround(x, y, uiBase, uiSlope);
}


//////////////////////////////////////////////////////////////////////////
//
// At a corner of a slip road's cells.  It's level at its foot, which is at
// its front, and goes up a step in every cell until it's as high as the
// motorway.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundMaker::GetSlipHeight(SLayoutLot* psLot, int32 x, int32 y)
{
	int32	iAlong;

	switch (psLot->eFront)
	{
	case CS_North:	iAlong = y - psLot->cRect.GetTop();		break;
	case CS_East:	iAlong = psLot->cRect.GetRight() - x;	break;
	case CS_South:	iAlong = psLot->cRect.GetBottom() - y;	break;
	default:		iAlong = x - psLot->cRect.GetLeft();	break;
	}
	return GROUND_LOWEST + Lesser(Greater(iAlong - SLIP_FOOT, 0), gasLineKinds[LK_Motorway].iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// A pattern of ground is at least one fine cell deep, so the next cell's
// ground has to be two or more lower for anything under it to be seen.
// Under a bridge there's always the same.
//
//////////////////////////////////////////////////////////////////////////
void CGroundMaker::SetFoundation(int32 x, int32 y)
{
	STurnedPattern	asLevels[GROUND_LEVELS_MOST];
	SFinePattern	sPattern;
	SCityColumn*	psColumn;
	SCityColumn*	psNext;
	SLayoutCell*	psCell;
	SLayoutCell*	psNextCell;
	SInt32Vec2		sStep;
	ECliffKind		eKind;
	bool			bCanal;
	int32			iLevels;
	int32			iSide;
	int32			iDrop;
	int32			i;

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell->uiMarks & LAYOUT_WATER) != 0)
	{
		for (i = 0; i < 2; i++)
		{
			MakeBridgePattern(&sPattern, i == 1);
			asLevels[i] = mpcGrid->GetPatterns()->Add(&sPattern);
		}
		mpcGrid->SetFoundation(x, y, 2, asLevels);
		return;
	}

	psColumn = mpcGrid->GetColumn(x, y);
	iDrop = 0;
	bCanal = false;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (!mpcLayout->IsInside(x + sStep.x, y + sStep.y))
		{
			continue;
		}

		psNextCell = mpcLayout->GetCell(x + sStep.x, y + sStep.y);
		bCanal = bCanal || ((psNextCell->uiMarks & LAYOUT_WATER) != 0) || ((psNextCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psNextCell->uiLot)->eUse == LU_Canal));

		//Down to the water that's under a bridge.
		if ((psNextCell->uiMarks & LAYOUT_WATER) != 0)
		{
			iDrop = Greater(iDrop, GetCornerHeight(psColumn, (uint8)iSide) - (GROUND_LOWEST + gasLineKinds[LK_Canal].iHeight));
			continue;
		}

		//The two corners at the ends of the side, and the next cell's that are at the same places.
		psNext = mpcGrid->GetColumn(x + sStep.x, y + sStep.y);
		iDrop = Greater(iDrop, GetCornerHeight(psColumn, (uint8)iSide) - GetCornerHeight(psNext, (uint8)((iSide + 3) & 3)));
		iDrop = Greater(iDrop, GetCornerHeight(psColumn, (uint8)((iSide + 1) & 3)) - GetCornerHeight(psNext, (uint8)((iSide + 2) & 3)));
	}
	if (iDrop < 2)
	{
		return;
	}

	eKind = ((psCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psCell->uiLot)->iStoreys == 0) && !IsLineUse(mpcLayout->GetLots()->Get(psCell->uiLot)->eUse)) ? CK_Rock : CK_Wall;
	eKind = bCanal ? CK_Canal : eKind;
	iLevels = Lesser((iDrop - 1 + PATTERN_SIZE - 1) / PATTERN_SIZE, GROUND_LEVELS_MOST);
	for (i = 0; i < iLevels; i++)
	{
		MakeCliffPattern(&sPattern, eKind, iLevels, iLevels - 1 - i);
		asLevels[i] = mpcGrid->GetPatterns()->Add(&sPattern);
	}
	mpcGrid->SetFoundation(x, y, iLevels, asLevels);
}

