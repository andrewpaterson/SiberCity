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
#include "LineBuilder.h"
#include "LinePlanner.h"
#include "GroundMaker.h"
#include "StreetBuilder.h"


#define PIER_EVERY			10		//Game cells along the motorway.
#define PIER_LENGTH			6		//Fine cells.
#define MOTORWAY_DASHES		3		//A line between lanes is one game cell in each of these.
#define MOTORWAY_LIGHTS		6		//Game cells from one light on its barrier to the next.
#define CANOPY_CELLS		16		//How much of a platform has a roof, in its middle.
#define CANOPY_POSTS		4
#define BOLLARD_EVERY		4


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpsLine = NULL;
	mbTurned = false;
	ClearPattern(&msPattern);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Kill(void)
{
	mpsLine = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// After the ground is made and before anything's hung or stood in the
// streets, so that what has no room isn't.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Build(void)
{
	SInt32Vec2	sCell;
	size		ui;
	int32		iLength;
	int32		iAcross;
	int32		iAlong;

	BuildQuays();
	for (ui = 0; ui < mpcLayout->GetLines()->NumElements(); ui++)
	{
		mpsLine = mpcLayout->GetLines()->Get(ui);
		if (mpsLine->eKind == LK_Canal)
		{
			continue;
		}
		mbTurned = mpsLine->bAlongX;
		iLength = mbTurned ? mpsLine->cRect.GetWidth() : mpsLine->cRect.GetHeight();
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			for (iAcross = 0; iAcross < gasLineKinds[mpsLine->eKind].iWidth; iAcross++)
			{
				sCell = GetCell(iAcross, iAlong);
				if (mpsLine->eKind == LK_Railway)
				{
					BuildRailway(iAcross - LINE_LANE_WIDTH, iAlong, sCell);
				}
				else
				{
					BuildMotorway(iAcross - LINE_LANE_WIDTH - SLIP_WIDTH, iAlong, sCell);
				}
			}
		}
	}

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		if (mpcLayout->GetLots()->Get(ui)->eUse == LU_Slip)
		{
			BuildSlip(ui);
		}
	}
	for (ui = 0; ui < mpcLayout->GetStations()->NumElements(); ui++)
	{
		BuildStation(mpcLayout->GetStations()->Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a lot of the canal's, and whether that's at the docks.
//
//////////////////////////////////////////////////////////////////////////
bool IsCanalWater(CCityLayout* pcLayout, int32 x, int32 y, bool* pbDocks)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;

	psCell = pcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiLot == CITY_NONE))
	{
		return false;
	}
	psLot = pcLayout->GetLots()->Get(psCell->uiLot);
	*pbDocks = pcLayout->GetBlocks()->Get(psLot->uiBlock)->bDocks;
	return psLot->eUse == LU_Canal;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the motorway's piers stands there: only on the ground that's
// under it, for its bays are between the roads it crosses.
//
//////////////////////////////////////////////////////////////////////////
bool IsMotorwayPier(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	SLayoutLine*	psLine;
	int32			iAcross;
	int32			iAlong;
	int32			iWidth;

	psCell = pcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiLot == CITY_NONE))
	{
		return false;
	}
	psLot = pcLayout->GetLots()->Get(psCell->uiLot);
	if (psLot->eUse != LU_Undercroft)
	{
		return false;
	}
	psLine = pcLayout->GetLines()->Get(pcLayout->GetBlocks()->Get(psLot->uiBlock)->uiLine);
	iAcross = (psLine->bAlongX ? (y - psLine->cRect.GetTop()) : (x - psLine->cRect.GetLeft())) - LINE_LANE_WIDTH - SLIP_WIDTH;
	iAlong = psLine->bAlongX ? (x - psLine->cRect.GetLeft()) : (y - psLine->cRect.GetTop());
	iWidth = gasLineKinds[LK_Motorway].iWidth - 2 * (LINE_LANE_WIDTH + SLIP_WIDTH);
	return (iAlong % PIER_EVERY == PIER_EVERY / 2) && ((iAcross == 1) || (iAcross == iWidth - 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the stairs of a station's platforms come down there.
//
//////////////////////////////////////////////////////////////////////////
bool IsStationStairs(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutStation*	psStation;
	bool			bAlongX;
	int32			iAcross;
	int32			iAlong;
	size			ui;

	for (ui = 0; ui < pcLayout->GetStations()->NumElements(); ui++)
	{
		psStation = pcLayout->GetStations()->Get(ui);
		bAlongX = pcLayout->GetLines()->Get(psStation->uiLine)->bAlongX;
		iAcross = bAlongX ? (y - psStation->cRect.GetTop()) : (x - psStation->cRect.GetLeft());
		iAlong = bAlongX ? (x - psStation->cRect.GetLeft()) : (y - psStation->cRect.GetTop());
		if (((iAcross == LINE_LANE_WIDTH - 1) || (iAcross == gasLineKinds[LK_Railway].iWidth - LINE_LANE_WIDTH)) &&
			(((iAlong < 0) && (iAlong >= -STATION_STAIRS)) || ((iAlong >= PLATFORM_LENGTH) && (iAlong < PLATFORM_LENGTH + STATION_STAIRS))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What's along every edge of the ground that's over the canal's water.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildQuays(void)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sStep;
	int32		iLevel;
	int32		iSide;
	int32		iPost;
	bool		bDocks;
	bool		bEdge;

	for (sCell.y = 0; sCell.y < mpcLayout->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < mpcLayout->GetWidth(); sCell.x++)
		{
			if (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Lot)
			{
				continue;
			}
			bEdge = false;
			iLevel = mpcGrid->GetGroundLevel(sCell.x, sCell.y);
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				if (!IsCanalWater(mpcLayout, sCell.x + sStep.x, sCell.y + sStep.y, &bDocks))
				{
					continue;
				}
				if (!bEdge)
				{
					Read(sCell, iLevel);
				}
				bEdge = true;
				if (bDocks)
				{
					FillSide(&msPattern, (ECitySide)iSide, 0, PATTERN_SIZE, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_YellowRoadLine);
					if ((sCell.x + sCell.y) % BOLLARD_EVERY == 0)
					{
						FillSide(&msPattern, (ECitySide)iSide, 3, 5, 1, 3, PAVEMENT_SURFACE_Z + 1, PAVEMENT_SURFACE_Z + 4, FK_Bollard);
					}
					continue;
				}
				FillSide(&msPattern, (ECitySide)iSide, 0, PATTERN_SIZE, 0, 1, PAVEMENT_SURFACE_Z + 4, PAVEMENT_SURFACE_Z + 5, FK_Railing);
				FillSide(&msPattern, (ECitySide)iSide, 0, PATTERN_SIZE, 0, 1, PAVEMENT_SURFACE_Z + 2, PAVEMENT_SURFACE_Z + 3, FK_Railing);
				for (iPost = 0; iPost < PATTERN_SIZE; iPost += PATTERN_SIZE / 2)
				{
					FillSide(&msPattern, (ECitySide)iSide, iPost, iPost + 1, 0, 1, PAVEMENT_SURFACE_Z + 1, PAVEMENT_SURFACE_Z + 5, FK_Railing);
				}
			}
			if (bEdge)
			{
				Put(sCell, iLevel);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell at a place on the line's strip.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CLineBuilder::GetCell(int32 iAcross, int32 iAlong)
{
	SInt32Vec2	sCell;

	sCell.Init(mpsLine->cRect.GetLeft() + (mbTurned ? iAlong : iAcross), mpsLine->cRect.GetTop() + (mbTurned ? iAcross : iAlong));
	return sCell;
}


//////////////////////////////////////////////////////////////////////////
//
// The level of a column that has a line's rails or road in it.
//
//////////////////////////////////////////////////////////////////////////
int32 CLineBuilder::GetLineLevel(SInt32Vec2 sCell, ELineKind eKind)
{
	return (GROUND_LOWEST + gasLineKinds[eKind].iHeight - mpcGrid->GetBase(sCell.x, sCell.y)) / PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Part of the pattern: across the line, along it and up.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Fill(int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind)
{
	if (mbTurned)
	{
		FillPattern(&msPattern, iAlong, iAcross, iBottom, iAlongTo, iAcrossTo, iHigh, uiKind);
	}
	else
	{
		FillPattern(&msPattern, iAcross, iAlong, iBottom, iAcrossTo, iAlongTo, iHigh, uiKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same, from the pattern's other side if it's for the line's other half.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Mirror(int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind, bool bMirror)
{
	Fill(bMirror ? PATTERN_SIZE - iAcrossTo : iAcross, iAlong, iBottom, bMirror ? PATTERN_SIZE - iAcross : iAcrossTo, iAlongTo, iHigh, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What's in the grid there already, to be added to.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Read(SInt32Vec2 sCell, int32 iLevel)
{
	STurnedPattern	sPattern;

	sPattern = mpcGrid->GetPattern(sCell.x, sCell.y, iLevel);
	TurnPattern(&msPattern, mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::Put(SInt32Vec2 sCell, int32 iLevel)
{
	mpcGrid->SetPattern(sCell.x, sCell.y, iLevel, mpcGrid->GetPatterns()->Add(&msPattern));
}


//////////////////////////////////////////////////////////////////////////
//
// iAcross is from the viaduct's west side, and less than 0 or past its
// other over the lanes.  A girder along each side with stiffeners, and
// between them the ballast, with two rails and their sleepers on every two
// game cells.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildRailway(int32 iAcross, int32 iAlong, SInt32Vec2 sCell)
{
	int32	iWidth;
	int32	iLevel;
	bool	bMirror;
	bool	bEdge;

	iWidth = gasLineKinds[LK_Railway].iWidth - 2 * LINE_LANE_WIDTH;
	if ((iAcross < 0) || (iAcross >= iWidth))
	{
		return;
	}
	iLevel = GetLineLevel(sCell, LK_Railway);
	bMirror = iAcross >= iWidth / 2;
	bEdge = (iAcross == 0) || (iAcross == iWidth - 1);

	ClearPattern(&msPattern);
	Fill(0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Concrete);
	if (bEdge)
	{
		Mirror(0, 0, 0, 1, PATTERN_SIZE, PATTERN_SIZE, FK_RivetedPlate, bMirror);
		Mirror(0, 0, 0, 1, PATTERN_SIZE, 1, FK_SteelGirder, bMirror);
		Mirror(0, 0, 0, 1, 1, PATTERN_SIZE, FK_SteelGirder, bMirror);
		Mirror(0, 4, 0, 1, 5, PATTERN_SIZE, FK_SteelGirder, bMirror);
	}
	Put(sCell, iLevel - 1);

	ClearPattern(&msPattern);
	Fill(0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, 1, FK_Gravel);
	Mirror(2, 1, 0, PATTERN_SIZE, 3, 1, FK_Concrete, (iAcross & 1) != 0);
	Mirror(2, 5, 0, PATTERN_SIZE, 7, 1, FK_Concrete, (iAcross & 1) != 0);
	Mirror(4, 0, 1, 5, PATTERN_SIZE, 2, FK_TramRail, (iAcross & 1) != 0);
	if (bEdge)
	{
		Mirror(0, 0, 0, 1, PATTERN_SIZE, 3, FK_SteelGirder, bMirror);
	}
	Put(sCell, iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// iAcross is from the west side of what's driven on.  It's a slab on two
// rows of piers, which stand only in the lots under it.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildMotorway(int32 iAcross, int32 iAlong, SInt32Vec2 sCell)
{
	SLayoutCell*	psCell;
	SInt32Vec2		sBeside;
	SFinePattern	sBeams;
	int32			iWidth;
	int32			iLevel;
	int32			iFold;		//From the nearer side.
	bool			bMirror;

	iWidth = gasLineKinds[LK_Motorway].iWidth - 2 * (LINE_LANE_WIDTH + SLIP_WIDTH);
	if ((iAcross < 0) || (iAcross >= iWidth))
	{
		return;
	}
	iLevel = GetLineLevel(sCell, LK_Motorway);
	bMirror = iAcross >= iWidth / 2;
	iFold = bMirror ? iWidth - 1 - iAcross : iAcross;

	ClearPattern(&msPattern);
	Fill(0, 0, 3, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Concrete);
	if (iFold == 0)
	{
		Mirror(0, 0, 2, 1, PATTERN_SIZE, PATTERN_SIZE, FK_ConcreteColumn, bMirror);
		Mirror(0, 0, 4, 1, PATTERN_SIZE, 5, FK_Conduit, bMirror);
	}
	else if ((iFold == 1) || (iFold == 3))
	{
		Mirror(4, 0, 0, 7, PATTERN_SIZE, 3, FK_SteelGirder, bMirror);
	}
	psCell = mpcLayout->GetCell(sCell.x, sCell.y);
	if ((iAlong % PIER_EVERY == PIER_EVERY / 2) && (psCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psCell->uiLot)->eUse == LU_Undercroft))
	{
		Fill(0, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, 3, FK_ConcreteColumn);
		if (iFold == 1)
		{
			sBeams = msPattern;
			BuildPier(iAcross, sCell, iLevel - 1);
			msPattern = sBeams;
		}
	}
	Put(sCell, iLevel - 1);

	ClearPattern(&msPattern);
	Fill(0, 0, ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_Asphalt);
	switch (iFold)
	{
	case 0:
		sBeside = GetCell(LINE_LANE_WIDTH + SLIP_WIDTH + (bMirror ? iWidth : -1), iAlong);
		if (IsSlipTop(sBeside))
		{
			Mirror(0, 0, ROAD_SURFACE_Z, 1, PATTERN_SIZE / 2, ROAD_SURFACE_Z + 1, FK_PaintedRoadLine, bMirror);
			break;
		}
		Mirror(2, 0, ROAD_SURFACE_Z, 3, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_YellowRoadLine, bMirror);
		Mirror(0, 0, 0, 1, PATTERN_SIZE, 4, FK_ConcreteBarrier, bMirror);
		if (iAlong % MOTORWAY_LIGHTS == 0)
		{
			Mirror(0, 3, 3, 1, 5, 5, FK_StreetLamp, bMirror);
		}
		break;
	case 1:
		if (iAlong % MOTORWAY_DASHES == 0)
		{
			Mirror(PATTERN_SIZE - 1, 0, ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_PaintedRoadLine, bMirror);
		}
		break;
	case 3:
		Mirror(PATTERN_SIZE - 1, 0, 0, PATTERN_SIZE, PATTERN_SIZE, 3, FK_ConcreteBarrier, bMirror);
		break;
	default:
		break;
	}
	Put(sCell, iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// From the ground up to under the level of beams.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildPier(int32 iAcross, SInt32Vec2 sCell, int32 iLevels)
{
	int32	iLevel;

	for (iLevel = mpcGrid->GetGroundLevel(sCell.x, sCell.y); iLevel < iLevels; iLevel++)
	{
		Read(sCell, iLevel);
		Fill((PATTERN_SIZE - PIER_LENGTH) / 2, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, (PATTERN_SIZE + PIER_LENGTH) / 2, (PATTERN_SIZE + PIER_LENGTH) / 2, PATTERN_SIZE, FK_ConcreteColumn);
		Put(sCell, iLevel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a slip road's where that's level with the motorway.
//
//////////////////////////////////////////////////////////////////////////
bool CLineBuilder::IsSlipTop(SInt32Vec2 sCell)
{
	SLayoutCell*	psCell;

	psCell = mpcLayout->GetCell(sCell.x, sCell.y);
	return (psCell != NULL) && (psCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psCell->uiLot)->eUse == LU_Slip) &&
		(mpcGrid->GetGroundHeight(sCell.x, sCell.y) == GROUND_LOWEST + gasLineKinds[LK_Motorway].iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Its road and the barriers at its sides, which end where it joins the
// motorway.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildSlip(size uiLot)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sCell;
	SInt32Vec2	sBeside;
	ECitySide	eSide;
	int32		iLevel;
	int32		iAcross;
	int32		x;
	int32		y;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	mbTurned = (psLot->eFront == CS_East) || (psLot->eFront == CS_West);
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			sCell.Init(x, y);
			iAcross = mbTurned ? y - psLot->cRect.GetTop() : x - psLot->cRect.GetLeft();
			eSide = mbTurned ? ((iAcross == 0) ? CS_North : CS_South) : ((iAcross == 0) ? CS_West : CS_East);
			sBeside = GetSideStep(eSide);
			sBeside.Init(x + sBeside.x, y + sBeside.y);
			ClearPattern(&msPattern);
			Fill(0, 0, ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_Asphalt);
			if (!IsSlipTop(sCell) || (mpcLayout->GetGround(sBeside.x, sBeside.y) != CG_Lot))
			{
				Mirror(0, 0, 0, 1, PATTERN_SIZE, 4, FK_ConcreteBarrier, iAcross != 0);
				Mirror(1, 0, ROAD_SURFACE_Z, 2, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_YellowRoadLine, iAcross != 0);
			}
			iLevel = mpcGrid->GetGroundLevel(x, y);
			Put(sCell, iLevel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildStation(SLayoutStation* psStation)
{
	int32	iWidth;
	int32	iFrom;
	int32	iAcross;
	int32	iAlong;
	int32	i;

	mpsLine = mpcLayout->GetLines()->Get(psStation->uiLine);
	mbTurned = mpsLine->bAlongX;
	iWidth = gasLineKinds[LK_Railway].iWidth;
	iFrom = mbTurned ? psStation->cRect.GetLeft() - mpsLine->cRect.GetLeft() : psStation->cRect.GetTop() - mpsLine->cRect.GetTop();
	for (iAlong = 0; iAlong < PLATFORM_LENGTH; iAlong++)
	{
		for (i = 0; i < 2 * LINE_LANE_WIDTH; i++)
		{
			iAcross = (i < LINE_LANE_WIDTH) ? i : iWidth - 1 - (i - LINE_LANE_WIDTH);
			BuildPlatform(iAcross, iAlong, GetCell(iAcross, iFrom + iAlong));
		}
	}
	for (i = 0; i < 2 * STATION_STAIRS; i++)
	{
		iAcross = (i < STATION_STAIRS) ? LINE_LANE_WIDTH - 1 : iWidth - LINE_LANE_WIDTH;
		BuildStairs(iAcross, i % STATION_STAIRS, true, GetCell(iAcross, iFrom - 1 - i % STATION_STAIRS));
		BuildStairs(iAcross, i % STATION_STAIRS, false, GetCell(iAcross, iFrom + PLATFORM_LENGTH + i % STATION_STAIRS));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A slab over the lane, with a railing at its back and its ends but for the
// stairs, and a roof on posts over its outer half.  The nearer platform has
// only the posts' lamps, so that who's on it can be seen.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildPlatform(int32 iAcross, int32 iAlong, SInt32Vec2 sCell)
{
	int32	iLevel;
	int32	iFromEnd;
	bool	bMirror;
	bool	bOuter;
	bool	bRoof;
	bool	bPost;

	iLevel = GetLineLevel(sCell, LK_Railway);
	bMirror = iAcross >= LINE_LANE_WIDTH;
	bOuter = (iAcross == 0) || (iAcross == gasLineKinds[LK_Railway].iWidth - 1);
	iFromEnd = Lesser(iAlong, PLATFORM_LENGTH - 1 - iAlong);
	bRoof = iFromEnd >= (PLATFORM_LENGTH - CANOPY_CELLS) / 2;
	bPost = bOuter && bRoof && ((iFromEnd - (PLATFORM_LENGTH - CANOPY_CELLS) / 2) % CANOPY_POSTS == 1);

	Read(sCell, iLevel - 1);
	Fill(0, 0, 5, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Concrete);
	Fill(0, 3, 2, PATTERN_SIZE, 5, 5, FK_SteelGirder);
	if (bOuter)
	{
		Mirror(0, 0, 5, 1, PATTERN_SIZE, PATTERN_SIZE, FK_SteelGirder, bMirror);
	}
	Put(sCell, iLevel - 1);

	Read(sCell, iLevel);
	Fill(0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PLATFORM_Z - 1, FK_Concrete);
	Fill(0, 0, PLATFORM_Z - 1, PATTERN_SIZE, PATTERN_SIZE, PLATFORM_Z, FK_PavingSlab);
	if (!bOuter)
	{
		Mirror(PATTERN_SIZE - 1, 0, PLATFORM_Z - 1, PATTERN_SIZE, PATTERN_SIZE, PLATFORM_Z, FK_PlatformEdge, bMirror);
		Mirror(PATTERN_SIZE - 3, 0, PLATFORM_Z - 1, PATTERN_SIZE - 2, PATTERN_SIZE, PLATFORM_Z, FK_TactilePaving, bMirror);
	}
	else
	{
		Mirror(0, 0, PLATFORM_Z, 1, PATTERN_SIZE, PATTERN_SIZE, FK_Railing, bMirror);
		if (iFromEnd == 0)
		{
			Fill(0, (iAlong == 0) ? 0 : PATTERN_SIZE - 1, PLATFORM_Z, PATTERN_SIZE, (iAlong == 0) ? 1 : PATTERN_SIZE, PATTERN_SIZE, FK_Railing);
		}
	}
	if (bPost)
	{
		Mirror(2, 3, PLATFORM_Z, 3, 4, PATTERN_SIZE, FK_Pole, bMirror);
	}
	Put(sCell, iLevel);

	Read(sCell, iLevel + 1);
	if (bOuter)
	{
		Mirror(0, 0, 0, 1, PATTERN_SIZE, 2, FK_Railing, bMirror);
		if (iFromEnd == 0)
		{
			Fill(0, (iAlong == 0) ? 0 : PATTERN_SIZE - 1, 0, PATTERN_SIZE, (iAlong == 0) ? 1 : PATTERN_SIZE, 2, FK_Railing);
		}
	}
	if (bPost)
	{
		Mirror(2, 3, 0, 3, 4, PATTERN_SIZE, FK_Pole, bMirror);
		if (bMirror)
		{
			Mirror(2, 2, PATTERN_SIZE - 2, 6, 5, PATTERN_SIZE - 1, FK_FluorescentTube, bMirror);
		}
	}
	Put(sCell, iLevel + 1);

	if (bRoof && !bMirror)
	{
		Read(sCell, iLevel + 2);
		Fill(0, 0, 1, bOuter ? PATTERN_SIZE : 4, PATTERN_SIZE, 2, FK_CorrugatedSteel);
		Fill(0, 0, 0, bOuter ? PATTERN_SIZE : 4, PATTERN_SIZE, 1, FK_SteelGirder);
		if (!bOuter)
		{
			Fill(3, 0, 0, 4, PATTERN_SIZE, 1, FK_FluorescentTube);
		}
		Put(sCell, iLevel + 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One game cell of the stairs down from a platform to the lane, iStep from
// the platform.  bBack: they go down towards the line's start.  They're as
// wide as the cell, with a railing at their outer side, and open underneath.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildStairs(int32 iAcross, int32 iStep, bool bBack, SInt32Vec2 sCell)
{
	int32	iGround;
	int32	iHigh;
	int32	iLength;
	int32	iFine;
	int32	iAlong;
	int32	iTread;
	int32	iLevel;
	int32	iBase;
	bool	bMirror;

	bMirror = iAcross >= LINE_LANE_WIDTH;
	iGround = mpcGrid->GetGroundLevel(sCell.x, sCell.y);
	iHigh = (GetLineLevel(sCell, LK_Railway) - iGround) * PATTERN_SIZE + PLATFORM_Z;
	iLength = STATION_STAIRS * PATTERN_SIZE;
	for (iLevel = iGround; iLevel <= iGround + iHigh / PATTERN_SIZE + 1; iLevel++)
	{
		Read(sCell, iLevel);
		iBase = (iLevel - iGround) * PATTERN_SIZE;
		for (iFine = 0; iFine < PATTERN_SIZE; iFine++)
		{
			//The top of the tread there, over the lane's own surface.
			iTread = iHigh - ((iHigh - PAVEMENT_SURFACE_Z - 1) * (iStep * PATTERN_SIZE + iFine + 1) + iLength / 2) / iLength;
			iAlong = bBack ? PATTERN_SIZE - 1 - iFine : iFine;
			Fill(0, iAlong, Greater(iTread - 1 - iBase, 0), PATTERN_SIZE, iAlong + 1, Lesser(iTread - iBase, PATTERN_SIZE), FK_StairStep);
			Mirror(0, iAlong, Greater(iTread - 3 - iBase, 0), 1, iAlong + 1, Lesser(iTread - iBase, PATTERN_SIZE), FK_SteelGirder, bMirror);
			Mirror(0, iAlong, Greater(iTread + 3 - iBase, 0), 1, iAlong + 1, Lesser(iTread + 4 - iBase, PATTERN_SIZE), FK_Railing, bMirror);
			if (iFine == 4)
			{
				Mirror(0, iAlong, Greater(iTread - iBase, 0), 1, iAlong + 1, Lesser(iTread + 4 - iBase, PATTERN_SIZE), FK_Railing, bMirror);
			}
		}
		Put(sCell, iLevel);
	}
}

