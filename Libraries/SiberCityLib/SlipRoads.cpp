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
