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
#include "BuildingPlan.h"


#define DOOR_STEPS		1000	//More than any wall is long, so a door goes where it needs none if there's anywhere.
#define DOOR_CUT_OFF	2000
#define DOORS_WIDE		10		//A wall as many game cells across has three front doors, and a narrower one two.
#define DOOR_NO_STAR	4000	//More than any steps are, of a police station's with no wall over it for the law's star.


//////////////////////////////////////////////////////////////////////////
//
// A building's doors, once every building is there.  If the pavement is too
// high for one of its front doors the lot is raised.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::PlaceDoors(size uiLot)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sPlace;
	int32			iLowest;
	int32			iSide;
	int32			i;

	psBuilding = masBuildings.Get(uiLot);
	psLot = mpcLayout->GetLots()->Get(uiLot);
	iLowest = -DOOR_STEP_HEIGHT;
	for (i = 0; i < psBuilding->iUnits; i++)
	{
		sPlace = GetWallPlace(psLot, FindUnitDoor(uiLot, i));
		iLowest = (mpcLayout->GetLotAt(sPlace.x, sPlace.y) == psLot) ? Lesser(iLowest, GetDrop(sPlace.x, sPlace.y, psLot->eFront)) : iLowest;
	}
	if (iLowest < -DOOR_STEP_HEIGHT)
	{
		mpcGround->RaiseLot(uiLot, -DOOR_STEP_HEIGHT - iLowest);
	}
	for (i = 0; i < psBuilding->iUnits; i++)
	{
		psBuilding->asUnits[i].iDoorAlong = FindUnitDoor(uiLot, i);
		WidenDoor(uiLot, i);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		psBuilding->aiBackDoors[iSide] = ((psBuilding->iUnits > 0) && (psBuilding->eKind != BK_Shanty) && (psBuilding->eKind != BK_Stack) && (iSide != psLot->eFront)) ? FindBackDoor(uiLot, (ECitySide)iSide) : -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along the lot's front a unit's door is: where it was planned, or
// the nearest place to that in the unit's own wall that's easier to get to.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::FindUnitDoor(size uiLot, int32 iUnit)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sPlace;
	int32		iPlanned;
	int32		iAlong;
	int32		iBest;
	int32		iBestCost;
	int32		iCost;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iPlanned = masBuildings.Get(uiLot)->asUnits[iUnit].iDoorAlong;
	iBest = iPlanned;
	iBestCost = INT32_MAX;
	for (iAlong = 0; iAlong < GetLotLength(psLot); iAlong++)
	{
		sPlace = GetWallPlace(psLot, iAlong);
		if ((mpcLayout->GetLotAt(sPlace.x, sPlace.y) == psLot) && (GetCell(sPlace.x, sPlace.y)->uiUnit == iUnit))
		{
			iCost = GetDoorCost(sPlace.x, sPlace.y, psLot->eFront) + Absolute(iAlong - iPlanned);
			iCost += ((psLot->eUse == LU_Police) && !HasWallOver(sPlace.x, sPlace.y, psLot->eFront)) ? DOOR_NO_STAR : 0;
			if (iCost < iBestCost)
			{
				iBest = iAlong;
				iBestCost = iCost;
			}
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Another door or two beside it, for a unit that has a lobby.  Where the street's too far below it or over it there's only the one, as
// its steps are.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::WidenDoor(size uiLot, int32 iUnit)
{
	SLayoutLot*		psLot;
	SBuildingUnit*	psUnit;
	int32			iWide;
	int32			i;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	psUnit = &masBuildings.Get(uiLot)->asUnits[iUnit];
	psUnit->iDoorsBefore = 0;
	psUnit->iDoorsAfter = 0;
	if (!HasLobby(uiLot, iUnit) || !CanBeDoor(psLot, psUnit->iDoorAlong, psUnit->iDoorAlong))
	{
		return;
	}
	iWide = 1;
	for (i = 1; CanBeDoor(psLot, psUnit->iDoorAlong + i, psUnit->iDoorAlong); i++)
	{
		iWide++;
	}
	for (i = 1; CanBeDoor(psLot, psUnit->iDoorAlong - i, psUnit->iDoorAlong); i++)
	{
		iWide++;
	}
	psUnit->iDoorsAfter = CanBeDoor(psLot, psUnit->iDoorAlong + 1, psUnit->iDoorAlong) ? 1 : 0;
	psUnit->iDoorsBefore = (((psUnit->iDoorsAfter == 0) || (iWide >= DOORS_WIDE)) && CanBeDoor(psLot, psUnit->iDoorAlong - 1, psUnit->iDoorAlong)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there can be a door at a place along the lot's front, in the same wall as one beside it, with no steps up to it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::CanBeDoor(SLayoutLot* psLot, int32 iAlong, int32 iBeside)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sBeside;

	if ((iAlong < 0) || (iAlong >= GetLotLength(psLot)))
	{
		return false;
	}
	sPlace = GetWallPlace(psLot, iAlong);
	sBeside = GetWallPlace(psLot, iBeside);
	return (mpcLayout->GetLotAt(sPlace.x, sPlace.y) == psLot) && (mpcLayout->GetLotAt(sBeside.x, sBeside.y) == psLot) && IsSameUnit(sPlace.x, sPlace.y, sBeside.x, sBeside.y) &&
		((sPlace.x == sBeside.x) || (sPlace.y == sBeside.y)) && !IsCore(sPlace.x, sPlace.y) && (Absolute(GetDrop(sPlace.x, sPlace.y, psLot->eFront)) <= DOOR_STEP_HEIGHT);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the storey over the ground's is as flat, there and to each side.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::HasWallOver(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sAlong;
	SInt32Vec2	sBeside;
	int32		i;

	sAlong = GetSideAlong(eSide);
	for (i = -1; i <= 1; i++)
	{
		sBeside = GetBeside(x + sAlong.x * i, y + sAlong.y * i, eSide);
		if (!IsBuilt(x + sAlong.x * i, y + sAlong.y * i, 1) || IsBuilt(sBeside.x, sBeside.y, 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cell back from the lot's front that's built on at the
// ground, or one outside the lot if there's none.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBuildingPlan::GetWallPlace(SLayoutLot* psLot, int32 iAlong)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sPlace;

	sStep = GetSideStep(GetOppositeSide(psLot->eFront));
	sPlace = GetLotPlace(psLot, iAlong, 0);
	while ((mpcLayout->GetLotAt(sPlace.x, sPlace.y) == psLot) && !IsBuilt(sPlace.x, sPlace.y, 0))
	{
		sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the door in a side that isn't the front is, or -1: the nearest to
// its middle of the easiest to get to, on an alley or a yard.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::FindBackDoor(size uiLot, ECitySide eSide)
{
	SLayoutLot*		psLot;
	SLayoutLot*		psNext;
	SInt32Vec2		sPlace;
	SInt32Vec2		sBeside;
	int32			iFrom;
	int32			iLength;
	int32			iAlong;
	int32			iBest;
	int32			iBestCost;
	int32			iCost;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iFrom = GetStart(&psLot->cRect, !IsAlongX(eSide));
	iLength = GetLength(&psLot->cRect, !IsAlongX(eSide));
	iBest = -1;
	iBestCost = DOOR_CUT_OFF;
	for (iAlong = 0; iAlong < iLength; iAlong++)
	{
		sPlace = GetCellInFrom(&psLot->cRect, eSide, iAlong, 0);
		if (!IsBuilt(sPlace.x, sPlace.y, 0) || IsCore(sPlace.x, sPlace.y))
		{
			continue;
		}
		sBeside = GetBeside(sPlace.x, sPlace.y, eSide);
		psNext = mpcLayout->GetLotAt(sBeside.x, sBeside.y);
		if ((mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Alley) || ((psNext != NULL) && (psNext->eUse == LU_Yard)))
		{
			iCost = GetDoorCost(sPlace.x, sPlace.y, eSide) + Absolute(iAlong - iLength / 2);
			if (iCost < iBestCost)
			{
				iBest = iFrom + iAlong;
				iBestCost = iCost;
			}
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a door in that side of a game cell: 0 if the ground outside is within
// a step of it, DOOR_STEPS if there's room for steps, or DOOR_CUT_OFF.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetDoorCost(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sOutside;
	int32		iDrop;

	iDrop = GetDrop(x, y, eSide);
	if (Absolute(iDrop) <= DOOR_STEP_HEIGHT)
	{
		return 0;
	}
	sOutside = GetOutside(x, y, eSide);
	return ((iDrop > 0) && (iDrop <= DOOR_HIGHEST) && mpcGround->IsLevel(sOutside.x, sOutside.y) && !mpcGrid->HasProps(sOutside.x, sOutside.y)) ? DOOR_STEPS : DOOR_CUT_OFF;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the lot is above the ground outside it, in fine cells, straight
// out from that side of a game cell.  0 at the city's edge.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetDrop(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sOutside;

	sOutside = GetOutside(x, y, eSide);
	if ((mpcGround == NULL) || !mpcLayout->IsInside(sOutside.x, sOutside.y))
	{
		return 0;
	}
	return mpcGround->GetHeight(x, y) - mpcGround->GetHeight(sOutside.x, sOutside.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cell that way that isn't the lot's.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBuildingPlan::GetOutside(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sOutside;
	SLayoutLot*	psLot;

	sStep = GetSideStep(eSide);
	sOutside.Init(x, y);
	psLot = mpcLayout->GetLotAt(x, y);
	while (mpcLayout->IsInside(sOutside.x, sOutside.y) && (mpcLayout->GetLotAt(sOutside.x, sOutside.y) == psLot))
	{
		sOutside.Init(sOutside.x + sStep.x, sOutside.y + sStep.y);
	}
	return sOutside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another lot's back door opens on to it, or a shack's.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsBeforeDoor(int32 x, int32 y)
{
	SInt32Vec2	sBeside;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (IsBuilt(sBeside.x, sBeside.y, 0) && HasBackDoor(sBeside.x, sBeside.y, GetOppositeSide(iSide)))
		{
			return true;
		}
	}
	return IsBeforeRoofDoor(x, y, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a door out on that side of a storey: onto a roof or what goes over a road, or onto the ground if it's a shack's.  None has till
// the storey's divided.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::HasRoofDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	return (mpcRooms != NULL) && IsBuilt(x, y, iStorey) && mpcRooms->IsDivided(mpcLayout->GetCell(x, y)->uiLot) && ((mpcRooms->GetCell(x, y, iStorey)->uiRoofDoors & (1 << eSide)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one opens on to a cell of the roof that's as high as that storey, or of the ground.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsBeforeRoofDoor(int32 x, int32 y, int32 iStorey)
{
	SInt32Vec2	sBeside;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (HasRoofDoor(sBeside.x, sBeside.y, GetOppositeSide(iSide), iStorey))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its building's door on that side, that isn't its front, is where the
// cell is along it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::HasBackDoor(int32 x, int32 y, ECitySide eSide) { return GetBuildingAt(x, y)->aiBackDoors[eSide] == (IsAlongX(eSide) ? y : x); }
