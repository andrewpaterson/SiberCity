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
#include "CityChance.h"
#include "LineBuilder.h"
#include "LotPlans.h"
#include "PropPlacer.h"


#define SIGN_Z				4	//How high in a shop's upper level its sign is.
#define SIGN_LOWEST			10	//Fine cells over the ground's bottom that a sign must be: a person and the ground.


//////////////////////////////////////////////////////////////////////////
//
// The plan's there already, and it's needed until this is killed.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Init(CBuildingPlan* pcPlan, CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	mpcPlan = pcPlan;
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpcRooms = pcPlan->GetRooms();
	mcFeatures.Init(pcPlan, pcLayout, mpcRooms);
	mcMade.Init();
	masSolid.Init();
	mabSolid.Init();
	if (mpcLayout->GetWidth() * mpcLayout->GetDepth() > 0)
	{
		mabSolid.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
		memset(mabSolid.GetData(), 0, mabSolid.ByteSize());
	}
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
	mpcRooms = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
	mpcPlan = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CBuildingPlan* CBuildingBuilder::GetPlan(void) { return mpcPlan; }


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
bool CBuildingBuilder::GetWallFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest)
{
	SSolidWall*	psSolid;
	size		ui;
	int32		iSide;

	if (!mcFeatures.Get(x, y, iLevel, psDest))
	{
		return false;
	}
	if (((psDest->uiPart != BP_Storey) && (psDest->uiPart != BP_Yard)) || masSolid.IsEmpty() || !*mabSolid.Get((size)y * mpcLayout->GetWidth() + x))
	{
		return true;
	}
	for (ui = 0; ui < masSolid.NumElements(); ui++)
	{
		psSolid = masSolid.Get(ui);
		if ((psSolid->x == x) && (psSolid->y == y) && (psSolid->uiChange == WC_Gate))
		{
			//The first of them, if a yard's cell has two, as a pattern has one.
			for (iSide = 0; (iSide < CS_Max) && (psDest->uiPart == BP_Yard) && (psDest->uiOpening != WO_Door); iSide++)
			{
				if ((psSolid->iSides & psDest->uiWalls & (1 << iSide)) != 0)
				{
					psDest->uiOpening = WO_Door;
					psDest->uiSide = (uint8)iSide;
				}
			}
		}
		else if ((psDest->uiPart == BP_Storey) && (psSolid->x == x) && (psSolid->y == y) && (psSolid->iStorey == iLevel / LEVELS_IN_STOREY))
		{
			psDest->uiBlank = (uint8)(psDest->uiBlank | ((psSolid->uiChange == WC_Solid) ? (psSolid->iSides & psDest->uiWalls) : 0));
			psDest->uiFront = (uint8)((psSolid->uiChange == WC_Fan) ? (uint8)WF_Fan : psDest->uiFront);
			for (iSide = 0; (iSide < CS_Max) && (psSolid->uiChange == WC_Door); iSide++)
			{
				if ((psSolid->iSides & (1 << iSide)) != 0)
				{
					psDest->uiOpening = WO_Door;
					psDest->uiSide = (uint8)iSide;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side of a game cell has some of its style's band of windows, or a pair of them, whose frame is as wide as the game cell.
//
//////////////////////////////////////////////////////////////////////////
static bool HasBand(const SBuildingFeatures* psFeatures, int32 iSide)
{
	if ((psFeatures->uiPart != BP_Storey) || (gasBuildingStyles[psFeatures->uiStyle].eWindow != WS_Ribbon) || ((psFeatures->uiWalls & ~psFeatures->uiBlank & (1 << iSide)) == 0) ||
		((psFeatures->uiOpening != WO_Window) && (psFeatures->uiSide == iSide)))
	{
		return false;
	}
	return (psFeatures->uiFront == WF_Dark) || (psFeatures->uiFront == WF_Lit) || (psFeatures->uiFront == WF_Blind) || (psFeatures->uiFront == WF_Pair) || (psFeatures->uiFront == WF_PairLit);
}


//////////////////////////////////////////////////////////////////////////
//
// Those of its sides with a band of windows that doesn't go on to the left, seen from outside.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetBandEnds(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psFeatures)
{
	SBuildingFeatures	sBesideFeatures;
	SInt32Vec2			sBeside;
	uint8				uiEnds;
	int32				iSide;

	uiEnds = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (!HasBand(psFeatures, iSide))
		{
			continue;
		}
		sBeside = GetBeside(x, y, (ECitySide)GetSideAfter(iSide));
		if (!mpcPlan->IsBuilt(sBeside.x, sBeside.y, iLevel / LEVELS_IN_STOREY) || !mpcPlan->IsSameUnit(x, y, sBeside.x, sBeside.y) || !GetWallFeatures(sBeside.x, sBeside.y, iLevel, &sBesideFeatures) ||
			(sBesideFeatures.uiStyle != psFeatures->uiStyle) || !HasBand(&sBesideFeatures, iSide))
		{
			uiEnds |= 1 << iSide;
		}
	}
	return uiEnds;
}


//////////////////////////////////////////////////////////////////////////
//
// As that, and where its bands of windows end.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest)
{
	if (!GetWallFeatures(x, y, iLevel, psDest))
	{
		return false;
	}
	psDest->uiBandEnds = GetBandEnds(x, y, iLevel, psDest);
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
void CBuildingBuilder::MakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey) { ChangeWall(x, y, iStorey, 1 << eSide, WC_Solid); }
void CBuildingBuilder::PutFan(int32 x, int32 y, int32 iStorey) { ChangeWall(x, y, iStorey, 0, WC_Fan); }
void CBuildingBuilder::PutDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey) { ChangeWall(x, y, iStorey, 1 << eSide, WC_Door); }
void CBuildingBuilder::ChangeWall(int32 x, int32 y, int32 iStorey, int32 iSides, EWallChange eChange)
{
	SBuildingFeatures	sFeatures;
	SSolidWall			sSolid;
	int32				i;

	sSolid.x = x;
	sSolid.y = y;
	sSolid.iStorey = iStorey;
	sSolid.iSides = iSides;
	sSolid.uiChange = (uint8)eChange;
	masSolid.Add(&sSolid);
	*mabSolid.Get((size)y * mpcLayout->GetWidth() + x) = true;
	for (i = 0; i < LEVELS_IN_STOREY; i++)
	{
		GetFeatures(x, y, iStorey * LEVELS_IN_STOREY + i, &sFeatures);
		mpcGrid->SetPattern(x, y, mpcGrid->GetStoreyLevel(x, y, iStorey) + i, GetMade(x, y, &sFeatures));
	}
	RemakeBands(x, y, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Those of the game cells beside one whose wall has changed, as they may end there now.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::RemakeBands(int32 x, int32 y, int32 iStorey)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;
	int32				iSide;
	int32				i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (!mpcPlan->IsBuilt(sBeside.x, sBeside.y, iStorey) || !mpcPlan->IsSameUnit(x, y, sBeside.x, sBeside.y))
		{
			continue;
		}
		for (i = 0; i < LEVELS_IN_STOREY; i++)
		{
			if (GetFeatures(sBeside.x, sBeside.y, iStorey * LEVELS_IN_STOREY + i, &sFeatures) && (sFeatures.uiBandEnds != 0))
			{
				mpcGrid->SetPattern(sBeside.x, sBeside.y, mpcGrid->GetStoreyLevel(sBeside.x, sBeside.y, iStorey) + i, GetMade(sBeside.x, sBeside.y, &sFeatures));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A way through on that side of a yard's game cell, to the ground beside it.  If its fence is there that has a gate from now on; what's put along the
// edges of lots later leaves a gap for it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutGate(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SSolidWall			sSolid;

	sSolid.x = x;
	sSolid.y = y;
	sSolid.iStorey = 0;
	sSolid.iSides = 1 << eSide;
	sSolid.uiChange = WC_Gate;
	masSolid.Add(&sSolid);
	*mabSolid.Get((size)y * mpcLayout->GetWidth() + x) = true;
	if (GetFeatures(x, y, 0, &sFeatures) && (sFeatures.uiPart == BP_Yard) && (sFeatures.uiOpening == WO_Door) && (sFeatures.uiSide == eSide))
	{
		mpcGrid->SetPattern(x, y, mpcGrid->GetGroundLevel(x, y), GetMade(x, y, &sFeatures));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::HasOwnGate(int32 x, int32 y, ECitySide eSide)
{
	SSolidWall*	psSolid;
	size		ui;

	if (!mpcLayout->IsInside(x, y) || masSolid.IsEmpty() || !*mabSolid.Get((size)y * mpcLayout->GetWidth() + x))
	{
		return false;
	}
	for (ui = 0; ui < masSolid.NumElements(); ui++)
	{
		psSolid = masSolid.Get(ui);
		if ((psSolid->x == x) && (psSolid->y == y) && (psSolid->uiChange == WC_Gate) && ((psSolid->iSides & (1 << eSide)) != 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's one between a game cell and the one on that side of it, whichever of them it was put on.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::HasGate(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	return HasOwnGate(x, y, eSide) || HasOwnGate(sBeside.x, sBeside.y, GetOppositeSide(eSide));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one's gone through from there or to there, so that nothing's to stand on it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsByGate(int32 x, int32 y)
{
	int32	iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (HasGate(x, y, (ECitySide)iSide))
		{
			return true;
		}
	}
	return false;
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
	return mpcPlan->GetUnit(x, y)->uiLook;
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

	iLevels = mpcPlan->GetLevels(x, y);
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
	if ((iChance < 25) && (((y - psLot->cRect.GetTop()) & 1) != 0) && !mpcPlan->IsNearCore(x, y) && ((gasLotPlans[psLot->eUse].auiIndoor[0] == IT_Desk) || (gasLotPlans[psLot->eUse].auiIndoor[1] == IT_Desk)))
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
// Before every door that's too high to step up to, down to the ground
// outside its lot.  Once the ground is made.  Returns how many doors are
// still cut off, as there wasn't room for them.
//
//////////////////////////////////////////////////////////////////////////
size CBuildingBuilder::PutSteps(void)
{
	static const uint16	auiSteps[] = {PR_StepsTwo, PR_StepsFour, PR_StepsSix, PR_StepsEight};
	static_assert(NUM_ROWS(auiSteps) == DOOR_HIGHEST / DOOR_STEP_HEIGHT, "Steps for each height that a door may have them.");
	SBuildingFeatures	sFeatures;
	CPropPlacer			cPlacer;
	SInt32Vec2			sOutside;
	size				uiCutOff;
	int32				iDrop;
	int32				x;
	int32				y;

	cPlacer.Init(mpcGrid);
	uiCutOff = 0;
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (!GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || !IsDoorOpening(sFeatures.uiOpening) || (mpcPlan->GetBuildingAt(x, y)->eKind == BK_Shanty))
			{
				continue;
			}
			iDrop = mpcPlan->GetDrop(x, y, (ECitySide)sFeatures.uiSide);
			if (Absolute(iDrop) > DOOR_STEP_HEIGHT)
			{
				sOutside = mpcPlan->GetOutside(x, y, (ECitySide)sFeatures.uiSide);
				if ((iDrop < 0) || (iDrop > DOOR_HIGHEST) ||
					!cPlacer.Put(sOutside.x, sOutside.y, mpcGrid->GetGroundHeight(sOutside.x, sOutside.y) + PROP_FOOT, auiSteps[iDrop / DOOR_STEP_HEIGHT - 1], (uint8)GetOppositeSide((ECitySide)sFeatures.uiSide)))
				{
					uiCutOff++;
				}
			}
		}
	}
	cPlacer.Kill();
	return uiCutOff;
}
