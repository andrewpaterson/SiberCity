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
#include "BuildingCrossings.h"
#include "BuildingPlanner.h"
#include "CityChance.h"
#include "RoofShacks.h"
#include "RoomPlanner.h"
#include "TableRows.h"
#include "BuildingPlan.h"


#define STEP_BAY			4	//Game cells along a wall that step back together.
#define STEP_STOREYS		3	//The least a tier has if its walls step back,
#define STEP_BOTTOM			2	//and how many of them never do.
#define STEP_TWICE_WIDTH	8	//A tier as wide steps back twice.
#define SHUTTER_EVERY		5	//Game cells along a wall from one that lorries use to the next,
#define SHUTTER_WIDE		3	//and how many of them it takes up.


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it, and the rooms are there already but have nothing in them.  Only the streets are in the grid so far.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::Init(CCityLayout* pcLayout, CCityGrid* pcGrid, CGroundMaker* pcGround, CCityRooms* pcRooms)
{
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpcGround = pcGround;
	mpcRooms = pcRooms;
	muiRoomsCutOff = 0;
	masBuildings.Init();
	masCells.Init();
	if (mpcLayout->GetLots()->NumElements() > 0)
	{
		masBuildings.AddNum(mpcLayout->GetLots()->NumElements());
	}
	if (mpcLayout->GetWidth() * mpcLayout->GetDepth() > 0)
	{
		masCells.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
		memset(masCells.GetData(), 0, masCells.NumElements() * sizeof(SBuiltCell));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::Kill(void)
{
	masCells.Kill();
	masBuildings.Kill();
	mpcRooms = NULL;
	mpcGround = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The planner has every lot in turn, then blocks are stepped back and have shacks put on them, and only then is there a place for each door.  The rooms are cut last,
// between the doors and what goes over the roads.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::Plan(void)
{
	CBuildingPlanner	cPlanner;
	CRoofShacks			cShacks;
	size				uiLot;

	cPlanner.Init(mpcLayout, this);
	cPlanner.PlanAll(mpcGround);
	cPlanner.Kill();
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		StepBuilding(uiLot);
	}
	cShacks.Init(mpcLayout, this);
	cShacks.AddAll();
	cShacks.Kill();
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		PlaceDoors(uiLot);
	}
	if (mpcRooms != NULL)
	{
		PlanRooms();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::PlanRooms(void)
{
	CRoomPlanner		cPlanner;
	CBuildingCrossings	cCrossings;
	size				uiLot;

	cCrossings.Init(mpcLayout, this, mpcGround, mpcGrid);
	cCrossings.Pick();
	cPlanner.Init(mpcLayout, this, mpcRooms, &cCrossings);
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		cPlanner.Plan(uiLot);
	}
	muiRoomsCutOff = cPlanner.NumCutOff();
	cPlanner.Kill();
	cCrossings.OpenWalls(mpcRooms);
	cCrossings.Kill();
	SetShackStyles();
}


//////////////////////////////////////////////////////////////////////////
//
// A room on a roof that nobody gets to from indoors is a shack too (CHomeCutter::MakeShacks), so it's built as one, unless it's
// nearly all of a storey.  A stack's are all shacks, inside its own walls.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::SetShackStyles(void)
{
	static const uint8	auiStyles[] = {BS_ShackSheet, BS_RustedShack};
	SCityRoom*			psRoom;
	uint8				uiStyle;
	size				ui;
	int32				x;
	int32				y;

	for (ui = 0; ui < mpcRooms->NumRooms(); ui++)
	{
		psRoom = mpcRooms->GetRoom(ui);
		if ((psRoom->uiKind != RK_Shack) || (psRoom->uiStorey == 0) || (Greater(psRoom->uiWidth, psRoom->uiDepth) > SHACK_LARGEST) || (masBuildings.Get(psRoom->uiLot)->eKind == BK_Stack))
		{
			continue;
		}
		uiStyle = auiStyles[GetChance(psRoom->uiX, psRoom->uiY, CH_RoofShackStyle) % NUM_ROWS(auiStyles)];
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				if ((mpcRooms->GetRoomAt(x, y, psRoom->uiStorey) == ui) && (GetStoreys(x, y) == psRoom->uiStorey + 1))
				{
					GetCell(x, y)->uiShack = (uint8)(uiStyle + 1);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lowers the outer cells of the highest tier, once every building is
// there.  Its middle, where the stair and the lift are, stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlan::StepBuilding(size uiLot)
{
	SLotBuilding*	psBuilding;
	CInt32Rect*		pcTier;
	SBuiltCell*		psCell;
	int32			iStoreys;
	int32			iDown;
	int32			iSide;
	int32			x;
	int32			y;

	psBuilding = masBuildings.Get(uiLot);
	if ((psBuilding->iTiers == 0) || (gasBuildingStyles[GetCell(psBuilding->acTiers[0].GetLeft(), psBuilding->acTiers[0].GetTop())->uiStyle].eWindow == WS_Slot))
	{
		return;
	}
	iStoreys = psBuilding->aiStoreys[psBuilding->iTiers - 1] - ((psBuilding->iTiers > 1) ? psBuilding->aiStoreys[psBuilding->iTiers - 2] : 0);
	if (iStoreys < STEP_STOREYS)
	{
		return;
	}

	pcTier = &psBuilding->acTiers[psBuilding->iTiers - 1];
	for (y = pcTier->GetTop(); y < pcTier->GetBottom(); y++)
	{
		for (x = pcTier->GetLeft(); x < pcTier->GetRight(); x++)
		{
			iDown = 0;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				iDown = Greater(iDown, GetStepDown(psBuilding, x, y, (ECitySide)iSide, iStoreys));
			}
			psCell = GetCell(x, y);
			psCell->uiStoreys = (uint8)(psCell->uiStoreys - iDown);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many storeys lower one side of the tier makes a cell: 1, 3 and 2 by
// turns along it, more on a high one, and 2 less in the row behind.  0 if
// it's further in, or another building is against that side.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys)
{
	CInt32Rect*	pcTier;
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	int32		iIn;
	int32		iAlong;
	int32		iWide;
	int32		iDown;

	pcTier = &psBuilding->acTiers[psBuilding->iTiers - 1];
	iIn = GetInFrom(pcTier, eSide, x, y);
	iAlong = GetAlong(pcTier, !IsAlongX(eSide), x, y);
	iWide = GetLength(pcTier, IsAlongX(eSide));
	if ((iWide < BUILDING_NARROWEST) || (iIn >= ((iWide >= STEP_TWICE_WIDTH) ? 2 : 1)))
	{
		return 0;
	}
	sStep = GetSideStep(eSide);
	sNext.Init(x + sStep.x * (iIn + 1), y + sStep.y * (iIn + 1));
	if ((mpcLayout->GetLotAt(sNext.x, sNext.y) != mpcLayout->GetLotAt(x, y)) && (GetStoreys(sNext.x, sNext.y) > 0))
	{
		return 0;
	}

	iDown = 1 + (iAlong / STEP_BAY * 2 + GetChance(pcTier->GetLeft(), pcTier->GetTop(), CH_StepDown + eSide)) % 3;
	iDown = Greater(0, iDown - iIn * 2) * Greater(1, iStoreys / 5);
	return Lesser(iDown, iStoreys - STEP_BOTTOM);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBuildingPlan::NumBuildings(void) const { return masBuildings.NumElements(); }
SLotBuilding* CBuildingPlan::GetBuilding(size uiLot) { return masBuildings.Get(uiLot); }


//////////////////////////////////////////////////////////////////////////
//
// The rooms, and how many homes or everybody's rooms couldn't be got to.
//
//////////////////////////////////////////////////////////////////////////
CCityRooms* CBuildingPlan::GetRooms(void) { return mpcRooms; }
size CBuildingPlan::NumRoomsCutOff(void) const { return muiRoomsCutOff; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CBuildingPlan::GetCell(int32 x, int32 y)
{
	return masCells.Get(mpcLayout->GetCellIndex(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey's walls are there.  Each of a stack's is of what was to be had.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingPlan::GetStyle(int32 x, int32 y, int32 iStorey)
{
	static const uint8	auiStack[] = {BS_Container, BS_Container, BS_Container, BS_WeldedPlate, BS_WeldedPlate, BS_OldCapsule};
	SLayoutLot*			psLot;

	if ((GetCell(x, y)->uiShack != 0) && (iStorey == GetStoreys(x, y) - 1))
	{
		return (uint8)(GetCell(x, y)->uiShack - 1);
	}
	if (GetBuildingAt(x, y)->eKind != BK_Stack)
	{
		return GetCell(x, y)->uiStyle;
	}
	psLot = mpcLayout->GetLotAt(x, y);
	return auiStack[GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_StackStyle + iStorey) % NUM_ROWS(auiStack)];
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its building's units it's in.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetUnitNumber(int32 x, int32 y) { return GetCell(x, y)->uiUnit; }


//////////////////////////////////////////////////////////////////////////
//
// Of a cell of a lot, and of one that something is built on.
//
//////////////////////////////////////////////////////////////////////////
SLotBuilding* CBuildingPlan::GetBuildingAt(int32 x, int32 y) { return masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot); }
SBuildingUnit* CBuildingPlan::GetUnit(int32 x, int32 y) { return &GetBuildingAt(x, y)->asUnits[GetCell(x, y)->uiUnit]; }


//////////////////////////////////////////////////////////////////////////
//
// 0 where nothing is built, and outside the city.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetStoreys(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the storeys are there: not those left open at the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetFloors(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys - GetCell(x, y)->uiLow : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsBuilt(int32 x, int32 y, int32 iStorey)
{
	return mpcLayout->IsInside(x, y) && (iStorey >= GetCell(x, y)->uiLow) && (iStorey < GetCell(x, y)->uiStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no wall between two cells that are both built.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY)
{
	return (mpcLayout->GetLotAt(x, y) == mpcLayout->GetLotAt(iOtherX, iOtherY)) && (GetCell(x, y)->uiUnit == GetCell(iOtherX, iOtherY)->uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing on the lot is at the ground between the cell and the
// street.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsAtFront(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;

	psLot = mpcLayout->GetLotAt(x, y);
	if (psLot == NULL)
	{
		return false;
	}
	sStep = GetSideStep(psLot->eFront);
	for (;;)
	{
		x += sStep.x;
		y += sStep.y;
		if (mpcLayout->GetLotAt(x, y) != psLot)
		{
			return true;
		}
		if (IsBuilt(x, y, 0))
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's a game cell wider than the law's star is, to each side.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsForStar(int32 x, int32 y, int32 iStorey)
{
	SLayoutLot*	psLot;
	int32		iAlong;
	int32		iBack;

	psLot = mpcLayout->GetLotAt(x, y);
	if ((iStorey != 1) || (psLot == NULL) || (psLot->eUse != LU_Police) || !IsBuilt(x, y, 1) || !IsAtFront(x, y))
	{
		return false;
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return Absolute(iAlong - GetUnit(x, y)->iDoorAlong) <= 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something holds up what's over an open cell: at its corners and
// in rows between, but never in a way to a door.  Capsules need none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsPost(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sBeside;
	int32		iAlong;
	int32		iBack;
	int32		iSide;
	int32		iEdges;

	if ((GetCell(x, y)->uiLow == 0) || (GetBuildingAt(x, y)->eKind == BK_Capsules) || IsWay(x, y))
	{
		return false;
	}
	psLot = mpcLayout->GetLotAt(x, y);
	iEdges = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if ((mpcLayout->GetLotAt(sBeside.x, sBeside.y) != psLot) || (GetStoreys(sBeside.x, sBeside.y) == 0))
		{
			iEdges |= 1 << iSide;
		}
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return (((iEdges & ((1 << CS_North) | (1 << CS_South))) != 0) && ((iEdges & ((1 << CS_East) | (1 << CS_West))) != 0)) || ((Absolute(iAlong - GetUnit(x, y)->iDoorAlong) % POST_EVERY == POST_EVERY / 2) && (iBack % POST_EVERY == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A roof is a level, over its storeys'.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlan::GetLevels(int32 x, int32 y)
{
	int32	iStoreys;

	iStoreys = GetStoreys(x, y);
	return iStoreys * LEVELS_IN_STOREY + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's open ground in line with a door that's behind it, or with
// doors lorries use.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsWay(int32 x, int32 y)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;
	int32			iAlong;
	int32			iBack;
	int32			iFromDoor;

	psLot = mpcLayout->GetLotAt(x, y);
	if ((psLot != NULL) && (GetBuildingAt(x, y)->eKind == BK_Shanty) && (psLot->eUse == LU_Vacant))
	{
		GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
		return !IsBuilt(x, y, 0) && (iAlong == GetBuildingAt(x, y)->asUnits[0].iDoorAlong);
	}
	if (!IsAtFront(x, y))
	{
		return false;
	}
	psBuilding = GetBuildingAt(x, y);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);

	//Beyond the ends of the building there's no wall for a door to be in.
	sStep = GetSideStep(GetOppositeSide(psLot->eFront));
	while (!IsBuilt(x, y, 0))
	{
		x += sStep.x;
		y += sStep.y;
		if (mpcLayout->GetLotAt(x, y) != psLot)
		{
			return false;
		}
	}
	iFromDoor = Absolute(iAlong - GetUnit(x, y)->iDoorAlong);
	return IsDoorAlong(GetUnit(x, y), iAlong) || ((psBuilding->eOpening == WO_Shutter) && (iFromDoor > 1) && ((iAlong % SHUTTER_EVERY) >= SHUTTER_EVERY - SHUTTER_WIDE));
}


//////////////////////////////////////////////////////////////////////////
//
// A flight goes up to the north or the west, so its head is that one.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetStairCorner(const SBuildingUnit* psUnit)
{
	SInt32Vec2	sUp;

	sUp = GetSideStep(GetOppositeSide(psUnit->eStairSide));
	return SInt32Vec2(psUnit->sStair.x + Lesser(sUp.x, 0), psUnit->sStair.y + Lesser(sUp.y, 0));
}
SInt32Vec2 GetStairFootOf(const SBuildingUnit* psUnit, int32 iStair) { return (iStair == 0) ? psUnit->sStair : psUnit->sSecondStair; }
bool IsStairAlongX(const SBuildingUnit* psUnit) { return (psUnit->eStairSide == CS_West) || (psUnit->eStairSide == CS_East); }


//////////////////////////////////////////////////////////////////////////
//
// The stairs, the lifts and the room round them.
//
//////////////////////////////////////////////////////////////////////////
CInt32Rect GetCoreRect(const SBuildingUnit* psUnit)
{
	CInt32Rect	cRect;
	SInt32Vec2	sCorner;
	bool		bAlongX;

	bAlongX = IsStairAlongX(psUnit);
	sCorner = GetStairCorner(psUnit);
	cRect.Init(sCorner.x - 1, sCorner.y - 1, sCorner.x - 1 + (bAlongX ? psUnit->iCoreLong : UNIT_CORE), sCorner.y - 1 + (bAlongX ? UNIT_CORE : psUnit->iCoreLong));
	return cRect;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of its front doors is in line with a place along the lot's front.
//
//////////////////////////////////////////////////////////////////////////
bool IsDoorAlong(const SBuildingUnit* psUnit, int32 iAlong) { return (iAlong >= psUnit->iDoorAlong - psUnit->iDoorsBefore) && (iAlong <= psUnit->iDoorAlong + psUnit->iDoorsAfter); }


//////////////////////////////////////////////////////////////////////////
//
// The stair that a game cell's the foot or the head of, and the lift that's in it, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 FindStairAt(const SBuildingUnit* psUnit, int32 x, int32 y, bool* pbHead)
{
	SInt32Vec2	sFoot;
	SInt32Vec2	sUp;
	int32		i;

	sUp = GetSideStep(GetOppositeSide(psUnit->eStairSide));
	for (i = 0; psUnit->bCore && (i < psUnit->iStairs); i++)
	{
		sFoot = GetStairFootOf(psUnit, i);
		*pbHead = (x == sFoot.x + sUp.x) && (y == sFoot.y + sUp.y);
		if (*pbHead || ((x == sFoot.x) && (y == sFoot.y)))
		{
			return i;
		}
	}
	return -1;
}
int32 FindLiftAt(const SBuildingUnit* psUnit, int32 x, int32 y)
{
	int32	i;

	for (i = 0; psUnit->bCore && (i < psUnit->iLifts); i++)
	{
		if ((x == psUnit->asLifts[i].x) && (y == psUnit->asLifts[i].y))
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a cell of one of its unit's stairs or lifts.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsCore(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;
	bool			bHead;

	psUnit = GetUnit(x, y);
	return psUnit->bCore && ((FindStairAt(psUnit, x, y, &bHead) != -1) || (FindLiftAt(psUnit, x, y) != -1) || (psUnit->bGlass && (x == psUnit->sGlass.x) && (y == psUnit->sGlass.y)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::IsNearCore(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;
	CInt32Rect		cRect;

	psUnit = GetUnit(x, y);
	if (!psUnit->bCore)
	{
		return false;
	}
	cRect = GetCoreRect(psUnit);
	return cRect.ContainsPoint(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether many people live, work or stay over its front door, so that there's a lobby behind it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlan::HasLobby(size uiLot, int32 iUnit)
{
	SBuildingUnit*	psUnit;

	psUnit = &masBuildings.Get(uiLot)->asUnits[iUnit];
	if (!psUnit->bCore || (psUnit->iLifts < 2))
	{
		return false;
	}
	switch (mpcLayout->GetLots()->Get(uiLot)->eUse)
	{
	case LU_Apartments:
	case LU_Clinic:
	case LU_Hotel:
	case LU_Offices:
	case LU_Police:
	case LU_School:
		return true;
	default:
		return false;
	}
}
