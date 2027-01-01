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
#include "CityChance.h"
#include "CityTraffic.h"
#include "GroundMaker.h"
#include "LineBuilder.h"
#include "BuildingFittings.h"
#include "LineFittings.h"
#include "LinePlanner.h"
#include "TableRows.h"
#include "VehicleColours.h"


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
#define GANTRY_APART		12		//At least, where one's further along because a slip road joins there.
#define PHONE_EVERY			30
#define CROSSING_TUBE_UP	6		//Fine cells under its rails or road that a tube is.
#define CROSSING_UNDER_LEAST	3	//The nearest under them that one may be hung from the deck, and the furthest,
#define CROSSING_UNDER_UP	20
#define CROSSING_UNDER_EVERY	3		//in every so many game cells.
#define SIGNAL_FOOT			3		//Fine cells over the ballast's bottom: on the girder.
#define GANTRY_FOOT			4		//Fine cells over the road: on the barrier.


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.  Everything's been built, and what's at the stops and whatever's parked is there already.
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
	SLayoutLine*	psLine;
	size			ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		psLot = mpcLayout->GetLots()->Get(ui);
		psBlock = mpcLayout->GetBlockOf(psLot);
		if (psLot->eUse == LU_Canal)
		{
			PutLockGate(psLot);
			MoorAll(psLot, psBlock->bDocks);
			PutBoats(psLot);
		}
		else if (psLot->eUse == LU_Undercroft)
		{
			ParkUnder(ui, mpcLayout->GetLines()->Get(psBlock->uiLine)->bAlongX);
		}
	}
	PutCranes();
	PutQuayThings();
	for (ui = 0; ui < mpcLayout->GetLines()->NumElements(); ui++)
	{
		psLine = mpcLayout->GetLines()->Get(ui);
		if (psLine->eKind == LK_Railway)
		{
			FitRailway(psLine);
			LightCrossings(psLine);
		}
		else if (psLine->eKind == LK_Motorway)
		{
			FitMotorway(psLine);
			LightCrossings(psLine);
		}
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
	uint16		uiHold;
	bool		bAlongX;
	int32		iLength;
	int32		iWidth;
	int32		iAlong;
	int32		iAcross;
	int32		iEvery;
	int32		iSide;
	int32		iHolds;
	int32		iPick;

	bAlongX = IsLongAlongX(&psLot->cRect);
	iLength = GetLength(&psLot->cRect, bAlongX);
	iWidth = GetBreadth(&psLot->cRect, bAlongX);
	iEvery = bDocks ? DOCK_BARGE_EVERY : BARGE_EVERY;
	for (iSide = 0; iSide < 2; iSide++)
	{
		iAcross = (iSide == 0) ? 0 : iWidth - BARGE_PIECE;
		for (iAlong = 1; iAlong < iLength; iAlong += iEvery)
		{
			sCell = GetCellAlong(&psLot->cRect, bAlongX, iAlong, iAcross);
			iPick = GetChance(sCell.x, sCell.y, CH_Moored);
			if (iPick >= (bDocks ? 80 : 34))
			{
				continue;
			}
			sCell += GetPlaceAlong(bAlongX, iPick % 3, 0);
			eBow = GetSideOn(bAlongX, false);
			eBow = (GetChance(sCell.x, sCell.y, CH_MooredTurned) < 50) ? GetOppositeSide(eBow) : eBow;
			iPick = GetChance(sCell.x, sCell.y, CH_MooredKind);
			uiHold = (iPick < 45) ? PR_BargeHold : (((iPick < 72) || bDocks) ? PR_BargeScrap : PR_HouseboatCabin);
			iHolds = 1 + iPick % BARGE_HOLDS_MOST;
			while ((iHolds > 0) && !Moor(sCell, eBow, iHolds, uiHold))
			{
				iHolds--;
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
	bAlongX = IsAlongX(eBow);
	bFirstIsStern = IsSeenSide(eBow);
	uiTurn = (uint8)GetSideBefore(eBow);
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
		sPiece = sCell + GetPlaceAlong(bAlongX, i * BARGE_PIECE, 0);
		uiProp = uiHold;
		if ((i == 0) || (i == iPieces - 1))
		{
			uiProp = ((i == 0) == bFirstIsStern) ? PR_BargeStern : PR_BargeBow;
		}
		mcPlacer.PutOnGround(sPiece.x, sPiece.y, uiProp, uiTurn);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::IsOpenWater(int32 x, int32 y)
{
	return IsCanalWater(mpcLayout, x, y) && !mpcGrid->HasProps(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// From side to side of a stretch of water, in some of them.  Nothing's moored yet.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::PutLockGate(SLayoutLot* psLot)
{
	SInt32Vec2	sCell;
	bool		bAlongX;
	int32		iLength;
	int32		iWidth;
	int32		iAcross;

	bAlongX = IsLongAlongX(&psLot->cRect);
	iLength = GetLength(&psLot->cRect, bAlongX);
	iWidth = GetBreadth(&psLot->cRect, bAlongX);
	if ((GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_LockGate) >= 18) || (iLength < 12) || (iWidth & 1))
	{
		return;
	}
	for (iAcross = 0; iAcross < iWidth; iAcross += 2)
	{
		sCell = GetCellAlong(&psLot->cRect, bAlongX, iLength / 2, iAcross);
		mcPlacer.PutOnGround(sCell.x, sCell.y, PR_LockGate, (uint8)GetSideOn(bAlongX, true));
	}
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

	bAlongX = IsLongAlongX(&psLot->cRect);
	iLength = GetLength(&psLot->cRect, bAlongX);
	iWidth = GetBreadth(&psLot->cRect, bAlongX);
	for (iSide = 0; iSide < 2; iSide++)
	{
		for (iAlong = 1; iAlong < iLength - 1; iAlong += BOAT_EVERY)
		{
			sCell = GetCellAlong(&psLot->cRect, bAlongX, iAlong, iSide * (iWidth - 1));
			iPick = GetChance(sCell.x, sCell.y, CH_RowingBoat);
			if (iPick < 38)
			{
				if (IsOpenWater(sCell.x, sCell.y) && IsOpenWater(sCell.x + (bAlongX ? 1 : 0), sCell.y + (bAlongX ? 0 : 1)))
				{
					mcPlacer.PutOnGround(sCell.x, sCell.y, PR_RowingBoat, (uint8)((bAlongX ? CS_East : CS_North) + ((iPick & 1) ? 2 : 0)));
				}
			}
			else if ((iPick < 72) && IsOpenWater(sCell.x, sCell.y))
			{
				mcPlacer.PutOnGround(sCell.x, sCell.y, PR_FloatingRubbish, CS_North);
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
	int32		iSide;
	int32		x;
	int32		y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetGround(x, y) != CG_Alley)
			{
				continue;
			}
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				if ((((sStep.x == 0) ? x : y) % QUAY_EVERY == 0) && IsCanalWater(mpcLayout, x + sStep.x, y + sStep.y))
				{
					PutQuayThing(x, y, (ECitySide)iSide, IsDockWater(mpcLayout, x + sStep.x, y + sStep.y));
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
	int32		iPick;

	iPick = GetChance(x, y, CH_QuayThing);
	if ((iPick < 60) && !mpcGrid->HasProps(x, y))
	{
		mcPlacer.PutOnGround(x, y, (uint16)((iPick < 22) ? PR_LifeRing : ((bDocks && (iPick < 42)) ? PR_QuayLadder : PR_MooringPost)), (uint8)eSide);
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
	int32		iSide;
	int32		iAlong;
	int32		x;
	int32		y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetGround(x, y) != CG_Alley)
			{
				continue;
			}
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				iAlong = (sStep.x == 0) ? x : y;
				if ((iAlong % CRANE_EVERY != 0) || !IsDockWater(mpcLayout, x + sStep.x, y + sStep.y))
				{
					continue;
				}

				//Modelled with its jib to the east, on two game cells each way and with the jib over a third.
				if ((mpcLayout->GetGround(x + sStep.x * -1, y + sStep.y * -1) == CG_Alley) && (mpcLayout->GetGround(x + Absolute(sStep.y), y + Absolute(sStep.x)) == CG_Alley) &&
					IsCanalWater(mpcLayout, x + sStep.x + Absolute(sStep.y), y + sStep.y + Absolute(sStep.x)))
				{
					mcPlacer.PutThing(x - Absolute(sStep.x), y - Absolute(sStep.y), mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, PR_DockCrane, (uint8)GetSideBefore(iSide));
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
	return mpcLayout->IsInside(x, y) && (mpcLayout->GetCell(x, y)->uiLot == uiLot) && !mpcGrid->HasProps(x, y) && !IsMotorwayPier(mpcLayout, x, y) &&
		(mpcGrid->GetPatternKind(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2, mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE) == FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the bays under the motorway are where vehicles are left, side by
// side along both edges with their noses in, as they're driven to by the middle from the street at its end.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::ParkUnder(size uiLot, bool bAlongX)
{
	SLayoutLot*			psLot;
	SInt32Vec2			sNose;
	SInt32Vec2			sStep;
	ECitySide			eIn;
	int32				iLength;
	int32				iWidth;
	int32				iAlong;
	int32				iAcross;
	int32				iEdge;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	if (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_ParkedUnder) >= 45)
	{
		return;
	}
	iLength = GetLength(&psLot->cRect, bAlongX);
	iWidth = GetBreadth(&psLot->cRect, bAlongX);
	for (iEdge = 0; iEdge < 2; iEdge++)
	{
		eIn = GetSideOver(bAlongX, iEdge == 0);
		sStep = GetSideStep(eIn);
		iAcross = (iEdge == 0) ? 1 : iWidth - 2;
		for (iAlong = 1; iAlong < iLength - 1; iAlong += PARKED_EVERY)
		{
			sNose = GetCellAlong(&psLot->cRect, bAlongX, iAlong, iAcross);
			if ((GetChance(sNose.x, sNose.y, CH_ParkedUnderCar) < 90) && IsClear(sNose.x, sNose.y, uiLot) && IsClear(sNose.x - sStep.x, sNose.y - sStep.y, uiLot))
			{
				mpcGrid->PutVehicle(sNose.x, sNose.y, mpcGrid->GetGroundLevel(sNose.x, sNose.y), VK_Car, 0, eIn);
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
	iLength = GetLength(&psStation->cRect, bAlongX);
	iHeight = GetLineHeight(LK_Railway) + PLATFORM_Z;
	iThings = NUM_ROWS(auiThings);
	for (i = 0; i < 2; i++)
	{
		eBack = GetSideOver(bAlongX, i != 0);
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

	iAcross += gasLineKinds[psLine->eKind].iMargin;
	sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iAcross);
	return mcPlacer.PutThing(sCell.x, sCell.y, GetLineHeight(psLine->eKind) + iUp, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// Signals on the girders at the viaduct's sides, clear of trains, each with its face to those that come along its side.  There's
// none at a station.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitRailway(SLayoutLine* psLine)
{
	SLayoutStation*	psStation;
	ECitySide		eAhead;			//The way that trains go along the first side.
	size			ui;
	int32			iLength;
	int32			iWidth;
	int32			iAlong;
	int32			iFirst;
	bool			bStation;

	iLength = GetLength(&psLine->cRect, psLine->bAlongX);
	iWidth = GetDeckWidth(LK_Railway);
	eAhead = psLine->bAlongX ? CS_East : CS_North;
	for (iAlong = SIGNAL_EVERY / 2; iAlong < iLength; iAlong += SIGNAL_EVERY)
	{
		bStation = false;
		for (ui = 0; ui < mpcLayout->GetStations()->NumElements(); ui++)
		{
			psStation = mpcLayout->GetStations()->Get(ui);
			iFirst = GetStart(&psStation->cRect, psLine->bAlongX) - GetStart(&psLine->cRect, psLine->bAlongX);
			bStation = bStation || ((mpcLayout->GetLines()->Get(psStation->uiLine) == psLine) && (iAlong >= iFirst - 1) && (iAlong <= iFirst + PLATFORM_LENGTH));
		}
		if (!bStation)
		{
			PutOnLine(psLine, 0, iAlong, SIGNAL_FOOT, PR_RailSignal, (uint8)eAhead);
			PutOnLine(psLine, iWidth - 1, iAlong, SIGNAL_FOOT, PR_RailSignal, (uint8)GetOppositeSide(eAhead));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Signs over it, and phones on its barriers, but not where there's none for
// a slip road.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::FitMotorway(SLayoutLine* psLine)
{
	int32	iLength;
	int32	iWidth;
	int32	iAlong;
	int32	iAt;
	int32	iSide;

	iLength = GetLength(&psLine->cRect, psLine->bAlongX);
	iWidth = GetDeckWidth(LK_Motorway);
	for (iAlong = GANTRY_EVERY / 2; iAlong < iLength; iAlong += GANTRY_EVERY)
	{
		for (iAt = iAlong; (iAt < Lesser(iAlong + GANTRY_EVERY - GANTRY_APART, iLength)) && (IsOpenAt(psLine, false, iAt) || IsOpenAt(psLine, true, iAt)); iAt++)
		{
		}
		if (iAt < Lesser(iAlong + GANTRY_EVERY - GANTRY_APART, iLength))
		{
			PutGantry(psLine, iAt);
		}
	}
	for (iAlong = PHONE_EVERY / 3; iAlong < iLength; iAlong += PHONE_EVERY)
	{
		iSide = (iAlong / PHONE_EVERY) & 1;
		if (IsOpenAt(psLine, iSide != 0, iAlong))
		{
			continue;
		}
		PutOnLine(psLine, iSide * (iWidth - 1), iAlong, GANTRY_FOOT, PR_EmergencyPhone, (uint8)(GetSideOver(psLine->bAlongX, iSide != 0)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's driven onto or off there, over its west or north side or the
// far one.
//
//////////////////////////////////////////////////////////////////////////
bool CLineFittings::IsOpenAt(SLayoutLine* psLine, bool bFarSide, int32 iAlong)
{
	int32	iAcross;

	iAcross = gasLineKinds[LK_Motorway].iMargin + (bFarSide ? GetDeckWidth(LK_Motorway) : -1);
	return IsMotorwayOpen(mpcLayout, GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iAcross), psLine->bAlongX);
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

	iWidth = GetDeckWidth(LK_Motorway);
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
// Tubes along the side of a line that's seen, wherever a road goes under it, and under it over the pavements.
//
//////////////////////////////////////////////////////////////////////////
void CLineFittings::LightCrossings(SLayoutLine* psLine)
{
	SInt32Vec2	sCell;
	int32		iLength;
	int32		iAlong;
	int32		iPast;
	int32		iAcross;
	int32		iUp;
	bool		bPut;

	iLength = GetLength(&psLine->cRect, psLine->bAlongX);
	iPast = gasLineKinds[psLine->eKind].iWidth - gasLineKinds[psLine->eKind].iMargin;
	for (iAlong = 0; iAlong < iLength; iAlong++)
	{
		sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iPast);
		if ((mpcLayout->GetGround(sCell.x, sCell.y) == CG_Arterial) || (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Street) || (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement))
		{
			mcPlacer.PutThing(sCell.x, sCell.y, GetLineHeight(psLine->eKind) - CROSSING_TUBE_UP, GetCrossingTube(psLine, sCell), (uint8)GetSideOver(psLine->bAlongX, false));
		}
		for (iAcross = gasLineKinds[psLine->eKind].iMargin + 1; iAcross < iPast; iAcross += CROSSING_UNDER_EVERY)
		{
			sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, iAcross);
			bPut = mpcLayout->GetGround(sCell.x, sCell.y) != CG_Pavement;
			for (iUp = CROSSING_UNDER_LEAST; (iUp <= CROSSING_UNDER_UP) && !bPut; iUp++)
			{
				bPut = mcPlacer.PutThing(sCell.x, sCell.y, GetLineHeight(psLine->eKind) - iUp, GetCrossingTube(psLine, sCell), (uint8)GetSideOver(!psLine->bAlongX, false));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One colour to a road where a line goes over it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CLineFittings::GetCrossingTube(SLayoutLine* psLine, SInt32Vec2 sCell)
{
	return (uint16)(PR_NeonBowlPink + NE_Tube * NEON_COLOURS + GetChance(mpcLayout->GetCell(sCell.x, sCell.y)->uiRoad, (int32)psLine->eKind, CH_CrossingTube) % NEON_COLOURS);
}

