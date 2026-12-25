/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BuildingBuilder.h"
#include "CityTraffic.h"
#include "GroundMaker.h"
#include "LineBuilder.h"
#include "LineFittings.h"
#include "VehicleColours.h"


#define LINE_CHANCES		1100	//What GetChance is asked for from here on.
#define BARGE_PIECE			2		//Game cells each way.
#define BARGE_HOLDS_MOST	3
#define BARGE_EVERY			24		//Game cells along the canal, and at the docks.
#define DOCK_BARGE_EVERY	13
#define CRANE_EVERY			11
#define PARKED_EVERY		2


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.  Everything's been built, and no other props are there.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::Init(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::Kill(void)
{
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitAll(void)
{
	SLayoutLot*		psLot;
	SLayoutBlock*	psBlock;
	size			ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		psBlock = mpcLayout->GetBlocks()->Get(psLot->uiBlock);
		if (psLot->eUse == LU_Canal)
		{
			MoorAll(psLot, psBlock->bDocks);
		}
		else if (psLot->eUse == LU_Undercroft)
		{
			ParkUnder(psLot, mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX);
		}
	}
	PutCranes();
	for (ui = 0; ui < mpcLayout->GetStations()->NumElements(); ui++)
	{
		FitStation(mpcLayout->GetStations()->Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Barges along both sides of a stretch of water, which is longer than it's
// wide.  Where they're against each other's ends the second isn't there.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::MoorAll(SLayoutLot* psLot, bool bDocks)
{
	SInt32Vec2	sCell;
	ECitySide	eBow;
	bool		bAlongX;
	int32		iLength;
	int32		iWidth;
	int32		iAlong;
	int32		iAcross;
	int32		iEvery;
	int32		iSide;
	int32		iHolds;
	int32		iPick;

	bAlongX = psLot->cRect.GetWidth() >= psLot->cRect.GetHeight();
	iLength = bAlongX ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
	iWidth = bAlongX ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	iEvery = bDocks ? DOCK_BARGE_EVERY : BARGE_EVERY;
	for (iSide = 0; iSide < 2; iSide++)
	{
		iAcross = (iSide == 0) ? 0 : iWidth - BARGE_PIECE;
		for (iAlong = 1; iAlong < iLength; iAlong += iEvery)
		{
			sCell.x = psLot->cRect.GetLeft() + (bAlongX ? iAlong : iAcross);
			sCell.y = psLot->cRect.GetTop() + (bAlongX ? iAcross : iAlong);
			iPick = GetChance(sCell.x, sCell.y, LINE_CHANCES);
			if (iPick >= (bDocks ? 80 : 34))
			{
				continue;
			}
			sCell.x += bAlongX ? iPick % 3 : 0;
			sCell.y += bAlongX ? 0 : iPick % 3;
			eBow = bAlongX ? CS_East : CS_South;
			eBow = (GetChance(sCell.x, sCell.y, LINE_CHANCES + 1) < 50) ? GetOppositeSide(eBow) : eBow;
			iPick = GetChance(sCell.x, sCell.y, LINE_CHANCES + 2);
			for (iHolds = 1 + iPick % BARGE_HOLDS_MOST; (iHolds > 0) && !Moor(sCell, eBow, iHolds, (iPick < 55) ? PR_BargeHold : PR_BargeScrap); iHolds--)
			{
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A stern, holds and a bow, from the cell at its north west.  As they're
// modelled they go east.  False if there isn't room for all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::Moor(SInt32Vec2 sCell, ECitySide eBow, int32 iHolds, uint16 uiHold)
{
	SInt32Vec2	sPiece;
	uint16		uiProp;
	uint8		uiTurn;
	bool		bAlongX;
	bool		bFirstIsStern;
	int32		iPieces;
	int32		i;
	int32		x;
	int32		y;

	iPieces = iHolds + 2;
	bAlongX = (eBow == CS_East) || (eBow == CS_West);
	bFirstIsStern = (eBow == CS_East) || (eBow == CS_South);
	uiTurn = (uint8)((eBow + 3) & 3);
	for (y = 0; y < (bAlongX ? 1 : iPieces) * BARGE_PIECE; y++)
	{
		for (x = 0; x < (bAlongX ? iPieces : 1) * BARGE_PIECE; x++)
		{
			if (!IsOpenWater(sCell.x + x, sCell.y + y))
			{
				return false;
			}
		}
	}

	for (i = 0; i < iPieces; i++)
	{
		sPiece.Init(sCell.x + (bAlongX ? i * BARGE_PIECE : 0), sCell.y + (bAlongX ? 0 : i * BARGE_PIECE));
		uiProp = uiHold;
		if ((i == 0) || (i == iPieces - 1))
		{
			uiProp = ((i == 0) == bFirstIsStern) ? PR_BargeStern : PR_BargeBow;
		}
		mcPlacer.PutThing(sPiece.x, sPiece.y, mpcGrid->GetGroundHeight(sPiece.x, sPiece.y) + PROP_FOOT, uiProp, uiTurn);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::IsOpenWater(int32 x, int32 y)
{
	SCityProp*	psProp;
	bool		bDocks;

	return IsCanalWater(mpcLayout, x, y, &bDocks) && (mpcGrid->GetProps(x, y, &psProp) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// On the docks' quays, each with its back to them and its jib over the
// water.  There's still a way past behind it.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutCranes(void)
{
	SInt32Vec2	sStep;
	bool		bDocks;
	int32		iSide;
	int32		iAlong;
	int32		x;
	int32		y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (mpcLayout->GetGround(x, y) == CG_Alley); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				iAlong = (sStep.x == 0) ? x : y;
				if ((iAlong % CRANE_EVERY != 0) || !IsCanalWater(mpcLayout, x + sStep.x, y + sStep.y, &bDocks) || !bDocks)
				{
					continue;
				}

				//Modelled with its jib to the east, on two game cells each way and with the jib over a third.
				if ((mpcLayout->GetGround(x + sStep.x * -1, y + sStep.y * -1) == CG_Alley) && (mpcLayout->GetGround(x + Absolute(sStep.y), y + Absolute(sStep.x)) == CG_Alley) &&
					IsCanalWater(mpcLayout, x + sStep.x + Absolute(sStep.y), y + sStep.y + Absolute(sStep.x), &bDocks))
				{
					mcPlacer.PutThing(x - Absolute(sStep.x), y - Absolute(sStep.y), mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, PR_DockCrane, (uint8)((iSide + 3) & 3));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle may stand there: it's ground of that lot with no pier
// on it and nothing else.
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::IsClear(int32 x, int32 y, size uiLot)
{
	SCityProp*	psProp;

	return mpcLayout->IsInside(x, y) && (mpcLayout->GetCell(x, y)->uiLot == uiLot) && (mpcGrid->GetProps(x, y, &psProp) == 0) &&
		(mpcGrid->GetPatternKind(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2, mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE) == FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the bays under the motorway are where vehicles are left, side by
// side along both edges with their noses out.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::ParkUnder(SLayoutLot* psLot, bool bAlongX)
{
	static const uint8	auiKinds[] = {VK_Car, VK_Car, VK_Saloon, VK_Saloon, VK_Van, VK_Van, VK_Van, VK_Truck};
	SInt32Vec2			sNose;
	SInt32Vec2			sStep;
	ECitySide			eOut;
	size				uiLot;
	uint8				uiKind;
	int32				iLength;
	int32				iWidth;
	int32				iAlong;
	int32				iAcross;
	int32				iEdge;

	uiLot = mpcLayout->GetCell(psLot->cRect.GetLeft(), psLot->cRect.GetTop())->uiLot;
	if (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), LINE_CHANCES + 10) >= 45)
	{
		return;
	}
	iLength = bAlongX ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
	iWidth = bAlongX ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	for (iEdge = 0; iEdge < 2; iEdge++)
	{
		eOut = bAlongX ? ((iEdge == 0) ? CS_North : CS_South) : ((iEdge == 0) ? CS_West : CS_East);
		sStep = GetSideStep(eOut);
		iAcross = (iEdge == 0) ? 0 : iWidth - 1;
		for (iAlong = 1; iAlong < iLength - 1; iAlong += PARKED_EVERY)
		{
			sNose.x = psLot->cRect.GetLeft() + (bAlongX ? iAlong : iAcross);
			sNose.y = psLot->cRect.GetTop() + (bAlongX ? iAcross : iAlong);
			if ((GetChance(sNose.x, sNose.y, LINE_CHANCES + 11) < 62) && IsClear(sNose.x, sNose.y, uiLot) && IsClear(sNose.x - sStep.x, sNose.y - sStep.y, uiLot))
			{
				uiKind = auiKinds[GetChance(sNose.x, sNose.y, LINE_CHANCES + 12) % sizeof(auiKinds)];
				mpcGrid->PutVehicle(sNose.x, sNose.y, mpcGrid->GetGroundLevel(sNose.x, sNose.y), uiKind, PickVehicleColour(uiKind, GetChance(sNose.x, sNose.y, LINE_CHANCES + 13) * 9 / 10), eOut);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the back of both platforms.  A post of the roof's may be where
// something would go, and then it's a cell further on.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitStation(SLayoutStation* psStation)
{
	static const uint16	auiThings[] = {PR_PlatformSign, PR_ParkBench, PR_VendingMachine, PR_ParkBench, PR_PlatformSign};
	SInt32Vec2			sCell;
	ECitySide			eBack;
	bool				bAlongX;
	int32				iLength;
	int32				iHeight;
	int32				iThing;
	int32				iThings;
	int32				iAlong;
	int32				iTry;
	int32				i;

	bAlongX = mpcLayout->GetLines()->Get(psStation->uiLine)->bAlongX;
	iLength = bAlongX ? psStation->cRect.GetWidth() : psStation->cRect.GetHeight();
	iHeight = GROUND_LOWEST + gasLineKinds[LK_Railway].iHeight + PLATFORM_Z;
	iThings = sizeof(auiThings) / sizeof(uint16);
	for (i = 0; i < 2; i++)
	{
		eBack = bAlongX ? ((i == 0) ? CS_North : CS_South) : ((i == 0) ? CS_West : CS_East);
		for (iThing = 0; iThing < iThings; iThing++)
		{
			iAlong = (iThing + 1) * iLength / (iThings + 1);
			for (iTry = 0; iTry < 3; iTry++)
			{
				sCell.x = bAlongX ? psStation->cRect.GetLeft() + iAlong + iTry : ((i == 0) ? psStation->cRect.GetLeft() : psStation->cRect.GetRight() - 1);
				sCell.y = bAlongX ? ((i == 0) ? psStation->cRect.GetTop() : psStation->cRect.GetBottom() - 1) : psStation->cRect.GetTop() + iAlong + iTry;
				if (mcPlacer.PutThing(sCell.x, sCell.y, iHeight, auiThings[iThing], (uint8)eBack))
				{
					break;
				}
			}
		}
	}
}

