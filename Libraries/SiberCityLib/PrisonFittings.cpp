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
#include "Props.h"
#include "PrisonFittings.h"
#include "TableRows.h"


#define WALL_IN_LEAST		2		//Game cells from the edge of the lot: as far as most of the banks go,
#define WALL_IN_MOST		3		//and as far as there's room for it to be.
#define TOWER_CELLS			2		//Game cells each way of a tower.
#define TOWER_HIGH			22		//Fine cells up to the floor of its cabin.
#define GATE_HIGH			18		//And over the gate, where its sign is.
#define YARD_EVERY			5		//Game cells between the things in the yard.


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The buildings have been built and the ground has its heights.
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
	miWallIn = WALL_IN_LEAST;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::Kill(void)
{
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::FitAll(void)
{
	SLayoutLot*	psLot;
	size		ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if (psLot->eUse == LU_Prison)
		{
			miWallIn = PickWallIn(psLot);
			FitTowers(psLot);
			FitWall(psLot);
			FitYard(psLot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever there's room for the most of it, between the banks and the building.
//
//////////////////////////////////////////////////////////////////////////
int32 CPrisonFittings::PickWallIn(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	int32		iLength;
	int32		iGaps;
	int32		iFewest;
	int32		iBest;
	int32		iSide;
	int32		i;

	iBest = WALL_IN_LEAST;
	iFewest = INT32_MAX;
	for (miWallIn = WALL_IN_LEAST; miWallIn <= WALL_IN_MOST; miWallIn++)
	{
		iGaps = 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			iLength = (!IsAlongX(iSide) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight()) - 2 * miWallIn;
			for (i = 0; i < iLength; i++)
			{
				sCell = GetRimCell(psLot, (ECitySide)iSide, i);
				iGaps += mcPlacer.CanPut(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, PR_PrisonWall, (uint8)iSide) ? 0 : 1;
			}
		}
		if (iGaps < iFewest)
		{
			iFewest = iGaps;
			iBest = miWallIn;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// What the wall goes round, its own cells too.  It's in from the lot's edge, where there are banks if the ground slopes.
//
//////////////////////////////////////////////////////////////////////////
CInt32Rect CPrisonFittings::GetWallRect(SLayoutLot* psLot)
{
	CInt32Rect	cWall;

	cWall.Init(psLot->cRect.GetLeft() + miWallIn, psLot->cRect.GetTop() + miWallIn, psLot->cRect.GetRight() - miWallIn, psLot->cRect.GetBottom() - miWallIn);
	return cWall;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's so far along a side of the wall, from its north or its west end.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CPrisonFittings::GetRimCell(SLayoutLot* psLot, ECitySide eSide, int32 iAlong)
{
	CInt32Rect	cWall;

	cWall = GetWallRect(psLot);
	switch (eSide)
	{
	case CS_North:	return SInt32Vec2(cWall.GetLeft() + iAlong, cWall.GetTop());
	case CS_East:	return SInt32Vec2(cWall.GetRight() - 1, cWall.GetTop() + iAlong);
	case CS_South:	return SInt32Vec2(cWall.GetLeft() + iAlong, cWall.GetBottom() - 1);
	default:		return SInt32Vec2(cWall.GetLeft(), cWall.GetTop() + iAlong);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So many fine cells over the ground.
//
//////////////////////////////////////////////////////////////////////////
bool CPrisonFittings::Put(SInt32Vec2 sCell, int32 iUp, uint16 uiProp, uint8 uiTurn)
{
	return mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT + iUp, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// Its cabin's on top of it, and looks out over the corner.
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::FitTowers(SLayoutLot* psLot)
{
	CInt32Rect	cWall;
	SInt32Vec2	sCell;
	int32		i;
	uint8		uiTurn;

	cWall = GetWallRect(psLot);
	for (i = 0; i < CS_Max; i++)
	{
		sCell.x = ((i == CS_North) || (i == CS_West)) ? cWall.GetLeft() : cWall.GetRight() - TOWER_CELLS;
		sCell.y = ((i == CS_North) || (i == CS_East)) ? cWall.GetTop() : cWall.GetBottom() - TOWER_CELLS;
		uiTurn = (uint8)i;
		if (Put(sCell, 0, PR_PrisonTower, uiTurn))
		{
			Put(sCell, TOWER_HIGH, PR_PrisonCabin, uiTurn);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along the front the way to the door is.  In the middle if there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 CPrisonFittings::FindGate(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	int32		iLength;
	int32		i;

	iLength = GetLotLength(psLot) - 2 * miWallIn;
	for (i = TOWER_CELLS; i < iLength - TOWER_CELLS - 1; i++)
	{
		sCell = GetRimCell(psLot, psLot->eFront, i);
		if (mpcBuildings->IsWay(sCell.x, sCell.y))
		{
			return i;
		}
	}
	return iLength / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The half that's gone through is where the way is, whichever way round that's turned.
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::PutGate(SLayoutLot* psLot, int32 iAlong)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sFirst;
	uint8		uiTurn;

	//What's to the east of a thing that isn't turned is to the west of it, or the north, once it's half round or more.
	uiTurn = (uint8)psLot->eFront;
	sFirst = GetRimCell(psLot, psLot->eFront, ((psLot->eFront == CS_North) || (psLot->eFront == CS_East)) ? iAlong : iAlong - 1);
	sCell = GetRimCell(psLot, psLot->eFront, iAlong);
	Put(sFirst, 0, PR_PrisonGate, uiTurn);
	Put(sCell, GATE_HIGH, PR_PrisonSign, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// Along every side between the towers, but for the gate.
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::FitWall(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	int32		iGate;
	int32		iOther;
	int32		iSide;
	int32		iLength;
	int32		i;

	iGate = FindGate(psLot);
	iOther = ((psLot->eFront == CS_North) || (psLot->eFront == CS_East)) ? iGate + 1 : iGate - 1;
	PutGate(psLot, iGate);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iLength = (!IsAlongX(iSide) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight()) - 2 * miWallIn;
		for (i = TOWER_CELLS; i < iLength - TOWER_CELLS; i++)
		{
			sCell = GetRimCell(psLot, (ECitySide)iSide, i);
			if ((iSide != psLot->eFront) || ((i != iGate) && (i != iOther)))
			{
				Put(sCell, 0, PR_PrisonWall, (uint8)iSide);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the yard behind the building there are lights at its ends, and weights and benches between them.
//
//////////////////////////////////////////////////////////////////////////
void CPrisonFittings::FitYard(SLayoutLot* psLot)
{
	static const uint16	auiThings[] = {PR_LightMast, PR_WeightsBench, PR_HoldingBench, PR_WeightsBench, PR_WeightsBench, PR_HoldingBench};
	SInt32Vec2			sCell;
	int32				iAlong;
	int32				iBack;
	int32				iIn;
	int32				i;

	i = 0;
	iIn = miWallIn + 2;
	for (iBack = GetLotDepth(psLot) - iIn; iBack > GetLotDepth(psLot) - iIn - 2 * YARD_EVERY; iBack -= YARD_EVERY)
	{
		for (iAlong = iIn; iAlong < GetLotLength(psLot) - iIn; iAlong += YARD_EVERY)
		{
			sCell = GetLotPlace(psLot, iAlong, iBack);
			if (!mpcBuildings->IsBuilt(sCell.x, sCell.y, 0) && !mpcBuildings->IsBeforeDoor(sCell.x, sCell.y) && Put(sCell, 0, auiThings[i % (int32)NUM_ROWS(auiThings)], (uint8)psLot->eFront))
			{
				i++;
			}
		}
	}
}

