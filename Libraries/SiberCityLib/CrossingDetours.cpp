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
#include "BuildingCrossings.h"
#include "CityPlaces.h"
#include "CrossingDetours.h"


#define DETOUR_FAR		300		//Game cells that are looked along the streets for at most.
#define DETOUR_DOORS	(CS_Max + 1)
#define DETOUR_STOREY	7		//Game cells that a flight of stairs counts as, and the way round to the next.


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CCrossingDetours::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan)
{
	size	ui;

	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	masReached.Init();
	mauiFar.Init();
	mauiFar.AddNum((size)pcLayout->GetWidth() * pcLayout->GetDepth());
	for (ui = 0; ui < mauiFar.NumElements(); ui++)
	{
		*mauiFar.Get(ui) = CITY_NONE;
	}
	muiLot = CITY_NONE;
	muiUnit = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCrossingDetours::Kill(void)
{
	mauiFar.Kill();
	masReached.Kill();
	mpcPlan = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells that whoever goes from one building's door to the other's is spared by it, with the stairs up to it and down again.  Less than 0 if it's longer.
//
//////////////////////////////////////////////////////////////////////////
int32 CCrossingDetours::GetSaved(const SRoomCrossing* psCrossing)
{
	SInt32Vec2	sEnd;
	SInt32Vec2	sStair;
	SInt32Vec2	sDoor;
	int32		iOver;
	int32		iEnd;
	int32		iFar;

	sEnd = psCrossing->asEnds[0];
	if ((mpcLayout->GetCell(sEnd.x, sEnd.y)->uiLot != muiLot) || (mpcPlan->GetCell(sEnd.x, sEnd.y)->uiUnit != muiUnit))
	{
		Measure(sEnd);
	}
	iOver = GetCrossingWidth(psCrossing) + psCrossing->uiStorey * DETOUR_STOREY * 2;
	for (iEnd = 0; iEnd < 2; iEnd++)
	{
		sEnd = psCrossing->asEnds[iEnd];
		if (!FindDoor(sEnd, &sDoor))
		{
			return 0;
		}
		sStair = mpcPlan->GetUnit(sEnd.x, sEnd.y)->sStair;
		iOver += GetCellsApart(sDoor, sStair) + GetCellsApart(sStair, sEnd);
	}
	iFar = *mauiFar.Get(mpcLayout->GetCellIndex(sDoor.x, sDoor.y));
	return Lesser(iFar, DETOUR_FAR) - iOver;
}


//////////////////////////////////////////////////////////////////////////
//
// How far everywhere near is from the door by the stair of the unit that a game cell's in.
//
//////////////////////////////////////////////////////////////////////////
void CCrossingDetours::Measure(SInt32Vec2 sBuilt)
{
	SInt32Vec2	sCell;
	size		ui;
	int32		iFar;
	int32		iSide;

	Forget();
	muiLot = mpcLayout->GetCell(sBuilt.x, sBuilt.y)->uiLot;
	muiUnit = mpcPlan->GetCell(sBuilt.x, sBuilt.y)->uiUnit;
	if (FindDoor(sBuilt, &sCell))
	{
		Come(sCell, 0);
	}
	for (ui = 0; ui < masReached.NumElements(); ui++)
	{
		sCell = *masReached.Get(ui);
		iFar = *mauiFar.Get(mpcLayout->GetCellIndex(sCell.x, sCell.y)) + 1;
		for (iSide = 0; (iSide < CS_Max) && (iFar <= DETOUR_FAR); iSide++)
		{
			Come(GetBeside(sCell.x, sCell.y, (ECitySide)iSide), iFar);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCrossingDetours::Forget(void)
{
	size	ui;

	for (ui = 0; ui < masReached.NumElements(); ui++)
	{
		*mauiFar.Get(mpcLayout->GetCellIndex(masReached.Get(ui)->x, masReached.Get(ui)->y)) = CITY_NONE;
	}
	masReached.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// To a game cell for the first time, if it can be walked on.
//
//////////////////////////////////////////////////////////////////////////
void CCrossingDetours::Come(SInt32Vec2 sCell, int32 iFar)
{
	uint16*	puiFar;

	if (!IsOpen(sCell))
	{
		return;
	}
	puiFar = mauiFar.Get(mpcLayout->GetCellIndex(sCell.x, sCell.y));
	if (*puiFar == CITY_NONE)
	{
		*puiFar = (uint16)iFar;
		masReached.Add(&sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCrossingDetours::IsOpen(SInt32Vec2 sCell)
{
	SLayoutCell*	psCell;

	if (!mpcLayout->IsInside(sCell.x, sCell.y))
	{
		return false;
	}
	psCell = mpcLayout->GetCell(sCell.x, sCell.y);
	return (psCell->uiGround == CG_Pavement) || (psCell->uiGround == CG_Alley) || ((psCell->uiMarks & LAYOUT_CROSSING) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cells outside the lot from its doors: the front one of the unit that a game cell's in, and the building's others, that all its units are
// near.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
size CCrossingDetours::FindDoors(SInt32Vec2 sBuilt, SInt32Vec2* psDoors)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sWall;
	size			uiDoors;
	int32			iSide;
	int32			iBack;

	psLot = mpcLayout->GetLotAt(sBuilt.x, sBuilt.y);
	psBuilding = mpcPlan->GetBuildingAt(sBuilt.x, sBuilt.y);
	sWall = mpcPlan->GetWallPlace(psLot, mpcPlan->GetUnit(sBuilt.x, sBuilt.y)->iDoorAlong);
	uiDoors = 0;
	if (mpcLayout->GetLotAt(sWall.x, sWall.y) == psLot)
	{
		psDoors[uiDoors++] = mpcPlan->GetOutside(sWall.x, sWall.y, psLot->eFront);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iBack = psBuilding->aiBackDoors[iSide];
		if (iBack >= 0)
		{
			psDoors[uiDoors] = GetCellInFrom(&psLot->cRect, (ECitySide)iSide, iBack - GetStart(&psLot->cRect, !IsAlongX(iSide)), 0);
			psDoors[uiDoors] = mpcPlan->GetOutside(psDoors[uiDoors].x, psDoors[uiDoors].y, (ECitySide)iSide);
			uiDoors++;
		}
	}
	return uiDoors;
}


//////////////////////////////////////////////////////////////////////////
//
// The one on a street that's nearest to the stair of the unit that a game cell's in.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCrossingDetours::FindDoor(SInt32Vec2 sBuilt, SInt32Vec2* psDoor)
{
	SInt32Vec2	asDoors[DETOUR_DOORS];
	SInt32Vec2	sStair;
	size		uiDoors;
	size		ui;
	int32		iFar;
	int32		iLeast;

	iLeast = INT32_MAX;
	sStair = mpcPlan->GetUnit(sBuilt.x, sBuilt.y)->sStair;
	uiDoors = FindDoors(sBuilt, asDoors);
	for (ui = 0; ui < uiDoors; ui++)
	{
		iFar = IsOpen(asDoors[ui]) ? GetCellsApart(asDoors[ui], sStair) : INT32_MAX;
		if (iFar < iLeast)
		{
			iLeast = iFar;
			*psDoor = asDoors[ui];
		}
	}
	return iLeast != INT32_MAX;
}

