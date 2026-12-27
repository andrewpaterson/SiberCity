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
#include "GroundFittings.h"


#define FITTING_CHANCES		1800	//Added to what's asked of a place, so that no answer is the same as another's.
#define BANK_HEIGHTS		4		//2, 4, 6 and 8 fine cells.
#define BANK_SHAPES			4		//Along a side, round the outside of a corner, round its inside, and level.
#define BANK_STEPS			7		//Of a hundred straight ones of grass, how many have steps up them,
#define BANK_PATHS			9		//and how many a path that feet have made.
#define LINE_REACH			5		//How many game cells from a line banks are concrete.
#define TREE_KINDS			11
#define TREE_PROPS			4		//One for each of its game cells.


//Each has its healths after it, the best first.
static const uint16	gauiTrees[TREE_KINDS] =
{
	PR_PlaneLush, PR_PlaneLush2, PR_PoplarLush, PR_WillowLush, PR_PineLush, PR_BirchLush, PR_BirchLush2, PR_OakLush, PR_OakLush2, PR_GinkgoLush, PR_CherryLush,
};


//A thing that lies about, and how often: in a hundred places of a kind that could have one, or 0.
struct SLyingThing
{
	uint16	uiProp;
	uint8	uiAlleys;
	uint8	uiPavements;
	uint8	uiYards;
	uint8	uiWaste;	//Vacant ground, and under the railway and the motorway.
	uint8	uiWorks;	//Yards among works.
};


static const SLyingThing	gasLying[] =
{
	//						Alleys	Pavements	Yards	Waste	Works
	{PR_Puddle,				4,		1,			1,		2,		2},
	{PR_LongPuddle,			4,		1,			1,		1,		1},
	{PR_OilyPuddle,			1,		0,			0,		1,		2},
	{PR_BrokenGlass,		3,		1,			1,		3,		1},
	{PR_BrokenPaving,		0,		1,			1,		1,		0},
	{PR_Mud,				0,		0,			1,		4,		0},
	{PR_LitGrating,			2,		1,			0,		0,		1},
	{PR_CyanGrating,		1,		0,			0,		0,		0},
};


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, COpenGround* pcOpen, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcOpen = pcOpen;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
	muiBanks = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::Kill(void)
{
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcOpen = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CGroundFittings::NumBanks(void) const { return muiBanks; }


//////////////////////////////////////////////////////////////////////////
//
// The small ones of the pavements.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetStreetTree(uint16 uiProp, EPlantHealth eHealth)
{
	bool	bTree;

	bTree = (uiProp == PR_StreetPlaneLush) || (uiProp == PR_StreetGinkgoLush) || (uiProp == PR_StreetCherryLush);
	return (uint16)(uiProp + (bTree ? eHealth : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, with nothing else on it.  PR_Max puts nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::Put(int32 x, int32 y, uint16 uiProp, uint8 uiTurn)
{
	return (uiProp != PR_Max) && mcPlacer.PutThing(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsBare(int32 x, int32 y)
{
	SCityProp*	psProp;

	return mpcLayout->IsInside(x, y) && (mpcGrid->GetSlope(x, y) == SLOPE_FLAT) && (mpcGrid->GetProps(x, y, &psProp) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutBanks(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if ((mpcOpen->GetCell(x, y)->uiBank != 0) && PutBank(x, y))
			{
				muiBanks++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much higher the ground is there than here, the most a bank can be, or
// 0 if it's a building or outside.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundFittings::GetRise(int32 x, int32 y, int32 iX, int32 iY)
{
	if (!mpcLayout->IsInside(iX, iY) || (mpcBuildings->GetStoreys(iX, iY) > 0))
	{
		return 0;
	}
	return Lesser(Greater(mpcGrid->GetGroundHeight(iX, iY) - mpcGrid->GetGroundHeight(x, y), 0), BANK_RISE);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the sides that are higher, one or two next to each other, or round
// a corner that is.  Its model is high at its north, and at its north west
// if it's round one, so it's turned from there.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutBank(int32 x, int32 y)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	EBankFace	eFace;
	int32		aiRises[CS_Max];
	int32		iHigh;
	int32		iRise;
	int32		iShape;
	int32		iSide;
	int32		iCorner;
	int32		iChance;
	uint16		uiProp;

	iHigh = 0;
	iSide = 0;
	for (iCorner = 0; iCorner < CS_Max; iCorner++)
	{
		sStep = GetSideStep((ECitySide)iCorner);
		aiRises[iCorner] = GetRise(x, y, x + sStep.x, y + sStep.y);
		if (aiRises[iCorner] >= 2)
		{
			iHigh++;
			iSide = iCorner;
		}
	}
	iShape = 0;
	iRise = aiRises[iSide];
	if (iHigh == 2)
	{
		//The one of the two that's next after the other, going round from north by east.
		iSide = (aiRises[(iSide + 1) & 3] >= 2) ? ((iSide + 1) & 3) : iSide;
		iShape = 2;
		iRise = Lesser(aiRises[iSide], aiRises[(iSide + 3) & 3]);
		iHigh = (iRise >= 2) ? 1 : 2;
	}
	else if (iHigh > 2)
	{
		//A hole, which is filled to the lowest of what's round it.
		for (iCorner = 0; iCorner < CS_Max; iCorner++)
		{
			iRise = (aiRises[iCorner] >= 2) ? Lesser(iRise, aiRises[iCorner]) : iRise;
		}
		iShape = 3;
		iHigh = 1;
	}
	else if (iHigh == 0)
	{
		for (iCorner = 0; (iCorner < CS_Max) && (iHigh == 0); iCorner++)
		{
			sStep = GetSideStep((ECitySide)iCorner);
			sNext = GetSideStep((ECitySide)((iCorner + 3) & 3));
			iRise = GetRise(x, y, x + sStep.x + sNext.x, y + sStep.y + sNext.y);
			if (iRise >= 2)
			{
				iHigh = 1;
				iSide = iCorner;
				iShape = 1;
			}
		}
	}
	if ((iHigh != 1) || !IsBare(x, y))
	{
		return false;
	}

	eFace = GetBankFace(x, y);
	iChance = GetChance(x, y, FITTING_CHANCES);
	iRise = iRise / 2 - 1;
	uiProp = (uint16)(PR_BankGrass2 + (eFace * BANK_SHAPES + iShape) * BANK_HEIGHTS + iRise);
	if ((iShape == 0) && (eFace == BF_Grass) && (iChance < BANK_STEPS + BANK_PATHS))
	{
		uiProp = (uint16)(PR_BankSteps2 + 2 * iRise + ((iChance < BANK_STEPS) ? 0 : 1));
	}
	return Put(x, y, uiProp, (uint8)iSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the canal, the railway or the motorway is no further than the street that's beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsByLine(int32 x, int32 y)
{
	SInt32Vec2	sStep;
	uint16		uiLot;
	int32		iSide;
	int32		iFar;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (iFar = 1; iFar <= LINE_REACH; iFar++)
		{
			if (!mpcLayout->IsInside(x + sStep.x * iFar, y + sStep.y * iFar))
			{
				break;
			}
			uiLot = mpcLayout->GetCell(x + sStep.x * iFar, y + sStep.y * iFar)->uiLot;
			if ((uiLot != CITY_NONE) && IsLineUse(mpcLayout->GetLots()->Get(uiLot)->eUse))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same along a lot: concrete among works, in the middle of the city and beside the canal and the lines, and what grows by its
// air anywhere else.
//
//////////////////////////////////////////////////////////////////////////
EBankFace CGroundFittings::GetBankFace(int32 x, int32 y)
{
	SLayoutLot*		psLot;
	ECityDistrict	eDistrict;
	EPlantHealth	eHealth;

	psLot = mpcLayout->GetLots()->Get(mpcLayout->GetCell(x, y)->uiLot);
	eDistrict = mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict;
	if (IsByLine(x, y))
	{
		return BF_Concrete;
	}
	if ((psLot->eUse != LU_Park) && (psLot->eUse != LU_Vacant) && ((eDistrict == CD_DenseCommerce) || (eDistrict == CD_LightCommerce) || (eDistrict == CD_Industry)))
	{
		return BF_Concrete;
	}
	eHealth = mpcOpen->GetHealthIn(mpcOpen->GetAir(x, y));
	if (psLot->eUse == LU_Vacant)
	{
		return (eHealth <= PH_Well) ? BF_Dry : BF_Rubble;
	}
	return (eHealth <= PH_Thin) ? BF_Grass : ((eHealth == PH_Dying) ? BF_Dry : BF_Rubble);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutThings(void)
{
	int32	x;
	int32	y;

	PutFootBridges();
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			PutOpenThing(x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two or three kinds to a lot, so that a park has its own.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetTree(int32 x, int32 y)
{
	CInt32Rect*	pcRect;
	int32		iKind;

	pcRect = &mpcLayout->GetLots()->Get(mpcLayout->GetCell(x, y)->uiLot)->cRect;
	iKind = GetChance(pcRect->GetLeft(), pcRect->GetTop(), FITTING_CHANCES + 1 + GetChance(x, y, FITTING_CHANCES + 5) % 3) % TREE_KINDS;
	return (uint16)(gauiTrees[iKind] + TREE_PROPS * mpcOpen->GetHealth(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutOpenThing(int32 x, int32 y)
{
	static const uint16	auiShrubs[PH_Max] = {PR_ShrubFlowers, PR_ShrubWell, PR_ShrubThin, PR_ShrubDying, PR_ShrubDying};
	static const uint16	auiSaplings[PH_Max] = {PR_SaplingWell, PR_SaplingWell, PR_SaplingThin, PR_SaplingDead, PR_TreeStump};
	static const uint16	auiStreet[] = {PR_StreetPlaneLush, PR_StreetGinkgoLush, PR_StreetCherryLush};
	SOpenCell*			psCell;
	CInt32Rect*			pcRect;
	EPlantHealth		eHealth;
	int32				iPick;

	psCell = mpcOpen->GetCell(x, y);
	if ((psCell->uiThing == OT_None) || (psCell->uiThing == OT_TreePart))
	{
		return;
	}
	pcRect = &mpcLayout->GetLots()->Get(mpcLayout->GetCell(x, y)->uiLot)->cRect;
	iPick = GetChance(pcRect->GetLeft(), pcRect->GetTop(), FITTING_CHANCES + 10);
	eHealth = mpcOpen->GetHealth(x, y);
	switch (psCell->uiThing)
	{
	case OT_Tree:		Put(x, y, GetTree(x, y), CS_North);													break;
	case OT_StreetTree:	Put(x, y, GetStreetTree(auiStreet[iPick % 3], eHealth), CS_North);					break;
	case OT_Shrub:		Put(x, y, auiShrubs[eHealth], CS_North);											break;
	case OT_Sapling:	Put(x, y, auiSaplings[eHealth], CS_North);											break;
	case OT_FlowerBed:	Put(x, y, (eHealth <= PH_Thin) ? (uint16)(PR_FlowerBedPink + iPick % 3) : (uint16)PR_DeadFlowerBed, (uint8)(psCell->uiSide & 1));	break;
	case OT_Fountain:	Put(x, y, (eHealth <= PH_Well) ? PR_Fountain : PR_DryFountain, CS_North);			break;
	case OT_Lamp:		Put(x, y, (eHealth <= PH_Dying) ? PR_ParkLamp : PR_DeadParkLamp, CS_North);			break;
	case OT_Bin:		Put(x, y, PR_ParkBin, CS_North);													break;
	case OT_Bench:		Put(x, y, PR_ParkBench, psCell->uiSide);											break;
	case OT_Reeds:		Put(x, y, PR_Reeds, CS_North);														break;
	case OT_Lilies:		Put(x, y, PR_LilyPads, CS_North);													break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutEdges(void)
{
	int32	iSide;
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && mpcOpen->IsOpen(x, y); iSide++)
			{
				PutEdge(x, y, (ECitySide)iSide);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One over a park's pond, where that's a cell across.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutFootBridges(void)
{
	SLayoutLot*		psLot;
	size			ui;
	int32			x;
	int32			y;
	bool			bPut;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		bPut = (psLot->eUse != LU_Park) || (mpcOpen->GetParkPlan(ui) != PP_Pond);
		for (y = psLot->cRect.GetTop(); (y < psLot->cRect.GetBottom()) && !bPut; y++)
		{
			for (x = psLot->cRect.GetLeft(); (x < psLot->cRect.GetRight()) && !bPut; x++)
			{
				bPut = PutFootBridge(x, y, true) || PutFootBridge(x, y, false);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a bank there over the next cell to the other.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutFootBridge(int32 x, int32 y, bool bAlongX)
{
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	int32		i;

	for (i = 0; i < 3; i++)
	{
		sCell.Init(x + (bAlongX ? i : 0), y + (bAlongX ? 0 : i));
		if (!mpcOpen->IsOpen(sCell.x, sCell.y) || (mpcGrid->GetSlope(sCell.x, sCell.y) != SLOPE_FLAT) || ((i != 1) && (mpcGrid->GetProps(sCell.x, sCell.y, &psProp) != 0)) ||
			((mpcOpen->GetCell(sCell.x, sCell.y)->uiYard == YK_Water) != (i == 1)) || (mpcGrid->GetGroundHeight(sCell.x, sCell.y) != mpcGrid->GetGroundHeight(x, y)))
		{
			return false;
		}
	}
	return Put(x, y, PR_FootBridge, bAlongX ? (uint8)CS_North : (uint8)CS_West);
}


//////////////////////////////////////////////////////////////////////////
//
// Along a lot's own edge, but for where a path or a way in goes through it.
// At the top of a drop there's a rail even in a yard.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutEdge(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProp;
	SLayoutLot*			psLot;
	SInt32Vec2			sStep;
	EOpenEdge			eEdge;
	uint16				uiLot;
	uint16				uiNext;
	bool				bDrop;

	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	psLot = mpcLayout->GetLots()->Get(uiLot);
	sStep = GetSideStep(eSide);
	if (!mpcLayout->IsInside(x + sStep.x, y + sStep.y) || (mpcBuildings->GetStoreys(x + sStep.x, y + sStep.y) > 0) || (mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot == uiLot))
	{
		return;
	}
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if (((sFeatures.uiWalls & (1 << eSide)) != 0) || mpcBuildings->IsWay(x, y) || mpcBuildings->IsBeforeDoor(x, y) || (mpcGrid->GetProps(x, y, &psProp) != 0))
	{
		return;
	}

	//Beside a road that a car park's cars come in by there's nothing.
	uiNext = mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot;
	bDrop = mpcGrid->GetGroundHeight(x, y) - mpcGrid->GetGroundHeight(x + sStep.x, y + sStep.y) >= 3;
	eEdge = mpcOpen->GetEdge(uiLot);
	if (bDrop && ((eEdge == OE_None) || (eEdge == OE_BrokenWall)))
	{
		eEdge = ((psLot->eUse == LU_Yard) && ((GetChance(uiLot, 0, FITTING_CHANCES + 11) & 1) != 0)) ? OE_LowWall : OE_Railing;
	}
	else if (!bDrop && ((eEdge == OE_None) || (sFeatures.uiYard == YK_Path) || ((psLot->eUse == LU_CarPark) && (eSide == psLot->eFront)) || ((uiNext != CITY_NONE) && (uiNext < uiLot) && (mpcOpen->GetEdge(uiNext) != OE_None))))
	{
		return;
	}
	Put(x, y, GetEdgeProp(eEdge, x, y), (uint8)eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// PR_Max for a gap.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetEdgeProp(EOpenEdge eEdge, int32 x, int32 y)
{
	static const uint16	auiHedges[PH_Max] = {PR_HedgeWell, PR_HedgeWell, PR_HedgeThin, PR_HedgeDying, PR_HedgeDying};
	int32				iChance;

	iChance = GetChance(x, y, FITTING_CHANCES + 12);
	switch (eEdge)
	{
	case OE_Hedge:		return auiHedges[mpcOpen->GetHealth(x, y)];
	case OE_Railing:	return PR_ParkRailing;
	case OE_LowWall:	return (iChance < 90) ? PR_LowWall : PR_BrokenWall;
	case OE_GuardRail:	return PR_GuardRail;
	case OE_RazorFence:	return (iChance < 80) ? PR_RazorFence : ((iChance < 94) ? PR_TornFence : PR_Max);
	case OE_TornFence:	return (iChance < 40) ? PR_TornFence : ((iChance < 70) ? PR_RazorFence : PR_Max);
	case OE_BrokenWall:	return (iChance < 44) ? PR_BrokenWall : ((iChance < 72) ? PR_LowWall : PR_Max);
	default:			return PR_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutLying(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (IsBare(x, y) && (mpcBuildings->GetStoreys(x, y) == 0))
			{
				PutLyingThing(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rails that nothing runs on across some of the works' yards, and a ditch
// across some waste ground.  Both go on from edge to edge, but for where
// something's on them.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutLine(int32 x, int32 y, SLayoutLot* psLot)
{
	ECityDistrict	eDistrict;
	uint16			uiProp;
	bool			bAlongX;
	int32			iChance;
	int32			iAcross;
	int32			iWide;

	iChance = GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), FITTING_CHANCES + 21);
	eDistrict = mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict;
	uiProp = PR_Max;
	if ((psLot->eUse == LU_Yard) && ((eDistrict == CD_Industry) || (eDistrict == CD_LightIndustry)) && (iChance < 45))
	{
		uiProp = PR_DeadRails;
	}
	else if ((psLot->eUse == LU_Vacant) && (iChance < 30))
	{
		uiProp = PR_Ditch;
	}
	if (uiProp == PR_Max)
	{
		return false;
	}
	bAlongX = psLot->cRect.GetWidth() >= psLot->cRect.GetHeight();
	iAcross = bAlongX ? (y - psLot->cRect.GetTop()) : (x - psLot->cRect.GetLeft());
	iWide = bAlongX ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	return (iAcross == iWide / 2) && !mpcBuildings->IsBeforeDoor(x, y) && Put(x, y, uiProp, bAlongX ? CS_North : CS_East);
}


//////////////////////////////////////////////////////////////////////////
//
// By what sort of ground it is.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutLyingThing(int32 x, int32 y)
{
	const SLyingThing*	psThing;
	SLayoutCell*		psCell;
	SLayoutLot*			psLot;
	ECityDistrict		eDistrict;
	int32				iChance;
	size				ui;

	psCell = mpcLayout->GetCell(x, y);
	psLot = (psCell->uiLot != CITY_NONE) ? mpcLayout->GetLots()->Get(psCell->uiLot) : NULL;
	if ((psLot == NULL) ? ((psCell->uiMarks & LAYOUT_WATER) != 0) : (mpcOpen->IsOpen(x, y) && (mpcOpen->GetCell(x, y)->uiYard == YK_Water)))
	{
		return;
	}
	if ((psLot != NULL) && PutLine(x, y, psLot))
	{
		return;
	}
	iChance = GetChance(x, y, FITTING_CHANCES + 20);
	for (ui = 0; ui < sizeof(gasLying) / sizeof(gasLying[0]); ui++)
	{
		psThing = &gasLying[ui];
		if (psLot == NULL)
		{
			iChance -= (psCell->uiGround == CG_Alley) ? psThing->uiAlleys : ((psCell->uiGround == CG_Pavement) ? psThing->uiPavements : 0);
		}
		else if ((psLot->eUse == LU_Vacant) || (psLot->eUse == LU_Undercroft))
		{
			iChance -= psThing->uiWaste;
		}
		else if ((psLot->eUse == LU_Yard) || (psLot->eUse == LU_CarPark))
		{
			eDistrict = mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict;
			iChance -= ((eDistrict == CD_Industry) || (eDistrict == CD_LightIndustry)) ? psThing->uiWorks : psThing->uiYards;
		}
		if (iChance < 0)
		{
			Put(x, y, psThing->uiProp, (uint8)(GetChance(x, y, FITTING_CHANCES + 22) & 3));
			return;
		}
	}
}

