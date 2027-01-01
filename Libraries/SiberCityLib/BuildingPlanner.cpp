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
#include "BuildingPlanner.h"
#include "CityChance.h"
#include "LineBuilder.h"
#include "LotPlans.h"


#define LOT_NEAR			3	//Game cells between lots that are neighbours, at most: an alley's width.
#define LOOK_TRIES			(2 * (BUILDING_LOOKS - 1))
#define TOWER_STOREYS		6	//A block higher than this is a tower on its podium, if there's room.
#define STEPPED_STOREYS		14	//One higher than this is stepped in again.
#define TOWER_INSET			2
#define GLASS_LIFT_HIDDEN	4	//Storeys of it that another building may stand before.
#define GLASS_LIFT_STOREYS	16	//One as high as this has a glass lift too, and goes straight up from its podium at the corner where that is.
#define WING_DEPTH			4
#define TERRACE_DEPTH		3
#define POD_SIZE			2
#define SHOP_WIDTH			5
#define GAP_WIDE_LEAST		(BUILDING_NARROWEST + 4)	//Game cells that are left of a lot for its gap to be two wide.
#define GAP_TRIES			4		//Times that all of them are looked at.
#define GAP_STOREYS			4		//The most that a block of flats is higher by, for the floor that its gaps take.
#define GAP_SHORT			3		//How many times worse it is for one to have less floor than there was than more.
#define LIFT_STOREYS		4	//The least that a house has a lift for.
#define THIRD_LIFT_STOREYS	10	//And the least that there's a third for.
#define LONG_CORE_LEAST		11	//Game cells along and across the highest of a unit that there have to be for two stairs,
#define LONG_CORE_ACROSS	8	//or too little's left of each storey.
#define TIER_STEPS			2	//The most rows that the outside of a block's highest tier is stepped back by.
#define KIND_TRIES			6
#define HOUSE_ROW_CHANCE	30	//Of a lot among dense housing being let have them.
#define SHANTY_CHANCE		45	//Of a vacant lot having shacks on it.
#define SHANTY_PITCH		4
#define SHEDS_CHANCE		24	//Of one that has none having a shed or two by themselves.
#define SHEDS_LEAST			4	//Game cells across a lot for one,
#define SHEDS_TWO_LEAST		8	//and for two.
#define UNDER_CHANCE		40	//Of a bay under the motorway having shacks.
#define UNDER_MOST			4	//How many, at most.
#define STOREY_REACHED		0x80
#define STACK_STEPPED		60	//Of 100 stacks, how many are lower down one side,
#define STACK_STEPPED_BACK	40	//and how many at the back.


//What a shack's made of.
static const uint8	gauiShackStyles[] = {BS_ShackSheet, BS_RustedShack};


const SBuildingKind	gasBuildingKinds[BK_Max] =
{
	//							Front.	Deep.	Vacant,	park, car park.	Offices, data hall, hotel, shops, apartments, school, clinic, police, factory, warehouse, power station, yard, stack, prison, canal, railway arch.  None's under the motorway or a slip road.
	{"any",						0,		0,		{0, 0, 0,				0, 0, 0, 0, 0,		0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"a plain block",			0,		0,		{1, 1, 1,				40, 30, 15, 12, 10,	50, 40, 60,	20, 35, 60,	1, 0, 1, 0, 1}},
	{"a row of shops",			10,		8,		{0, 0, 0,				0, 0, 0, 42, 0,		0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"flats round a court",		10,		10,		{0, 0, 0,				0, 0, 10, 0, 24,	50, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"terraces",				8,		10,		{0, 0, 0,				24, 0, 20, 4, 16,	0, 30, 0,	0, 0, 0,	0, 0, 0}},
	{"capsules",				10,		10,		{0, 0, 0,				0, 0, 40, 0, 18,	0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"on stilts",				10,		10,		{0, 0, 0,				22, 0, 0, 0, 15,	0, 30, 0, 	0, 0, 0,	0, 0, 0}},
	{"a corner tower",			12,		10,		{0, 0, 0,				24, 0, 25, 16, 0,	0, 0, 15,	0, 0, 0,	0, 0, 0}},
	{"works",					12,		12,		{0, 0, 0,				0, 0, 0, 0, 0,		0, 0, 0,	62, 30, 0,	0, 0, 0}},
	{"a machine hall",			10,		11,		{0, 0, 0,				0, 70, 0, 0, 0,		0, 0, 0,	18, 35, 60,	0, 0, 0}},
	{"a market hall",			12,		8,		{0, 0, 0,				0, 0, 0, 14, 0,		0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"grown",					10,		10,		{0, 0, 0,				0, 0, 0, 14, 20,	0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"a small one",				10,		10,		{0, 0, 0,				0, 0, 0, 10, 0,		0, 0, 0, 	0, 8, 0,	0, 0, 0}},
	{"a row of houses",			10,		8,		{0, 0, 0,				0, 0, 0, 0, 90,		0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"shacks",					6,		6,		{0, 0, 0,				0, 0, 0, 0, 0,		0, 0, 0,	0, 0, 0,	0, 0, 0}},
	{"a showroom",				10,		10,		{0, 0, 0,				0, 0, 0, 1, 0,		0, 0, 0,	0, 0, 0,	0, 0, 0}},	//Only on a lot that's a dealer's.
	{"a stack",					5,		5,		{0, 0, 0,				0, 0, 0, 0, 0,		0, 0, 0,	0, 0, 0,	0, 1}},
};


//////////////////////////////////////////////////////////////////////////
//
// Moves a side of the rectangle in, if what's left is wide enough.
//
//////////////////////////////////////////////////////////////////////////
static void MoveSideIn(CInt32Rect* pcRect, ECitySide eSide, int32 iCells)
{
	int32	iWide;

	iWide = !IsAlongX(eSide) ? pcRect->GetHeight() : pcRect->GetWidth();
	if (iWide - iCells < BUILDING_NARROWEST)
	{
		return;
	}
	switch (eSide)
	{
	case CS_North:	pcRect->msTopLeft.y += iCells;		break;
	case CS_East:	pcRect->msBottomRight.x -= iCells;	break;
	case CS_South:	pcRect->msBottomRight.y -= iCells;	break;
	default:		pcRect->msTopLeft.x += iCells;		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.  The plan has nothing built on any of its cells yet, and a building for each of the layout's lots.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan)
{
	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	mpsLot = NULL;
	mpsBuilding = NULL;
	miLength = 0;
	miDepth = 0;
	miStoreysMost = 0;
	mbPlanned = false;
	mbStreetBehind = false;
	muiStyle = 0;
	memset(maiGaps, 0, sizeof(maiGaps));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::Kill(void)
{
	mpcPlan = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Then those with a wall that ground beside them would come up against are planned again with less of the lot to build on.  That can
// leave others' walls bare, so they're looked at until there are none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanAll(CGroundMaker* pcGround)
{
	CArrayTemplate<int32>	aiStoreys;
	CArrayTemplate<int32>	aiFloors;	//The cells of all of a lot's storeys, without any gaps.
	CArrayTemplate<uint8>	auiGaps;	//Of each side of each lot.
	size					uiLot;
	int32					iTry;
	int32					iSide;
	bool					bGaps;

	aiStoreys.Init();
	aiFloors.Init();
	auiGaps.Init();
	for (uiLot = 0; uiLot < mpcPlan->NumBuildings(); uiLot++)
	{
		aiStoreys.Add(&mpcLayout->GetLots()->Get(uiLot)->iStoreys);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			*auiGaps.Add() = 0;
		}
		Plan(uiLot);
		*aiFloors.Add() = CountFloor(uiLot);
	}
	mbPlanned = true;
	bGaps = pcGround != NULL;
	for (iTry = 0; bGaps && (iTry < GAP_TRIES); iTry++)
	{
		bGaps = false;
		for (uiLot = 0; uiLot < mpcPlan->NumBuildings(); uiLot++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				maiGaps[iSide] = *auiGaps.Get(uiLot * CS_Max + iSide);
			}
			if ((mpcPlan->GetBuilding(uiLot)->iUnits > 0) && FindGaps(uiLot, pcGround))
			{
				bGaps = true;
				PlanHigher(uiLot, *aiStoreys.Get(uiLot), *aiFloors.Get(uiLot));
				for (iSide = 0; iSide < CS_Max; iSide++)
				{
					*auiGaps.Get(uiLot * CS_Max + iSide) = (uint8)maiGaps[iSide];
				}
			}
		}
	}
	DropWalledIn();
	memset(maiGaps, 0, sizeof(maiGaps));
	auiGaps.Kill();
	aiFloors.Kill();
	aiStoreys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tower has no glass lift where a high building's against one of the sides of it that are seen.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::DropWalledIn(void)
{
	SLotBuilding*	psBuilding;
	SBuildingUnit*	psUnit;
	SInt32Vec2		sBeside;
	size			uiLot;
	int32			iSide;

	for (uiLot = 0; uiLot < mpcPlan->NumBuildings(); uiLot++)
	{
		psBuilding = mpcPlan->GetBuilding(uiLot);
		psUnit = &psBuilding->asUnits[0];
		for (iSide = CS_East; (iSide <= CS_South) && (psBuilding->iUnits > 0) && psUnit->bGlass; iSide++)
		{
			sBeside = GetBeside(psUnit->sGlass.x, psUnit->sGlass.y, (ECitySide)iSide);
			if (mpcLayout->IsInside(sBeside.x, sBeside.y) && (GetCell(sBeside.x, sBeside.y)->uiStoreys > GLASS_LIFT_HIDDEN))
			{
				psUnit->bGlass = false;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Flats that have less room for their gaps have more storeys, as many as have the nearest to the floor that there was, and rather more of it
// than less.  With one more they can be another kind of building, that has several times as much.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanHigher(size uiLot, int32 iStoreys, int32 iFloor)
{
	int32	iMore;
	int32	iBest;
	int32	iOver;
	int32	iOff;
	int32	iLeast;

	PlanAgain(uiLot, iStoreys);
	iOver = CountFloor(uiLot) - iFloor;
	if ((mpcLayout->GetLots()->Get(uiLot)->eUse != LU_Apartments) || (iOver >= 0))
	{
		return;
	}
	iBest = 0;
	iLeast = -iOver * GAP_SHORT;
	for (iMore = 1; (iMore <= GAP_STOREYS) && (iStoreys + iMore <= HIGHEST_STOREYS); iMore++)
	{
		PlanAgain(uiLot, iStoreys + iMore);
		iOver = CountFloor(uiLot) - iFloor;
		iOff = (iOver < 0) ? -iOver * GAP_SHORT : iOver;
		if (iOff < iLeast)
		{
			iLeast = iOff;
			iBest = iMore;
		}
	}
	PlanAgain(uiLot, iStoreys + iBest);
}


//////////////////////////////////////////////////////////////////////////
//
// The cells of each storey that's built on the lot.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlanner::CountFloor(size uiLot)
{
	SLayoutLot*	psLot;
	int32		iFloor;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iFloor = 0;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			iFloor += Greater((int32)GetCell(x, y)->uiStoreys - (int32)GetCell(x, y)->uiLow, 0);
		}
	}
	return iFloor;
}


//////////////////////////////////////////////////////////////////////////
//
// With its storeys as they were before, and nothing on it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanAgain(size uiLot, int32 iStoreys)
{
	SLayoutLot*	psLot;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	psLot->iStoreys = iStoreys;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			memset(GetCell(x, y), 0, sizeof(SBuiltCell));
		}
	}
	Plan(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the gaps that it needs to those it has.  True if there are any more.  There's none before its front, where its door has to be at the
// pavement.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::FindGaps(size uiLot, CGroundMaker* pcGround)
{
	SLayoutLot*	psLot;
	int32		iSide;
	int32		iWide;
	bool		bMore;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	bMore = false;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((iSide != psLot->eFront) && (maiGaps[iSide] == 0) && IsSunk(psLot, (ECitySide)iSide, pcGround))
		{
			iWide = GetGapWide(psLot, (ECitySide)iSide);
			maiGaps[iSide] = iWide;
			bMore = bMore || (iWide > 0);
		}
	}
	return bMore;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a wall on that side of the lot has ground against it that's higher than its own, and no other building.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsSunk(SLayoutLot* psLot, ECitySide eSide, CGroundMaker* pcGround)
{
	SBuiltCell*	psCell;
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	int32		x;
	int32		y;

	sStep = GetSideStep(eSide);
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			sNext.Init(x + sStep.x, y + sStep.y);
			if ((GetCell(x, y)->uiStoreys == 0) || (GetCell(x, y)->uiLow != 0) || !mpcLayout->IsInside(sNext.x, sNext.y) || (mpcLayout->GetLotAt(sNext.x, sNext.y) == psLot))
			{
				continue;
			}
			psCell = GetCell(sNext.x, sNext.y);
			if (((psCell->uiStoreys == 0) || (psCell->uiLow != 0)) && (pcGround->GetHeight(sNext.x, sNext.y) - pcGround->GetHeight(x, y) >= GROUND_DROP))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How wide a gap there's room for on that side, beside those it has: 0 if the lot's too narrow for any.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlanner::GetGapWide(SLayoutLot* psLot, ECitySide eSide)
{
	int32	iLeft;

	iLeft = (IsAlongX(eSide) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight()) - maiGaps[eSide] - maiGaps[GetOppositeSide(eSide)];
	if (iLeft - 2 >= GAP_WIDE_LEAST)
	{
		return 2;
	}
	return (iLeft - 1 >= BUILDING_NARROWEST) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The lots are planned in turn, as a lot's kind is by what its neighbours
// already are.  Its storeys become those of what's built.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::Plan(size uiLot)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sFirst;
	int32		iAside;
	int32		iBack;
	int32		i;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	mpsLot = psLot;
	mpsBuilding = mpcPlan->GetBuilding(uiLot);
	memset(mpsBuilding, 0, sizeof(SLotBuilding));
	mpsBuilding->eOpening = gasLotPlans[mpsLot->eUse].eFront;
	if ((mpsLot->iStoreys == 0) && IsShantyLot())
	{
		mpsLot->eKind = BK_Shanty;
		mpsLot->iStoreys = 1;
	}
	if (mpsLot->iStoreys == 0)
	{
		return;
	}

	mbWholeShanty = IsWholeShanty();
	mcRandom.Init((uint32)(mpsLot->cRect.GetLeft() * 0x10001 + mpsLot->cRect.GetTop() * 769 + 5));
	msLeft = *psLot;
	mpsLot = &msLeft;
	for (i = 0; i < CS_Max; i++)
	{
		MoveSideIn(&msLeft.cRect, (ECitySide)i, maiGaps[i]);
	}
	miLength = GetLotLength(mpsLot);
	miDepth = GetLotDepth(mpsLot);
	mbStreetBehind = !IsSeenSide(mpsLot->eFront);
	miStoreysMost = mbStreetBehind ? LOW_STOREYS_FRONT : LOW_STOREYS;
	muiStyle = gasLotPlans[mpsLot->eUse].auiStyles[GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_BuildingStyle) & 3];

	mpsBuilding->eKind = (mpsLot->eKind != BK_Any) ? mpsLot->eKind : PickKind(uiLot);
	switch (mpsBuilding->eKind)
	{
	case BK_ShopRow:		PlanShopRow();		break;
	case BK_Court:			PlanCourt();		break;
	case BK_Terraces:		PlanTerraces();		break;
	case BK_Capsules:		PlanCapsules();		break;
	case BK_Stilts:			PlanStilts();		break;
	case BK_Corner:			PlanCorner();		break;
	case BK_Works:			PlanWorks();		break;
	case BK_MachineHall:	PlanMachineHall();	break;
	case BK_MarketHall:		PlanMarketHall();	break;
	case BK_Grown:			PlanGrown();		break;
	case BK_Small:			PlanSmall();		break;
	case BK_HouseRow:		PlanHouseRow();		break;
	case BK_Shanty:			PlanShanty();		break;
	case BK_Showroom:		PlanShowroom();		break;
	case BK_Stack:			PlanStack();		break;
	default:				PlanBlock();		break;
	}
	PlaceCores();
	PickLooks(uiLot);

	//Its doors are as far along the whole of the lot.
	sFirst = GetLotPlace(mpsLot, 0, 0);
	GetPlaceInLot(psLot, sFirst.x, sFirst.y, &iAside, &iBack);
	psLot->iStoreys = 0;
	for (i = 0; i < mpsBuilding->iUnits; i++)
	{
		mpsBuilding->asUnits[i].iDoorAlong += iAside;
		psLot->iStoreys = Greater(psLot->iStoreys, mpsBuilding->asUnits[i].iStoreys);
	}
	mpsLot = NULL;
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By its use's weights, again if a lot beside it is the same kind.
//
//////////////////////////////////////////////////////////////////////////
EBuildingKind CBuildingPlanner::PickKind(size uiLot)
{
	EBuildingKind	eKind;
	int32			aiWeights[BK_Max];
	int32			iAll;
	int32			iKind;
	int32			iTry;

	for (iKind = 0; iKind < BK_Max; iKind++)
	{
		aiWeights[iKind] = CanBe((EBuildingKind)iKind) ? gasBuildingKinds[iKind].aiWeights[mpsLot->eUse] : 0;
	}
	iAll = SumWeights(aiWeights, BK_Max);
	eKind = BK_Block;
	for (iTry = 0; (iTry < KIND_TRIES) && (iAll > 0); iTry++)
	{
		eKind = (EBuildingKind)PickWeighted(aiWeights, BK_Max, mcRandom.Next(0, iAll - 1));
		if (!HasNeighbourLike(uiLot, eKind))
		{
			break;
		}
	}
	return eKind;
}


//////////////////////////////////////////////////////////////////////////
//
// A tower is always a block.  A corner building needs a corner of streets,
// and rows of houses are mostly where there's little that's dense.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::CanBe(EBuildingKind eKind)
{
	ECityDistrict	eDistrict;

	if (((mpsLot->iStoreys > LOW_STOREYS) && (eKind != BK_Block)) || (eKind == BK_Showroom))
	{
		return false;
	}
	if ((eKind == BK_Corner) && !IsRoadBeside(true) && !IsRoadBeside(false))
	{
		return false;
	}
	if (eKind == BK_HouseRow)
	{
		eDistrict = mpcLayout->GetDistrictOf(mpsLot);
		if ((eDistrict != CD_LightHousing) && ((eDistrict != CD_DenseHousing) || (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_HouseRow) >= HOUSE_ROW_CHANCE)))
		{
			return false;
		}
	}
	return (miLength >= gasBuildingKinds[eKind].iLengthLeast) && (miDepth >= gasBuildingKinds[eKind].iDepthLeast);
}


//////////////////////////////////////////////////////////////////////////
//
// How many lots there are to look at from the first, for what's near this one: those before it and itself, or all of them if it's being
// planned again.
//
//////////////////////////////////////////////////////////////////////////
size CBuildingPlanner::NumPlanned(size uiLot) { return mbPlanned ? mpcPlan->NumBuildings() : uiLot + 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a lot no further than an alley's width from it is already the
// same kind, with the same walls if it's a block.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::HasNeighbourLike(size uiLot, EBuildingKind eKind)
{
	SLayoutLot*	psOther;
	SInt32Vec2	sPlace;
	size		ui;

	for (ui = 0; ui < NumPlanned(uiLot); ui++)
	{
		psOther = mpcLayout->GetLots()->Get(ui);
		if ((ui != uiLot) && (mpcPlan->GetBuilding(ui)->iUnits > 0) && (mpcPlan->GetBuilding(ui)->eKind == eKind) && IsLotNear(psOther))
		{
			sPlace.Init((psOther->cRect.GetLeft() + psOther->cRect.GetRight()) / 2, (psOther->cRect.GetTop() + psOther->cRect.GetBottom()) / 2);
			if ((eKind != BK_Block) || (GetCell(sPlace.x, sPlace.y)->uiStyle == muiStyle))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A look for each unit that no unit beside it has, nor any building near:
// not even one of the same colour, if there's another.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PickLooks(size uiLot)
{
	int32	iUnit;
	int32	iFirst;
	int32	iTry;
	int32	iLook;
	uint8	uiLook;

	for (iUnit = 0; iUnit < mpsBuilding->iUnits; iUnit++)
	{
		iFirst = GetChance(mpsLot->cRect.GetLeft() * 8 + iUnit, mpsLot->cRect.GetTop(), CH_Looks) * 100 + GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop() * 8 + iUnit, CH_LooksLow);
		uiLook = LOOK_NONE;
		for (iTry = 0; iTry < LOOK_TRIES; iTry++)
		{
			//7 is prime to how many looks there are, so every one of them comes up in as many tries.
			iLook = (iFirst + iTry * 7) % (LOOK_SHEETS * LOOK_TINTS);
			uiLook = MakeLook(iLook / LOOK_TINTS, iLook % LOOK_TINTS);
			if (!IsLookNear(uiLot, iUnit, uiLook, iTry < LOOK_SHEETS * LOOK_TINTS))
			{
				break;
			}
		}
		mpsBuilding->asUnits[iUnit].uiLook = uiLook;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no more than LOT_NEAR between it and the lot being planned.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsLotNear(SLayoutLot* psOther)
{
	return (psOther->cRect.GetLeft() <= mpsLot->cRect.GetRight() + LOT_NEAR) && (psOther->cRect.GetRight() >= mpsLot->cRect.GetLeft() - LOT_NEAR) &&
		(psOther->cRect.GetTop() <= mpsLot->cRect.GetBottom() + LOT_NEAR) && (psOther->cRect.GetBottom() >= mpsLot->cRect.GetTop() - LOT_NEAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a unit of the lot's before this one, or of a lot near it, has the
// same look, or one of the same colour if that's what's asked.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsLookNear(size uiLot, int32 iUnit, uint8 uiLook, bool bColour)
{
	SLotBuilding*	psBuilding;
	uint8			uiOther;
	size			ui;
	int32			i;

	for (ui = 0; ui < NumPlanned(uiLot); ui++)
	{
		psBuilding = mpcPlan->GetBuilding(ui);
		if (IsLotNear(mpcLayout->GetLots()->Get(ui)))
		{
			for (i = 0; i < ((ui == uiLot) ? iUnit : psBuilding->iUnits); i++)
			{
				uiOther = psBuilding->asUnits[i].uiLook;
				if (bColour ? (GetLookTint(uiOther) == GetLookTint(uiLook)) : (uiOther == uiLook))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the lot ends at a street, and not an alley, where its front
// starts or, if bFar, where it ends.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsRoadBeside(bool bFar)
{
	SInt32Vec2	sPlace;

	sPlace = GetLotPlace(mpsLot, bFar ? miLength : -1, 0);
	return mpcLayout->IsInside(sPlace.x, sPlace.y) && (mpcLayout->GetGround(sPlace.x, sPlace.y) == CG_Pavement);
}


//////////////////////////////////////////////////////////////////////////
//
// Any of them but iNot, which may be -1.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingPlanner::PickStyle(const uint8* puiStyles, int32 iStyles, int32 iNot)
{
	int32	i;

	i = mcRandom.Next(0, iStyles - 1);
	return puiStyles[(puiStyles[i] == iNot) ? (i + 1) % iStyles : i];
}


//////////////////////////////////////////////////////////////////////////
//
// What's set after this is of the new unit.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::AddUnit(int32 iDoorAlong)
{
	mpsBuilding->asUnits[mpsBuilding->iUnits].iDoorAlong = iDoorAlong;
	mpsBuilding->iUnits++;
}


//////////////////////////////////////////////////////////////////////////
//
// All of the lot is one unit, with its door in the middle.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::AddWholeUnit(void) { AddUnit(miLength / 2); }


//////////////////////////////////////////////////////////////////////////
//
// The lot's storeys and some more, for a kind that has at least iLeast and at
// most iMost.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlanner::LimitStoreys(int32 iLeast, int32 iMore, int32 iMost) { return Lesser(Greater(mpsLot->iStoreys, iLeast) + iMore, iMost); }


//////////////////////////////////////////////////////////////////////////
//
// How far back from the street works stand, and how many narrow buildings are
// side by side in a row.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingPlanner::GetWorksYard(void) { return (miDepth >= BUILDING_NARROWEST * 2 + 1) ? 3 : 1; }
int32 CBuildingPlanner::GetRowUnits(void) { return Lesser(Greater(miLength / SHOP_WIDTH, 2), BUILDING_UNITS); }


//////////////////////////////////////////////////////////////////////////
//
// Builds on some of the lot, in place of what was there, as part of the
// last unit.  What's outside the lot is left out.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::Set(int32 iAlong, int32 iBack, int32 iWide, int32 iDeep, int32 iLow, int32 iStoreys, uint8 uiStyle)
{
	SInt32Vec2	sPlace;
	int32		iA;
	int32		iB;

	for (iB = Greater(iBack, 0); iB < Lesser(iBack + iDeep, miDepth); iB++)
	{
		for (iA = Greater(iAlong, 0); iA < Lesser(iAlong + iWide, miLength); iA++)
		{
			sPlace = GetLotPlace(mpsLot, iA, iB);
			SetCell(sPlace.x, sPlace.y, iLow, iStoreys, uiStyle, mpsBuilding->iUnits - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of anywhere in the city.
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CBuildingPlanner::GetCell(int32 x, int32 y) { return mpcPlan->GetCell(x, y); }


//////////////////////////////////////////////////////////////////////////
//
// In the middle of the lot, from the ground up: only as large as what a stair
// and a lift need.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::SetCoreBox(int32 iStoreys, uint8 uiStyle)
{
	Set((miLength - UNIT_CORE) / 2, (miDepth - UNIT_CORE) / 2, UNIT_CORE, UNIT_CORE, 0, iStoreys, uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::SetCell(int32 x, int32 y, int32 iLow, int32 iStoreys, uint8 uiStyle, int32 iUnit)
{
	SBuiltCell*	psCell;

	psCell = GetCell(x, y);
	psCell->uiLow = (uint8)iLow;
	psCell->uiStoreys = (uint8)iStoreys;
	psCell->uiStyle = uiStyle;
	psCell->uiUnit = (uint8)iUnit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlaceCores(void)
{
	SBuiltCell*		psCell;
	SBuildingUnit*	psUnit;
	int32			x;
	int32			y;
	int32			i;

	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			psCell = GetCell(x, y);
			if (psCell->uiStoreys > 0)
			{
				psUnit = &mpsBuilding->asUnits[psCell->uiUnit];
				psUnit->iStoreys = Greater(psUnit->iStoreys, (int32)psCell->uiStoreys);
			}
		}
	}
	for (i = 0; i < mpsBuilding->iUnits; i++)
	{
		if (mpsBuilding->asUnits[i].iStoreys > 1)
		{
			PlaceCore(i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the unit is highest, in the middle of that as nearly as can be.
// The flights run the way there's most room, with a floor at both ends,
// and the lifts are beside them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlaceCore(int32 iUnit)
{
	SBuildingUnit*	psUnit;
	CInt32Rect		cHighest;
	SInt32Vec2		sBest;
	SInt32Vec2		sAlong;
	SInt32Vec2		sAcross;
	int32			iLong;
	bool			bAlongX;
	bool			bHigh;		//It may have more than one of each.

	psUnit = &mpsBuilding->asUnits[iUnit];
	if (!FindCore(iUnit, SInt32Vec2(UNIT_CORE, UNIT_CORE), &cHighest, &sBest))
	{
		return;
	}
	psUnit->bCore = true;
	bAlongX = cHighest.GetWidth() >= cHighest.GetHeight();
	bHigh = (psUnit->iStoreys >= LOBBY_STOREYS) && (mpsBuilding->eKind != BK_HouseRow) && (mpsBuilding->eKind != BK_ShopRow) && (mpsBuilding->eKind != BK_Stack) && !IsGoodsUse(mpsLot->eUse);
	iLong = UNIT_CORE;
	if (bHigh && (GetLength(&cHighest, bAlongX) >= LONG_CORE_LEAST) && (GetLength(&cHighest, !bAlongX) >= LONG_CORE_ACROSS) && FindCore(iUnit, bAlongX ? SInt32Vec2(UNIT_CORE_LONG, UNIT_CORE) : SInt32Vec2(UNIT_CORE, UNIT_CORE_LONG), &cHighest, &sBest))
	{
		iLong = UNIT_CORE_LONG;
	}

	sAlong = bAlongX ? SInt32Vec2(1, 0) : SInt32Vec2(0, 1);
	sAcross.Init(sAlong.y, sAlong.x);
	psUnit->iCoreLong = iLong;
	psUnit->eStairSide = bAlongX ? CS_East : CS_South;
	psUnit->iStairs = (iLong == UNIT_CORE_LONG) ? 2 : 1;
	psUnit->sStair.Init(sBest.x + sAlong.x * 2 + sAcross.x, sBest.y + sAlong.y * 2 + sAcross.y);
	psUnit->sSecondStair.Init(psUnit->sStair.x + sAlong.x * 3, psUnit->sStair.y + sAlong.y * 3);

	psUnit->eLiftSide = bAlongX ? CS_South : CS_East;
	psUnit->iLifts = ((psUnit->iStoreys >= LIFT_STOREYS) || ((mpsBuilding->eKind != BK_HouseRow) && (mpsBuilding->eKind != BK_ShopRow))) ? 1 : 0;
	psUnit->iLifts = (mpsBuilding->eKind == BK_Stack) ? 0 : (bHigh ? (((iLong == UNIT_CORE_LONG) && (psUnit->iStoreys >= THIRD_LIFT_STOREYS)) ? 3 : 2) : psUnit->iLifts);
	psUnit->asLifts[0].Init(sBest.x + sAlong.x + sAcross.x * 2, sBest.y + sAlong.y + sAcross.y * 2);
	psUnit->asLifts[1].Init(psUnit->asLifts[0].x + sAlong.x, psUnit->asLifts[0].y + sAlong.y);
	psUnit->asLifts[2].Init(psUnit->asLifts[0].x + sAlong.x * 3, psUnit->asLifts[0].y + sAlong.y * 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The place for a core of a size that's nearest to the middle of where there can be one, which is what's covered by all of those.
// False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::FindCore(int32 iUnit, SInt32Vec2 sSize, CInt32Rect* pcHighest, SInt32Vec2* psBest)
{
	SInt32Vec2	sLow;
	SInt32Vec2	sHigh;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	sLow.Init(mpcLayout->GetWidth(), mpcLayout->GetDepth());
	sHigh.Init(0, 0);
	for (y = mpsLot->cRect.GetTop(); y <= mpsLot->cRect.GetBottom() - sSize.y; y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x <= mpsLot->cRect.GetRight() - sSize.x; x++)
		{
			if (IsCoreClear(x, y, sSize, iUnit))
			{
				sLow.Init(Lesser(sLow.x, x), Lesser(sLow.y, y));
				sHigh.Init(Greater(sHigh.x, x + sSize.x), Greater(sHigh.y, y + sSize.y));
			}
		}
	}

	iBest = INT32_MAX;
	for (y = sLow.y; y <= sHigh.y - sSize.y; y++)
	{
		for (x = sLow.x; x <= sHigh.x - sSize.x; x++)
		{
			iFar = Absolute(x + sSize.x / 2 - (sLow.x + sHigh.x) / 2) + Absolute(y + sSize.y / 2 - (sLow.y + sHigh.y) / 2);
			if ((iFar < iBest) && IsCoreClear(x, y, sSize, iUnit))
			{
				iBest = iFar;
				psBest->Init(x, y);
			}
		}
	}
	if (iBest == INT32_MAX)
	{
		return false;
	}
	pcHighest->Init(sLow.x, sLow.y, sHigh.x, sHigh.y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit goes from the ground to its highest in every cell that a core there has round it.  A long one keeps clear of the
// outside of a block's highest tier too, which may be stepped back once every building's there.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsCoreClear(int32 x, int32 y, SInt32Vec2 sSize, int32 iUnit)
{
	CInt32Rect*	pcTier;
	SBuiltCell*	psCell;
	int32		i;

	if ((mpsBuilding->iTiers > 0) && (sSize.x != sSize.y))
	{
		pcTier = &mpsBuilding->acTiers[mpsBuilding->iTiers - 1];
		if ((x < pcTier->GetLeft() + TIER_STEPS) || (y < pcTier->GetTop() + TIER_STEPS) || (x + sSize.x > pcTier->GetRight() - TIER_STEPS) || (y + sSize.y > pcTier->GetBottom() - TIER_STEPS))
		{
			return false;
		}
	}
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		psCell = GetCell(x + i % sSize.x, y + i / sSize.x);
		if ((psCell->uiUnit != iUnit) || (psCell->uiLow != 0) || (psCell->uiStoreys != mpsBuilding->asUnits[iUnit].iStoreys))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Straight up from what its yards leave of the lot; a high one is a tower
// on a podium, and the highest are stepped in again.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanBlock(void)
{
	const SLotPlan*	psPlan;
	CInt32Rect		cRect;
	int32			iSide;
	int32			iYard;
	int32			iTier;
	int32			iNear;		//As many game cells in at the sides that are seen as at the others, or none.
	int32			x;
	int32			y;

	psPlan = &gasLotPlans[mpsLot->eUse];
	AddWholeUnit();
	cRect = mpsLot->cRect;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iYard = psPlan->iSideYard;
		iYard = (iSide == mpsLot->eFront) ? psPlan->iFrontYard : iYard;
		iYard = (iSide == GetOppositeSide(mpsLot->eFront)) ? psPlan->iBackYard : iYard;
		MoveSideIn(&cRect, (ECitySide)iSide, Greater(iYard - maiGaps[iSide], 0));
	}
	mpsBuilding->acTiers[0] = cRect;
	mpsBuilding->aiStoreys[0] = mpsLot->iStoreys;
	mpsBuilding->iTiers = 1;

	if ((psPlan->iPodium > 0) && (mpsLot->iStoreys > TOWER_STOREYS) && (cRect.GetWidth() >= BUILDING_NARROWEST + 2 * TOWER_INSET) && (cRect.GetHeight() >= BUILDING_NARROWEST + 2 * TOWER_INSET))
	{
		mpsBuilding->aiStoreys[0] = psPlan->iPodium;
		iNear = (mpsLot->iStoreys >= GLASS_LIFT_STOREYS) ? 0 : 1;
		cRect.Shrink(TOWER_INSET * (2 - iNear), TOWER_INSET * (2 - iNear), TOWER_INSET * iNear, TOWER_INSET * iNear);
		mpsBuilding->acTiers[1] = cRect;
		mpsBuilding->aiStoreys[1] = mpsLot->iStoreys;
		mpsBuilding->iTiers = 2;
		if ((mpsLot->iStoreys > STEPPED_STOREYS) && (cRect.GetWidth() >= BUILDING_NARROWEST + 2) && (cRect.GetHeight() >= BUILDING_NARROWEST + 2))
		{
			mpsBuilding->aiStoreys[1] = mpsLot->iStoreys * 2 / 3;
			cRect.Shrink(2 - iNear, 2 - iNear, iNear, iNear);
			mpsBuilding->acTiers[2] = cRect;
			mpsBuilding->aiStoreys[2] = mpsLot->iStoreys;
			mpsBuilding->iTiers = 3;
		}
	}

	for (iTier = 0; iTier < mpsBuilding->iTiers; iTier++)
	{
		for (y = mpsBuilding->acTiers[iTier].GetTop(); y < mpsBuilding->acTiers[iTier].GetBottom(); y++)
		{
			for (x = mpsBuilding->acTiers[iTier].GetLeft(); x < mpsBuilding->acTiers[iTier].GetRight(); x++)
			{
				SetCell(x, y, 0, mpsBuilding->aiStoreys[iTier], muiStyle, 0);
			}
		}
	}
	if ((mpsBuilding->iTiers > 1) && (mpsLot->iStoreys >= GLASS_LIFT_STOREYS))
	{
		PlaceGlassLift();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up the corner of the highest tier that's nearest to whoever looks at the city, which all the others have as well.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlaceGlassLift(void)
{
	SBuildingUnit*	psUnit;
	CInt32Rect*		pcRect;

	psUnit = &mpsBuilding->asUnits[0];
	pcRect = &mpsBuilding->acTiers[mpsBuilding->iTiers - 1];
	psUnit->bGlass = true;
	psUnit->sGlass.Init(pcRect->GetRight() - 1, pcRect->GetBottom() - 1);
	psUnit->eGlassSide = IsLongAlongX(pcRect) ? CS_West : CS_North;
}


//////////////////////////////////////////////////////////////////////////
//
// Narrow shops side by side, no two next to each other as high or with the
// same walls.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanShopRow(void)
{
	static const uint8	auiStyles[] = {BS_RustedSheet, BS_RivetedPanels, BS_PanelBlock, BS_GlazedTile, BS_ConcreteSlab, BS_RibbedConcrete, BS_PatchedSheet, BS_CapsuleShell};
	int32				iUnits;
	int32				iUnit;
	int32				iAlong;
	int32				iWide;
	int32				iStoreys;
	int32				iLast;
	uint8				uiStyle;

	iUnits = GetRowUnits();
	iAlong = 0;
	iLast = 0;
	uiStyle = 0;
	for (iUnit = 0; iUnit < iUnits; iUnit++)
	{
		iWide = (miLength - iAlong) / (iUnits - iUnit);
		if ((iUnit < iUnits - 1) && (iWide > UNIT_CORE) && (mcRandom.Next(0, 1) == 0))
		{
			iWide--;
		}
		iStoreys = Lesser(Greater(mpsLot->iStoreys + mcRandom.Next(-1, 1), 1), miStoreysMost);
		if (iStoreys == iLast)
		{
			iStoreys = (iStoreys > 1) ? iStoreys - 1 : 2;
		}
		iLast = iStoreys;
		uiStyle = PickStyle(auiStyles, sizeof(auiStyles), (iUnit == 0) ? -1 : uiStyle);
		AddUnit(iAlong + iWide / 2);
		Set(iAlong, 0, iWide, Greater(miDepth - mcRandom.Next(0, 3), UNIT_CORE), 0, iStoreys, uiStyle);
		iAlong += iWide;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Narrow houses side by side, some set back a little from the street.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanHouseRow(void)
{
	static const uint8	auiStyles[] = {BS_ConcreteSlab, BS_PanelBlock, BS_RibbedConcrete, BS_RivetedPanels, BS_CapsuleShell, BS_GlazedTile};
	int32				iUnits;
	int32				iUnit;
	int32				iAlong;
	int32				iWide;
	int32				iFront;
	int32				iDeep;
	uint8				uiStyle;

	iUnits = GetRowUnits();
	iAlong = 0;
	uiStyle = 0;
	for (iUnit = 0; iUnit < iUnits; iUnit++)
	{
		iWide = (miLength - iAlong) / (iUnits - iUnit);
		iFront = (miDepth >= 12) ? mcRandom.Next(0, 2) : 0;
		iDeep = Lesser(miDepth - iFront, mcRandom.Next(9, 12));
		uiStyle = PickStyle(auiStyles, sizeof(auiStyles), (iUnit == 0) ? -1 : uiStyle);
		AddUnit(iAlong + iWide / 2);
		Set(iAlong, iFront, iWide, iDeep, 0, Lesser(mcRandom.Next(2, 3), miStoreysMost), uiStyle);
		iAlong += iWide;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether people have put up shacks on a lot that nothing's built on: a shanty, a shed or two by themselves, or a few under the
// motorway.  Its rect is the whole of it, whatever's been left for gaps.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsShantyLot(void)
{
	SInt32Vec2	sCorner;
	int32		iAcross;

	sCorner.Init(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop());
	iAcross = GetShortSide(&mpsLot->cRect);
	if (mpsLot->eUse == LU_Undercroft)
	{
		return (iAcross >= gasLineKinds[LK_Motorway].iWidth - 2 * LINE_LANE_WIDTH) && (GetChance(sCorner.x, sCorner.y, CH_UnderShacks) < UNDER_CHANCE);	//Beside a slip road nobody could get to them.
	}
	if (mpsLot->eUse != LU_Vacant)
	{
		return false;
	}
	return IsWholeShanty() || ((iAcross >= SHEDS_LEAST) && (GetChance(sCorner.x, sCorner.y, CH_LoneShacks) < SHEDS_CHANCE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's large enough for rows of them, and has some.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingPlanner::IsWholeShanty(void) { return (GetShortSide(&mpsLot->cRect) >= gasBuildingKinds[BK_Shanty].iDepthLeast) && (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_Shacks) < SHANTY_CHANCE); }


//////////////////////////////////////////////////////////////////////////
//
// A shed at one end of a lot, and another at its other end if there's room, with the way in between them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanSheds(void)
{
	int32	iAlong;
	int32	iBack;
	int32	iWide;
	uint8	uiStyle;

	iWide = Lesser(mcRandom.Next(2, 3), miLength / 2);
	iAlong = mcRandom.Next(0, miLength / 2 - iWide);
	iBack = mcRandom.Next(1, Greater(miDepth - 3, 1));
	uiStyle = PickStyle(gauiShackStyles, sizeof(gauiShackStyles), -1);
	Set(iAlong, iBack, iWide, 2, 0, 1, uiStyle);
	if ((miLength >= SHEDS_TWO_LEAST) && (mcRandom.Next(0, 1) == 0))
	{
		iBack = mcRandom.Next(1, Greater(miDepth - 3, 1));
		uiStyle = PickStyle(gauiShackStyles, sizeof(gauiShackStyles), uiStyle);
		Set(miLength - 3, iBack, 2, 2, 0, 1, uiStyle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a row down the middle of a bay, between the two rows of piers, so that cars can still be left along its edges.  They're a storey
// high, and the deck is over three.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanUnderMotorway(void)
{
	SInt32Vec2	sPlace;
	int32		iLong;
	int32		iAcross;
	int32		iAlong;
	int32		iWide;
	int32		iShacks;
	int32		i;
	uint8		uiStyle;
	bool		bAlongX;
	bool		bClear;

	bAlongX = IsLongAlongX(&mpsLot->cRect);
	iLong = GetLength(&mpsLot->cRect, bAlongX);
	iAlong = mcRandom.Next(1, 4);
	iShacks = 0;
	uiStyle = 0;
	while ((iShacks < UNDER_MOST) && (iAlong + 3 < iLong))
	{
		iWide = mcRandom.Next(2, 3);
		iAcross = GetBreadth(&mpsLot->cRect, bAlongX) / 2 - 2 + mcRandom.Next(0, 2);
		uiStyle = PickStyle(gauiShackStyles, sizeof(gauiShackStyles), (iShacks == 0) ? -1 : uiStyle);
		bClear = true;
		for (i = 0; i < iWide * 2; i++)
		{
			sPlace = GetCellAlong(&mpsLot->cRect, bAlongX, iAlong + i % iWide, iAcross + i / iWide);
			bClear = bClear && !IsMotorwayPier(mpcLayout, sPlace.x, sPlace.y);
		}
		for (i = 0; bClear && (i < iWide * 2); i++)
		{
			sPlace = GetCellAlong(&mpsLot->cRect, bAlongX, iAlong + i % iWide, iAcross + i / iWide);
			SetCell(sPlace.x, sPlace.y, 0, 1, uiStyle, 0);
		}
		iShacks += bClear ? 1 : 0;
		iAlong += iWide + mcRandom.Next(1, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shacks of one room on waste ground, in rows with a path round each, and one
// from the street to the back.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanShanty(void)
{
	int32				iAlong;
	int32				iBack;
	int32				iWide;
	int32				iDeep;
	uint8				uiStyle;

	AddWholeUnit();
	if (mpsLot->eUse == LU_Undercroft)
	{
		PlanUnderMotorway();
		return;
	}
	if (!mbWholeShanty)
	{
		PlanSheds();
		return;
	}
	for (iBack = 0; iBack + 2 <= miDepth; iBack += SHANTY_PITCH)
	{
		for (iAlong = 0; iAlong + 2 <= miLength; iAlong += iWide + 1)
		{
			iWide = mcRandom.Next(2, 3);
			if (IsLikely(&mcRandom, 85) && ((iAlong > miLength / 2) || (iAlong + iWide <= miLength / 2)))	//That's the way in.
			{
				uiStyle = PickStyle(gauiShackStyles, sizeof(gauiShackStyles), -1);
				iDeep = mcRandom.Next(2, SHANTY_PITCH - 1);
				Set(iAlong, iBack, iWide, iDeep, 0, 1, uiStyle);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A dealer's: glass along the front with offices over it, less of it with a home over it for a scooter shop, or for a cheap one a low shed at the back of its yard, with a second storey in
// the middle that has its sign.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanShowroom(void)
{
	int32	iWide;
	int32	iDeep;

	mpsBuilding->eOpening = WO_Shop;
	AddWholeUnit();
	if (mpsLot->eDealer == DL_Cheap)
	{
		iDeep = Lesser(miDepth - 4, 7);
		Set(miLength / 2 - 4, miDepth - iDeep - 1, 8, iDeep, 0, 1, BS_PatchedSheet);
		Set(miLength / 2 - UNIT_CORE / 2, miDepth - iDeep - 1, UNIT_CORE, iDeep, 0, 2, BS_PatchedSheet);
		return;
	}
	iWide = Lesser(miLength - 2, (mpsLot->eDealer == DL_Scooters) ? 9 : 13);
	iDeep = Lesser(miDepth - 2, (mpsLot->eDealer == DL_Scooters) ? 8 : 11);
	Set((miLength - iWide) / 2, 1, iWide, iDeep, 0, 2, BS_GlazedTile);
}


//////////////////////////////////////////////////////////////////////////
//
// Wings round a court.  The court is on the side it's seen from: with the
// street there it opens to it, and otherwise the wing on the street is in
// front of the court and only one goes back from it, on the far side.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanCourt(void)
{
	static const uint8	auiStyles[] = {BS_PanelBlock, BS_RibbedConcrete, BS_RustedSheet, BS_ConcreteSlab};
	uint8				uiStyle;
	int32				iStoreys;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	iStoreys = LimitStoreys(2, mbStreetBehind ? 0 : mcRandom.Next(0, 1), miStoreysMost);
	AddWholeUnit();
	if (mbStreetBehind)
	{
		Set(0, 0, miLength, WING_DEPTH, 0, Greater(iStoreys - 1, 1), uiStyle);
		Set(0, 0, WING_DEPTH, miDepth, 0, iStoreys, uiStyle);
		return;
	}
	Set(0, 0, WING_DEPTH, miDepth, 0, Greater(iStoreys - 1, 1), uiStyle);
	if (miLength >= 2 * WING_DEPTH + BUILDING_NARROWEST)
	{
		Set(miLength - WING_DEPTH, 0, WING_DEPTH, miDepth, 0, Greater(iStoreys - 2, 1), uiStyle);
	}
	Set(0, miDepth - WING_DEPTH, miLength, WING_DEPTH, 0, iStoreys, uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
// Each storey further back from the street than the one below it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanTerraces(void)
{
	static const uint8	auiStyles[] = {BS_ConcreteSlab, BS_RibbedConcrete, BS_GlazedTile, BS_PanelBlock};
	uint8				uiStyle;
	int32				iStoreys;
	int32				iStep;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	iStoreys = LimitStoreys(3, mcRandom.Next(0, 1), miStoreysMost);
	AddWholeUnit();
	for (iStep = 0; iStep < 3; iStep++)
	{
		Set(0, iStep * TERRACE_DEPTH, miLength, miDepth, 0, iStoreys - 2 + iStep, uiStyle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Pods stacked round a plain tower for the stair, as high as they happen to
// be, and some at the edges with nothing under them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanCapsules(void)
{
	int32	iStoreys;
	int32	iHigh;
	int32	iLow;
	int32	iWide;
	int32	iDeep;
	int32	iAlong;
	int32	iBack;
	bool	bEdge;

	iStoreys = LimitStoreys(3, mbStreetBehind ? 0 : mcRandom.Next(0, 1), miStoreysMost);
	AddWholeUnit();
	for (iBack = 0; iBack < miDepth - 1; iBack += POD_SIZE)
	{
		iDeep = (iBack + POD_SIZE == miDepth - 1) ? POD_SIZE + 1 : POD_SIZE;
		for (iAlong = 0; iAlong < miLength - 1; iAlong += POD_SIZE)
		{
			iWide = (iAlong + POD_SIZE == miLength - 1) ? POD_SIZE + 1 : POD_SIZE;
			bEdge = (iAlong == 0) || (iBack == 0) || (iAlong + iWide >= miLength) || (iBack + iDeep >= miDepth);
			iHigh = Greater(iStoreys - mcRandom.Next(0, 2), 2);
			iLow = (bEdge && IsLikely(&mcRandom, 35)) ? 1 : 0;
			if ((iBack == 0) && (miLength / 2 >= iAlong - 1) && (miLength / 2 <= iAlong + iWide))
			{
				iLow = 0;	//The door is there.
			}
			Set(iAlong, iBack, iWide, iDeep, iLow, iHigh, BS_CapsuleShell);
		}
	}
	SetCoreBox(iStoreys, BS_RibbedConcrete);
	CutLoose(iStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Lowers what can't be got to on some storey from the middle of the lot,
// where the stair will be, to under that storey.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::CutLoose(int32 iStoreys)
{
	CArrayTemplate<SInt32Vec2>	asNext;
	SBuiltCell*					psCell;
	SInt32Vec2					sStep;
	SInt32Vec2					sPlace;
	size						uiNext;
	int32						iStorey;
	int32						iSide;
	int32						x;
	int32						y;

	for (iStorey = 0; iStorey < iStoreys; iStorey++)
	{
		//Those got to have STOREY_REACHED on their unit for now.
		asNext.Init();
		sPlace = GetLotPlace(mpsLot, miLength / 2, miDepth / 2);
		asNext.Add(&sPlace);
		GetCell(sPlace.x, sPlace.y)->uiUnit |= STOREY_REACHED;
		for (uiNext = 0; uiNext < asNext.NumElements(); uiNext++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				sPlace.Init(asNext.Get(uiNext)->x + sStep.x, asNext.Get(uiNext)->y + sStep.y);
				if ((sPlace.x < mpsLot->cRect.GetLeft()) || (sPlace.x >= mpsLot->cRect.GetRight()) || (sPlace.y < mpsLot->cRect.GetTop()) || (sPlace.y >= mpsLot->cRect.GetBottom()))
				{
					continue;
				}
				psCell = GetCell(sPlace.x, sPlace.y);
				if ((iStorey >= psCell->uiLow) && (iStorey < psCell->uiStoreys) && ((psCell->uiUnit & STOREY_REACHED) == 0))
				{
					psCell->uiUnit |= STOREY_REACHED;
					asNext.Add(&sPlace);
				}
			}
		}
		asNext.Kill();

		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				psCell = GetCell(x, y);
				if (((psCell->uiUnit & STOREY_REACHED) == 0) && (iStorey >= psCell->uiLow) && (iStorey < psCell->uiStoreys))
				{
					psCell->uiStoreys = (uint8)((iStorey == psCell->uiLow) ? 0 : iStorey);
					psCell->uiLow = (psCell->uiStoreys == 0) ? (uint8)0 : psCell->uiLow;
				}
				psCell->uiUnit &= ~STOREY_REACHED;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ground storey is open but for the box the door and the stair are in.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanStilts(void)
{
	static const uint8	auiStyles[] = {BS_RivetedPanels, BS_ConcreteSlab, BS_CapsuleShell, BS_RibbedConcrete};
	uint8				uiStyle;
	int32				iStoreys;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	iStoreys = LimitStoreys(2, mcRandom.Next(0, 1), miStoreysMost);
	mpsBuilding->eOpening = WO_Window;
	AddWholeUnit();
	Set(0, 0, miLength, miDepth, 1, iStoreys, uiStyle);
	SetCoreBox(iStoreys, uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
// Higher at the corner of the streets, with the very corner cut out at the
// ground.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanCorner(void)
{
	static const uint8	auiStyles[] = {BS_GlazedTile, BS_ConcreteSlab, BS_RivetedPanels, BS_RibbedConcrete};
	uint8				uiStyle;
	int32				iStoreys;
	bool				bFar;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	bFar = IsRoadBeside(true) && (!IsRoadBeside(false) || (mcRandom.Next(0, 1) == 0));
	iStoreys = LimitStoreys(2, 0, miStoreysMost - 1);
	AddWholeUnit();
	Set(0, 0, miLength, miDepth, 0, iStoreys, uiStyle);
	iStoreys = Lesser(iStoreys + 2, miStoreysMost);
	Set(bFar ? miLength - BUILDING_NARROWEST : 0, 0, BUILDING_NARROWEST, BUILDING_NARROWEST, 0, iStoreys, uiStyle);
	Set(bFar ? miLength - 2 : 0, 0, 2, 2, 1, iStoreys, uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
// A long hall under a saw-toothed roof, with an office at one end of its
// front and sheds against the side it's seen from.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanWorks(void)
{
	int32	iYard;
	int32	iStoreys;

	iYard = GetWorksYard();
	iStoreys = LimitStoreys(1, 0, miStoreysMost - 1);
	mpsBuilding->eOpening = WO_Shutter;
	AddWholeUnit();
	Set(0, iYard, miLength - WING_DEPTH, miDepth - iYard, 0, iStoreys, BS_WorksPanels);
	Set(miLength - WING_DEPTH, iYard + 1, WING_DEPTH, miDepth - iYard - 2 - mcRandom.Next(0, 2), 0, 1, BS_PatchedSheet);
	Set(0, iYard, UNIT_CORE + 1, UNIT_CORE, 0, iStoreys + 1, BS_PanelBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// Low and nearly without windows, and higher down its middle where the
// ducts are.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanMachineHall(void)
{
	static const uint8	auiStyles[] = {BS_ArmouredHall, BS_SheetSteel};
	uint8				uiStyle;
	int32				iYard;
	int32				iStoreys;
	int32				iMiddle;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	iYard = GetWorksYard();
	iStoreys = LimitStoreys(1, 0, 2);
	iMiddle = Greater(miLength / 3, UNIT_CORE);
	mpsBuilding->eOpening = WO_Shutter;
	AddWholeUnit();
	Set(0, iYard, miLength, miDepth - iYard, 0, iStoreys, uiStyle);
	Set((miLength - iMiddle) / 2, iYard + 2, iMiddle, Greater(miDepth - iYard - 4, UNIT_CORE), 0, iStoreys + 1, BS_RivetedPanels);
}


//////////////////////////////////////////////////////////////////////////
//
// A way right through it at the ground, with shops along both sides.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanMarketHall(void)
{
	static const uint8	auiStyles[] = {BS_WorksPanels, BS_RustedSheet, BS_GlazedTile};
	uint8				uiStyle;
	int32				iStoreys;

	uiStyle = PickStyle(auiStyles, sizeof(auiStyles), -1);
	iStoreys = LimitStoreys(2, 0, miStoreysMost);
	mpsBuilding->eOpening = WO_Shop;
	AddWholeUnit();
	Set(0, 0, miLength, miDepth, 0, iStoreys, uiStyle);
	Set(miLength / 2 + 2, 0, 3, miDepth, 1, Greater(iStoreys - 1, 2), uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
// A plain old building that rooms and sheds have been added to, on its
// roof and against its side.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanGrown(void)
{
	static const uint8	auiOld[] = {BS_ConcreteSlab, BS_PanelBlock, BS_RibbedConcrete};
	static const uint8	auiNew[] = {BS_PatchedSheet, BS_RustedSheet, BS_CapsuleShell, BS_RivetedPanels};
	int32				iStoreys;
	int32				iTop;
	int32				iWide;
	int32				iDeep;
	int32				iX;
	int32				iY;
	int32				iPartWide;
	int32				iPartDeep;
	uint8				uiPartStyle;
	int32				i;

	iStoreys = LimitStoreys(2, 0, miStoreysMost - 1);
	iTop = Lesser(iStoreys + 2, miStoreysMost);
	iWide = miLength - 3;
	iDeep = miDepth - 2;
	AddWholeUnit();
	Set(0, 0, iWide, iDeep, 0, iStoreys, PickStyle(auiOld, sizeof(auiOld), -1));
	Set(iWide, 1, 3, 4, 0, 1, PickStyle(auiNew, sizeof(auiNew), -1));
	Set(iWide, 5, 2, iDeep - 7, 0, Greater(iStoreys - 1, 1), PickStyle(auiNew, sizeof(auiNew), BS_PatchedSheet));
	for (i = 0; i < 3; i++)
	{
		//One at a time, as which of a line's calls is made first isn't settled.
		uiPartStyle = PickStyle(auiNew, sizeof(auiNew), -1);
		iPartDeep = mcRandom.Next(2, 3);
		iPartWide = mcRandom.Next(2, 3);
		iY = mcRandom.Next(1, iDeep - 3);
		iX = mcRandom.Next(0, iWide - 3);
		Set(iX, iY, iPartWide, iPartDeep, 0, iStoreys + 1, uiPartStyle);
	}
	Set(mcRandom.Next(1, iWide - UNIT_CORE - 1), iDeep - UNIT_CORE - 1, UNIT_CORE, UNIT_CORE, 0, iTop, BS_PatchedSheet);
}


//////////////////////////////////////////////////////////////////////////
//
// A garage, a bar, a filling station or a pump house on its own in a yard.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanSmall(void)
{
	int32	iWide;
	int32	iAlong;
	int32	iWhich;

	iWide = Lesser(mcRandom.Next(6, 8), miLength - 2);
	iAlong = miLength / 2 - iWide / 2;
	iWhich = mcRandom.Next(0, 3);
	AddWholeUnit();
	switch (iWhich)
	{
	case 0:
		mpsBuilding->eOpening = WO_Shutter;
		Set(iAlong, miDepth - 6, iWide, 5, 0, 1, BS_RivetedPanels);
		Set(iAlong, miDepth - 6, UNIT_CORE, 5, 0, 2, BS_RivetedPanels);
		break;
	case 1:
		mpsBuilding->eOpening = WO_Shop;
		Set(iAlong, 1, iWide, 6, 0, 1, BS_GlazedTile);
		Set(iAlong, 2, UNIT_CORE, 5, 0, 2, BS_PatchedSheet);
		break;
	case 2:
		mpsBuilding->eOpening = WO_Shop;
		Set(iAlong, miDepth - 5, iWide, 4, 0, 1, BS_CapsuleShell);
		Set(1, 1, miLength - 2, Lesser(Greater(miDepth - 7, POST_EVERY), 5), 1, 1, BS_SheetSteel);
		break;
	default:
		mpsBuilding->eOpening = WO_Window;
		Set(iAlong, miDepth / 2 - 3, iWide, 6, 0, 1, BS_ArmouredHall);
		Set(iAlong + 1, miDepth / 2 - 2, UNIT_CORE, UNIT_CORE, 0, 2, BS_ArmouredHall);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of its lot, with a storey or two missing along an edge here and there.
// Its walls are by the storey (CBuildingPlan::GetStyle).
//
//////////////////////////////////////////////////////////////////////////
void CBuildingPlanner::PlanStack(void)
{
	int32	iStoreys;
	int32	iLower;

	iStoreys = Lesser(Greater(mpsLot->iStoreys, 2), LOW_STOREYS);
	AddWholeUnit();
	Set(0, 0, miLength, miDepth, 0, iStoreys, BS_Container);
	iLower = Greater(iStoreys - mcRandom.Next(1, 2), 1);
	if ((miLength > UNIT_CORE + 1) && IsLikely(&mcRandom, STACK_STEPPED))
	{
		Set((mcRandom.Next(0, 1) == 0) ? 0 : miLength - 1, 0, 1, miDepth, 0, iLower, BS_Container);
	}
	iLower = Greater(iStoreys - mcRandom.Next(1, 2), 1);
	if ((miDepth > UNIT_CORE + 1) && IsLikely(&mcRandom, STACK_STEPPED_BACK))
	{
		Set(0, miDepth - 1, miLength, 1, 0, iLower, BS_Container);
	}
}

