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
#include "TableRows.h"
#include "BuildingBuilder.h"
#include "BuildingCrossings.h"
#include "CityChance.h"
#include "LineBuilder.h"
#include "LotPlans.h"
#include "PropPlacer.h"
#include "RoomPlanner.h"


#define STEP_BAY			4	//Game cells along a wall that step back together.
#define STEP_STOREYS		3	//The least a tier has if its walls step back,
#define STEP_BOTTOM			2	//and how many of them never do.
#define SIGN_Z				4	//How high in a shop's upper level its sign is.
#define SIGN_LOWEST			10	//Fine cells over the ground's bottom that a sign must be: a person and the ground.
#define STEP_TWICE_WIDTH	8	//A tier as wide steps back twice.
#define SHUTTER_EVERY		5	//Game cells along a wall from one that lorries use to the next,
#define SHUTTER_WIDE		3	//and how many of them it takes up.


//////////////////////////////////////////////////////////////////////////
//
// The planner has every lot in turn, then blocks are stepped back.  The
// ground is needed until it's killed, and so are the rooms, which are there
// already but have nothing in them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid, CGroundMaker* pcGround, CCityRooms* pcRooms)
{
	CBuildingPlanner	cPlanner;
	CRoomPlanner		cRoomPlanner;
	CBuildingCrossings	cCrossings;
	size				uiLot;

	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpcGround = pcGround;
	mpcRooms = pcRooms;
	mcFeatures.Init(this, pcLayout, pcRooms);
	muiRoomsCutOff = 0;
	masBuildings.Init();
	masCells.Init();
	mcMade.Init();
	masSolid.Init();
	mabSolid.Init();
	if (mpcLayout->GetLots()->NumElements() > 0)
	{
		masBuildings.AddNum(mpcLayout->GetLots()->NumElements());
	}
	if (mpcLayout->GetWidth() * mpcLayout->GetDepth() > 0)
	{
		masCells.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
		memset(masCells.GetData(), 0, masCells.NumElements() * sizeof(SBuiltCell));
		mabSolid.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
		memset(mabSolid.GetData(), 0, mabSolid.ByteSize());
	}

	cPlanner.Init(pcLayout, &masCells, &masBuildings);
	cPlanner.PlanAll(mpcGround);
	cPlanner.Kill();
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		StepBuilding(uiLot);
	}
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		PlaceDoors(uiLot);
	}
	if (mpcRooms != NULL)
	{
		cCrossings.Init(pcLayout, &masCells, &masBuildings, mpcGround, mpcGrid);
		cCrossings.Pick();
		cRoomPlanner.Init(pcLayout, &masCells, mpcRooms, &cCrossings);
		for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
		{
			cRoomPlanner.Plan(uiLot, masBuildings.Get(uiLot));
		}
		muiRoomsCutOff = cRoomPlanner.NumCutOff();
		cRoomPlanner.Kill();
		cCrossings.OpenWalls(mpcRooms);
		cCrossings.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lowers the outer cells of the highest tier, once every building is
// there.  Its middle, where the stair and the lift are, stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::StepBuilding(size uiLot)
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
int32 CBuildingBuilder::GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys)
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
void CBuildingBuilder::Kill(void)
{
	mabSolid.Kill();
	masSolid.Kill();
	mcMade.Kill();
	masCells.Kill();
	masBuildings.Kill();
	mpcRooms = NULL;
	mpcGround = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLotBuilding* CBuildingBuilder::GetBuilding(size uiLot)
{
	return masBuildings.Get(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// The rooms, and how many homes or everybody's rooms couldn't be got to.
//
//////////////////////////////////////////////////////////////////////////
CCityRooms* CBuildingBuilder::GetRooms(void) { return mpcRooms; }
size CBuildingBuilder::NumRoomsCutOff(void) const { return muiRoomsCutOff; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CBuildingBuilder::GetCell(int32 x, int32 y)
{
	return masCells.Get(mpcLayout->GetCellIndex(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey's walls are there.  Each of a stack's is of what was to be had.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetStyle(int32 x, int32 y, int32 iStorey)
{
	static const uint8	auiStack[] = {BS_Container, BS_Container, BS_Container, BS_WeldedPlate, BS_WeldedPlate, BS_OldCapsule};
	SLayoutLot*			psLot;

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
int32 CBuildingBuilder::GetUnitNumber(int32 x, int32 y) { return GetCell(x, y)->uiUnit; }


//////////////////////////////////////////////////////////////////////////
//
// Of a cell of a lot, and of one that something is built on.
//
//////////////////////////////////////////////////////////////////////////
SLotBuilding* CBuildingBuilder::GetBuildingAt(int32 x, int32 y) { return masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot); }
SBuildingUnit* CBuildingBuilder::GetUnit(int32 x, int32 y) { return &GetBuildingAt(x, y)->asUnits[GetCell(x, y)->uiUnit]; }


//////////////////////////////////////////////////////////////////////////
//
// 0 where nothing is built, and outside the city.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetStoreys(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the storeys are there: not those left open at the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetFloors(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys - GetCell(x, y)->uiLow : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsBuilt(int32 x, int32 y, int32 iStorey)
{
	return mpcLayout->IsInside(x, y) && (iStorey >= GetCell(x, y)->uiLow) && (iStorey < GetCell(x, y)->uiStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no wall between two cells that are both built.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY)
{
	return (mpcLayout->GetLotAt(x, y) == mpcLayout->GetLotAt(iOtherX, iOtherY)) && (GetCell(x, y)->uiUnit == GetCell(iOtherX, iOtherY)->uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing on the lot is at the ground between the cell and the
// street.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsAtFront(int32 x, int32 y)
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
bool CBuildingBuilder::IsForStar(int32 x, int32 y, int32 iStorey)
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
bool CBuildingBuilder::IsPost(int32 x, int32 y)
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
int32 CBuildingBuilder::GetLevels(int32 x, int32 y)
{
	int32	iStoreys;

	iStoreys = GetStoreys(x, y);
	return iStoreys * LEVELS_IN_STOREY + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Before Build.  It outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::SetOpenGround(COpenGround* pcOpen) { mcFeatures.SetOpenGround(pcOpen); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Build(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetCell(x, y)->uiLot != CITY_NONE)
			{
				BuildColumn(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it is, with nothing in those of its walls that have been made solid.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest)
{
	SSolidWall*	psSolid;
	size		ui;

	if (!mcFeatures.Get(x, y, iLevel, psDest))
	{
		return false;
	}
	if ((psDest->uiPart != BP_Storey) || masSolid.IsEmpty() || !*mabSolid.Get((size)y * mpcLayout->GetWidth() + x))
	{
		return true;
	}
	for (ui = 0; ui < masSolid.NumElements(); ui++)
	{
		psSolid = masSolid.Get(ui);
		if ((psSolid->x == x) && (psSolid->y == y) && (psSolid->iStorey == iLevel / LEVELS_IN_STOREY))
		{
			psDest->uiBlank = (uint8)(psDest->uiBlank | (psSolid->iSides & psDest->uiWalls));
			psDest->uiFront = (uint8)(psSolid->bFan ? (uint8)WF_Fan : psDest->uiFront);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With its building's look.
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CBuildingBuilder::GetMade(int32 x, int32 y, SBuildingFeatures* psFeatures)
{
	SFinePattern	sPattern;
	STurnedPattern	sMade;
	STurnedPattern*	psMade;
	bool			bAdded;

	psMade = mcMade.FindOrAdd(psFeatures, &bAdded);
	if (bAdded)
	{
		MakeBuildingPattern(psFeatures, &sPattern);
		*psMade = mpcGrid->GetPatterns()->Add(&sPattern);
	}
	sMade = *psMade;
	sMade.uiLook = GetLook(x, y, psFeatures);
	return sMade;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a storey's wall could have no window, once the ground is made: it has nothing but one in it, and it's still as it was built.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::CanMakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SBuildingFeatures	sFeatures;
	STurnedPattern		sMade;
	STurnedPattern		sThere;
	int32				i;

	for (i = 0; i < LEVELS_IN_STOREY; i++)
	{
		if (!GetFeatures(x, y, iStorey * LEVELS_IN_STOREY + i, &sFeatures) || (sFeatures.uiPart != BP_Storey) || ((sFeatures.uiWalls & (1 << eSide)) == 0) || ((sFeatures.uiOpening != WO_Window) && (sFeatures.uiSide == eSide)))
		{
			return false;
		}
		sMade = GetMade(x, y, &sFeatures);
		sThere = mpcGrid->GetPattern(x, y, mpcGrid->GetStoreyLevel(x, y, iStorey) + i);
		if ((sMade.uiPattern != sThere.uiPattern) || (sMade.uiTurn != sThere.uiTurn))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Only if it could be.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::MakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey) { ChangeWall(x, y, iStorey, 1 << eSide, false); }
void CBuildingBuilder::PutFan(int32 x, int32 y, int32 iStorey) { ChangeWall(x, y, iStorey, 0, true); }
void CBuildingBuilder::ChangeWall(int32 x, int32 y, int32 iStorey, int32 iSides, bool bFan)
{
	SBuildingFeatures	sFeatures;
	SSolidWall			sSolid;
	int32				i;

	sSolid.x = x;
	sSolid.y = y;
	sSolid.iStorey = iStorey;
	sSolid.iSides = iSides;
	sSolid.bFan = bFan;
	masSolid.Add(&sSolid);
	*mabSolid.Get((size)y * mpcLayout->GetWidth() + x) = true;
	for (i = 0; i < LEVELS_IN_STOREY; i++)
	{
		GetFeatures(x, y, iStorey * LEVELS_IN_STOREY + i, &sFeatures);
		mpcGrid->SetPattern(x, y, mpcGrid->GetStoreyLevel(x, y, iStorey) + i, GetMade(x, y, &sFeatures));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its building's look, if any of its outside walls can be seen.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetLook(int32 x, int32 y, SBuildingFeatures* psFeatures)
{
	if (((psFeatures->uiPart != BP_Storey) && (psFeatures->uiPart != BP_Roof)) || ((psFeatures->uiWalls & SEEN_SIDES) == 0))
	{
		return LOOK_NONE;
	}
	return GetUnit(x, y)->uiLook;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::BuildColumn(int32 x, int32 y)
{
	STurnedPattern		asLevels[CITY_LEVELS_MAX];
	SBuildingFeatures	asFeatures[CITY_LEVELS_MAX];
	bool				abBuilt[CITY_LEVELS_MAX];	//Or it is only air.
	SBuildingFeatures*	psFeatures;
	uint16				uiProp;
	uint8				uiTurn;
	int32				iLevels;
	int32				iLevel;

	iLevels = GetLevels(x, y);
	memset(asLevels, 0, iLevels * sizeof(STurnedPattern));
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		psFeatures = &asFeatures[iLevel];
		abBuilt[iLevel] = GetFeatures(x, y, iLevel, psFeatures);
		if (!abBuilt[iLevel])
		{
			continue;
		}
		asLevels[iLevel] = GetMade(x, y, psFeatures);
	}
	mpcGrid->SetColumn(x, y, asLevels, iLevels);
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		psFeatures = &asFeatures[iLevel];
		if (abBuilt[iLevel] && GetBuildingProp(psFeatures, &uiProp, &uiTurn) && !IsMotorwayPier(mpcLayout, x, y))
		{
			PutThing(x, y, iLevel, uiProp, uiTurn);
		}
		else if ((psFeatures->uiPart == BP_Storey) && (psFeatures->uiUpper == 0) && (psFeatures->uiWalls == 0) && (psFeatures->uiThing == IT_None) && ((mpcRooms == NULL) || (mpcRooms->GetKind(x, y, iLevel / LEVELS_IN_STOREY) == RK_None)))
		{
			PutLooseChair(x, y, iLevel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle's halves each know which way the other is, and weeds on hard ground have the ground broken under them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SInt32Vec3			sPlace;

	if (uiProp == PR_TerminalDesk)
	{
		PutDesk(x, y, iLevel);
		return;
	}
	if (IsRooted(uiProp) && IsHardGround(mpcGrid->GetGroundKind(x, y)))
	{
		//They come up between the slabs where those have lifted.
		psShape = mpcGrid->GetPropTable()->Get(uiProp);
		sPlace.Init(psShape->asHomes[uiTurn].x, psShape->asHomes[uiTurn].y, psShape->iHomeHeight + mpcGrid->GetPropTable()->Get(PR_BrokenPaving)->iHeight);
		mpcGrid->PutProp(x, y, iLevel, PR_BrokenPaving, uiTurn);
		mpcGrid->AddProp(x, y, iLevel, sPlace, uiProp, uiTurn);
		return;
	}
	if (!IsVehicle(uiProp))
	{
		mpcGrid->PutProp(x, y, iLevel, uiProp, uiTurn);
		return;
	}
	mpcGrid->PutProp(x, y, iLevel, uiProp, uiTurn);
	mpcGrid->LinkProp(x, y, GetOppositeSide((ECitySide)uiTurn));
}


//////////////////////////////////////////////////////////////////////////
//
// A desk and its chair, some with a mug, some without a terminal and some
// the other way round.  The chair isn't always where it should be.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutDesk(int32 x, int32 y, int32 iLevel)
{
	const SPropShape*	psChair;
	SInt32Vec3			sPlace;
	int32				iChance;
	uint8				uiTurn;

	iChance = GetChance(x, y, CH_Desk + iLevel);
	uiTurn = (iChance % 4 == 3) ? CS_South : CS_North;
	mpcGrid->PutProp(x, y, iLevel, (iChance < 80) ? PR_TerminalDesk : PR_Desk, uiTurn);

	psChair = mpcGrid->GetPropTable()->Get(PR_SwivelChair);
	sPlace.Init(psChair->asHomes[uiTurn].x + ((iChance % 5 == 1) ? 2 : ((iChance % 5 == 2) ? -2 : 0)), psChair->asHomes[uiTurn].y, psChair->iHomeHeight);
	mpcGrid->AddProp(x, y, iLevel, sPlace, PR_SwivelChair, (uint8)GetOppositeSide((ECitySide)uiTurn));
	if (iChance % 3 == 0)
	{
		sPlace.Init((uiTurn == CS_North) ? 2 : 5, (uiTurn == CS_North) ? 3 : 4, 5);
		mpcGrid->AddProp(x, y, iLevel, sPlace, PR_Mug, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One here and there where there are desks, in the rows that things are in,
// turned any way.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutLooseChair(int32 x, int32 y, int32 iLevel)
{
	SLayoutLot*	psLot;
	SInt32Vec3	sPlace;
	int32		iChance;

	psLot = mpcLayout->GetLotAt(x, y);
	iChance = GetChance(x, y, CH_LooseChair + iLevel);
	if ((iChance < 25) && (((y - psLot->cRect.GetTop()) & 1) != 0) && !mcFeatures.IsNearCore(x, y) && ((gasLotPlans[psLot->eUse].auiIndoor[0] == IT_Desk) || (gasLotPlans[psLot->eUse].auiIndoor[1] == IT_Desk)))
	{
		sPlace.Init(1 + iChance % 5, 1 + (iChance / 5) % 5, mpcGrid->GetPropTable()->Get(PR_SwivelChair)->iHomeHeight);
		mpcGrid->AddProp(x, y, iLevel, sPlace, PR_SwivelChair, (uint8)(iChance & 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A sign over each shop's window that's lit, on its outside: in the game
// cell in front of the wall, as high up as the shop is whatever the
// ground there is at.  Where that's too low to walk under, or too high, or
// something's there, there's none.  Once the ground is made.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::HangSigns(void)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProps;
	SInt32Vec2			sBeside;
	SInt32Vec3			sPlace;
	const SPropShape*	psShape;
	CPropPlacer			cPlacer;
	uint8				uiTurn;
	size				uiProps;
	int32				iHeight;
	int32				iUp;
	int32				x;
	int32				y;

	cPlacer.Init(mpcGrid);
	psShape = mpcGrid->GetPropTable()->Get(PR_Sign);
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (!GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || (sFeatures.uiOpening != WO_Shop) || !IsLitFront(sFeatures.uiFront) || (mpcLayout->GetLotAt(x, y)->eDealer == DL_Smart) || (mpcLayout->GetLotAt(x, y)->eDealer == DL_Cheap))
			{
				continue;
			}
			sBeside = GetBeside(x, y, (ECitySide)sFeatures.uiSide);
			if (!mpcLayout->IsInside(sBeside.x, sBeside.y))
			{
				continue;
			}
			uiTurn = (uint8)GetOppositeSide((ECitySide)sFeatures.uiSide);
			iUp = mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE + SIGN_Z;
			iHeight = iUp - mpcGrid->GetGroundHeight(sBeside.x, sBeside.y) - cPlacer.GetRise(sBeside.x, sBeside.y, PR_Sign, uiTurn);
			uiProps = mpcGrid->GetProps(sBeside.x, sBeside.y, &psProps);
			if ((iHeight >= SIGN_LOWEST) && (iHeight <= PROP_HEIGHT_MASK) && (uiProps < 2) && cPlacer.CanPut(sBeside.x, sBeside.y, iUp, PR_Sign, uiTurn))
			{
				sPlace.Init(psShape->asHomes[uiTurn].x, psShape->asHomes[uiTurn].y, iHeight);
				mpcGrid->AddProp(sBeside.x, sBeside.y, mpcGrid->GetGroundLevel(sBeside.x, sBeside.y), sPlace, (uint16)(PR_Sign + GetChance(x, y, CH_Sign) % PROP_SIGNS), uiTurn);
			}
		}
	}
	cPlacer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's open ground in line with a door that's behind it, or with
// doors lorries use.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsWay(int32 x, int32 y)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;
	int32			iAlong;
	int32			iBack;
	int32			iFromDoor;

	if (!IsAtFront(x, y))
	{
		return false;
	}
	psLot = mpcLayout->GetLotAt(x, y);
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
	return (iFromDoor == 0) || ((psBuilding->eOpening == WO_Shutter) && (iFromDoor > 1) && ((iAlong % SHUTTER_EVERY) >= SHUTTER_EVERY - SHUTTER_WIDE));
}
