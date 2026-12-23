/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/BinaryHeap.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/UnionFind.h"
#include "CityPlanner.h"


#define PLANNER_CLEAR_CELLS		10	//Two roads meeting another from opposite sides, not in line, are this far apart if they can be.
#define PLANNER_SHORT_CELLS		6	//How much shorter than its least a block may be, for streets not to overlap where they meet.


//Offices and factories have the longest lots, shops the shortest.
const SLotLengths	gasLotLengths[] =
{
	{16,	30},
	{10,	20},
	{12,	24},
	{24,	44},
};


//The storeys, then the weights in the core, commerce, housing and factories.
const SLotUseKind	gasLotUseKinds[] =
{
	{0,		0,	{0,		3,	6,	8},		0},		//Vacant.
	{0,		0,	{6,		4,	8,	0},		2},		//Park.
	{0,		0,	{2,		8,	5,	8},		0},		//Car park.
	{4,		20,	{60,	14,	0,	3},		0},		//Offices.
	{2,		8,	{14,	5,	0,	4},		2},		//Data hall.
	{4,		18,	{10,	8,	1,	0},		1},		//Hotel.
	{1,		4,	{4,		42,	9,	0},		0},		//Shops.
	{5,		20,	{2,		12,	62,	0},		0},		//Apartments.
	{1,		3,	{0,		0,	3,	0},		2},		//School.
	{1,		5,	{1,		1,	2,	0},		1},		//Clinic.
	{2,		5,	{1,		2,	1,	0},		1},		//Police.
	{1,		3,	{0,		0,	0,	42},	0},		//Factory.
	{1,		2,	{0,		1,	3,	32},	0},		//Warehouse.
	{1,		2,	{0,		0,	0,	3},		1},		//Power station.
};


struct SBlockCost
{
	int64	iCost;
	size	uiBlock;
};


//////////////////////////////////////////////////////////////////////////
//
// Blocks at the same cost come in the order of their indices, so the
// city doesn't depend on how a heap arranges them.
//
//////////////////////////////////////////////////////////////////////////
bool BlockCostLess(SBlockCost* ps1, SBlockCost* ps2)
{
	return (ps1->iCost != ps2->iCost) ? (ps1->iCost < ps2->iCost) : (ps1->uiBlock < ps2->uiBlock);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitCityLimits(SCityLimits* psLimits)
{
	psLimits->iSuperblockMin = 143;
	psLimits->iSuperblockMax = 229;
	psLimits->iBlockMin = 34;
	psLimits->iBlockMax = 69;
	psLimits->iAlleyDepth = 44;
	psLimits->iRowDepth = 30;
	psLimits->iCorePercent = 9;
	psLimits->iCommercePercent = 20;
	psLimits->iFactoryPercent = 20;
	psLimits->iStoreysMax = 20;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::Init(CCityLayout* pcLayout, uint32 uiSeed)
{
	SCityLimits	sLimits;

	InitCityLimits(&sLimits);
	Init(pcLayout, uiSeed, &sLimits);
}


//////////////////////////////////////////////////////////////////////////
//
// The layout is an empty one, straight from its Init.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::Init(CCityLayout* pcLayout, uint32 uiSeed, SCityLimits* psLimits)
{
	mpcLayout = pcLayout;
	msLimits = *psLimits;
	mcRandom.Init(uiSeed);
	macSuperblocks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::Kill(void)
{
	macSuperblocks.Kill();
	mcRandom.Kill();
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::Plan(void)
{
	PlanArterials();
	PlanStreets();
	PlanAlleys();
	mpcLayout->MarkCrossings();
	PlanDistricts();
	PlanLots();
	PlanUses();
	mpcLayout->SetDistricts();
}


//////////////////////////////////////////////////////////////////////////
//
// The superblocks' starts and ends along one side of the city: as few as
// their greatest length allows.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::CutAxis(int32 iLength, CArrayTemplate<SInt32Vec2>* pasPieces)
{
	SInt32Vec2	sPiece;
	int32		iRoad;
	int32		iPieces;
	int32		iStart;
	int32		iPiece;

	iRoad = gasRoadKinds[CG_Arterial].iWidth;
	iPieces = 1;
	while (iPieces * msLimits.iSuperblockMax + (iPieces - 1) * iRoad < iLength)
	{
		iPieces++;
	}

	iStart = 0;
	for (; iPieces > 0; iPieces--)
	{
		iPiece = GetRandomCut(&mcRandom, iLength - iStart, iPieces, iRoad, msLimits.iSuperblockMin, msLimits.iSuperblockMax);
		sPiece.Init(iStart, iStart + iPiece);
		pasPieces->Add(&sPiece);
		iStart += iPiece + iRoad;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanArterials(void)
{
	CArrayTemplate<SInt32Vec2>	asAcross;
	CArrayTemplate<SInt32Vec2>	asDown;
	SInt32Vec2					sAcross;
	SInt32Vec2					sDown;
	CInt32Rect					cRect;
	size						ui;
	size						uj;

	asAcross.Init();
	asDown.Init();
	CutAxis(mpcLayout->GetWidth(), &asAcross);
	CutAxis(mpcLayout->GetDepth(), &asDown);

	for (ui = 1; ui < asDown.NumElements(); ui++)
	{
		cRect.Init(0, asDown.Get(ui - 1)->y, mpcLayout->GetWidth(), asDown.Get(ui)->x);
		mpcLayout->AddRoad(CG_Arterial, true, &cRect);
	}
	for (ui = 1; ui < asAcross.NumElements(); ui++)
	{
		cRect.Init(asAcross.Get(ui - 1)->y, 0, asAcross.Get(ui)->x, mpcLayout->GetDepth());
		mpcLayout->AddRoad(CG_Arterial, false, &cRect);
	}

	for (uj = 0; uj < asDown.NumElements(); uj++)
	{
		for (ui = 0; ui < asAcross.NumElements(); ui++)
		{
			sAcross = *asAcross.Get(ui);
			sDown = *asDown.Get(uj);
			cRect.Init(sAcross.x, sDown.x, sAcross.y, sDown.y);
			macSuperblocks.Add(&cRect);
		}
	}
	asDown.Kill();
	asAcross.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanStreets(void)
{
	size	ui;

	for (ui = 0; ui < macSuperblocks.NumElements(); ui++)
	{
		SplitSuperblock(macSuperblocks.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a length can be cut into blocks that are all within the limits,
// or as much as iShort cells shorter.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::CanCut(int32 iLength, int32 iShort) const
{
	int32	iRoad;
	int32	iPieces;

	iRoad = gasRoadKinds[CG_Street].iWidth;
	iPieces = 1;
	while (iPieces * msLimits.iBlockMax + (iPieces - 1) * iRoad < iLength)
	{
		iPieces++;
	}
	return iPieces * (msLimits.iBlockMin - iShort) + (iPieces - 1) * iRoad <= iLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The longer side is cut first, and what that leaves is cut in its turn,
// so a street ends at the streets cut before it.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SplitSuperblock(CInt32Rect* pcRect)
{
	CArrayTemplate<CInt32Rect>	acWaiting;
	CInt32Rect					cRect;
	CInt32Rect					cStreet;
	CInt32Rect					cFirst;
	CInt32Rect					cSecond;
	bool						bAlongX;
	int32						iSplit;
	int32						iRoad;

	iRoad = gasRoadKinds[CG_Street].iWidth;
	acWaiting.Init();
	acWaiting.Push(pcRect);
	while (acWaiting.Pop(&cRect))
	{
		bAlongX = cRect.GetHeight() > cRect.GetWidth();
		if ((bAlongX ? cRect.GetHeight() : cRect.GetWidth()) <= msLimits.iBlockMax)
		{
			AddBlock(&cRect);
			continue;
		}

		iSplit = FindSplit(&cRect, bAlongX);
		if (bAlongX)
		{
			cFirst.Init(cRect.GetLeft(), cRect.GetTop(), cRect.GetRight(), iSplit);
			cStreet.Init(cRect.GetLeft(), iSplit, cRect.GetRight(), iSplit + iRoad);
			cSecond.Init(cRect.GetLeft(), iSplit + iRoad, cRect.GetRight(), cRect.GetBottom());
		}
		else
		{
			cFirst.Init(cRect.GetLeft(), cRect.GetTop(), iSplit, cRect.GetBottom());
			cStreet.Init(iSplit, cRect.GetTop(), iSplit + iRoad, cRect.GetBottom());
			cSecond.Init(iSplit + iRoad, cRect.GetTop(), cRect.GetRight(), cRect.GetBottom());
		}
		mpcLayout->AddRoad(CG_Street, bAlongX, &cStreet);
		acWaiting.Push(&cSecond);
		acWaiting.Push(&cFirst);
	}
	acWaiting.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a street through the block starts: one of the places that leave
// both sides a length that can be cut into blocks, picked from those
// whose ends are the clearest of other streets.  Where every one overlaps
// a street opposite, blocks a little shorter are let in.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::FindSplit(CInt32Rect* pcRect, bool bAlongX)
{
	CArrayTemplate<int32>	aiClearest;
	int32					iStart;
	int32					iLength;
	int32					iRoad;
	int32					iFirst;
	int32					iPlace;
	int32					iClear;
	int32					iMost;
	int32					iShort;

	aiClearest.Init();
	iMost = -1;
	iRoad = gasRoadKinds[CG_Street].iWidth;
	iStart = bAlongX ? pcRect->GetTop() : pcRect->GetLeft();
	iLength = bAlongX ? pcRect->GetHeight() : pcRect->GetWidth();
	for (iShort = 0; (iShort <= PLANNER_SHORT_CELLS) && (iMost < iRoad); iShort += PLANNER_SHORT_CELLS)
	{
		for (iFirst = msLimits.iBlockMin - iShort; iFirst <= iLength - iRoad - msLimits.iBlockMin + iShort; iFirst++)
		{
			if (!CanCut(iFirst, iShort) || !CanCut(iLength - iRoad - iFirst, iShort))
			{
				continue;
			}
			iPlace = iStart + iFirst;
			if (bAlongX)
			{
				iClear = Lesser(GetClearance(pcRect->GetLeft() - 1, iPlace, -1, 0), GetClearance(pcRect->GetRight(), iPlace, 1, 0));
			}
			else
			{
				iClear = Lesser(GetClearance(iPlace, pcRect->GetTop() - 1, 0, -1), GetClearance(iPlace, pcRect->GetBottom(), 0, 1));
			}
			if (iClear > iMost)
			{
				iMost = iClear;
				aiClearest.ReInit();
			}
			if (iClear == iMost)
			{
				aiClearest.Add(&iPlace);
			}
		}
	}

	if (aiClearest.NumElements() == 0)
	{
		iPlace = iStart + (iLength - iRoad) / 2;	//Limits too close together for this length.
	}
	else
	{
		iPlace = *aiClearest.Get(mcRandom.Next(0, (int32)aiClearest.NumElements() - 1));
	}
	aiClearest.Kill();
	return iPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A street would end at (x, y), its first cell of the road it meets, if
// it started there going the other way.  Returns how many cells there are
// between it and the nearest street on that road's other side, up to
// PLANNER_CLEAR_CELLS; a street in line with it is no nearer than that.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::GetClearance(int32 x, int32 y, int32 iStepX, int32 iStepY)
{
	SLayoutCell*	psCell;
	SLayoutRoad*	psRoad;
	int32			iWidth;
	int32			iRoad;
	int32			i;
	int32			iPlace;
	int32			iClear;

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiRoad == CITY_NONE))
	{
		return PLANNER_CLEAR_CELLS;
	}

	//The row of cells on the road's other side.
	iWidth = gasRoadKinds[mpcLayout->GetRoads()->Get(psCell->uiRoad)->eKind].iWidth;
	x += iStepX * iWidth;
	y += iStepY * iWidth;
	iRoad = gasRoadKinds[CG_Street].iWidth;
	iClear = PLANNER_CLEAR_CELLS;
	for (i = -PLANNER_CLEAR_CELLS; i < iRoad + PLANNER_CLEAR_CELLS; i++)
	{
		psCell = (iStepX != 0) ? mpcLayout->GetCell(x, y + i) : mpcLayout->GetCell(x + i, y);
		if ((psCell != NULL) && (psCell->uiRoad != CITY_NONE))
		{
			psRoad = mpcLayout->GetRoads()->Get(psCell->uiRoad);
			iPlace = (iStepX != 0) ? psRoad->cRect.GetTop() : psRoad->cRect.GetLeft();
			if ((psRoad->eKind != CG_Street) || (iPlace != ((iStepX != 0) ? y : x)))
			{
				iClear = Lesser(iClear, Greater(Greater(-i - 1, i - iRoad), 0));
			}
		}
	}
	return iClear;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::AddBlock(CInt32Rect* pcRect)
{
	SLayoutBlock*	psBlock;

	psBlock = mpcLayout->GetBlocks()->Add();
	psBlock->cRect.Init(pcRect->GetLeft(), pcRect->GetTop(), pcRect->GetRight(), pcRect->GetBottom());
	psBlock->eDistrict = CD_Max;
	psBlock->uiDistrict = CITY_NONE;
	psBlock->bArterial = RoadRunsBeside(pcRect, CG_Arterial);
	psBlock->bEdge = (pcRect->GetLeft() == 0) || (pcRect->GetTop() == 0) || (pcRect->GetRight() == mpcLayout->GetWidth()) || (pcRect->GetBottom() == mpcLayout->GetDepth());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the block's sides is on a road of that kind.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::RoadRunsBeside(CInt32Rect* pcRect, ECityGround eKind)
{
	SLayoutCell*	psCell;
	SInt32Vec2		sStep;
	int32			iSide;
	int32			x;
	int32			y;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		x = (sStep.x > 0) ? pcRect->GetRight() : (pcRect->GetLeft() + sStep.x);
		y = (sStep.y > 0) ? pcRect->GetBottom() : (pcRect->GetTop() + sStep.y);
		psCell = mpcLayout->GetCell(x, y);
		if ((psCell != NULL) && (psCell->uiRoad != CITY_NONE) && (mpcLayout->GetRoads()->Get(psCell->uiRoad)->eKind == eKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Along a block's longer side, near its middle.  A block on the city's
// edge always has one: a row of lots along the edge has no other road.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanAlleys(void)
{
	SLayoutBlock*	psBlock;
	CInt32Rect		cRect;
	CInt32Rect		cAlley;
	size			ui;
	bool			bAlongX;
	int32			iDepth;
	int32			iPlace;
	int32			iWidth;

	iWidth = gasRoadKinds[CG_Alley].iWidth;
	for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
	{
		psBlock = mpcLayout->GetBlocks()->Get(ui);
		cRect.Init(psBlock->cRect.GetLeft(), psBlock->cRect.GetTop(), psBlock->cRect.GetRight(), psBlock->cRect.GetBottom());
		bAlongX = cRect.GetWidth() >= cRect.GetHeight();
		iDepth = bAlongX ? cRect.GetHeight() : cRect.GetWidth();
		if ((iDepth < msLimits.iAlleyDepth) && !psBlock->bEdge)
		{
			continue;
		}

		iPlace = (iDepth - iWidth) / 2 + mcRandom.Next(-2, 2);
		if (bAlongX)
		{
			cAlley.Init(cRect.GetLeft(), cRect.GetTop() + iPlace, cRect.GetRight(), cRect.GetTop() + iPlace + iWidth);
		}
		else
		{
			cAlley.Init(cRect.GetLeft() + iPlace, cRect.GetTop(), cRect.GetLeft() + iPlace + iWidth, cRect.GetBottom());
		}
		mpcLayout->AddRoad(CG_Alley, bAlongX, &cAlley);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The block without a district whose middle is nearest to (x, y), of
// those on the city's edge if bEdge.  -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::PickBlock(int32 x, int32 y, bool bEdge)
{
	SLayoutBlock*	psBlock;
	int32			iBest;
	int32			iBestDistance;
	int32			iDistance;
	int32			iX;
	int32			iY;
	size			ui;

	iBest = -1;
	iBestDistance = 0;
	for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
	{
		psBlock = mpcLayout->GetBlocks()->Get(ui);
		if ((psBlock->eDistrict != CD_Max) || (bEdge && !psBlock->bEdge))
		{
			continue;
		}
		iX = (psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()) / 2 - x;
		iY = (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()) / 2 - y;
		iDistance = iX * iX + iY * iY;
		if ((iBest == -1) || (iDistance < iBestDistance))
		{
			iBest = (int32)ui;
			iBestDistance = iDistance;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether only a road is between two blocks, and more than their corners
// face each other across it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::AreNeighbours(size uiFirst, size uiSecond)
{
	CInt32Rect*	pcFirst;
	CInt32Rect*	pcSecond;
	int32		iGapX;
	int32		iGapY;
	int32		iRoad;

	pcFirst = &mpcLayout->GetBlocks()->Get(uiFirst)->cRect;
	pcSecond = &mpcLayout->GetBlocks()->Get(uiSecond)->cRect;
	iRoad = gasRoadKinds[CG_Arterial].iWidth;
	iGapX = Greater(pcFirst->GetLeft(), pcSecond->GetLeft()) - Lesser(pcFirst->GetRight(), pcSecond->GetRight());
	iGapY = Greater(pcFirst->GetTop(), pcSecond->GetTop()) - Lesser(pcFirst->GetBottom(), pcSecond->GetBottom());
	return ((iGapX < 0) && (iGapY <= iRoad)) || ((iGapY < 0) && (iGapX <= iRoad));
}


//////////////////////////////////////////////////////////////////////////
//
// Gives blocks to a district, the cheapest to reach from its seeds first,
// until it has iCells of ground.  A step between blocks costs their
// distance apart, as much as 40% more or less by chance, times the cost
// (in tenths) for a block on an arterial or another.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::GrowDistrict(ECityDistrict eDistrict, CArrayTemplate<size>* pauiSeeds, int64 iCells, int32 iArterialCost, int32 iOtherCost)
{
	CArrayTemplate<SBlockCost>	asHeap;
	CArrayLayoutBlock*			pasBlocks;
	SLayoutBlock*				psBlock;
	SLayoutBlock*				psNext;
	SBlockCost					sCost;
	SBlockCost					sNext;
	size						ui;
	int64						iDistance;

	pasBlocks = mpcLayout->GetBlocks();
	asHeap.Init();
	for (ui = 0; ui < pauiSeeds->NumElements(); ui++)
	{
		sCost.iCost = 0;
		sCost.uiBlock = *pauiSeeds->Get(ui);
		BinaryHeapPush(&asHeap, &sCost, BlockCostLess);
	}

	while ((iCells > 0) && (asHeap.NumElements() > 0))
	{
		BinaryHeapPop(&asHeap, &sCost, BlockCostLess);
		psBlock = pasBlocks->Get(sCost.uiBlock);
		if (psBlock->eDistrict != CD_Max)
		{
			continue;
		}
		psBlock->eDistrict = eDistrict;
		iCells -= psBlock->cRect.GetArea();

		for (ui = 0; ui < pasBlocks->NumElements(); ui++)
		{
			psNext = pasBlocks->Get(ui);
			if ((psNext->eDistrict == CD_Max) && AreNeighbours(sCost.uiBlock, ui))
			{
				iDistance = Absolute((psNext->cRect.GetLeft() + psNext->cRect.GetRight()) - (psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()));
				iDistance += Absolute((psNext->cRect.GetTop() + psNext->cRect.GetBottom()) - (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()));
				sNext.iCost = sCost.iCost + iDistance * mcRandom.Next(6, 14) * (psNext->bArterial ? iArterialCost : iOtherCost);
				sNext.uiBlock = ui;
				BinaryHeapPush(&asHeap, &sNext, BlockCostLess);
			}
		}
	}
	asHeap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The core first, then the factories on one edge, then commerce from the
// core's neighbours outwards, soonest along the arterials.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanDistricts(void)
{
	CArrayTemplate<size>	auiSeeds;
	CArrayLayoutBlock*		pasBlocks;
	SLayoutBlock*			psBlock;
	int64					iCells;
	int32					iPicked;
	int32					x;
	int32					y;
	size					ui;
	size					uj;
	size					uiSeed;

	pasBlocks = mpcLayout->GetBlocks();
	iCells = 0;
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		iCells += pasBlocks->Get(ui)->cRect.GetArea();
	}

	auiSeeds.Init();
	iPicked = PickBlock(mpcLayout->GetWidth() / 2, mpcLayout->GetDepth() / 2, false);
	if (iPicked != -1)
	{
		uiSeed = (size)iPicked;
		auiSeeds.Add(&uiSeed);
	}
	GrowDistrict(CD_Core, &auiSeeds, iCells * msLimits.iCorePercent / 100, 10, 10);

	auiSeeds.ReInit();
	x = mcRandom.Next(0, mpcLayout->GetWidth() - 1);
	y = mcRandom.Next(0, mpcLayout->GetDepth() - 1);
	switch (mcRandom.Next(0, CS_Max - 1))
	{
	case CS_North:	y = 0;							break;
	case CS_East:	x = mpcLayout->GetWidth() - 1;	break;
	case CS_South:	y = mpcLayout->GetDepth() - 1;	break;
	default:		x = 0;							break;
	}
	iPicked = PickBlock(x, y, true);
	if (iPicked != -1)
	{
		uiSeed = (size)iPicked;
		auiSeeds.Add(&uiSeed);
	}
	GrowDistrict(CD_Factory, &auiSeeds, iCells * msLimits.iFactoryPercent / 100, 10, 10);

	auiSeeds.ReInit();
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		for (uj = 0; (uj < pasBlocks->NumElements()) && (pasBlocks->Get(ui)->eDistrict == CD_Core); uj++)
		{
			if ((pasBlocks->Get(uj)->eDistrict == CD_Max) && AreNeighbours(ui, uj))
			{
				auiSeeds.Add(&uj);
			}
		}
	}
	GrowDistrict(CD_Commerce, &auiSeeds, iCells * msLimits.iCommercePercent / 100, 4, 16);
	auiSeeds.Kill();

	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		psBlock = pasBlocks->Get(ui);
		psBlock->eDistrict = (psBlock->eDistrict == CD_Max) ? CD_Housing : psBlock->eDistrict;
	}
	LabelDistricts();
}


//////////////////////////////////////////////////////////////////////////
//
// Neighbouring blocks of one kind are one district.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::LabelDistricts(void)
{
	CUnionFind				cSets;
	CArrayTemplate<uint16>	auiLabels;
	CArrayLayoutBlock*		pasBlocks;
	SLayoutDistrict*		psDistrict;
	uint16*					puiLabel;
	uint16					uiNone;
	size					ui;
	size					uj;

	pasBlocks = mpcLayout->GetBlocks();
	cSets.Init();
	cSets.AddNum(pasBlocks->NumElements());
	auiLabels.Init();
	uiNone = CITY_NONE;
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		auiLabels.Add(&uiNone);
		for (uj = 0; uj < ui; uj++)
		{
			if ((pasBlocks->Get(ui)->eDistrict == pasBlocks->Get(uj)->eDistrict) && AreNeighbours(ui, uj))
			{
				cSets.Join(ui, uj);
			}
		}
	}

	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		puiLabel = auiLabels.Get(cSets.Find(ui));
		if (*puiLabel == CITY_NONE)
		{
			*puiLabel = (uint16)mpcLayout->GetDistricts()->NumElements();
			psDistrict = mpcLayout->GetDistricts()->Add();
			psDistrict->eKind = pasBlocks->Get(ui)->eDistrict;
		}
		pasBlocks->Get(ui)->uiDistrict = *puiLabel;
	}
	auiLabels.Kill();
	cSets.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block without an alley is one strip, one with an alley the two beside
// it.  A strip runs along the alley, or the block's longer side.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanLots(void)
{
	CArrayLayoutBlock*	pasBlocks;
	CInt32Rect			cBlock;
	CInt32Rect			cStrip;
	size				ui;
	bool				bAlongX;
	int32				iAlley;
	int32				iMiddle;
	int32				iWidth;

	pasBlocks = mpcLayout->GetBlocks();
	iWidth = gasRoadKinds[CG_Alley].iWidth;
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		cBlock.Init(pasBlocks->Get(ui)->cRect.GetLeft(), pasBlocks->Get(ui)->cRect.GetTop(), pasBlocks->Get(ui)->cRect.GetRight(), pasBlocks->Get(ui)->cRect.GetBottom());
		bAlongX = cBlock.GetWidth() >= cBlock.GetHeight();

		if (bAlongX)
		{
			iMiddle = cBlock.GetLeft();
			for (iAlley = cBlock.GetTop(); (iAlley < cBlock.GetBottom()) && (mpcLayout->GetGround(iMiddle, iAlley) != CG_Alley); iAlley++);
			cStrip.Init(cBlock.GetLeft(), cBlock.GetTop(), cBlock.GetRight(), iAlley);
			DivideStrip(&cStrip, (uint16)ui, bAlongX);
			if (iAlley < cBlock.GetBottom())
			{
				cStrip.Init(cBlock.GetLeft(), iAlley + iWidth, cBlock.GetRight(), cBlock.GetBottom());
				DivideStrip(&cStrip, (uint16)ui, bAlongX);
			}
		}
		else
		{
			iMiddle = cBlock.GetTop();
			for (iAlley = cBlock.GetLeft(); (iAlley < cBlock.GetRight()) && (mpcLayout->GetGround(iAlley, iMiddle) != CG_Alley); iAlley++);
			cStrip.Init(cBlock.GetLeft(), cBlock.GetTop(), iAlley, cBlock.GetBottom());
			DivideStrip(&cStrip, (uint16)ui, bAlongX);
			if (iAlley < cBlock.GetRight())
			{
				cStrip.Init(iAlley + iWidth, cBlock.GetTop(), cBlock.GetRight(), cBlock.GetBottom());
				DivideStrip(&cStrip, (uint16)ui, bAlongX);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A strip between two roads that is too deep for one row is two, back to
// back.  One beside an alley or the edge always has one road on a long
// side, and may have only the one, so it stays a single row.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::DivideStrip(CInt32Rect* pcRect, uint16 uiBlock, bool bAlongX)
{
	SLayoutBlock*	psBlock;
	CInt32Rect		cRow;
	int32			iDepth;
	int32			iHalf;
	bool			bWhole;

	psBlock = mpcLayout->GetBlocks()->Get(uiBlock);
	iDepth = bAlongX ? pcRect->GetHeight() : pcRect->GetWidth();
	bWhole = iDepth == (bAlongX ? psBlock->cRect.GetHeight() : psBlock->cRect.GetWidth());
	if (!bWhole || (iDepth <= msLimits.iRowDepth))
	{
		DivideRow(pcRect, uiBlock, bAlongX);
		return;
	}

	iHalf = iDepth / 2;
	if (bAlongX)
	{
		cRow.Init(pcRect->GetLeft(), pcRect->GetTop(), pcRect->GetRight(), pcRect->GetTop() + iHalf);
		DivideRow(&cRow, uiBlock, bAlongX);
		cRow.Init(pcRect->GetLeft(), pcRect->GetTop() + iHalf, pcRect->GetRight(), pcRect->GetBottom());
		DivideRow(&cRow, uiBlock, bAlongX);
	}
	else
	{
		cRow.Init(pcRect->GetLeft(), pcRect->GetTop(), pcRect->GetLeft() + iHalf, pcRect->GetBottom());
		DivideRow(&cRow, uiBlock, bAlongX);
		cRow.Init(pcRect->GetLeft() + iHalf, pcRect->GetTop(), pcRect->GetRight(), pcRect->GetBottom());
		DivideRow(&cRow, uiBlock, bAlongX);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cut along its length into as many lots as chance gives, of those the
// district's lengths allow.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::DivideRow(CInt32Rect* pcRect, uint16 uiBlock, bool bAlongX)
{
	const SLotLengths*	psLengths;
	CInt32Rect			cLot;
	int32				iLength;
	int32				iFewest;
	int32				iMost;
	int32				iLots;
	int32				iPlace;
	int32				iPiece;

	psLengths = &gasLotLengths[mpcLayout->GetBlocks()->Get(uiBlock)->eDistrict];
	iLength = bAlongX ? pcRect->GetWidth() : pcRect->GetHeight();
	iFewest = (iLength + psLengths->iMax - 1) / psLengths->iMax;
	iMost = Greater(iLength / psLengths->iMin, iFewest);

	iPlace = bAlongX ? pcRect->GetLeft() : pcRect->GetTop();
	for (iLots = mcRandom.Next(iFewest, iMost); iLots > 0; iLots--)
	{
		iPiece = GetRandomCut(&mcRandom, iLength, iLots, 0, psLengths->iMin, psLengths->iMax);
		if (bAlongX)
		{
			cLot.Init(iPlace, pcRect->GetTop(), iPlace + iPiece, pcRect->GetBottom());
		}
		else
		{
			cLot.Init(pcRect->GetLeft(), iPlace, pcRect->GetRight(), iPlace + iPiece);
		}
		mpcLayout->AddLot(&cLot, uiBlock);
		iPlace += iPiece;
		iLength -= iPiece;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanUses(void)
{
	CArrayLayoutLot*	pasLots;
	SLayoutLot*			psLot;
	size				ui;

	pasLots = mpcLayout->GetLots();
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		psLot = pasLots->Get(ui);
		psLot->eUse = PickUse(mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict);
	}
	AddMissingUses();
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		SetStoreys(pasLots->Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ELotUse CCityPlanner::PickUse(ECityDistrict eDistrict)
{
	int32	iTotal;
	int32	iPicked;
	int32	iUse;

	iTotal = 0;
	for (iUse = 0; iUse < LU_Max; iUse++)
	{
		iTotal += gasLotUseKinds[iUse].aiWeight[eDistrict];
	}
	iPicked = mcRandom.Next(0, iTotal - 1);
	for (iUse = 0; iPicked >= gasLotUseKinds[iUse].aiWeight[eDistrict]; iUse++)
	{
		iPicked -= gasLotUseKinds[iUse].aiWeight[eDistrict];
	}
	return (ELotUse)iUse;
}


//////////////////////////////////////////////////////////////////////////
//
// A city needs its power station, schools and police: where chance gave
// too few, lots in the district that has them most often are changed, of
// those whose own use can spare one.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::AddMissingUses(void)
{
	CArrayTemplate<size>	auiLots;
	CArrayLayoutLot*		pasLots;
	SLayoutLot*				psLot;
	int32					aiCount[LU_Max];
	int32					iUse;
	int32					iDistrict;
	int32					i;
	size					ui;

	pasLots = mpcLayout->GetLots();
	for (iUse = 0; iUse < LU_Max; iUse++)
	{
		aiCount[iUse] = 0;
	}
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		aiCount[pasLots->Get(ui)->eUse]++;
	}

	auiLots.Init();
	for (iUse = 0; iUse < LU_Max; iUse++)
	{
		iDistrict = 0;
		for (i = 1; i < CD_Max; i++)
		{
			iDistrict = (gasLotUseKinds[iUse].aiWeight[i] > gasLotUseKinds[iUse].aiWeight[iDistrict]) ? i : iDistrict;
		}

		auiLots.ReInit();
		for (ui = 0; (ui < pasLots->NumElements()) && (aiCount[iUse] < gasLotUseKinds[iUse].iAtLeast); ui++)
		{
			psLot = pasLots->Get(ui);
			if ((mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict == iDistrict) && (gasLotUseKinds[psLot->eUse].iAtLeast == 0))
			{
				auiLots.Add(&ui);
			}
		}
		while ((aiCount[iUse] < gasLotUseKinds[iUse].iAtLeast) && (auiLots.NumElements() > 0))
		{
			i = mcRandom.Next(0, (int32)auiLots.NumElements() - 1);
			pasLots->Get(*auiLots.Get(i))->eUse = (ELotUse)iUse;
			auiLots.RemoveAt(i);
			aiCount[iUse]++;
		}
	}
	auiLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Between the use's least and most by how near the middle the lot is,
// a quarter more or less by chance.  An arterial's frontage adds a fifth,
// and a narrow lot is kept low.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SetStoreys(SLayoutLot* psLot)
{
	const SLotUseKind*	psUse;
	int32				iX;
	int32				iY;
	int32				iAway;
	int32				iHalf;
	int32				iStoreys;
	int32				iNarrow;

	psUse = &gasLotUseKinds[psLot->eUse];
	if (psUse->iStoreysMax == 0)
	{
		psLot->iStoreys = 0;
		return;
	}

	iX = Absolute(psLot->cRect.GetLeft() + psLot->cRect.GetRight() - mpcLayout->GetWidth());
	iY = Absolute(psLot->cRect.GetTop() + psLot->cRect.GetBottom() - mpcLayout->GetDepth());
	iHalf = Greater(mpcLayout->GetWidth(), mpcLayout->GetDepth());
	iAway = Lesser(Greater(iX, iY) * 100 / iHalf, 100);

	iStoreys = psUse->iStoreysMin * 100 + (psUse->iStoreysMax - psUse->iStoreysMin) * (100 - iAway);
	iStoreys = iStoreys * mcRandom.Next(75, 125) / 100;
	iStoreys = (psLot->eFrontRoad == CG_Arterial) ? iStoreys * 6 / 5 : iStoreys;
	iStoreys = (iStoreys + 50) / 100;

	iNarrow = Lesser(psLot->cRect.GetWidth(), psLot->cRect.GetHeight());
	iStoreys = (iNarrow < 12) ? Lesser(iStoreys, 8) : iStoreys;
	iStoreys = Lesser(iStoreys, Lesser(psUse->iStoreysMax, msLimits.iStoreysMax));
	psLot->iStoreys = Greater(iStoreys, 1);
}

