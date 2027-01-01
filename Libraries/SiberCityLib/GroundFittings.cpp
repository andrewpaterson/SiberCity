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
#include "TableRows.h"
#include "GroundFittings.h"
#include "FineKind.h"
#include "FireEscapes.h"
#include "FootPaths.h"
#include "IndoorWays.h"
#include "NeonDesigns.h"
#include "OutdoorSpots.h"


#define BRIDGE_SAVES	4		//Game cells that one over a pond has to spare whoever goes over it and not round.
#define BRIDGE_SIDE		10		//Parts that a game cell is when it's crossed from side to side,
#define BRIDGE_CORNER	14		//and from corner to corner.

#define BANK_LOWEST			2		//Fine cells.  Ground that's only one higher has none.
#define BANK_HEIGHTS		(BANK_RISE - BANK_LOWEST + 1)
#define BANK_SHAPES			4		//Along a side, round the outside of a corner, round its inside, and level.
#define BANK_STEPS			7		//Of a hundred straight ones that are grass or would be, how many have steps up them if they're seen from in front,
#define BANK_PATHS			9		//and how many a path that feet have made.
#define BANK_WAYS			3		//Up each height of one: steps on grass, steps on concrete and a path.
#define LINE_REACH			5		//How many game cells from a line banks are concrete.
#define TREE_KINDS			11
#define DEALER_PRICES		3		//Game cells from one price to the next in a car dealer's yard.
#define YARD_ACROSS			224		//Fine cells each way that a way out of a yard is looked for in, as many as CFireEscapes looks in.
#define YARD_KNOWN			0x80	//In mauiBarriers, with a bit for each ECitySide that has one: they've been found,
#define YARD_REACHED		0x40	//and the way out that's being looked for has come to the game cell.
#define GATE_IN				2		//Fine cells from a game cell's edge that the ground's height is taken at for a gate, clear of what's along the edge.


//Each kind's first picture, at its best.  Those that there are two of are as likely again.
static const uint16	gauiTrees[TREE_KINDS] =
{
	PR_PlaneLush, PR_PlaneLush, PR_PoplarLush, PR_WillowLush, PR_PineLush, PR_BirchLush, PR_BirchLush, PR_OakLush, PR_OakLush, PR_GinkgoLush, PR_CherryLush,
};


//The best of each one's healths, which go on from it.
#define PARK_NEONS			3		//Kinds of sign beside a park's paths.
#define STALL_NEONS			60		//In how many of 100 stalls that sell food there's one on the roof.


static const uint16	gauiShrubs[] = {PR_PlumbagoShrubLush, PR_NumNumShrubLush, PR_BarberryShrubLush, PR_HibiscusShrubLush};
static const uint16	gauiHedges[] = {PR_BoxHedgeLush, PR_BarberryHedgeLush, PR_PrivetHedgeLush, PR_PlumbagoHedgeLush, PR_NumNumHedgeLush, PR_HibiscusHedgeLush};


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
void CGroundFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, COpenGround* pcOpen, CCityGrid* pcGrid, CCityTrees* pcTrees)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcPlan = pcBuildings->GetPlan();
	mpcOpen = pcOpen;
	mpcGrid = pcGrid;
	mpcTrees = pcTrees;
	masBanks.Init();
	mauiBarriers.Init();
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::Kill(void)
{
	mcPlacer.Kill();
	mauiBarriers.Kill();
	masBanks.Kill();
	mpcTrees = NULL;
	mpcGrid = NULL;
	mpcOpen = NULL;
	mpcPlan = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The small ones of the pavements, and the shrub in a planter.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetStreetTree(uint16 uiProp, EPlantHealth eHealth)
{
	return (uint16)(uiProp + ((IsStreetTree(uiProp) || (uiProp == PR_BoxShrubLush)) ? eHealth : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, with nothing else on it.  PR_Max puts nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::Put(int32 x, int32 y, uint16 uiProp, uint8 uiTurn)
{
	return (uiProp != PR_Max) && mcPlacer.PutOnGround(x, y, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsBare(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) && (mpcGrid->GetSlope(x, y) == SLOPE_FLAT) && !mpcGrid->HasProps(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// All of them are worked out before any's put, as what one's made of depends on those next to it.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutBanks(void)
{
	SGroundBank	sBank;
	int32		x;
	int32		y;

	masBanks.ReInit();
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			sBank.bBank = (mpcOpen->GetCell(x, y)->uiBank != 0) && FindBank(x, y, &sBank);
			sBank.bPaved = false;
			masBanks.Add(&sBank);
		}
	}
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (GetBank(x, y)->bBank && !GetBank(x, y)->bPaved && GetBank(x, y)->bHardTop && IsHardGround(mpcGrid->GetGroundKind(x, y)))
			{
				PaveBanks(SInt32Vec2(x, y));
			}
		}
	}
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (GetBank(x, y)->bBank)
			{
				PutBank(x, y);
			}
		}
	}
	masBanks.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SGroundBank* CGroundFittings::GetBank(int32 x, int32 y) { return masBanks.Get(mpcLayout->GetCellIndex(x, y)); }


//////////////////////////////////////////////////////////////////////////
//
// One that goes from hard ground up to hard ground is concrete, and so are those next to it along the same lot's hard ground.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PaveBanks(SInt32Vec2 sFrom)
{
	CArrayTemplate<SInt32Vec2>	asCells;
	SInt32Vec2					sCell;
	SInt32Vec2					sNext;
	uint16						uiLot;
	size						ui;
	int32						iSide;

	asCells.Init();
	asCells.Add(&sFrom);
	uiLot = mpcLayout->GetCell(sFrom.x, sFrom.y)->uiLot;
	GetBank(sFrom.x, sFrom.y)->bPaved = true;
	for (ui = 0; ui < asCells.NumElements(); ui++)
	{
		sCell = *asCells.Get(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sNext = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
			if (mpcLayout->IsInside(sNext.x, sNext.y) && (mpcLayout->GetCell(sNext.x, sNext.y)->uiLot == uiLot) && GetBank(sNext.x, sNext.y)->bBank && !GetBank(sNext.x, sNext.y)->bPaved && IsHardGround(mpcGrid->GetGroundKind(sNext.x, sNext.y)))
			{
				GetBank(sNext.x, sNext.y)->bPaved = true;
				asCells.Add(&sNext);
			}
		}
	}
	asCells.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How much higher the ground is there than here, the most a bank can be, or
// 0 if it's a building or outside.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundFittings::GetRise(int32 x, int32 y, int32 iX, int32 iY)
{
	if (!mpcLayout->IsInside(iX, iY) || (mpcPlan->GetStoreys(iX, iY) > 0))
	{
		return 0;
	}
	return Lesser(Greater(mpcGrid->GetGroundHeight(iX, iY) - mpcGrid->GetGroundHeight(x, y), 0), BANK_RISE);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the sides that are higher, one or two next to each other, or round
// a corner that is.  Its model is high at its north, and at its north west
// if it's round one, so it's turned from there.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::FindBank(int32 x, int32 y, SGroundBank* psDest)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	int32		aiRises[CS_Max];
	int32		iHigh;
	int32		iRise;
	int32		iShape;
	int32		iSide;
	int32		i;
	bool		bBank;

	iHigh = 0;
	iSide = 0;
	psDest->bHardTop = true;
	for (i = 0; i < CS_Max; i++)
	{
		sStep = GetSideStep((ECitySide)i);
		aiRises[i] = GetRise(x, y, x + sStep.x, y + sStep.y);
		if (aiRises[i] >= BANK_LOWEST)
		{
			iHigh++;
			iSide = i;
			psDest->bHardTop = psDest->bHardTop && IsHardGround(mpcGrid->GetGroundKind(x + sStep.x, y + sStep.y));
		}
	}
	bBank = iHigh == 1;
	iShape = 0;
	iRise = aiRises[iSide];
	if (iHigh == 2)
	{
		//The one of the two that's next after the other, going round from north by east.
		iSide = (aiRises[GetSideAfter(iSide)] >= BANK_LOWEST) ? GetSideAfter(iSide) : iSide;
		iShape = 2;
		iRise = Lesser(aiRises[iSide], aiRises[GetSideBefore(iSide)]);
		bBank = iRise >= BANK_LOWEST;
	}
	else if (iHigh > 2)
	{
		//A hole, which is filled to the lowest of what's round it.
		for (i = 0; i < CS_Max; i++)
		{
			iRise = (aiRises[i] >= BANK_LOWEST) ? Lesser(iRise, aiRises[i]) : iRise;
		}
		iShape = 3;
		bBank = true;
	}
	else if (iHigh == 0)
	{
		for (i = 0; (i < CS_Max) && !bBank; i++)
		{
			sStep = GetSideStep((ECitySide)i);
			sNext = GetSideStep(GetSideBefore(i));
			iRise = GetRise(x, y, x + sStep.x + sNext.x, y + sStep.y + sNext.y);
			if (iRise >= BANK_LOWEST)
			{
				bBank = true;
				iSide = i;
				iShape = 1;
				psDest->bHardTop = IsHardGround(mpcGrid->GetGroundKind(x + sStep.x + sNext.x, y + sStep.y + sNext.y));
			}
		}
	}
	psDest->uiSide = (uint8)iSide;
	psDest->uiShape = (uint8)iShape;
	psDest->uiRise = (uint8)iRise;
	return bBank && IsBare(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a yard's fence is along that side of a game cell, from either side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasFence(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;

	sBeside = GetBeside(x, y, eSide);
	return (mpcBuildings->GetFeatures(x, y, 0, &sFeatures) && ((sFeatures.uiWalls & (1 << eSide)) != 0)) || (mpcBuildings->GetFeatures(sBeside.x, sBeside.y, 0, &sFeatures) && ((sFeatures.uiWalls & (1 << GetOppositeSide(eSide))) != 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutBank(int32 x, int32 y)
{
	SGroundBank*	psBank;
	EBankFace		eGrown;
	EBankFace		eFace;
	int32			iRise;
	int32			iChance;
	uint16			uiProp;

	psBank = GetBank(x, y);
	eGrown = GetBankFace(x, y);
	eFace = psBank->bPaved ? BF_Concrete : eGrown;
	iChance = GetChance(x, y, CH_BankThing);
	iRise = psBank->uiRise - BANK_LOWEST;
	uiProp = (uint16)(PR_BankGrass2 + (eFace * BANK_SHAPES + psBank->uiShape) * BANK_HEIGHTS + iRise);
	if (HasFence(x, y, (ECitySide)psBank->uiSide))
	{
		//Nobody goes up to one.
	}
	else if ((psBank->uiShape == 0) && (eGrown == BF_Grass) && (iChance < BANK_STEPS) && !IsSeenSide(psBank->uiSide))
	{
		uiProp = (uint16)(((eFace == BF_Grass) ? PR_BankSteps2 : PR_BankStepsConcrete2) + iRise * BANK_WAYS);
	}
	else if ((psBank->uiShape == 0) && (eFace == BF_Grass) && (iChance >= BANK_STEPS) && (iChance < BANK_STEPS + BANK_PATHS))
	{
		uiProp = (uint16)(PR_BankPath2 + iRise * BANK_WAYS);
	}
	Put(x, y, uiProp, psBank->uiSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the canal, the railway or the motorway is no further than the street that's beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsByLine(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	int32		iSide;
	int32		iFar;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (iFar = 1; iFar <= LINE_REACH; iFar++)
		{
			psLot = mpcLayout->GetLotAt(x + sStep.x * iFar, y + sStep.y * iFar);
			if ((psLot != NULL) && IsLineUse(psLot->eUse))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same along a lot, but for where it's paved over and under it: concrete among works, in the middle of the city and beside the canal and the lines, and what grows by its
// air anywhere else.
//
//////////////////////////////////////////////////////////////////////////
EBankFace CGroundFittings::GetBankFace(int32 x, int32 y)
{
	SLayoutLot*		psLot;
	ECityDistrict	eDistrict;
	EPlantHealth	eHealth;

	psLot = mpcLayout->GetLotAt(x, y);
	eDistrict = mpcLayout->GetDistrictOf(psLot);
	if (IsByLine(x, y))
	{
		return BF_Concrete;
	}
	if ((psLot->eUse != LU_Park) && (psLot->eUse != LU_Vacant) && (IsCommerce(eDistrict) || (eDistrict == CD_Industry)))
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
	PutDealerYards();
	PutCarParkSigns();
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
// Strings of lamps along the front of a cheap car dealer's yard with prices behind them, but for the way in.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutDealerYards(void)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sFirst;
	SInt32Vec2	sNext;
	size		ui;
	int32		i;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if ((psLot->eKind != BK_Showroom) || (psLot->eDealer != DL_Cheap))
		{
			continue;
		}
		for (i = 0; i + 1 < GetLotLength(psLot); i += 2)
		{
			sFirst = GetLotPlace(psLot, i, 0);
			sNext = GetLotPlace(psLot, i + 1, 0);
			if (IsYardFree(sFirst) && IsYardFree(sNext))
			{
				Put(Lesser(sFirst.x, sNext.x), Lesser(sFirst.y, sNext.y), PR_LampString, (uint8)(IsAlongX(psLot->eFront) ? CS_East : CS_North));
			}
		}
		for (i = 1; i < GetLotLength(psLot); i += DEALER_PRICES)
		{
			sFirst = GetLotPlace(psLot, i, 1);
			if (IsYardFree(sFirst))
			{
				Put(sFirst.x, sFirst.y, PR_PriceStand, (uint8)GetOppositeSide(psLot->eFront));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One at the front of each car park, as near as can be to the middle of it, in the first two rows.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutCarParkSigns(void)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sCell;
	size		ui;
	int32		iLength;
	int32		i;
	bool		bPut;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		if (psLot->eUse != LU_CarPark)
		{
			continue;
		}
		iLength = GetLotLength(psLot);
		bPut = false;
		for (i = 0; (i < 2 * iLength) && !bPut; i++)
		{
			sCell = GetLotPlace(psLot, iLength / 2 + ((i % 2 == 0) ? 1 : -1) * ((i % iLength + 1) / 2), i / iLength);
			bPut = mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetLotAt(sCell.x, sCell.y) == psLot) && IsYardFree(sCell) && Put(sCell.x, sCell.y, PR_CarParkNeon, IsAlongX(psLot->eFront) ? (uint8)CS_West : (uint8)CS_North);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the roofs of some of the stalls that sell food, once they're all there.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutStallSigns(void)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiProp;
	int32		iChance;
	int32		x;
	int32		y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			iChance = GetChance(x, y, CH_StallNeon);
			for (uiProps = (iChance < STALL_NEONS) ? mpcGrid->GetProps(x, y, &psProp) : 0; uiProps > 0; uiProps--, psProp++)
			{
				uiProp = GetPlainProp(psProp->uiProp);
				if ((uiProp == PR_FoodStall) || (uiProp == PR_NoodleBar) || (uiProp == PR_DumplingBar))
				{
					mcPlacer.PutThing(x, y, mpcGrid->GetPropPlace(x, y, psProp).z + mpcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight, (uint16)(PR_StallNeonPink + iChance % STANDING_COLOURS), GetPropTurn(psProp));
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing there, nor a way in over it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsYardFree(SInt32Vec2 sCell)
{
	return IsBare(sCell.x, sCell.y) && !mpcPlan->IsBuilt(sCell.x, sCell.y, 0) && !mpcPlan->IsWay(sCell.x, sCell.y) && !mpcPlan->IsBeforeDoor(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Two or three kinds to a lot, so that a park has its own.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetTree(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sLot;
	int32		iKind;
	int32		iFiner;
	int32		iChance;
	uint16		uiTree;

	psLot = mpcLayout->GetLotAt(x, y);
	iChance = GetChance(x, y, CH_Tree);
	sLot.Init(psLot->cRect.GetLeft(), psLot->cRect.GetTop());
	iKind = GetChance(sLot.x, sLot.y, CH_LotTree + iChance % 3);
	iFiner = iKind * 100 + GetChance(sLot.x, sLot.y, CH_PlaceTree + iChance % 3);
	uiTree = mpcTrees->HasPlace() ? mpcTrees->Pick(GetTreeGround(psLot->eUse), (uint32)iFiner, (uint32)iChance / 3) : GetTreePicture(gauiTrees[iKind % TREE_KINDS], (uint32)iChance / 3);
	return (uint16)(uiTree + TREE_PROPS * mpcOpen->GetHealth(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// Two kinds to a lot at the most, and a hedge is one kind all round it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetShrub(int32 x, int32 y)
{
	CInt32Rect*	pcRect;
	int32		iKind;

	pcRect = &mpcLayout->GetLotAt(x, y)->cRect;
	iKind = GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_LotShrub + (GetChance(x, y, CH_Shrub) & 1));
	return (uint16)(gauiShrubs[iKind % (int32)(sizeof(gauiShrubs) / sizeof(uint16))] + mpcOpen->GetHealth(x, y));
}


uint16 CGroundFittings::GetHedge(int32 x, int32 y)
{
	CInt32Rect*	pcRect;

	pcRect = &mpcLayout->GetLotAt(x, y)->cRect;
	return (uint16)(gauiHedges[GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_Hedge) % (int32)(sizeof(gauiHedges) / sizeof(uint16))] + mpcOpen->GetHealth(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// Two or three kinds to a square that are much the same size and shape: those that stand in planters, those with broad leaves, or, in a city that is
// somewhere, those that grow wild there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetSquareTree(int32 x, int32 y)
{
	static const uint16	aauiTrees[][3] =
	{
		{PR_StreetGinkgoLush,	PR_StreetCherryLush,	PR_StreetGinkgoLush},
		{PR_StreetCherryLush,	PR_StreetGinkgoLush,	PR_StreetCherryLush},
		{PR_StreetPlaneLush,	PR_StreetGinkgoLush,	PR_StreetPlaneLush},
		{PR_StreetPlaneLush,	PR_StreetHackberryLush,	PR_StreetStinkwoodLush},
		{PR_StreetKareeLush,	PR_StreetHookThornLush,	PR_StreetStinkwoodLush},
	};
	CInt32Rect*			pcRect;
	int32				iKinds;

	pcRect = &mpcLayout->GetLotAt(x, y)->cRect;
	iKinds = mpcTrees->HasPlace() ? (int32)NUM_ROWS(aauiTrees) : 3;
	return aauiTrees[GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_OpenThing) % iKinds][(x + y) / 3 % 3];		//They're three apart, so each kind's in lines from corner to corner.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutOpenThing(int32 x, int32 y)
{
	static const uint16	auiSaplings[PH_Max] = {PR_SaplingWell, PR_SaplingWell, PR_SaplingThin, PR_SaplingDead, PR_TreeStump};
	SOpenCell*			psCell;
	CInt32Rect*			pcRect;
	EPlantHealth		eHealth;
	int32				iPick;

	psCell = mpcOpen->GetCell(x, y);
	if ((psCell->uiThing == OT_None) || (psCell->uiThing == OT_TreePart))
	{
		return;
	}
	pcRect = &mpcLayout->GetLotAt(x, y)->cRect;
	iPick = GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_OpenThing);
	eHealth = mpcOpen->GetHealth(x, y);
	switch (psCell->uiThing)
	{
	case OT_Tree:		Put(x, y, GetTree(x, y), CS_North);													break;
	case OT_StreetTree:	mcPlacer.PutPlanted(x, y, GetStreetTree(GetSquareTree(x, y), eHealth), CS_North);	break;
	case OT_Shrub:		Put(x, y, GetShrub(x, y), CS_North);												break;
	case OT_Sapling:	Put(x, y, auiSaplings[eHealth], CS_North);											break;
	case OT_FlowerBed:	mcPlacer.PutPlanted(x, y, (eHealth <= PH_Thin) ? (uint16)(PR_BedFlowersPink + iPick % 3) : (uint16)PR_BedFlowersDead, (uint8)(psCell->uiSide & 1));	break;
	case OT_Fountain:	Put(x, y, (eHealth <= PH_Well) ? PR_Fountain : PR_DryFountain, CS_North);			break;
	case OT_Lamp:		Put(x, y, (eHealth <= PH_Dying) ? PR_ParkLamp : PR_DeadParkLamp, CS_North);			break;
	case OT_Bin:		Put(x, y, PR_ParkBin, CS_North);													break;
	case OT_Bench:		Put(x, y, PR_ParkBench, psCell->uiSide);											break;
	case OT_NeonSign:	Put(x, y, (uint16)(PR_ParkNeonTreePink + GetChance(x, y, CH_ParkNeonKind) % PARK_NEONS * STANDING_COLOURS + iPick % STANDING_COLOURS), psCell->uiSide);	break;
	case OT_NeonArch:	Put(x, y, (uint16)(PR_ParkNeonArchPink + iPick % STANDING_COLOURS), psCell->uiSide);	break;
	case OT_Reeds:
	case OT_Lilies:
		if (!mpcGrid->HasProps(x, y))	//A bridge.
		{
			Put(x, y, (psCell->uiThing == OT_Reeds) ? PR_Reeds : PR_LilyPads, CS_North);
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A way out of each yard that a fire escape comes down in and that's shut in all round: whoever has come down has to be able to go on to the
// street.  Once every building has what hangs on it and the yards have what stands in them, and before anything's put along the edges of the lots.
// How many gates were put, and how many of them got steps of their own.
//
//////////////////////////////////////////////////////////////////////////
size CGroundFittings::PutGates(size* puiSteps)
{
	SCityProp*	psProp;
	size		uiProps;
	ECitySide	eWall;
	int32		x;
	int32		y;

	muiGates = 0;
	muiGateSteps = 0;
	mauiBarriers.ReInit();
	mauiBarriers.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
	mauiBarriers.Zero();
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiProp == PR_FireEscapeFoot)
				{
					eWall = (ECitySide)GetPropTurn(psProp);
					PutGateFor(GetFlightFoot(GetBeside(x, y, eWall), GetOppositeSide(eWall)));
				}
			}
		}
	}
	mauiBarriers.ReInit();
	*puiSteps = muiGateSteps;
	return muiGates;
}


//////////////////////////////////////////////////////////////////////////
//
// From the fine cell that a flight comes down to, over the yard and whatever other it's open to, as CFireEscapes looks for the way out.  If none of
// that gets to where anybody walks, the first game cell come to that has only a fence or the like between it and such ground gets a gate there,
// if nothing stands in it or beyond it.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutGateFor(SInt32Vec2 sFoot)
{
	CArrayTemplate<SInt32Vec2>	asQueue;
	CArrayTemplate<SInt32Vec2>	asCells;	//The game cells come to, in the order that they were.
	CArrayTemplate<uint8>		auiReached;
	SInt32Vec2					sCorner;
	SInt32Vec2					sAt;
	SInt32Vec2					sNext;
	SInt32Vec2					sCell;
	size						ui;
	int32						iSide;
	int32						iIndex;
	bool						bOut;

	sCorner.Init(sFoot.x - YARD_ACROSS / 2, sFoot.y - YARD_ACROSS / 2);
	auiReached.Init();
	auiReached.AddNum(YARD_ACROSS * YARD_ACROSS);
	auiReached.Zero();
	asQueue.Init();
	asQueue.Add(&sFoot);
	*auiReached.Get((YARD_ACROSS / 2) * YARD_ACROSS + YARD_ACROSS / 2) = 1;
	asCells.Init();
	bOut = false;
	for (ui = 0; (ui < asQueue.NumElements()) && !bOut; ui++)
	{
		sAt = *asQueue.Get(ui);
		sCell.Init(sAt.x >> PATTERN_SHIFT, sAt.y >> PATTERN_SHIFT);
		bOut = IsForAnybody(sCell.x, sCell.y);
		if ((*mauiBarriers.Get((size)sCell.y * mpcLayout->GetWidth() + sCell.x) & YARD_REACHED) == 0)
		{
			*mauiBarriers.Get((size)sCell.y * mpcLayout->GetWidth() + sCell.x) |= YARD_REACHED;
			asCells.Add(&sCell);
			bOut = bOut || IsGateNear(sCell);
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sNext = GetSideStep((ECitySide)iSide);
			sNext.Init(sAt.x + sNext.x, sAt.y + sNext.y);
			iIndex = ((sNext.x < sCorner.x) || (sNext.y < sCorner.y) || (sNext.x >= sCorner.x + YARD_ACROSS) || (sNext.y >= sCorner.y + YARD_ACROSS)) ? -1 : ((sNext.y - sCorner.y) * YARD_ACROSS + sNext.x - sCorner.x);
			if ((iIndex >= 0) && (*auiReached.Get(iIndex) == 0) && CanStepInYard(sAt, sNext, (ECitySide)iSide))
			{
				*auiReached.Get(iIndex) = 1;
				asQueue.Add(&sNext);
			}
		}
	}
	for (ui = 0; (ui < asCells.NumElements()) && !bOut; ui++)
	{
		sCell = *asCells.Get(ui);
		for (iSide = 0; (iSide < CS_Max) && !bOut; iSide++)
		{
			bOut = PutGate(sCell, (ECitySide)iSide);
		}
	}
	for (ui = 0; ui < asCells.NumElements(); ui++)
	{
		sCell = *asCells.Get(ui);
		*mauiBarriers.Get((size)sCell.y * mpcLayout->GetWidth() + sCell.x) &= (uint8)~YARD_REACHED;
	}
	asCells.Kill();
	asQueue.Kill();
	auiReached.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell of a yard has a gate already, or the next one of the same lot on any side has: one with steps is filled by them.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsGateNear(SInt32Vec2 sCell)
{
	SInt32Vec2	sBeside;
	int32		iSide;

	if (mpcBuildings->IsByGate(sCell.x, sCell.y))
	{
		return true;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
		if (mpcLayout->IsInside(sBeside.x, sBeside.y) && (mpcLayout->GetLotAt(sBeside.x, sBeside.y) == mpcLayout->GetLotAt(sCell.x, sCell.y)) && mpcBuildings->IsByGate(sBeside.x, sBeside.y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody in a yard can go from a fine cell to the next one on that side of it: there's room for them, it isn't a building, a road, water or a
// drop, and nothing is or will be along the edge between.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::CanStepInYard(SInt32Vec2 sFrom, SInt32Vec2 sTo, ECitySide eSide)
{
	static const int32	aaiPlaces[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	SInt32Vec2			sWas;
	SInt32Vec2			sCell;
	size				ui;
	int32				iFeet;

	sWas.Init(sFrom.x >> PATTERN_SHIFT, sFrom.y >> PATTERN_SHIFT);
	sCell.Init(sTo.x >> PATTERN_SHIFT, sTo.y >> PATTERN_SHIFT);
	if ((sCell.x != sWas.x) || (sCell.y != sWas.y))
	{
		if (!mpcLayout->IsInside(sCell.x, sCell.y) || mpcPlan->IsBuilt(sCell.x, sCell.y, 0) || (mpcLayout->GetGround(sCell.x, sCell.y) <= CG_Street) || IsWater(sCell.x, sCell.y))
		{
			return false;
		}
		if (HasBarrierBetween(sWas, eSide))
		{
			return false;
		}
	}
	iFeet = GetFeetHeight(sTo);
	if (abs(iFeet - GetFeetHeight(sFrom)) > WALK_STEP_HEIGHT)
	{
		return false;
	}
	for (ui = 0; ui < NUM_ROWS(aaiPlaces); ui++)
	{
		if (mpcGrid->HasSolid(sTo.x + aaiPlaces[ui][0], sTo.y + aaiPlaces[ui][1], iFeet + 1, PERSON_HEIGHT - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How high somebody's feet are at a fine cell of the ground, in fine cells, as CFootRoom will find it, but for the slope within a cell.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundFittings::GetFeetHeight(SInt32Vec2 sFine)
{
	int32	iFeet;
	int32	iSteps;
	int32	iSide;

	iFeet = mpcGrid->GetGroundHeight(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) + 1;
	iSteps = 1;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iSteps = HasStepsUp(SInt32Vec2(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT), (ECitySide)iSide) ? BANK_RISE + 1 : iSteps;
	}
	for (; (iSteps > 0) && IsFineKindSolid(mpcGrid->GetKind(sFine.x, sFine.y, iFeet)); iSteps--)
	{
		iFeet++;
	}
	return iFeet;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a game cell is flat and nothing stands on it: what's hung on a wall beside it isn't in anybody's way, but for a fire escape.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsClearGround(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	if (!mpcLayout->IsInside(x, y) || (mpcGrid->GetSlope(x, y) != SLOPE_FLAT))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (!IsHung(psProp->uiProp) || ((psProp->uiProp >= PR_FireEscape) && (psProp->uiProp <= PR_DropLadder)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One on that side of a yard's game cell, out to where anybody walks, if there can be.  Where feet are as high on both sides, or a step off it,
// only a fence or what's to be along the edge is between and nothing stands in either cell.  Where they're higher on one side, steps go up from the
// lower, and there has to be ground at their foot that's come to from the yard, or that's anybody's and clear.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutGate(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sBeside;
	SInt32Vec2	sLow;
	SInt32Vec2	sFoot;
	ECitySide	eUp;
	int32		iHigh;
	int32		iDrop;

	sBeside = GetBeside(sCell.x, sCell.y, eSide);
	if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || !IsForAnybody(sBeside.x, sBeside.y) || mpcBuildings->IsByGate(sCell.x, sCell.y))
	{
		return false;
	}
	iHigh = Greater(GetFeetHeight(GetBesideWall(sCell, eSide, -GATE_IN)), GetFeetHeight(GetBesideWall(sCell, eSide, GATE_IN + 1)));
	iDrop = GetFeetHeight(GetBesideWall(sCell, eSide, -GATE_IN)) - GetFeetHeight(GetBesideWall(sCell, eSide, GATE_IN + 1));
	if (abs(iDrop) <= WALK_STEP_HEIGHT)
	{
		if (!IsClearGround(sCell.x, sCell.y) || !IsClearGround(sBeside.x, sBeside.y) || !HasBarrierBetween(sCell, eSide))
		{
			return false;
		}
	}
	else
	{
		sLow = (iDrop > 0) ? sBeside : sCell;
		eUp = (iDrop > 0) ? GetOppositeSide(eSide) : eSide;
		sFoot = GetBeside(sLow.x, sLow.y, GetOppositeSide(eUp));
		if (!IsClearGround((iDrop > 0) ? sCell.x : sBeside.x, (iDrop > 0) ? sCell.y : sBeside.y) || !mpcLayout->IsInside(sFoot.x, sFoot.y) ||
			(mpcGrid->GetSlope(sFoot.x, sFoot.y) != SLOPE_FLAT) || (mpcGrid->GetGroundHeight(sFoot.x, sFoot.y) != mpcGrid->GetGroundHeight(sLow.x, sLow.y)))
		{
			return false;
		}
		if ((iDrop > 0) ? (!IsForAnybody(sFoot.x, sFoot.y) || !IsClearGround(sFoot.x, sFoot.y)) : ((*mauiBarriers.Get(mpcLayout->GetCellIndex(sFoot.x, sFoot.y)) & YARD_REACHED) == 0))
		{
			return false;
		}
		if (!PutStepsUp(sLow, eUp, iHigh - mpcGrid->GetGroundHeight(sLow.x, sLow.y) - PROP_FOOT))
		{
			return false;
		}
	}
	mpcBuildings->PutGate(sCell.x, sCell.y, eSide);
	muiGates++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Steps in a game cell up to the higher ground on that side of it, which is iUp fine cells over where they stand.  A bank that's there gets them, if
// it's a straight one up that side: its cells are the same with them, so it's changed where it is.  One whose steps would be seen from behind is left as
// it is, as PutBank leaves it, and is gone up all the same.  If nothing stands there, steps as a door has are put.  False if there can't be any, or
// they'd stop more than a step off the top.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutStepsUp(SInt32Vec2 sCell, ECitySide eUp, int32 iUp)
{
	static const uint16	auiSteps[] = {PR_StepsTwo, PR_StepsFour, PR_StepsSix, PR_StepsEight};
	static_assert(NUM_ROWS(auiSteps) == DOOR_HIGHEST / DOOR_STEP_HEIGHT, "Steps for each height that a gate may have them.");
	SCityProp*			psProp;
	SCityProp*			psBank;
	size				uiProps;
	int32				iBank;
	int32				iRise;

	psBank = NULL;
	for (uiProps = mpcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		psBank = IsBank(psProp->uiProp) ? psProp : psBank;
	}
	if (psBank == NULL)
	{
		if (!IsClearGround(sCell.x, sCell.y) || (iUp < DOOR_STEP_HEIGHT) || (iUp > DOOR_HIGHEST) ||
			!mcPlacer.Put(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, auiSteps[iUp / DOOR_STEP_HEIGHT - 1], (uint8)eUp))
		{
			return false;
		}
		muiGateSteps++;
		return true;
	}
	if ((mpcGrid->GetProps(sCell.x, sCell.y, &psProp) != 1) || (GetPropTurn(psBank) != eUp))
	{
		return false;
	}
	iBank = psBank->uiProp - PR_BankGrass2;
	iRise = IsStepBank(psBank->uiProp) ? ((psBank->uiProp - PR_BankSteps2) / BANK_WAYS) : (iBank % BANK_HEIGHTS);
	if ((!IsStepBank(psBank->uiProp) && ((iBank / BANK_HEIGHTS) % BANK_SHAPES != 0)) || (abs(iUp - (iRise + BANK_LOWEST)) > WALK_STEP_HEIGHT))
	{
		return false;
	}
	if (!IsStepBank(psBank->uiProp) && !IsSeenSide(eUp))
	{
		psBank->uiProp = (uint16)(((iBank / (BANK_SHAPES * BANK_HEIGHTS) <= BF_Dry) ? PR_BankSteps2 : PR_BankStepsConcrete2) + iRise * BANK_WAYS);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A pavement, an alley, or the ground of a park or of a yard that buildings share.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsForAnybody(int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = mpcLayout->GetLotAt(x, y);
	if (psLot == NULL)
	{
		return (mpcLayout->GetGround(x, y) == CG_Pavement) || (mpcLayout->GetGround(x, y) == CG_Alley);
	}
	return mpcOpen->IsOpen(x, y) && ((psLot->eUse == LU_Yard) || (psLot->eUse == LU_Park)) && !IsWater(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::IsWater(int32 x, int32 y) { return (mpcLayout->GetLotAt(x, y) != NULL) && mpcOpen->IsOpen(x, y) && (mpcOpen->GetCell(x, y)->uiYard == YK_Water); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a fence, or there will be something, along the edge between a game cell and the one on that side of it, and no gate in it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasBarrierBetween(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(sCell.x, sCell.y, eSide);
	return !mpcBuildings->HasGate(sCell.x, sCell.y, eSide) && (HasBarrier(sCell.x, sCell.y, eSide) || HasBarrier(sBeside.x, sBeside.y, GetOppositeSide(eSide)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a lot's open ground has a fence along that side, or is to have something else along it.  Each game cell's are found once.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasBarrier(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	uint8*				puiBarriers;
	int32				iSide;

	if (!mpcLayout->IsInside(x, y) || (mpcLayout->GetLotAt(x, y) == NULL) || !mpcOpen->IsOpen(x, y))
	{
		return false;
	}
	puiBarriers = mauiBarriers.Get((size)y * mpcLayout->GetWidth() + x);
	if ((*puiBarriers & YARD_KNOWN) == 0)
	{
		mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
		*puiBarriers |= (uint8)(YARD_KNOWN | (sFeatures.uiWalls & ((1 << CS_Max) - 1)));
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			*puiBarriers |= (uint8)((GetEdgeAt(x, y, (ECitySide)iSide) != PR_Max) ? (1 << iSide) : 0);
		}
	}
	return (*puiBarriers & (1 << eSide)) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Round every lot that's open, and along the top of every drop.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutEdges(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			PutEdgesOf(x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever there's room beside what else is in the game cell.  Two sides that meet have one piece that goes round the corner, as there's no room for
// both where they'd cross.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutEdgesOf(int32 x, int32 y)
{
	uint16	auiEdges[CS_Max];
	uint16	uiCorner;
	int32	iBefore;
	int32	i;

	for (i = 0; i < CS_Max; i++)
	{
		auiEdges[i] = mpcOpen->IsOpen(x, y) ? GetEdgeAt(x, y, (ECitySide)i) : GetDropRail(x, y, (ECitySide)i);
		auiEdges[i] = (mpcBuildings->HasGate(x, y, (ECitySide)i) || HasUserAt(x, y, (ECitySide)i)) ? (uint16)PR_Max : auiEdges[i];
	}
	for (i = 0; i < CS_Max; i++)
	{
		iBefore = (i + CS_Max - 1) % CS_Max;
		uiCorner = GetEdgeCorner(auiEdges[i]);
		if ((uiCorner != PR_Max) && (GetEdgeCorner(auiEdges[iBefore]) == uiCorner) && Put(x, y, uiCorner, (uint8)i))
		{
			auiEdges[i] = PR_Max;
			auiEdges[iBefore] = PR_Max;
		}
	}
	for (i = 0; i < CS_Max; i++)
	{
		Put(x, y, auiEdges[i], (uint8)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The piece for a corner that two sides of it come to, or PR_Max if it has none.  Hedges fill a corner as they are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetEdgeCorner(uint16 uiEdge)
{
	switch (uiEdge)
	{
	case PR_LowWall:
	case PR_BrokenWall:
		return PR_LowWallCorner;
	case PR_ParkRailing:
		return PR_ParkRailingCorner;
	case PR_GuardRail:
		return PR_GuardRailCorner;
	case PR_RazorFence:
	case PR_TornFence:
		return PR_RazorFenceCorner;
	default:
		return PR_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something in a game cell is used by somebody who stands beyond that side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasUserAt(int32 x, int32 y, ECitySide eSide)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsUsedOutdoors(GetPlainProp(psProp->uiProp)) && (GetPropTurn(psProp) == GetOppositeSide(eSide)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasBank(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsBank(psProp->uiProp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a bank in a game cell has steps, or a path, up to that side of it: there's nothing across the top of them.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasStepsUp(SInt32Vec2 sCell, ECitySide eUp)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsStepBank(psProp->uiProp) && (GetPropTurn(psProp) == eUp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the pavement or a building's yard where the lot beside it is a drop down, but for where it's gone down to by steps or a way in.  PR_Max for nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetDropRail(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sNext;

	sNext = GetBeside(x, y, eSide);
	if (!mpcLayout->IsInside(sNext.x, sNext.y) || (mpcLayout->GetLotAt(sNext.x, sNext.y) == NULL) || (mpcLayout->GetLotAt(sNext.x, sNext.y) == mpcLayout->GetLotAt(x, y)) ||
		IsLineUse(mpcLayout->GetLotAt(sNext.x, sNext.y)->eUse) || (mpcPlan->GetStoreys(x, y) > 0) || (mpcPlan->GetStoreys(sNext.x, sNext.y) > 0) ||
		(mpcGrid->GetGroundHeight(x, y) - mpcGrid->GetGroundHeight(sNext.x, sNext.y) < GROUND_DROP))
	{
		return PR_Max;
	}
	if ((mpcLayout->GetGround(x, y) != CG_Pavement) && ((mpcLayout->GetGround(x, y) != CG_Lot) || IsLineUse(mpcLayout->GetLotAt(x, y)->eUse) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y)))
	{
		return PR_Max;
	}
	return HasStepsUp(sNext, GetOppositeSide(eSide)) ? (uint16)PR_Max : (uint16)PR_ParkRailing;
}


//////////////////////////////////////////////////////////////////////////
//
// One over each park's pond that it's far to go round.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutFootBridges(void)
{
	size	ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		if ((mpcLayout->GetLots()->Get(ui)->eUse == LU_Park) && (mpcOpen->GetParkPlan(ui) == PP_Pond))
		{
			PutFootBridge(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Across the middle of the pond the shorter way, where the park's own path comes to the water on both sides.  There's none if the path round the
// pond is hardly longer, or if the ground or what stands there is in the way.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutFootBridge(size uiLot)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHalf;
	SInt32Vec2	sCell;
	int32		iHalf;
	int32		iLonger;
	int32		i;
	bool		bAlongX;
	bool		bBank;

	sMiddle = mpcOpen->GetPondMiddle(uiLot);
	sHalf = mpcOpen->GetPondHalf(uiLot);
	bAlongX = sHalf.x <= sHalf.y;
	iHalf = bAlongX ? sHalf.x : sHalf.y;
	iLonger = bAlongX ? sHalf.y : sHalf.x;

	//Round it is over the corners to the far end of the water and back, and straight on for the rest.
	if ((iHalf + 1) * (BRIDGE_CORNER - BRIDGE_SIDE) + (iLonger - iHalf) * BRIDGE_SIDE < BRIDGE_SAVES * BRIDGE_SIDE / 2)
	{
		return false;
	}
	for (i = -iHalf - 1; i <= iHalf + 1; i++)
	{
		sCell = sMiddle + GetPlaceAlong(bAlongX, i, 0);
		bBank = abs(i) > iHalf;
		if (!mpcOpen->IsOpen(sCell.x, sCell.y) || (mpcLayout->GetCell(sCell.x, sCell.y)->uiLot != uiLot) || !IsBare(sCell.x, sCell.y) || ((mpcOpen->GetCell(sCell.x, sCell.y)->uiYard == YK_Water) == bBank) ||
			(mpcGrid->GetGroundHeight(sCell.x, sCell.y) != mpcGrid->GetGroundHeight(sMiddle.x, sMiddle.y)))
		{
			return false;
		}
	}
	for (i = -iHalf; i <= iHalf; i++)
	{
		sCell = sMiddle + GetPlaceAlong(bAlongX, i, 0);
		Put(sCell.x, sCell.y, (abs(i) == iHalf) ? PR_FootBridgeEnd : PR_FootBridgeMiddle, (uint8)((GetSideOver(bAlongX, false) + ((i == iHalf) ? 2 : 0)) % CS_Max));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What goes along that side of a cell of open ground, or PR_Max for nothing, as where a path or a way in goes through it, or where a bank goes up to it.
// At the top of a drop there's a rail even in a yard, and where a hedge would have paving to grow out of.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetEdgeAt(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SInt32Vec2			sStep;
	EOpenEdge			eEdge;
	uint16				uiLot;
	bool				bDrop;

	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	psLot = mpcLayout->GetLots()->Get(uiLot);
	sStep = GetSideStep(eSide);
	if (!mpcLayout->IsInside(x + sStep.x, y + sStep.y) || (mpcPlan->GetStoreys(x + sStep.x, y + sStep.y) > 0) || (mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot == uiLot))
	{
		return PR_Max;
	}
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if (((sFeatures.uiWalls & (1 << eSide)) != 0) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y) || HasBank(x, y))
	{
		return PR_Max;
	}

	//Beside a road that a car park's cars come in by there's nothing.
	bDrop = mpcGrid->GetGroundHeight(x, y) - mpcGrid->GetGroundHeight(x + sStep.x, y + sStep.y) >= GROUND_DROP;
	if (HasStepsUp(SInt32Vec2(x + sStep.x, y + sStep.y), GetOppositeSide(eSide)))
	{
		return PR_Max;
	}
	eEdge = mpcOpen->GetEdge(uiLot);
	if (bDrop && ((eEdge == OE_None) || (eEdge == OE_BrokenWall)))
	{
		eEdge = ((psLot->eUse == LU_Yard) && ((GetChance(uiLot, 0, CH_YardWall) & 1) != 0)) ? OE_LowWall : OE_Railing;
	}
	else if (!bDrop && ((eEdge == OE_None) || (sFeatures.uiYard == YK_Path) || ((psLot->eUse == LU_CarPark) && (eSide == psLot->eFront)) || HasEdgeBeyond(SInt32Vec2(x, y), eSide)))
	{
		return PR_Max;
	}
	if ((eEdge == OE_Hedge) && IsHardGround(mpcGrid->GetGroundKind(x, y)))
	{
		if (!bDrop)
		{
			return PR_Max;
		}
		eEdge = OE_Railing;
	}
	return GetEdgeProp(eEdge, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the lot beyond that side comes first, and has something along its side of it: one's enough for both.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasEdgeBeyond(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sNext;
	uint16		uiNext;

	sNext = GetBeside(sCell.x, sCell.y, eSide);
	uiNext = mpcLayout->GetCell(sNext.x, sNext.y)->uiLot;
	return (uiNext != CITY_NONE) && (uiNext < mpcLayout->GetCell(sCell.x, sCell.y)->uiLot) && mpcOpen->IsOpen(sNext.x, sNext.y) && (GetEdgeAt(sNext.x, sNext.y, GetOppositeSide(eSide)) != PR_Max);
}


//////////////////////////////////////////////////////////////////////////
//
// PR_Max for a gap.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGroundFittings::GetEdgeProp(EOpenEdge eEdge, int32 x, int32 y)
{
	int32	iChance;

	iChance = GetChance(x, y, CH_EdgePiece);
	switch (eEdge)
	{
	case OE_Hedge:		return GetHedge(x, y);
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
			if (IsBare(x, y) && (mpcPlan->GetStoreys(x, y) == 0) && !IsGateNear(SInt32Vec2(x, y)))
			{
				PutLyingThing(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A ditch across some waste ground, from edge to edge but for where
// something's on it.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::PutDitch(int32 x, int32 y, SLayoutLot* psLot)
{
	bool	bAlongX;
	int32	iAcross;
	int32	iWide;

	if ((psLot->eUse != LU_Vacant) || (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_WashingLine) >= 30))
	{
		return false;
	}
	bAlongX = IsLongAlongX(&psLot->cRect);
	iAcross = GetAcross(&psLot->cRect, bAlongX, x, y);
	iWide = GetBreadth(&psLot->cRect, bAlongX);
	return (iAcross == iWide / 2) && !mpcPlan->IsBeforeDoor(x, y) && Put(x, y, PR_Ditch, bAlongX ? CS_North : CS_East);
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
	psLot = mpcLayout->GetLotAt(x, y);
	if ((psLot == NULL) ? ((psCell->uiMarks & LAYOUT_WATER) != 0) : (mpcOpen->IsOpen(x, y) && (mpcOpen->GetCell(x, y)->uiYard == YK_Water)))
	{
		return;
	}
	if ((psLot != NULL) && PutDitch(x, y, psLot))
	{
		return;
	}
	iChance = GetChance(x, y, CH_LyingThing);
	for (ui = 0; ui < NUM_ROWS(gasLying); ui++)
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
			eDistrict = mpcLayout->GetDistrictOf(psLot);
			iChance -= ((eDistrict == CD_Industry) || (eDistrict == CD_LightIndustry)) ? psThing->uiWorks : psThing->uiYards;
		}
		if (iChance < 0)
		{
			Put(x, y, psThing->uiProp, (uint8)(GetChance(x, y, CH_LyingThingTurn) & 3));
			return;
		}
	}
}

