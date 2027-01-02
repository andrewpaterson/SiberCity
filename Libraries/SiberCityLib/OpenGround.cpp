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
#include "CityChance.h"
#include "LotPlans.h"
#include "OpenGround.h"


#define SUNKEN_PARKS	60		//How many in a hundred gardens and squares have a court that's lower,
#define SUNKEN_LEAST	13		//game cells either way at least,
#define SUNKEN_FROM		3		//from how far inside the edge,
#define SUNKEN_STEPS	3		//and how many steps down it is,
#define SUNKEN_STEP		2		//in fine cells: what can be walked.
#define AIR_CLEAN			100		//Of a place with nothing foul near it.
#define AIR_WATER			14		//What water near by helps,
#define AIR_PAVED			10		//and what paving all round harms.
#define AIR_LUCK			26		//From the worst to the best.
#define WATER_NEAR			4		//Game cells.
#define BANKS_MOST			3		//Terraces, one above the other.
#define TREE_EVERY			3
#define NEON_LEAST			2		//Signs in a park, and how many more there may be.
#define NEON_MORE			2
#define NEON_APART			5		//Game cells.
#define NEON_TRIES			12
#define SQUARE_HALF			4		//Game cells paved each way from the middle of a square, with its planters on them.
#define GRASS_CELLS			3		//Game cells a side that have the same grass, as a slab of ground has.
#define POND_LEAST			9		//Game cells of a park, the shorter way.
#define GARDEN_LEAST		8
#define PARK_HALF			60		//More than any park has either side of its middle, so that no place in it's less than nothing.  In threes.


//The least a place's air is for a plant to do so well.  Any that has less than the last is dead.
static const int32	gaiHealths[PH_Max - 1] = {84, 66, 46, 26};


//////////////////////////////////////////////////////////////////////////
//
// The buildings are planned, and the ground.  All of these outlive it.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CCityLayers* pcLayers)
{
	SOpenCell	sCell;
	int32		i;

	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcPlan = pcBuildings->GetPlan();
	mpcGround = pcGround;
	mpcLayers = pcLayers;
	masCells.Init();
	mauiPlans.Init();
	sCell.uiHeight = GROUND_NONE;
	sCell.uiYard = YARD_AS_LOT;
	sCell.uiThing = OT_None;
	sCell.uiSide = 0;
	sCell.uiBank = 0;
	for (i = 0; i < pcLayout->GetWidth() * pcLayout->GetDepth(); i++)
	{
		masCells.Add(&sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::Kill(void)
{
	mauiPlans.Kill();
	masCells.Kill();
	mpcLayers = NULL;
	mpcGround = NULL;
	mpcPlan = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// (x, y) is inside the city.
//
//////////////////////////////////////////////////////////////////////////
SOpenCell* COpenGround::GetCell(int32 x, int32 y)
{
	return masCells.Get(mpcLayout->GetCellIndex(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::Plan(void)
{
	SLayoutLot*	psLot;
	size		ui;
	int32		x;
	int32		y;

	if (mpcGround != NULL)
	{
		for (y = 0; y < mpcLayout->GetDepth(); y++)
		{
			for (x = 0; x < mpcLayout->GetWidth(); x++)
			{
				if (CanBank(x, y))
				{
					PlanBank(x, y);
				}
			}
		}
	}
	mauiPlans.AddNum(mpcLayout->GetLots()->NumElements());
	mauiPlans.Zero();
	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if (psLot->eUse == LU_Park)
		{
			PlanPark(ui);
		}
		else if ((psLot->eUse == LU_Vacant) || (gasLotPlans[psLot->eUse].eYard == YK_Grass))
		{
			PlanGarden(ui);
		}
	}
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			PlanGrass(x, y);
		}
	}
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			PlanRoots(x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a lot's ground with nothing built on it or over it.
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::IsOpen(int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = mpcLayout->GetLotAt(x, y);
	return (psLot != NULL) && !IsLineUse(psLot->eUse) && (mpcPlan->GetStoreys(x, y) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::HasWaterNear(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	int32		iX;
	int32		iY;

	for (iY = y - WATER_NEAR; iY <= y + WATER_NEAR; iY += 2)
	{
		for (iX = x - WATER_NEAR; iX <= x + WATER_NEAR; iX += 2)
		{
			psLot = mpcLayout->GetLotAt(iX, iY);
			if ((psLot != NULL) && ((psLot->eUse == LU_Canal) || (GetCell(iX, iY)->uiYard == YK_Water)))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How good a place is for what grows there: 0 to a little over AIR_CLEAN.
// Good land is looked after.
//
//////////////////////////////////////////////////////////////////////////
int32 COpenGround::GetAir(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sCell;
	int32		iAir;

	sCell.Init(x, y);
	psLot = mpcLayout->GetLotAt(x, y);
	iAir = AIR_CLEAN - mpcLayers->Get(CITY_LAYER_POLLUTION, sCell) * 3 / 5;
	iAir += (mpcLayers->Get(CITY_LAYER_LAND_VALUE, sCell) - 110) / 6;
	iAir += HasWaterNear(x, y) ? AIR_WATER : 0;
	iAir -= ((psLot == NULL) || (psLot->eUse == LU_Yard)) ? AIR_PAVED : 0;
	return Greater(iAir, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPlantHealth COpenGround::GetHealthIn(int32 iAir)
{
	int32	i;

	for (i = 0; (i < PH_Dead) && (iAir < gaiHealths[i]); i++)
	{
	}
	return (EPlantHealth)i;
}


//////////////////////////////////////////////////////////////////////////
//
// One plant's, with its own luck.
//
//////////////////////////////////////////////////////////////////////////
EPlantHealth COpenGround::GetHealth(int32 x, int32 y)
{
	return GetHealthWith(x, y, GetChance(x, y, CH_PlantAir));
}


//////////////////////////////////////////////////////////////////////////
//
// With so much luck, 0 to 99.
//
//////////////////////////////////////////////////////////////////////////
EPlantHealth COpenGround::GetHealthWith(int32 x, int32 y, int32 iChance)
{
	return GetHealthIn(GetAir(x, y) + iChance * AIR_LUCK / 100 - AIR_LUCK / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Ground that may go up or down: nobody's way in, and nothing's built
// beside it that it would bury.  A yard is walked through, so there has to
// be level ground beyond a bank there.
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::CanBank(int32 x, int32 y)
{
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SInt32Vec2			sStep;
	uint16				uiLot;
	int32				iSide;

	if (!IsOpen(x, y) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y))
	{
		return false;
	}
	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	psLot = mpcLayout->GetLots()->Get(uiLot);
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if ((psLot->eUse == LU_CarPark) || (sFeatures.uiWalls != 0))
	{
		return false;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (mpcPlan->GetStoreys(x + sStep.x, y + sStep.y) > 0)
		{
			return false;
		}
		if ((psLot->eUse == LU_Yard) && mpcLayout->IsInside(x + sStep.x, y + sStep.y) && (mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot != uiLot) &&
			(!mpcLayout->IsInside(x - 3 * sStep.x, y - 3 * sStep.y) || (mpcLayout->GetCell(x - 3 * sStep.x, y - 3 * sStep.y)->uiLot != uiLot)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the next ground each way, as far off as a bank could reach.  Down to a
// road the lot's own ground is cut away, and up to any that's higher it's
// heaped.  A yard's isn't changed: it only has a bank where that's no more
// than a rise over it.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanBank(int32 x, int32 y)
{
	SLayoutCell*	psNext;
	SLayoutLot*		psNextLot;
	SInt32Vec2		sNext;
	SInt32Vec2		sStep;
	uint16			uiLot;
	int32			iOwn;
	int32			iHeight;
	int32			iNext;
	int32			iFar;
	int32			iSide;

	GetCell(x, y)->uiBank = 1;
	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	if (mpcLayout->GetLots()->Get(uiLot)->eUse == LU_Yard)
	{
		return;
	}
	iOwn = mpcGround->GetLotHeight(uiLot);
	iHeight = iOwn;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		//To the lot's edge that way, if all between could be banks too.
		sStep = GetSideStep((ECitySide)iSide);
		sNext.Init(x + sStep.x, y + sStep.y);
		for (iFar = 1; (iFar < BANKS_MOST) && mpcLayout->IsInside(sNext.x, sNext.y) && (mpcLayout->GetCell(sNext.x, sNext.y)->uiLot == uiLot) && CanBank(sNext.x, sNext.y); iFar++)
		{
			sNext.Init(sNext.x + sStep.x, sNext.y + sStep.y);
		}
		if (!mpcLayout->IsInside(sNext.x, sNext.y) || (mpcPlan->GetStoreys(sNext.x, sNext.y) > 0))
		{
			continue;
		}
		psNext = mpcLayout->GetCell(sNext.x, sNext.y);
		psNextLot = mpcLayout->GetLotAt(sNext.x, sNext.y);
		if ((psNext->uiLot == uiLot) || ((psNext->uiMarks & LAYOUT_WATER) != 0) || ((psNextLot != NULL) && IsLineUse(psNextLot->eUse)))
		{
			continue;
		}
		iNext = mpcGround->GetHeight(sNext.x, sNext.y);
		if (iNext >= iOwn + 2)
		{
			iHeight = Greater(iHeight, iNext - BANK_RISE * iFar);
		}
		else if ((iNext <= iOwn - 2) && (psNext->uiLot == CITY_NONE) && (iHeight <= iOwn))
		{
			iHeight = Lesser(iHeight, iNext + BANK_RISE * (iFar - 1));
		}
	}
	if (iHeight != iOwn)
	{
		GetCell(x, y)->uiHeight = (uint16)iHeight;
		mpcGround->SetCellHeight(x, y, (uint16)iHeight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell's one of those right round a park, where its fence is and nothing else stands.
//
//////////////////////////////////////////////////////////////////////////
bool IsParkEdge(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = pcLayout->GetLotAt(x, y);
	return (psLot != NULL) && (psLot->eUse == LU_Park) && ((x == psLot->cRect.GetLeft()) || (x == psLot->cRect.GetRight() - 1) || (y == psLot->cRect.GetTop()) || (y == psLot->cRect.GetBottom() - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can stand there: it's the lot's own level ground, with
// nothing on it yet.
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::IsFree(int32 x, int32 y)
{
	SOpenCell*	psCell;

	if (!IsOpen(x, y) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y))
	{
		return false;
	}
	psCell = GetCell(x, y);
	return (psCell->uiThing == OT_None) && (psCell->uiHeight == GROUND_NONE) && (psCell->uiYard != YK_Water) && !IsParkEdge(mpcLayout, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// From its north west cell, if there's room on the lot.  A tree isn't on a
// path.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PutTwoByTwo(int32 x, int32 y, EOpenThing eThing)
{
	int32	iX;
	int32	iY;
	int32	i;

	for (i = 0; i < 4; i++)
	{
		iX = x + i % 2;
		iY = y + i / 2;
		if (!IsFree(iX, iY) || (mpcLayout->GetCell(iX, iY)->uiLot != mpcLayout->GetCell(x, y)->uiLot) || ((eThing == OT_Tree) && (GetCell(iX, iY)->uiYard == YK_Path)))
		{
			return;
		}
	}
	for (i = 0; i < 4; i++)
	{
		GetCell(x + i % 2, y + i / 2)->uiThing = (i == 0) ? (uint8)eThing : (uint8)OT_TreePart;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a park's laid out, once they're planned.
//
//////////////////////////////////////////////////////////////////////////
EParkPlan COpenGround::GetParkPlan(size uiLot) { return (EParkPlan)*mauiPlans.Get(uiLot); }


//////////////////////////////////////////////////////////////////////////
//
// The game cell that a park's paths cross at, in the middle of its pond, and how many the water goes on for each way from there.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 COpenGround::GetPondMiddle(size uiLot)
{
	CInt32Rect*	pcRect;

	pcRect = &mpcLayout->GetLots()->Get(uiLot)->cRect;
	return SInt32Vec2(pcRect->GetLeft() + pcRect->GetWidth() / 2, pcRect->GetTop() + pcRect->GetHeight() / 2);
}
SInt32Vec2 COpenGround::GetPondHalf(size uiLot)
{
	CInt32Rect*	pcRect;

	pcRect = &mpcLayout->GetLots()->Get(uiLot)->cRect;
	return SInt32Vec2(Greater(pcRect->GetWidth() / 2 - 3, 2), Greater(pcRect->GetHeight() / 2 - 3, 2));
}


//////////////////////////////////////////////////////////////////////////
//
// A small one has no room for much, and in foul air nobody keeps a garden.
//
//////////////////////////////////////////////////////////////////////////
EParkPlan COpenGround::PickParkPlan(size uiLot)
{
	CInt32Rect*	pcRect;
	int32		iShort;
	int32		iChance;
	int32		iAir;

	pcRect = &mpcLayout->GetLots()->Get(uiLot)->cRect;
	iShort = GetShortSide(pcRect);
	iChance = GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_ParkPlan);
	iAir = GetAir(pcRect->GetLeft() + pcRect->GetWidth() / 2, pcRect->GetTop() + pcRect->GetHeight() / 2);
	if ((iChance < 26) && (iShort >= POND_LEAST))
	{
		return PP_Pond;
	}
	if ((iChance < 52) && (iShort >= GARDEN_LEAST) && (GetHealthIn(iAir) <= PH_Thin))
	{
		return PP_Garden;
	}
	return (iChance < 70) ? PP_Grove : ((iChance < 84) ? PP_Square : PP_Cross);
}


//////////////////////////////////////////////////////////////////////////
//
// The ground first, and what stands beside a path.  Then trees where
// there's room left.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanPark(size uiLot)
{
	static const int32	aiTrees[PP_Max] = {58, 58, 34, 88, 46};
	SLayoutLot*			psLot;
	SOpenCell*			psCell;
	EParkPlan			ePlan;
	int32				iChance;
	int32				x;
	int32				y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	ePlan = PickParkPlan(uiLot);
	*mauiPlans.Get(uiLot) = (uint8)ePlan;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			PlanParkCell(psLot, ePlan, x, y);
		}
	}
	if ((ePlan == PP_Garden) || (ePlan == PP_Square))
	{
		PutTwoByTwo(psLot->cRect.GetLeft() + psLot->cRect.GetWidth() / 2 - 1, psLot->cRect.GetTop() + psLot->cRect.GetHeight() / 2 - 1, OT_Fountain);
	}
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			psCell = GetCell(x, y);
			iChance = GetChance(x, y, CH_ParkTree);
			if (((y - psLot->cRect.GetTop()) % TREE_EVERY == 0) && ((x + GetChance(0, y, CH_ParkTreeRow)) % TREE_EVERY == 0) && (iChance < aiTrees[ePlan]))
			{
				PutTwoByTwo(x, y, OT_Tree);
			}
			else if ((iChance >= 92) && (psCell->uiYard != YK_Path) && IsFree(x, y))
			{
				psCell->uiThing = (iChance >= 98) ? (uint8)OT_Sapling : (uint8)OT_Shrub;
			}
		}
	}
	PlanNeon(uiLot);
	if (((ePlan == PP_Garden) || (ePlan == PP_Square)) && (mpcGround != NULL) && (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_SunkenPark) < SUNKEN_PARKS))
	{
		SinkPark(uiLot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iX and iY are from its middle.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanParkCell(SLayoutLot* psLot, EParkPlan ePlan, int32 x, int32 y)
{
	SOpenCell*	psCell;
	ECitySide	eSide;
	int32		iX;
	int32		iY;
	int32		iWide;
	int32		iDeep;
	int32		iRound;
	int32		iChance;
	bool		bPath;
	bool		bBeside;

	psCell = GetCell(x, y);
	if (psCell->uiHeight != GROUND_NONE)
	{
		return;		//A bank's.
	}
	iX = x - (psLot->cRect.GetLeft() + psLot->cRect.GetWidth() / 2);
	iY = y - (psLot->cRect.GetTop() + psLot->cRect.GetHeight() / 2);
	iChance = GetChance(x, y, CH_ParkCell);
	bPath = (iX == 0) || (iY == 0);
	bBeside = (iX == -1) || (iY == -1);
	eSide = (iY == -1) ? CS_South : CS_East;
	switch (ePlan)
	{
	case PP_Pond:
		//How far from the middle, squared, 100 at the water's edge.
		iWide = GetPondHalf(mpcLayout->GetCell(x, y)->uiLot).x;
		iDeep = GetPondHalf(mpcLayout->GetCell(x, y)->uiLot).y;
		iRound = iX * iX * 100 / (iWide * iWide) + iY * iY * 100 / (iDeep * iDeep);
		if (iRound <= 100)
		{
			psCell->uiYard = YK_Water;
			psCell->uiThing = ((iRound > 45) && (iChance < 30)) ? (uint8)OT_Reeds : ((iChance > 86) ? (uint8)OT_Lilies : (uint8)OT_None);
			return;
		}
		bPath = bPath || (iX * iX * 100 / ((iWide + 1) * (iWide + 1)) + iY * iY * 100 / ((iDeep + 1) * (iDeep + 1)) <= 120);
		bBeside = (iY == -iDeep - 2) || (iX == -iWide - 2);
		eSide = (iY == -iDeep - 2) ? CS_South : CS_East;
		break;

	case PP_Garden:
		//Paths two wide, for the fountain where they meet.
		bPath = bPath || bBeside;
		bBeside = false;
		if (!bPath && ((iX == 1) || (iX == -2) || (iY == 1) || (iY == -2)) && !IsParkEdge(mpcLayout, x, y))
		{
			psCell->uiThing = (((iX + iY) & 3) == 0) ? (uint8)OT_Bench : (uint8)OT_FlowerBed;
			psCell->uiSide = (iX == 1) ? (uint8)CS_West : ((iX == -2) ? (uint8)CS_East : ((iY == 1) ? (uint8)CS_North : (uint8)CS_South));
			return;
		}
		break;

	case PP_Grove:
		//It goes a cell to one side or the other every third, by way of the cell between.
		iRound = GetChance((iX + PARK_HALF) / 3, psLot->cRect.GetLeft(), CH_ParkPath) % 3 - 1;
		iWide = ((iX + PARK_HALF) % 3 == 0) ? (GetChance((iX + PARK_HALF) / 3 - 1, psLot->cRect.GetLeft(), CH_ParkPath) % 3 - 1) : iRound;
		bPath = (iY >= Lesser(iRound, iWide)) && (iY <= Greater(iRound, iWide));
		bBeside = iY == Lesser(iRound, iWide) - 1;
		eSide = CS_South;
		break;

	case PP_Square:
		//Paved in the middle, with 3 rows of 3 planters and benches between them, and a path from each side to it.
		if ((abs(iX) <= SQUARE_HALF) && (abs(iY) <= SQUARE_HALF) && !IsParkEdge(mpcLayout, x, y))
		{
			psCell->uiYard = YK_Path;
			if ((iX % 3 == 0) && (iY % 3 == 0) && !mpcPlan->IsBeforeDoor(x, y))
			{
				psCell->uiThing = OT_StreetTree;
				return;
			}
			bPath = false;
			bBeside = iY % 3 == 0;
			eSide = CS_South;
		}
		break;

	default:
		break;
	}
	if (bPath)
	{
		psCell->uiYard = YK_Path;
	}
	else if (bBeside && (((iX + iY) & 3) == 2) && IsFree(x, y))
	{
		psCell->uiThing = (iChance < 55) ? (uint8)OT_Bench : ((iChance < 88) ? (uint8)OT_Lamp : (uint8)OT_Bin);
		psCell->uiSide = (uint8)eSide;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Signs in neon beside a park's paths, and an arch over the way in if that's narrow enough, all in the one colour.  Each is seen from the path.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanNeon(size uiLot)
{
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SLayoutLot*					psLot;
	SInt32Vec2					sCell;
	int32						iWanted;
	int32						i;
	int32						x;
	int32						y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	asPlaces.Init();
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			if (IsFree(x, y) && (GetCell(x, y)->uiYard != YK_Path) && (GetPathBeside(x, y) != CS_Max))
			{
				sCell.Init(x, y);
				asPlaces.Add(&sCell);
			}
		}
	}
	iWanted = NEON_LEAST + GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_ParkNeon) % (NEON_MORE + 1);
	iWanted -= PlanArch(psLot) ? 1 : 0;
	for (i = 0; (i < NEON_TRIES) && (iWanted > 0) && (asPlaces.NumElements() > 0); i++)
	{
		sCell = *asPlaces.Get((size)GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_ParkNeon + 1 + i) * asPlaces.NumElements() / 100);
		if (!IsThingNear(sCell, OT_NeonSign, NEON_APART))
		{
			GetCell(sCell.x, sCell.y)->uiThing = OT_NeonSign;
			GetCell(sCell.x, sCell.y)->uiSide = IsAlongX(GetPathBeside(sCell.x, sCell.y)) ? (uint8)CS_West : (uint8)CS_North;
			iWanted--;
		}
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Over a path one game cell wide, where it comes into the park.  False if there's no such path.
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::PlanArch(SLayoutLot* psLot)
{
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SInt32Vec2					sCell;
	bool						bAlongX;		//The path, where it comes in.
	bool						bArch;
	int32						x;
	int32						y;

	asPlaces.Init();
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			bAlongX = (x == psLot->cRect.GetLeft()) || (x == psLot->cRect.GetRight() - 1);
			if (IsParkEdge(mpcLayout, x, y) && IsPath(x, y) && (GetCell(x, y)->uiThing == OT_None) && (GetCell(x, y)->uiHeight == GROUND_NONE) &&
				!IsPath(x - (bAlongX ? 0 : 1), y - (bAlongX ? 1 : 0)) && !IsPath(x + (bAlongX ? 0 : 1), y + (bAlongX ? 1 : 0)) && !mpcPlan->IsBeforeDoor(x, y))
			{
				sCell.Init(x, y);
				asPlaces.Add(&sCell);
			}
		}
	}
	bArch = asPlaces.NumElements() > 0;
	if (bArch)
	{
		sCell = *asPlaces.Get((size)GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_ParkNeonKind) * asPlaces.NumElements() / 100);
		bAlongX = (sCell.x == psLot->cRect.GetLeft()) || (sCell.x == psLot->cRect.GetRight() - 1);
		GetCell(sCell.x, sCell.y)->uiThing = OT_NeonArch;
		GetCell(sCell.x, sCell.y)->uiSide = bAlongX ? (uint8)CS_West : (uint8)CS_North;
	}
	asPlaces.Kill();
	return bArch;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::IsPath(int32 x, int32 y) { return IsOpen(x, y) && (GetCell(x, y)->uiYard == YK_Path); }


//////////////////////////////////////////////////////////////////////////
//
// Which side of a game cell a path goes by, or CS_Max if none does.
//
//////////////////////////////////////////////////////////////////////////
ECitySide COpenGround::GetPathBeside(int32 x, int32 y)
{
	SInt32Vec2	sBeside;
	int32		i;

	for (i = 0; i < CS_Max; i++)
	{
		sBeside = GetBeside(x, y, (ECitySide)i);
		if (IsPath(sBeside.x, sBeside.y))
		{
			return (ECitySide)i;
		}
	}
	return CS_Max;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::IsThingNear(SInt32Vec2 sCell, EOpenThing eThing, int32 iFar)
{
	int32	x;
	int32	y;

	for (y = sCell.y - iFar; y <= sCell.y + iFar; y++)
	{
		for (x = sCell.x - iFar; x <= sCell.x + iFar; x++)
		{
			if (IsOpen(x, y) && (GetCell(x, y)->uiThing == eThing))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Down in steps that are walked, a game cell of each, to a court in the middle.  A tree on more than one of them goes.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::SinkPark(size uiLot)
{
	SLayoutLot*	psLot;
	int32		iFrom;
	int32		iOwn;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iOwn = mpcGround->GetLotHeight(uiLot);
	if ((GetShortSide(&psLot->cRect) < SUNKEN_LEAST) || (iOwn - SUNKEN_STEPS * SUNKEN_STEP < GROUND_LOWEST))
	{
		return;
	}
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			iFrom = Lesser(Lesser(x - psLot->cRect.GetLeft(), psLot->cRect.GetRight() - 1 - x), Lesser(y - psLot->cRect.GetTop(), psLot->cRect.GetBottom() - 1 - y));
			iFrom = Lesser(iFrom - SUNKEN_FROM + 1, SUNKEN_STEPS);
			if ((iFrom > 0) && IsOpen(x, y))
			{
				GetCell(x, y)->uiHeight = (uint16)(iOwn - iFrom * SUNKEN_STEP);
				mpcGround->SetCellHeight(x, y, GetCell(x, y)->uiHeight);
				GetCell(x, y)->uiBank = 0;
			}
		}
	}
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom() - 1; y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight() - 1; x++)
		{
			if ((GetCell(x, y)->uiThing == OT_Tree) && ((GetCell(x + 1, y)->uiHeight != GetCell(x, y)->uiHeight) || (GetCell(x, y + 1)->uiHeight != GetCell(x, y)->uiHeight) || (GetCell(x + 1, y + 1)->uiHeight != GetCell(x, y)->uiHeight)))
			{
				GetCell(x, y)->uiThing = OT_None;
				GetCell(x + 1, y)->uiThing = OT_None;
				GetCell(x, y + 1)->uiThing = OT_None;
				GetCell(x + 1, y + 1)->uiThing = OT_None;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tree or two of a home's own, and a few on waste ground.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanGarden(size uiLot)
{
	SLayoutLot*	psLot;
	int32		iTrees;
	int32		iShrubs;
	int32		iChance;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iTrees = (psLot->eUse == LU_Vacant) ? 5 : 22;
	iShrubs = (psLot->eUse == LU_Vacant) ? 8 : 14;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			iChance = GetChance(x, y, CH_Garden);
			if (iChance < iTrees)
			{
				PutTwoByTwo(x, y, OT_Tree);
			}
			else if ((iChance >= 100 - iShrubs) && IsFree(x, y))
			{
				GetCell(x, y)->uiThing = (iChance == 99) ? (uint8)OT_Sapling : (uint8)OT_Shrub;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Grass by the air, a few game cells together the same.  Where it's foulest
// there's only earth.  Some grows on waste ground too.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanGrass(int32 x, int32 y)
{
	static const uint8	auiYards[PH_Max] = {YK_Grass, YK_Grass, YK_PatchyGrass, YK_DryGrass, YK_Earth};
	SOpenCell*			psCell;
	SLayoutLot*			psLot;

	psCell = GetCell(x, y);
	if (!IsOpen(x, y) || (psCell->uiYard != YARD_AS_LOT))
	{
		return;
	}
	psLot = mpcLayout->GetLotAt(x, y);
	if (gasLotPlans[psLot->eUse].eYard == YK_Grass)
	{
		psCell->uiYard = auiYards[GetHealthWith(x, y, GetChance(x / GRASS_CELLS, y / GRASS_CELLS, CH_GrassAir))];
	}
	else if ((psLot->eUse == LU_Vacant) && (GetChance(x / GRASS_CELLS, y / GRASS_CELLS, CH_VacantGrass) < GetAir(x, y) / 2))
	{
		psCell->uiYard = YK_DryGrass;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::IsEarth(int32 x, int32 y)
{
	uint8	uiYard;

	if (!IsOpen(x, y))
	{
		return false;
	}
	uiYard = GetCell(x, y)->uiYard;
	return (uiYard == YK_Earth) || ((uiYard == YARD_AS_LOT) && (gasLotPlans[mpcLayout->GetLotAt(x, y)->eUse].eYard == YK_Earth));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a tree, a sapling or a shrub grows there, or there may be a hedge along its lot's edge.
//
//////////////////////////////////////////////////////////////////////////
bool COpenGround::HasRoots(int32 x, int32 y)
{
	SInt32Vec2	sStep;
	uint8		uiThing;
	uint16		uiLot;
	int32		iSide;

	uiThing = GetCell(x, y)->uiThing;
	if ((uiThing == OT_Tree) || (uiThing == OT_TreePart) || (uiThing == OT_Sapling) || (uiThing == OT_Shrub))
	{
		return true;
	}
	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	if ((uiLot == CITY_NONE) || (GetEdge(uiLot) != OE_Hedge))
	{
		return false;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (mpcLayout->IsInside(x + sStep.x, y + sStep.y) && (mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot != uiLot))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Earth is shown as a broken concrete floor in places, which nothing grows out of: so there's dry grass for as far as a slab of it
// goes, round what has roots.
//
//////////////////////////////////////////////////////////////////////////
void COpenGround::PlanRoots(int32 x, int32 y)
{
	int32	iX;
	int32	iY;

	if (!IsEarth(x, y) || !HasRoots(x, y))
	{
		return;
	}
	for (iY = y / GRASS_CELLS * GRASS_CELLS; iY < Lesser(y / GRASS_CELLS * GRASS_CELLS + GRASS_CELLS, mpcLayout->GetDepth()); iY++)
	{
		for (iX = x / GRASS_CELLS * GRASS_CELLS; iX < Lesser(x / GRASS_CELLS * GRASS_CELLS + GRASS_CELLS, mpcLayout->GetWidth()); iX++)
		{
			if (IsEarth(iX, iY))
			{
				GetCell(iX, iY)->uiYard = YK_DryGrass;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a lot has round it, the same on all of its sides.
//
//////////////////////////////////////////////////////////////////////////
EOpenEdge COpenGround::GetEdge(size uiLot)
{
	SLayoutLot*	psLot;
	int32		iChance;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iChance = GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_OpenEdge);
	switch (psLot->eUse)
	{
	case LU_Park:
		return (iChance < 36) ? OE_Railing : ((iChance < 66) ? OE_Hedge : ((iChance < 82) ? OE_LowWall : OE_None));
	case LU_Apartments:
		return (iChance < 34) ? OE_Hedge : ((iChance < 62) ? OE_LowWall : ((iChance < 72) ? OE_BrokenWall : ((iChance < 86) ? OE_Railing : OE_None)));
	case LU_Vacant:
		return (iChance < 34) ? OE_TornFence : ((iChance < 54) ? OE_BrokenWall : ((iChance < 74) ? OE_RazorFence : OE_None));
	case LU_CarPark:
		return (iChance < 70) ? OE_GuardRail : OE_LowWall;
	default:
		return OE_None;
	}
}

