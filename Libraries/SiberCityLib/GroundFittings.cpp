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


//Each kind's first picture, at its best.  Those that there are two of are as likely again.
static const uint16	gauiTrees[TREE_KINDS] =
{
	PR_PlaneLush, PR_PlaneLush, PR_PoplarLush, PR_WillowLush, PR_PineLush, PR_BirchLush, PR_BirchLush, PR_OakLush, PR_OakLush, PR_GinkgoLush, PR_CherryLush,
};


//The best of each one's healths, which go on from it.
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
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::Kill(void)
{
	mcPlacer.Kill();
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
	if ((psBank->uiShape == 0) && (eGrown == BF_Grass) && (iChance < BANK_STEPS) && !IsSeenSide(psBank->uiSide))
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
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutOpenThing(int32 x, int32 y)
{
	static const uint16	auiSaplings[PH_Max] = {PR_SaplingWell, PR_SaplingWell, PR_SaplingThin, PR_SaplingDead, PR_TreeStump};
	static const uint16	auiStreet[] = {PR_StreetPlaneLush, PR_StreetGinkgoLush, PR_StreetCherryLush};
	SOpenCell*			psCell;
	CInt32Rect*			pcRect;
	EPlantHealth		eHealth;
	int32				iPick;
	int32				iFiner;

	psCell = mpcOpen->GetCell(x, y);
	if ((psCell->uiThing == OT_None) || (psCell->uiThing == OT_TreePart))
	{
		return;
	}
	pcRect = &mpcLayout->GetLotAt(x, y)->cRect;
	iPick = GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_OpenThing);
	iFiner = iPick * 100 + GetChance(pcRect->GetLeft(), pcRect->GetTop(), CH_PlaceStreetTree);
	eHealth = mpcOpen->GetHealth(x, y);
	switch (psCell->uiThing)
	{
	case OT_Tree:		Put(x, y, GetTree(x, y), CS_North);													break;
	case OT_StreetTree:	mcPlacer.PutPlanted(x, y, GetStreetTree(mpcTrees->PickStreet(auiStreet[iPick % 3], (uint32)iFiner), eHealth), CS_North);	break;
	case OT_Shrub:		Put(x, y, GetShrub(x, y), CS_North);												break;
	case OT_Sapling:	Put(x, y, auiSaplings[eHealth], CS_North);											break;
	case OT_FlowerBed:	mcPlacer.PutPlanted(x, y, (eHealth <= PH_Thin) ? (uint16)(PR_BedFlowersPink + iPick % 3) : (uint16)PR_BedFlowersDead, (uint8)(psCell->uiSide & 1));	break;
	case OT_Fountain:	Put(x, y, (eHealth <= PH_Well) ? PR_Fountain : PR_DryFountain, CS_North);			break;
	case OT_Lamp:		Put(x, y, (eHealth <= PH_Dying) ? PR_ParkLamp : PR_DeadParkLamp, CS_North);			break;
	case OT_Bin:		Put(x, y, PR_ParkBin, CS_North);													break;
	case OT_Bench:		Put(x, y, PR_ParkBench, psCell->uiSide);											break;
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
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				if (mpcOpen->IsOpen(x, y))
				{
					PutEdge(x, y, (ECitySide)iSide);
				}
				else
				{
					PutDropRail(x, y, (ECitySide)iSide);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the pavement or a building's yard where the lot beside it is a drop down, but for where it's gone down to by steps or a way in.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutDropRail(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sNext;

	sNext = GetSideStep(eSide);
	sNext.Init(x + sNext.x, y + sNext.y);
	if (!mpcLayout->IsInside(sNext.x, sNext.y) || (mpcLayout->GetLotAt(sNext.x, sNext.y) == NULL) || (mpcLayout->GetLotAt(sNext.x, sNext.y) == mpcLayout->GetLotAt(x, y)) ||
		IsLineUse(mpcLayout->GetLotAt(sNext.x, sNext.y)->eUse) || (mpcPlan->GetStoreys(x, y) > 0) || (mpcPlan->GetStoreys(sNext.x, sNext.y) > 0) ||
		(mpcGrid->GetGroundHeight(x, y) - mpcGrid->GetGroundHeight(sNext.x, sNext.y) < GROUND_DROP))
	{
		return;
	}
	if ((mpcLayout->GetGround(x, y) != CG_Pavement) && ((mpcLayout->GetGround(x, y) != CG_Lot) || IsLineUse(mpcLayout->GetLotAt(x, y)->eUse) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y)))
	{
		return;
	}
	if (HasOnlyRailings(x, y))
	{
		Put(x, y, PR_ParkRailing, (uint8)eSide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing else is there: at a corner there's one on each side.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundFittings::HasOnlyRailings(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (GetPlainProp(psProp->uiProp) != PR_ParkRailing)
		{
			return false;
		}
		psProp++;
	}
	return true;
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
// Along a lot's own edge, but for where a path or a way in goes through it.
// At the top of a drop there's a rail even in a yard, and where a hedge would have paving to grow out of.
//
//////////////////////////////////////////////////////////////////////////
void CGroundFittings::PutEdge(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SInt32Vec2			sStep;
	EOpenEdge			eEdge;
	uint16				uiLot;
	uint16				uiNext;
	bool				bDrop;

	uiLot = mpcLayout->GetCell(x, y)->uiLot;
	psLot = mpcLayout->GetLots()->Get(uiLot);
	sStep = GetSideStep(eSide);
	if (!mpcLayout->IsInside(x + sStep.x, y + sStep.y) || (mpcPlan->GetStoreys(x + sStep.x, y + sStep.y) > 0) || (mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot == uiLot))
	{
		return;
	}
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if (((sFeatures.uiWalls & (1 << eSide)) != 0) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y) || mpcGrid->HasProps(x, y))
	{
		return;
	}

	//Beside a road that a car park's cars come in by there's nothing.
	uiNext = mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot;
	bDrop = mpcGrid->GetGroundHeight(x, y) - mpcGrid->GetGroundHeight(x + sStep.x, y + sStep.y) >= GROUND_DROP;
	eEdge = mpcOpen->GetEdge(uiLot);
	if (bDrop && ((eEdge == OE_None) || (eEdge == OE_BrokenWall)))
	{
		eEdge = ((psLot->eUse == LU_Yard) && ((GetChance(uiLot, 0, CH_YardWall) & 1) != 0)) ? OE_LowWall : OE_Railing;
	}
	else if (!bDrop && ((eEdge == OE_None) || (sFeatures.uiYard == YK_Path) || ((psLot->eUse == LU_CarPark) && (eSide == psLot->eFront)) || ((uiNext != CITY_NONE) && (uiNext < uiLot) && (mpcOpen->GetEdge(uiNext) != OE_None))))
	{
		return;
	}
	if ((eEdge == OE_Hedge) && IsHardGround(mpcGrid->GetGroundKind(x, y)))
	{
		if (!bDrop)
		{
			return;
		}
		eEdge = OE_Railing;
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
			if (IsBare(x, y) && (mpcPlan->GetStoreys(x, y) == 0))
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

