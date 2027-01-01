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
#include "BaseLib/BinaryHeap.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/UnionFind.h"
#include "CityChance.h"
#include "TableRows.h"
#include "CityPlanner.h"
#include "DealerPlaces.h"
#include "LineDivider.h"
#include "SlipRoads.h"
#include "SlumDivider.h"
#include "PrisonPlanner.h"
#include "SlumPlanner.h"
#include "CityNumbers.h"


#define PLANNER_CLEAR_CELLS		10	//Two roads meeting another from opposite sides, not in line, are this far apart if they can be.
#define PLANNER_SHORT_CELLS		6	//How much shorter than its least a block may be, for streets not to overlap where they meet,
#define PLANNER_SHORTEST_CELLS	12	//and for a bus to have room between them.
#define PLANNER_BUS_CELLS		4	//What a bus needs there, with room before it and behind it.


#define PLANNER_LINE_TRIES		200	//Superblocks for the lines, before there's held to be no room for them.


#define PLANNER_SLUM_SEED			0x51B3C17A
#define PLANNER_SWEEPS			6	//How many times each block picks its district again.
#define PLANNER_INDUSTRY_APART	120	//Areas of industry are this far apart if they can be.
#define PLANNER_TALL_APART		24	//So are tall buildings,
#define PLANNER_TALL_LEAST		14	//and each is on a lot at least this wide and deep.
#define PLANNER_TALL_DEPTH		35	//None is further to the front than this, of 100.
#define PLANNER_LIGHT_STOREYS	3	//The most in the light districts,
#define PLANNER_NEAR_STOREYS	3	//and on the lots right in front of a street, which they'd hide.


//By depth, then by arterials, then by what's beside it, in the districts' order.
const SDistrictKind	gasDistrictKinds[] =
{
	{{120,	60,		12,		2,		1},		130,	{240,	130,	140,	50,		25,		5,	100}},	//Dense commerce.
	{{25,	42,		55,		50,		42},	190,	{130,	160,	130,	130,	110,	90,	100}},	//Light commerce.
	{{60,	110,	70,		14,		3},		100,	{140,	130,	220,	90,		40,		5,	100}},	//Dense housing.
	{{3,	20,		60,		100,	110},	70,		{50,	130,	90,		210,	110,	80,	100}},	//Light housing.
	{{4,	18,		34,		42,		40},	100,	{25,	110,	40,		110,	170,	320,	100}},	//Light industry.
	{{1,	22,		60,		90,		80},	100,	{0,		0,		0,		0,		0,		0,		0}},	//Industry, which is put down first.
	{{0,	0,		0,		0,		0},		100,	{0,		0,		0,		0,		0,		0,		0}},	//The slum, which is cut off one of the others.
};
static_assert(NUM_ROWS(gasDistrictKinds) == CD_Max, "A row for each district.");


//The storeys, then the weights in dense and light commerce, dense and light housing, light industry, industry and the slum.
const SLotUseKind	gasLotUseKinds[] =
{
	{0,		0,	{0,		3,	2,	7,	5,	6,	1},		0},		//Vacant.
	{0,		0,	{4,		3,	7,	9,	2,	0,	0},		2},		//Park.
	{0,		0,	{3,		7,	5,	4,	8,	6,	0},		0},		//Car park.
	{3,		5,	{52,	10,	0,	0,	4,	2,	0},		0},		//Offices.
	{2,		4,	{16,	3,	0,	0,	4,	4,	0},		2},		//Data hall.
	{3,		5,	{12,	6,	3,	0,	0,	0,	0},		1},		//Hotel.
	{1,		4,	{10,	52,	12,	10,	6,	0,	0},		0},		//Shops.
	{2,		5,	{4,		12,	64,	60,	0,	0,	0},		0},		//Apartments.
	{1,		2,	{0,		0,	4,	5,	0,	0,	0},		2},		//School.
	{1,		3,	{1,		3,	2,	2,	0,	0,	0},		1},		//Clinic.
	{2,		3,	{1,		2,	1,	1,	0,	0,	0},		1},		//Police.
	{1,		3,	{0,		0,	0,	0,	26,	50,	0},	0},		//Factory.
	{1,		2,	{0,		1,	0,	1,	45,	28,	0},	0},		//Warehouse.
	{1,		2,	{0,		0,	0,	0,	0,	4,	0},		1},		//Power station.
	{0,		0,	{0,		0,	0,	0,	0,	0,	0},		0},		//Yard: put down by the block's divider.
	{2,		5,	{0,		0,	0,	0,	0,	0,	0},		0},		//Stack: by the slum's.
	{2,		2,	{0,		0,	0,	0,	0,	0,	0},		0},		//Prison.
	{0,		0,	{0,		0,	0,	0,	0,	0,	0},		0},		//Canal, arch, undercroft and slip road: put down by the lines'.
	{0,		0,	{0,		0,	0,	0,	0,	0,	0},		0},
	{0,		0,	{0,		0,	0,	0,	0,	0,	0},		0},
	{0,		0,	{0,		0,	0,	0,	0,	0,	0},		0},
};
static_assert(NUM_ROWS(gasLotUseKinds) == LU_Max, "A row for each use.");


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
	psLimits->iBlockMin = 44;
	psLimits->iBlockMax = 92;
	psLimits->iAlleyDepth = 40;
	psLimits->iIndustryAreas = 3;
	psLimits->iIndustryPercent = 14;
	psLimits->iTallMost = 6;
	psLimits->iStoreysUsual = 5;
	psLimits->iStoreysMax = HIGHEST_STOREYS;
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
	mcSlumRandom.Init(uiSeed ^ PLANNER_SLUM_SEED);
	muiPrison = CITY_NONE;
	miCornerStreets = 0;
	macSuperblocks.Init();
	masAcross.Init();
	masDown.Init();
	mcLines.Init(pcLayout);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::Kill(void)
{
	mcLines.Kill();
	masDown.Kill();
	masAcross.Kill();
	macSuperblocks.Kill();
	mcSlumRandom.Kill();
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
	PlanLines();
	PlanStreets();
	PlanDistricts();
	PlanBlocks();
	mpcLayout->MarkCrossings();
	PlanUses();
	mpcLayout->SetDistricts();
}


//////////////////////////////////////////////////////////////////////////
//
// As few pieces as a length can be cut into, if none's longer than iMost and
// there's iGap between them.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFewestPieces(int32 iLength, int32 iMost, int32 iGap)
{
	int32	iPieces;

	iPieces = 1;
	while (iPieces * iMost + (iPieces - 1) * iGap < iLength)
	{
		iPieces++;
	}
	return iPieces;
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
	iPieces = GetFewestPieces(iLength, msLimits.iSuperblockMax, iRoad);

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
	SInt32Vec2	sAcross;
	SInt32Vec2	sDown;
	CInt32Rect	cRect;
	size		ui;
	size		uj;

	CutAxis(mpcLayout->GetWidth(), &masAcross);
	CutAxis(mpcLayout->GetDepth(), &masDown);

	for (ui = 1; ui < masDown.NumElements(); ui++)
	{
		cRect.Init(0, masDown.Get(ui - 1)->y, mpcLayout->GetWidth(), masDown.Get(ui)->x);
		mpcLayout->AddRoad(CG_Arterial, true, &cRect);
	}
	for (ui = 1; ui < masAcross.NumElements(); ui++)
	{
		cRect.Init(masAcross.Get(ui - 1)->y, 0, masAcross.Get(ui)->x, mpcLayout->GetDepth());
		mpcLayout->AddRoad(CG_Arterial, false, &cRect);
	}

	for (uj = 0; uj < masDown.NumElements(); uj++)
	{
		for (ui = 0; ui < masAcross.NumElements(); ui++)
		{
			sAcross = *masAcross.Get(ui);
			sDown = *masDown.Get(uj);
			cRect.Init(sAcross.x, sDown.x, sAcross.y, sDown.y);
			macSuperblocks.Add(&cRect);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanStreets(void)
{
	CInt32Rect		cRect;
	CInt32Rect		cFirst;
	CInt32Rect		cSecond;
	SLayoutLine*	psAlongX;
	SLayoutLine*	psAlongY;
	size			ui;

	FindCornerStreets();
	for (ui = 0; ui < macSuperblocks.NumElements(); ui++)
	{
		cRect = *macSuperblocks.Get(ui);
		psAlongX = mcLines.FindLine(&cRect, true);
		psAlongY = mcLines.FindLine(&cRect, false);
		if (mcLines.FindCorner(&cRect, &cFirst, &cSecond))
		{
			SplitAtCorner(&cRect, &cFirst, &cSecond);
		}
		else if ((psAlongX != NULL) || (psAlongY != NULL))
		{
			SplitByLines(&cRect, psAlongX, psAlongY);
		}
		else
		{
			SplitSuperblock(&cRect, false);
		}
	}
	mcLines.AddBlocks();
	mcLines.AddStations();
}


//////////////////////////////////////////////////////////////////////////
//
// Where they go, turned or not by chance.  A city that has no room for them
// has none.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanLines(void)
{
	bool	bTurned;

	if ((masAcross.NumElements() < 2) || (masDown.NumElements() < 2))
	{
		return;
	}
	bTurned = mcRandom.Next(0, 1) == 1;
	if (!PickLines(bTurned))
	{
		PickLines(!bTurned);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The railway through a column of superblocks nearer the west than the
// canal's second leg, and the canal's first through a row nearer the north
// than the motorway.  False if one has nowhere to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::PickLines(bool bTurned)
{
	CArrayTemplate<SInt32Vec2>*	pasAcross;
	CArrayTemplate<SInt32Vec2>*	pasDown;
	SInt32Vec2					sCanal;
	int32						iRailway;
	int32						iMotorway;
	int32						iFirst;
	int32						iSecond;
	int32						iTry;

	pasAcross = bTurned ? &masDown : &masAcross;
	pasDown = bTurned ? &masAcross : &masDown;
	for (iTry = 0; iTry < PLANNER_LINE_TRIES; iTry++)
	{
		iSecond = mcRandom.Next(1, (int32)pasAcross->NumElements() - 1);
		iFirst = mcRandom.Next(0, iSecond - 1);
		if (!PickPlace(pasAcross->Get(iFirst), gasLineKinds[LK_Railway].iWidth, SLIP_LENGTH, 0, &iRailway) || !PickPlace(pasAcross->Get(iSecond), gasLineKinds[LK_Canal].iWidth, SLIP_LENGTH, 0, &sCanal.x) || !CanTurn(pasAcross->Get(iSecond), sCanal.x, false))
		{
			continue;
		}
		iSecond = mcRandom.Next(1, (int32)pasDown->NumElements() - 1);
		iFirst = mcRandom.Next(0, iSecond - 1);
		if (PickPlace(pasDown->Get(iFirst), gasLineKinds[LK_Canal].iWidth, msLimits.iBlockMin, DOCK_DEPTH + DOCK_BLOCK_LEAST, &sCanal.y) && CanTurn(pasDown->Get(iFirst), sCanal.y, true) && PickPlace(pasDown->Get(iSecond), gasLineKinds[LK_Motorway].iWidth, msLimits.iBlockMin, 0, &iMotorway))
		{
			mcLines.AddLines(iRailway, sCanal, iMotorway, bTurned);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A place for a line through a superblock, that leaves on both sides a
// length that can be cut into blocks, the one at its outer end as long as
// iLeast.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::PickPlace(SInt32Vec2* psPiece, int32 iWidth, int32 iLeast, int32 iLeastAfter, int32* piPlace)
{
	CArrayTemplate<int32>	aiPlaces;
	int32					iBefore;
	int32					iAfter;
	int32					i;
	bool					bFound;

	aiPlaces.Init();
	for (i = psPiece->x + iLeast; i <= psPiece->y - iWidth - Greater(iLeast, iLeastAfter); i++)
	{
		iBefore = i - psPiece->x;
		iAfter = psPiece->y - i - iWidth;
		if (CanCut(iBefore, 0) && CanCut(iAfter, 0) && CanEnd(iBefore, iLeast) && CanEnd(iAfter, iLeast))
		{
			aiPlaces.Add(&i);
		}
	}
	bFound = aiPlaces.NumElements() > 0;
	if (bFound)
	{
		*piPlace = *aiPlaces.Get(mcRandom.Next(0, (int32)aiPlaces.NumElements() - 1));
	}
	aiPlaces.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the canal can turn there, with a street outside each of its sides
// and one block inside: before that place for the leg that comes to the
// corner, and after it, behind the basin, for the one that goes on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::CanTurn(SInt32Vec2* psPiece, int32 iPlace, bool bDocks) const
{
	int32	iWidth;
	int32	iStreet;

	iWidth = gasLineKinds[LK_Canal].iWidth;
	iStreet = gasRoadKinds[CG_Street].iWidth;
	if (bDocks)
	{
		return CanCut(iPlace - iStreet - psPiece->x, 0) && CanCut(psPiece->y - iPlace, 0) && (psPiece->y - iPlace - iWidth - DOCK_DEPTH <= msLimits.iBlockMax);
	}
	return CanCut(iPlace + iWidth - psPiece->x, 0) && CanCut(psPiece->y - iPlace - iWidth - iStreet, 0) && (iPlace - psPiece->x <= msLimits.iBlockMax);
}


//////////////////////////////////////////////////////////////////////////
//
// Streets right across a superblock and the line that's in its way, until
// what's between them is no longer than a block, on each side of the line
// that goes the same way as they do.  The first piece and the last are at
// least as long as iLeastEnd.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::CutAcross(CInt32Rect* pcRect, bool bAlongX, SLayoutLine* psLine, int32 iLeastEnd, CArrayTemplate<SInt32Vec2>* pasPieces)
{
	CArrayTemplate<SInt32Vec2>	asWaiting;
	SInt32Vec2					sPiece;
	SInt32Vec2					sNext;
	CInt32Rect					cRect;
	SInt32Vec2					sEnds;
	int32						iSplit;
	int32						iRoad;

	iRoad = gasRoadKinds[CG_Street].iWidth;
	asWaiting.Init();
	sEnds.Init(GetStart(pcRect, !bAlongX), GetEnd(pcRect, !bAlongX));
	sPiece = sEnds;
	if (psLine != NULL)
	{
		sNext.Init(GetEnd(&psLine->cRect, !bAlongX), sPiece.y);
		asWaiting.Push(&sNext);
		sPiece.y = GetStart(&psLine->cRect, !bAlongX);
	}
	asWaiting.Push(&sPiece);
	while (asWaiting.Pop(&sPiece))
	{
		if (sPiece.y - sPiece.x <= msLimits.iBlockMax)
		{
			pasPieces->Add(&sPiece);
			continue;
		}
		InitAlong(&cRect, bAlongX, GetStart(pcRect, bAlongX), GetEnd(pcRect, bAlongX), sPiece.x, sPiece.y);
		iSplit = FindSplit(&cRect, bAlongX, (sPiece.x == sEnds.x) ? iLeastEnd : 0, (sPiece.y == sEnds.y) ? iLeastEnd : 0);
		InitAlong(&cRect, bAlongX, GetStart(pcRect, bAlongX), GetEnd(pcRect, bAlongX), iSplit, iSplit + iRoad);
		mpcLayout->AddRoad(CG_Street, bAlongX, &cRect);
		sNext.Init(iSplit + iRoad, sPiece.y);
		asWaiting.Push(&sNext);
		sNext.Init(sPiece.x, iSplit);
		asWaiting.Push(&sNext);
	}
	asWaiting.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A street that comes to a line goes on over it or under it, so those that
// cross one go right through the superblock.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SplitByLines(CInt32Rect* pcRect, SLayoutLine* psAlongX, SLayoutLine* psAlongY)
{
	CArrayTemplate<SInt32Vec2>	asAcross;
	CArrayTemplate<SInt32Vec2>	asDown;
	SInt32Vec2					sPiece;
	CInt32Rect					cRect;
	size						ui;
	size						uj;

	asAcross.Init();
	asDown.Init();
	if (psAlongY != NULL)
	{
		CutAcross(pcRect, true, psAlongX, (psAlongY->eKind == LK_Motorway) ? SLIP_LENGTH : 0, &asDown);
	}
	else
	{
		sPiece.Init(pcRect->GetTop(), psAlongX->cRect.GetTop());
		asDown.Add(&sPiece);
		sPiece.Init(psAlongX->cRect.GetBottom(), pcRect->GetBottom());
		asDown.Add(&sPiece);
	}
	if (psAlongX != NULL)
	{
		CutAcross(pcRect, false, psAlongY, (psAlongX->eKind == LK_Motorway) ? SLIP_LENGTH : 0, &asAcross);
	}
	else
	{
		sPiece.Init(pcRect->GetLeft(), psAlongY->cRect.GetLeft());
		asAcross.Add(&sPiece);
		sPiece.Init(psAlongY->cRect.GetRight(), pcRect->GetRight());
		asAcross.Add(&sPiece);
	}

	for (uj = 0; uj < asDown.NumElements(); uj++)
	{
		for (ui = 0; ui < asAcross.NumElements(); ui++)
		{
			cRect.Init(asAcross.Get(ui)->x, asDown.Get(uj)->x, asAcross.Get(ui)->y, asDown.Get(uj)->y);
			SplitSuperblock(&cRect, false);
		}
	}
	asDown.Kill();
	asAcross.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The streets along the canal's turn can't be anywhere else, so where they'll be is known before any other's picked: one that meets the same
// road from across it would be laid too near to them otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::FindCornerStreets(void)
{
	CInt32Rect	cFirst;
	CInt32Rect	cSecond;
	size		ui;

	for (ui = 0; (ui < macSuperblocks.NumElements()) && (miCornerStreets == 0); ui++)
	{
		if (mcLines.FindCorner(macSuperblocks.Get(ui), &cFirst, &cSecond))
		{
			GetCornerStreets(macSuperblocks.Get(ui), &cFirst, &cSecond, macCornerStreets);
			miCornerStreets = 2;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Turns them all if the canal's first leg goes along y, so that it goes along x.  Whether it did.
//
//////////////////////////////////////////////////////////////////////////
static bool TurnCorner(CInt32Rect* pcRect, CInt32Rect* pcFirst, CInt32Rect* pcSecond)
{
	if (pcFirst->GetHeight() <= pcFirst->GetWidth())
	{
		return false;
	}
	TurnRect(pcRect);
	TurnRect(pcFirst);
	TurnRect(pcSecond);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The one along x and then the one along y, or the other way round if the canal's turned.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::GetCornerStreets(CInt32Rect* pcRect, CInt32Rect* pcFirst, CInt32Rect* pcSecond, CInt32Rect* pacStreets)
{
	CInt32Rect	cRect;
	CInt32Rect	cFirst;
	CInt32Rect	cSecond;
	bool		bTurned;
	int32		iStreet;

	cRect = *pcRect;
	cFirst = *pcFirst;
	cSecond = *pcSecond;
	bTurned = TurnCorner(&cRect, &cFirst, &cSecond);
	iStreet = gasRoadKinds[CG_Street].iWidth;
	pacStreets[0].Init(cRect.GetLeft(), cFirst.GetTop() - iStreet, cRect.GetRight(), cFirst.GetTop());
	pacStreets[1].Init(cSecond.GetRight(), cRect.GetTop(), cSecond.GetRight() + iStreet, cRect.GetBottom());
	if (bTurned)
	{
		TurnRect(&pacStreets[0]);
		TurnRect(&pacStreets[1]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the canal turns, streets go along the outside of both its legs, so
// none has to end at the water, and inside there's the block that has the
// basin.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SplitAtCorner(CInt32Rect* pcRect, CInt32Rect* pcFirst, CInt32Rect* pcSecond)
{
	CInt32Rect	acBlocks[4];
	CInt32Rect	acStreets[2];
	CInt32Rect	cRect;
	CInt32Rect	cFirst;
	CInt32Rect	cSecond;
	bool		bTurned;
	int32		iStreet;
	int32		i;

	cRect = *pcRect;
	cFirst = *pcFirst;
	cSecond = *pcSecond;
	bTurned = TurnCorner(&cRect, &cFirst, &cSecond);

	iStreet = gasRoadKinds[CG_Street].iWidth;
	GetCornerStreets(pcRect, pcFirst, pcSecond, acStreets);
	acBlocks[0].Init(cRect.GetLeft(), cRect.GetTop(), cSecond.GetRight(), cFirst.GetTop() - iStreet);
	acBlocks[1].Init(cSecond.GetRight() + iStreet, cRect.GetTop(), cRect.GetRight(), cFirst.GetTop() - iStreet);
	acBlocks[2].Init(cSecond.GetRight() + iStreet, cFirst.GetTop(), cRect.GetRight(), cRect.GetBottom());
	acBlocks[3].Init(cRect.GetLeft(), cSecond.GetTop(), cSecond.GetLeft(), cRect.GetBottom());
	for (i = 0; i < 2; i++)
	{
		mpcLayout->AddRoad(CG_Street, (i == 0) != bTurned, &acStreets[i]);
	}
	for (i = 0; i < 4; i++)
	{
		if (bTurned)
		{
			TurnRect(&acBlocks[i]);
		}
		SplitSuperblock(&acBlocks[i], i == 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a length can be cut so that the block at its end is as long as
// iLeast.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::CanEnd(int32 iLength, int32 iLeast) const
{
	return (iLength >= iLeast) && ((iLength <= msLimits.iBlockMax) || (iLength >= iLeast + gasRoadKinds[CG_Street].iWidth + msLimits.iBlockMin));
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
	iPieces = GetFewestPieces(iLength, msLimits.iBlockMax, iRoad);
	return iPieces * (msLimits.iBlockMin - iShort) + (iPieces - 1) * iRoad <= iLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The longer side is cut first, and what that leaves is cut in its turn,
// so a street ends at the streets cut before it.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SplitSuperblock(CInt32Rect* pcRect, bool bDocks)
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
		if (GetBreadth(&cRect, bAlongX) <= msLimits.iBlockMax)
		{
			AddBlock(&cRect, bDocks);
			continue;
		}

		iSplit = FindSplit(&cRect, bAlongX, 0, 0);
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
// a street opposite, blocks a little shorter are let in, and shorter again
// where a bus still hasn't room between the two: it'd wait there for ever.
// Each side can be asked to be longer than a block has to be.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::FindSplit(CInt32Rect* pcRect, bool bAlongX, int32 iLeastBefore, int32 iLeastAfter)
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
	iStart = GetStart(pcRect, !bAlongX);
	iLength = GetBreadth(pcRect, bAlongX);
	for (iShort = 0; (iShort <= PLANNER_SHORTEST_CELLS) && (iMost < ((iShort > PLANNER_SHORT_CELLS) ? PLANNER_BUS_CELLS : iRoad)); iShort += PLANNER_SHORT_CELLS)
	{
		for (iFirst = msLimits.iBlockMin - iShort; iFirst <= iLength - iRoad - msLimits.iBlockMin + iShort; iFirst++)
		{
			if (!CanEnd(iFirst, iLeastBefore) || !CanEnd(iLength - iRoad - iFirst, iLeastAfter) || !CanCut(iFirst, iShort) || !CanCut(iLength - iRoad - iFirst, iShort))
			{
				continue;
			}
			if ((iShort > 0) && CanCut(iFirst, iShort - PLANNER_SHORT_CELLS) && CanCut(iLength - iRoad - iFirst, iShort - PLANNER_SHORT_CELLS))
			{
				continue;	//It has been looked at.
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
// Whether a street along the canal's turn is there or will be, and which.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::IsCornerStreet(int32 x, int32 y, CInt32Rect* pcStreet)
{
	int32	i;

	for (i = 0; i < miCornerStreets; i++)
	{
		if (macCornerStreets[i].ContainsPoint(x, y))
		{
			*pcStreet = macCornerStreets[i];
			return true;
		}
	}
	return false;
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
	SLayoutRoad*	psRoad;
	CInt32Rect		cStreet;
	int32			iWidth;
	int32			iRoad;
	int32			i;
	int32			iPlace;
	int32			iClear;

	psRoad = mpcLayout->GetRoadAt(x, y);
	if (psRoad == NULL)
	{
		return PLANNER_CLEAR_CELLS;
	}

	//The row of cells on the road's other side.
	iWidth = gasRoadKinds[psRoad->eKind].iWidth;
	x += iStepX * iWidth;
	y += iStepY * iWidth;
	iRoad = gasRoadKinds[CG_Street].iWidth;
	iClear = PLANNER_CLEAR_CELLS;
	for (i = -PLANNER_CLEAR_CELLS; i < iRoad + PLANNER_CLEAR_CELLS; i++)
	{
		psRoad = (iStepX != 0) ? mpcLayout->GetRoadAt(x, y + i) : mpcLayout->GetRoadAt(x + i, y);
		if (psRoad != NULL)
		{
			cStreet = psRoad->cRect;
		}
		if ((psRoad != NULL) || IsCornerStreet((iStepX != 0) ? x : x + i, (iStepX != 0) ? y + i : y, &cStreet))
		{
			iPlace = (iStepX != 0) ? cStreet.GetTop() : cStreet.GetLeft();
			if (((psRoad != NULL) && (psRoad->eKind != CG_Street)) || (iPlace != ((iStepX != 0) ? y : x)))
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
void CCityPlanner::AddBlock(CInt32Rect* pcRect, bool bDocks)
{
	SLayoutBlock*	psBlock;

	psBlock = mpcLayout->AddBlock(pcRect, LK_None, CITY_NONE);
	psBlock->bArterial = RoadRunsBeside(pcRect, CG_Arterial);
	psBlock->bDocks = bDocks;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the block's sides is on a road of that kind.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::RoadRunsBeside(CInt32Rect* pcRect, ECityGround eKind)
{
	SLayoutRoad*	psRoad;
	SInt32Vec2		sStep;
	int32			iSide;
	int32			x;
	int32			y;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		x = (sStep.x > 0) ? pcRect->GetRight() : (pcRect->GetLeft() + sStep.x);
		y = (sStep.y > 0) ? pcRect->GetBottom() : (pcRect->GetTop() + sStep.y);
		psRoad = mpcLayout->GetRoadAt(x, y);
		if ((psRoad != NULL) && (psRoad->eKind == eKind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Once their districts are known, as each kind's are divided differently.
// The slum has a divider of its own, and a prison takes all of its block.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanBlocks(void)
{
	CBlockDivider	cDivider;
	CLineDivider	cLines;
	CSlumDivider	cSlums;
	size			ui;
	uint16			uiLot;

	cDivider.Init(mpcLayout, &mcRandom);
	cLines.Init(mpcLayout, &mcRandom);
	cSlums.Init(mpcLayout, &mcSlumRandom);
	for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
	{
		if (mpcLayout->GetBlocks()->Get(ui)->eLine != LK_None)
		{
			cLines.Divide((uint16)ui);
		}
	}
	for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
	{
		if (mpcLayout->GetBlocks()->Get(ui)->eDistrict == CD_Slum)
		{
			cSlums.Divide((uint16)ui);
		}
		else if (ui == muiPrison)
		{
			uiLot = mpcLayout->AddLot(&mpcLayout->GetBlocks()->Get(ui)->cRect, (uint16)ui);
			mpcLayout->GetLots()->Get(uiLot)->eUse = LU_Prison;
		}
		else if (mpcLayout->GetBlocks()->Get(ui)->eLine == LK_None)
		{
			cDivider.Divide((uint16)ui, msLimits.iAlleyDepth);
		}
	}
	cSlums.Kill();
	cLines.Kill();
	cDivider.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far to the front the middle of it is: 0 at the city's back corner,
// 100 at the one nearest to whoever looks at it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::GetDepthPercent(CInt32Rect* pcRect)
{
	return (pcRect->GetLeft() + pcRect->GetRight() + pcRect->GetTop() + pcRect->GetBottom()) * 50 / (mpcLayout->GetWidth() + mpcLayout->GetDepth());
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the lengths for each depth, the depth being between two of them.
//
//////////////////////////////////////////////////////////////////////////
int32 GetDepthWeight(ECityDistrict eDistrict, int32 iPercent)
{
	const int32*	piDepths;
	int32			iStep;
	int32			iPart;

	piDepths = gasDistrictKinds[eDistrict].aiDepths;
	iPercent = iPercent * (DISTRICT_DEPTHS - 1);
	iStep = Lesser(iPercent / 100, DISTRICT_DEPTHS - 2);
	iPart = iPercent - iStep * 100;
	return (piDepths[iStep] * (100 - iPart) + piDepths[iStep + 1] * iPart) / 100;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the middles of it and a block of industry are nearer than iApart.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPlanner::IsNearIndustry(CInt32Rect* pcRect, int32 iApart)
{
	SLayoutBlock*	psBlock;
	int32			iX;
	int32			iY;
	size			ui;

	for (ui = 0; ui < mpcLayout->GetBlocks()->NumElements(); ui++)
	{
		psBlock = mpcLayout->GetBlocks()->Get(ui);
		iX = Absolute(psBlock->cRect.GetLeft() + psBlock->cRect.GetRight() - pcRect->GetLeft() - pcRect->GetRight()) / 2;
		iY = Absolute(psBlock->cRect.GetTop() + psBlock->cRect.GetBottom() - pcRect->GetTop() - pcRect->GetBottom()) / 2;
		if ((psBlock->eDistrict == CD_Industry) && (iX + iY < iApart))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A block for a new area of industry to grow from, by its weight, or -1 if
// there's none that far from the areas there are.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPlanner::PickIndustryBlock(int32 iApart)
{
	CArrayTemplate<int32>	aiWeights;
	SLayoutBlock*			psBlock;
	int32					iWeight;
	int32					iTotal;
	int32					i;

	aiWeights.Init();
	for (i = 0; i < (int32)mpcLayout->GetBlocks()->NumElements(); i++)
	{
		psBlock = mpcLayout->GetBlocks()->Get(i);
		iWeight = GetDepthWeight(CD_Industry, GetDepthPercent(&psBlock->cRect));
		iWeight = ((psBlock->eDistrict != CD_Max) || (psBlock->eLine != LK_None) || IsNearIndustry(&psBlock->cRect, iApart)) ? 0 : iWeight;
		aiWeights.Add(&iWeight);
	}

	iTotal = SumWeights(aiWeights.GetData(), aiWeights.NumElements());
	i = (iTotal > 0) ? (int32)PickWeighted(aiWeights.GetData(), aiWeights.NumElements(), mcRandom.Next(0, iTotal - 1)) : -1;
	aiWeights.Kill();
	return i;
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
// Gives blocks to industry, the nearest to its seed first, until it has
// iCells of ground.  A step between blocks costs their distance apart, as
// much as 40% more or less by chance.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::GrowIndustry(size uiSeed, int64 iCells)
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
	sCost.iCost = 0;
	sCost.uiBlock = uiSeed;
	BinaryHeapPush(&asHeap, &sCost, BlockCostLess);
	while ((iCells > 0) && (asHeap.NumElements() > 0))
	{
		BinaryHeapPop(&asHeap, &sCost, BlockCostLess);
		psBlock = pasBlocks->Get(sCost.uiBlock);
		if (psBlock->eDistrict != CD_Max)
		{
			continue;
		}
		psBlock->eDistrict = CD_Industry;
		iCells -= psBlock->cRect.GetArea();

		for (ui = 0; ui < pasBlocks->NumElements(); ui++)
		{
			psNext = pasBlocks->Get(ui);
			if ((psNext->eDistrict == CD_Max) && AreNeighbours(sCost.uiBlock, ui))
			{
				iDistance = Absolute((psNext->cRect.GetLeft() + psNext->cRect.GetRight()) - (psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()));
				iDistance += Absolute((psNext->cRect.GetTop() + psNext->cRect.GetBottom()) - (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()));
				sNext.iCost = sCost.iCost + iDistance * mcRandom.Next(6, 14);
				sNext.uiBlock = ui;
				BinaryHeapPush(&asHeap, &sNext, BlockCostLess);
			}
		}
	}
	asHeap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Any kind but industry, by the weights for where the block is and what its
// neighbours are now.  One without a district yet counts for nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PickDistrict(size uiBlock)
{
	CArrayLayoutBlock*	pasBlocks;
	SLayoutBlock*		psBlock;
	int64				aiWeights[CD_Industry];
	int64				iTotal;
	int64				iPicked;
	int32				iKind;
	int32				iPercent;
	size				ui;

	pasBlocks = mpcLayout->GetBlocks();
	psBlock = pasBlocks->Get(uiBlock);
	iPercent = GetDepthPercent(&psBlock->cRect);
	for (iKind = 0; iKind < CD_Industry; iKind++)
	{
		aiWeights[iKind] = GetDepthWeight((ECityDistrict)iKind, iPercent) * 1000;
		aiWeights[iKind] = psBlock->bArterial ? aiWeights[iKind] * gasDistrictKinds[iKind].iArterial / 100 : aiWeights[iKind];
	}
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		if ((ui != uiBlock) && (pasBlocks->Get(ui)->eDistrict != CD_Max) && AreNeighbours(uiBlock, ui))
		{
			for (iKind = 0; iKind < CD_Industry; iKind++)
			{
				aiWeights[iKind] = aiWeights[iKind] * gasDistrictKinds[iKind].aiBeside[pasBlocks->Get(ui)->eDistrict] / 100;
			}
		}
	}

	iTotal = 0;
	for (iKind = 0; iKind < CD_Industry; iKind++)
	{
		aiWeights[iKind]++;
		iTotal += aiWeights[iKind];
	}
	iPicked = iTotal * mcRandom.Next(0, 9999) / 10000;		//They're too large to be PickWeighted's.
	for (iKind = 0; iPicked >= aiWeights[iKind]; iKind++)
	{
		iPicked -= aiWeights[iKind];
	}
	psBlock->eDistrict = (ECityDistrict)iKind;
}


//////////////////////////////////////////////////////////////////////////
//
// Industry has a small city's place in it only if there's room for the
// rest as well.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::PlanDistricts(void)
{
	CArrayLayoutBlock*	pasBlocks;
	int64				iCells;
	int32				iAreas;
	int32				iArea;
	int32				iPicked;
	int32				iSweep;
	size				ui;

	pasBlocks = mpcLayout->GetBlocks();
	iCells = 0;
	for (ui = 0; ui < pasBlocks->NumElements(); ui++)
	{
		iCells += pasBlocks->Get(ui)->cRect.GetArea();
		pasBlocks->Get(ui)->eDistrict = pasBlocks->Get(ui)->bDocks ? CD_LightIndustry : CD_Max;
	}

	iAreas = (pasBlocks->NumElements() > CD_Max) ? mcRandom.Next(1, msLimits.iIndustryAreas) : 0;
	for (iArea = 0; iArea < iAreas; iArea++)
	{
		iPicked = PickIndustryBlock(PLANNER_INDUSTRY_APART);
		if (iPicked != -1)
		{
			GrowIndustry((size)iPicked, iCells * msLimits.iIndustryPercent / (100 * iAreas));
		}
	}

	for (iSweep = 0; iSweep < PLANNER_SWEEPS; iSweep++)
	{
		for (ui = 0; ui < pasBlocks->NumElements(); ui++)
		{
			if ((pasBlocks->Get(ui)->eDistrict != CD_Industry) && !pasBlocks->Get(ui)->bDocks)
			{
				PickDistrict(ui);
			}
		}
	}
	PlanSlums(mpcLayout, &mcSlumRandom);
	muiPrison = PlanPrison(mpcLayout, &mcSlumRandom);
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
		psLot->eUse = (psLot->eUse >= LU_Yard) ? psLot->eUse : PickUse(psLot);
	}
	AddMissingUses();
	MoveToStreets();
	ShowStations();
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		SetStoreys(pasLots->Get(ui));
	}
	RaiseTall();
	PlaceCarDealers(mpcLayout);
}


//////////////////////////////////////////////////////////////////////////
//
// What's open is likelier at the front of its block, where a building would
// stand before the rest.
//
//////////////////////////////////////////////////////////////////////////
ELotUse CCityPlanner::PickUse(SLayoutLot* psLot)
{
	SLayoutBlock*	psBlock;
	int32			aiWeights[LU_Max];
	int32			iUse;
	bool			bFront;

	psBlock = mpcLayout->GetBlockOf(psLot);
	bFront = (psLot->cRect.GetRight() == psBlock->cRect.GetRight()) || (psLot->cRect.GetBottom() == psBlock->cRect.GetBottom());
	for (iUse = 0; iUse < LU_Max; iUse++)
	{
		aiWeights[iUse] = gasLotUseKinds[iUse].aiWeight[psBlock->eDistrict];
		aiWeights[iUse] *= (bFront && (gasLotUseKinds[iUse].iStoreysMax == 0)) ? 2 : 1;
	}
	return (ELotUse)PickWeighted(aiWeights, LU_Max, mcRandom.Next(0, SumWeights(aiWeights, LU_Max) - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles only get to a car park, a police station or a clinic from a street, so one by an alley changes places with the nearest
// vacant lot that's by a street.  If there's none a car park's vacant too.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::MoveToStreets(void)
{
	CArrayLayoutLot*	pasLots;
	SLayoutLot*			psLot;
	SLayoutLot*			psOther;
	SLayoutLot*			psBest;
	size				ui;
	size				uiOther;
	int32				iFar;
	int32				iBest;

	pasLots = mpcLayout->GetLots();
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		psLot = pasLots->Get(ui);
		if (((psLot->eUse != LU_CarPark) && (psLot->eUse != LU_Police) && (psLot->eUse != LU_Clinic)) || (psLot->eFrontRoad <= CG_Street))
		{
			continue;
		}
		psBest = NULL;
		iBest = INT32_MAX;
		for (uiOther = 0; uiOther < pasLots->NumElements(); uiOther++)
		{
			psOther = pasLots->Get(uiOther);
			iFar = GetLotsApart(psOther, psLot);
			if ((psOther->eUse == LU_Vacant) && (psOther->eFrontRoad <= CG_Street) && (iFar < iBest))
			{
				psBest = psOther;
				iBest = iFar;
			}
		}
		if (psBest != NULL)
		{
			psBest->eUse = psLot->eUse;
			psLot->eUse = LU_Vacant;
		}
		else if (psLot->eUse == LU_CarPark)
		{
			psLot->eUse = LU_Vacant;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A police station has the law's star over its door, so it's on a street that's on a side of it that's seen, and faces that.  One that
// isn't changes places with the nearest lot that is, of a use that the city can have any number of, but not
// with shops: whoever has no kitchen near those eats there.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::ShowStations(void)
{
	CArrayLayoutLot*	pasLots;
	SLayoutLot*			psLot;
	SLayoutLot*			psOther;
	SLayoutLot*			psBest;
	ECitySide			eSide;
	ECityGround			eRoad;
	size				ui;
	size				uiOther;
	int32				iFar;
	int32				iBest;

	pasLots = mpcLayout->GetLots();
	for (ui = 0; ui < pasLots->NumElements(); ui++)
	{
		psLot = pasLots->Get(ui);
		if (psLot->eUse != LU_Police)
		{
			continue;
		}
		psBest = NULL;
		iBest = INT32_MAX;
		for (uiOther = 0; uiOther < pasLots->NumElements(); uiOther++)
		{
			psOther = pasLots->Get(uiOther);
			iFar = GetLotsApart(psOther, psLot);
			if ((iFar < iBest) && ((psOther == psLot) || ((psOther->eUse < LU_Yard) && (psOther->eUse != LU_Shops) && (gasLotUseKinds[psOther->eUse].iAtLeast == 0))) && mpcLayout->FindFront(&psOther->cRect, SEEN_SIDES, &eSide, &eRoad) && (eRoad <= CG_Street))
			{
				psBest = psOther;
				iBest = iFar;
			}
		}
		if (psBest != NULL)
		{
			psLot->eUse = psBest->eUse;
			psBest->eUse = LU_Police;
			mpcLayout->FindFront(&psBest->cRect, SEEN_SIDES, &psBest->eFront, &psBest->eFrontRoad);
		}
	}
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
	bool					abTried[CD_Max];
	int32					aiCount[LU_Max];
	int32					iUse;
	int32					iDistrict;
	int32					iTry;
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
		memset(abTried, 0, sizeof(abTried));
		for (iTry = 0; (iTry < CD_Max) && (aiCount[iUse] < gasLotUseKinds[iUse].iAtLeast); iTry++)
		{
			iDistrict = CD_Max;
			for (i = 0; i < CD_Max; i++)
			{
				if (!abTried[i] && ((iDistrict == CD_Max) || (gasLotUseKinds[iUse].aiWeight[i] > gasLotUseKinds[iUse].aiWeight[iDistrict])))
				{
					iDistrict = i;
				}
			}
			abTried[iDistrict] = true;

			auiLots.ReInit();
			for (ui = 0; ui < pasLots->NumElements(); ui++)
			{
				psLot = pasLots->Get(ui);
				if ((mpcLayout->GetDistrictOf(psLot) == iDistrict) && (gasLotUseKinds[psLot->eUse].iAtLeast == 0) && (psLot->eUse < LU_Yard))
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
	}
	auiLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Between the use's least and most by how far back the lot is in the city
// and in its block, a quarter more or less by chance.  The light districts
// are kept low, and so is a lot right in front of a street.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::SetStoreys(SLayoutLot* psLot)
{
	const SLotUseKind*	psUse;
	SLayoutBlock*		psBlock;
	int32				iMost;
	int32				iIn;
	int32				iBack;
	int32				iStoreys;
	bool				bLight;

	psUse = &gasLotUseKinds[psLot->eUse];
	if (psUse->iStoreysMax == 0)
	{
		psLot->iStoreys = (psLot->eUse == LU_Arch) ? 1 : 0;	//As high as the railway's deck.
		return;
	}

	psBlock = mpcLayout->GetBlockOf(psLot);
	iIn = (psLot->cRect.GetLeft() + psLot->cRect.GetRight() - 2 * psBlock->cRect.GetLeft()) * 25 / psBlock->cRect.GetWidth();
	iIn += (psLot->cRect.GetTop() + psLot->cRect.GetBottom() - 2 * psBlock->cRect.GetTop()) * 25 / psBlock->cRect.GetHeight();
	iBack = 100 - (GetDepthPercent(&psLot->cRect) * 60 + iIn * 40) / 100;

	bLight = (psBlock->eDistrict == CD_LightCommerce) || (psBlock->eDistrict == CD_LightHousing) || (psBlock->eDistrict == CD_LightIndustry);
	iMost = Lesser(psUse->iStoreysMax, bLight ? PLANNER_LIGHT_STOREYS : msLimits.iStoreysUsual);
	iMost = ((psLot->cRect.GetLeft() == psBlock->cRect.GetLeft()) || (psLot->cRect.GetTop() == psBlock->cRect.GetTop())) ? Lesser(iMost, PLANNER_NEAR_STOREYS) : iMost;
	iStoreys = psUse->iStoreysMin * 100 + (psUse->iStoreysMax - psUse->iStoreysMin) * iBack;
	iStoreys = (iStoreys * mcRandom.Next(75, 125) / 100 + 50) / 100;
	psLot->iStoreys = Greater(Lesser(iStoreys, iMost), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The few tall buildings, on the lots furthest back of those that are big
// enough, and each lower than the last.
//
//////////////////////////////////////////////////////////////////////////
void CCityPlanner::RaiseTall(void)
{
	CArrayTemplate<size>	auiTall;
	CArrayLayoutLot*		pasLots;
	SLayoutLot*				psLot;
	SLayoutLot*				psTall;
	size					uiBest;
	size					ui;
	size					uj;
	int32					iTall;
	int32					iBest;
	int32					iBack;
	bool					bFits;

	pasLots = mpcLayout->GetLots();
	auiTall.Init();
	for (iTall = 0; iTall < msLimits.iTallMost; iTall++)
	{
		uiBest = pasLots->NumElements();
		iBest = 0;
		for (ui = 0; ui < pasLots->NumElements(); ui++)
		{
			psLot = pasLots->Get(ui);
			iBack = psLot->cRect.GetLeft() + psLot->cRect.GetTop();
			bFits = (psLot->eUse == LU_Offices) || (psLot->eUse == LU_Hotel) || (psLot->eUse == LU_Apartments);
			bFits = bFits && (GetShortSide(&psLot->cRect) >= PLANNER_TALL_LEAST);
			bFits = bFits && (GetDepthPercent(&psLot->cRect) < PLANNER_TALL_DEPTH) && ((uiBest == pasLots->NumElements()) || (iBack < iBest));
			for (uj = 0; bFits && (uj < auiTall.NumElements()); uj++)
			{
				psTall = pasLots->Get(*auiTall.Get(uj));
				bFits = GetLotsApart(psTall, psLot) >= PLANNER_TALL_APART;
			}
			if (bFits)
			{
				uiBest = ui;
				iBest = iBack;
			}
		}
		if (uiBest == pasLots->NumElements())
		{
			break;
		}
		auiTall.Add(&uiBest);
		pasLots->Get(uiBest)->iStoreys = msLimits.iStoreysMax - (msLimits.iStoreysMax - msLimits.iStoreysUsual) * iTall / msLimits.iTallMost;
	}
	auiTall.Kill();
}

