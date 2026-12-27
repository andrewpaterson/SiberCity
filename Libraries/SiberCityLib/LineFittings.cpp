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
#include "BuildingFittings.h"
#include "LineFittings.h"
#include "LinePlanner.h"
#include "VehicleColours.h"


#define LINE_CHANCES		1100	//What GetChance is asked for from here on.
#define BARGE_PIECE			2		//Game cells each way.
#define BARGE_HOLDS_MOST	3
#define BARGE_EVERY			24		//Game cells along the canal, and at the docks.
#define DOCK_BARGE_EVERY	13
#define CRANE_EVERY			11
#define PARKED_EVERY		2
#define BOAT_EVERY			9
#define QUAY_EVERY			7
#define SIGNAL_EVERY		29
#define GANTRY_EVERY		42
#define PHONE_EVERY			30
#define CROSSING_TUBE_UP	6		//Fine cells under its rails or road that a tube is.
#define SIGNAL_FOOT			3		//Fine cells over the ballast's bottom: on the girder.
#define GANTRY_FOOT			4		//Fine cells over the road: on the barrier.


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
			PutLockGate(psLot);
			MoorAll(psLot, psBlock->bDocks);
			PutBoats(psLot);
		}
		else if (psLot->eUse == LU_Undercroft)
		{
			ParkUnder(psLot, mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX);
		}
	}
	PutCranes();
	PutQuayThings();
	for (ui = 0; ui < mpcLayout->GetLines()->NumElements(); ui++)
	{
		FitRailway(mpcLayout->GetLines()->Get(ui));
		FitMotorway(mpcLayout->GetLines()->Get(ui));
		LightCrossings(mpcLayout->GetLines()->Get(ui));
	}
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
			for (iHolds = 1 + iPick % BARGE_HOLDS_MOST; (iHolds > 0) && !Moor(sCell, eBow, iHolds, (uint16)((iPick < 45) ? PR_BargeHold : (((iPick < 72) || bDocks) ? PR_BargeScrap : PR_HouseboatCabin))); iHolds--)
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
// From side to side of a stretch of water, in some of them.  Nothing's moored yet.
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::PutLockGate(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	bool		bAlongX;
	int32		iLength;
	int32		iWidth;
	int32		iAcross;

	bAlongX = psLot->cRect.GetWidth() >= psLot->cRect.GetHeight();
	iLength = bAlongX ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
	iWidth = bAlongX ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	if ((GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), LINE_CHANCES + 20) >= 18) || (iLength < 12) || (iWidth & 1))
	{
		return false;
	}
	for (iAcross = 0; iAcross < iWidth; iAcross += 2)
	{
		sCell.x = psLot->cRect.GetLeft() + (bAlongX ? iLength / 2 : iAcross);
		sCell.y = psLot->cRect.GetTop() + (bAlongX ? iAcross : iLength / 2);
		mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, PR_LockGate, bAlongX ? (uint8)CS_West : (uint8)CS_North);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Small ones by the sides, and what floats there.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutBoats(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	bool		bAlongX;
	int32		iLength;
	int32		iWidth;
	int32		iAlong;
	int32		iSide;
	int32		iPick;

	bAlongX = psLot->cRect.GetWidth() >= psLot->cRect.GetHeight();
	iLength = bAlongX ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
	iWidth = bAlongX ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	for (iSide = 0; iSide < 2; iSide++)
	{
		for (iAlong = 1; iAlong < iLength - 1; iAlong += BOAT_EVERY)
		{
			sCell.x = psLot->cRect.GetLeft() + (bAlongX ? iAlong : iSide * (iWidth - 1));
			sCell.y = psLot->cRect.GetTop() + (bAlongX ? iSide * (iWidth - 1) : iAlong);
			iPick = GetChance(sCell.x, sCell.y, LINE_CHANCES + 21);
			if (iPick < 38)
			{
				if (IsOpenWater(sCell.x, sCell.y) && IsOpenWater(sCell.x + (bAlongX ? 1 : 0), sCell.y + (bAlongX ? 0 : 1)))
				{
					mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, PR_RowingBoat, (uint8)((bAlongX ? CS_East : CS_North) + ((iPick & 1) ? 2 : 0)));
				}
			}
			else if ((iPick < 72) && IsOpenWater(sCell.x, sCell.y))
			{
				mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, PR_FloatingRubbish, CS_North);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutQuayThings(void)
{
	SInt32Vec2	sStep;
	bool		bDocks;
	int32		iSide;
	int32		x;
	int32		y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (mpcLayout->GetGround(x, y) == CG_Alley); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				if ((((sStep.x == 0) ? x : y) % QUAY_EVERY == 0) && IsCanalWater(mpcLayout, x + sStep.x, y + sStep.y, &bDocks))
				{
					PutQuayThing(x, y, (ECitySide)iSide, bDocks);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With its back to the water, inside the railing if there is one.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutQuayThing(int32 x, int32 y, ECitySide eSide, bool bDocks)
{
	SCityProp*	psProp;
	int32		iPick;

	iPick = GetChance(x, y, LINE_CHANCES + 22);
	if ((iPick < 60) && (mpcGrid->GetProps(x, y, &psProp) == 0))
	{
		mcPlacer.PutThing(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, (uint16)((iPick < 22) ? PR_LifeRing : ((bDocks && (iPick < 42)) ? PR_QuayLadder : PR_MooringPost)), (uint8)eSide);
	}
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


//////////////////////////////////////////////////////////////////////////
//
// Puts something over a line's rails or road: iAcross is from the west side of those, or the north, and iUp from the level
// they're in.
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::PutOnLine(SLayoutLine* psLine, int32 iAcross, int32 iAlong, int32 iUp, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sCell;

	iAcross += LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0);
	sCell.x = psLine->cRect.GetLeft() + (psLine->bAlongX ? iAlong : iAcross);
	sCell.y = psLine->cRect.GetTop() + (psLine->bAlongX ? iAcross : iAlong);
	return mcPlacer.PutThing(sCell.x, sCell.y, GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight + iUp, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// Signals on the girders at the viaduct's sides, clear of trains, each to be seen by those that keep to its side.  There's
// none at a station.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitRailway(SLayoutLine* psLine)
{
	SLayoutStation*	psStation;
	size			ui;
	int32			iLength;
	int32			iWidth;
	int32			iAlong;
	int32			iFirst;
	bool			bStation;

	if (psLine->eKind != LK_Railway)
	{
		return;
	}
	iLength = psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight();
	iWidth = gasLineKinds[LK_Railway].iWidth - 2 * LINE_LANE_WIDTH;
	for (iAlong = SIGNAL_EVERY / 2; iAlong < iLength; iAlong += SIGNAL_EVERY)
	{
		bStation = false;
		for (ui = 0; ui < mpcLayout->GetStations()->NumElements(); ui++)
		{
			psStation = mpcLayout->GetStations()->Get(ui);
			iFirst = psLine->bAlongX ? psStation->cRect.GetLeft() - psLine->cRect.GetLeft() : psStation->cRect.GetTop() - psLine->cRect.GetTop();
			bStation = bStation || ((mpcLayout->GetLines()->Get(psStation->uiLine) == psLine) && (iAlong >= iFirst - 1) && (iAlong <= iFirst + PLATFORM_LENGTH));
		}
		if (!bStation)
		{
			PutOnLine(psLine, 0, iAlong, SIGNAL_FOOT, PR_RailSignal, psLine->bAlongX ? (uint8)CS_North : (uint8)CS_West);
			PutOnLine(psLine, iWidth - 1, iAlong, SIGNAL_FOOT, PR_RailSignal, psLine->bAlongX ? (uint8)CS_South : (uint8)CS_East);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Signs over it, and phones by its barriers.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitMotorway(SLayoutLine* psLine)
{
	int32	iLength;
	int32	iWidth;
	int32	iAlong;
	int32	iSide;

	if (psLine->eKind != LK_Motorway)
	{
		return;
	}
	iLength = psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight();
	iWidth = gasLineKinds[LK_Motorway].iWidth - 2 * (LINE_LANE_WIDTH + SLIP_WIDTH);
	for (iAlong = GANTRY_EVERY / 2; iAlong < iLength; iAlong += GANTRY_EVERY)
	{
		PutGantry(psLine, iAlong);
	}
	for (iAlong = PHONE_EVERY / 3; iAlong < iLength; iAlong += PHONE_EVERY)
	{
		iSide = (iAlong / PHONE_EVERY) & 1;
		PutOnLine(psLine, iSide * (iWidth - 1), iAlong, PROP_FOOT, PR_EmergencyPhone, (uint8)(psLine->bAlongX ? (iSide ? CS_South : CS_North) : (iSide ? CS_East : CS_West)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A leg on each barrier and between them two signs, one for each way that's driven, on the left.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutGantry(SLayoutLine* psLine, int32 iAlong)
{
	int32	iWidth;
	int32	iMiddle;
	uint8	uiTurn;

	iWidth = gasLineKinds[LK_Motorway].iWidth - 2 * (LINE_LANE_WIDTH + SLIP_WIDTH);
	uiTurn = psLine->bAlongX ? (uint8)CS_East : (uint8)CS_North;
	if (!PutOnLine(psLine, 0, iAlong, GANTRY_FOOT, PR_GantryLeg, uiTurn))
	{
		return;
	}
	PutOnLine(psLine, iWidth - 1, iAlong, GANTRY_FOOT, PR_GantryLeg, (uint8)(uiTurn + 2));
	for (iMiddle = 1; iMiddle + 1 < iWidth - 1; iMiddle += 2)
	{
		PutOnLine(psLine, iMiddle, iAlong, GANTRY_FOOT, PR_GantrySign, (iMiddle < iWidth / 2) ? uiTurn : (uint8)(uiTurn + 2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tubes along the side of a line that's seen, wherever a road goes under it.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::LightCrossings(SLayoutLine* psLine)
{
	SInt32Vec2	sCell;
	int32		iLength;
	int32		iWidth;
	int32		iAlong;
	int32		iFirst;
	uint16		uiProp;

	if (psLine->eKind == LK_Canal)
	{
		return;
	}
	iLength = psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight();
	iFirst = LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0);
	iWidth = gasLineKinds[psLine->eKind].iWidth - 2 * iFirst;
	for (iAlong = 0; iAlong < iLength; iAlong++)
	{
		sCell.x = psLine->cRect.GetLeft() + (psLine->bAlongX ? iAlong : iFirst + iWidth);
		sCell.y = psLine->cRect.GetTop() + (psLine->bAlongX ? iFirst + iWidth : iAlong);
		if ((mpcLayout->GetGround(sCell.x, sCell.y) == CG_Arterial) || (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Street) || (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement))
		{
			//One colour to a road.
			uiProp = (uint16)(PR_NeonBowlPink + NE_Tube * NEON_COLOURS + GetChance(mpcLayout->GetCell(sCell.x, sCell.y)->uiRoad, (int32)psLine->eKind, LINE_CHANCES + 30) % NEON_COLOURS);
			mcPlacer.PutThing(sCell.x, sCell.y, GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight - CROSSING_TUBE_UP, uiProp, psLine->bAlongX ? (uint8)CS_North : (uint8)CS_West);
		}
	}
}

