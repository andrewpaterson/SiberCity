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
#include "SlipRoads.h"
#include "GroundMaker.h"
#include "StreetBuilder.h"
#include "FootPaths.h"
#include "CityUnits.h"


#define PIER_EVERY			10		//Game cells along the motorway.
#define PIER_LENGTH			6		//Fine cells.
#define SLIP_SLAB			5		//As thick as the motorway's, in fine cells,
#define SLIP_EDGE			6		//with its edge a little lower,
#define SLIP_BEAM			8		//and the bottom of the beam that a pier holds it up by.
#define SLIP_CLEAR			(PROP_FOOT + PERSON_HEIGHT)		//Under which nobody fits.
#define MOTORWAY_LINE		2		//Fine cells from its edge that its yellow line is, and a slip road's.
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
					BuildRailway(iAcross - gasLineKinds[LK_Railway].iMargin, sCell);
				}
				else
				{
					BuildMotorway(iAcross - gasLineKinds[LK_Motorway].iMargin, iAlong, sCell);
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
// Whether it's a lot of the canal's.
//
//////////////////////////////////////////////////////////////////////////
bool IsCanalWater(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = pcLayout->GetLotAt(x, y);
	return (psLot != NULL) && (psLot->eUse == LU_Canal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsDockWater(CCityLayout* pcLayout, int32 x, int32 y)
{
	return IsCanalWater(pcLayout, x, y) && pcLayout->GetBlocks()->Get(pcLayout->GetLotAt(x, y)->uiBlock)->bDocks;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the motorway's piers stands there: only on the ground that's
// under it, for its bays are between the roads it crosses.
//
//////////////////////////////////////////////////////////////////////////
bool IsMotorwayPier(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*		psLot;
	SLayoutLine*	psLine;
	int32			iAcross;
	int32			iAlong;
	int32			iWidth;

	psLot = pcLayout->GetLotAt(x, y);
	if ((psLot == NULL) || (psLot->eUse != LU_Undercroft))
	{
		return false;
	}
	psLine = pcLayout->GetLines()->Get(pcLayout->GetBlockOf(psLot)->uiLine);
	iAcross = GetAcross(&psLine->cRect, psLine->bAlongX, x, y) - gasLineKinds[LK_Motorway].iMargin;
	iAlong = GetAlong(&psLine->cRect, psLine->bAlongX, x, y);
	iWidth = GetDeckWidth(LK_Motorway);
	if (iAlong % PIER_EVERY != PIER_EVERY / 2)
	{
		return false;
	}
	if ((iAcross < 0) || (iAcross >= iWidth))
	{
		return GetMergeWidth(pcLayout, SInt32Vec2(x, y), psLine->bAlongX, PATTERN_SIZE / 2) == SLIP_WIDTH * PATTERN_SIZE;
	}
	return (iAcross == 1) || (iAcross == iWidth - 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell from the motorway's edge that the yellow line of the lane
// beside it is in, less than 0 if that's in the lane.  It's nearer than its
// barrier's by up to one where that comes in, as that takes the farther fine
// cell of the two that it's between and this the nearer.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetMergeLine(CCityLayout* pcLayout, SInt32Vec2 sCell, bool bAlongX, int32 iFine)
{
	int32	iPast;

	iPast = GetMergePast(pcLayout, sCell, bAlongX, iFine);
	if (iPast == SLIP_PAST)
	{
		return -SLIP_WIDTH * PATTERN_SIZE - 1;
	}
	return MOTORWAY_LINE - SLIP_WIDTH * PATTERN_SIZE + (iPast * SLIP_WIDTH + SLIP_TAPER - 1) / SLIP_TAPER;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the motorway has no barrier by a game cell that's beside it, as
// it's driven onto from there or off it.
//
//////////////////////////////////////////////////////////////////////////
bool IsMotorwayOpen(CCityLayout* pcLayout, SInt32Vec2 sBeside, bool bAlongX)
{
	return IsSlipTop(pcLayout, sBeside) || (GetMergeWidth(pcLayout, sBeside, bAlongX, PATTERN_SIZE / 2) > 0);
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
		iAcross = GetAcross(&psStation->cRect, bAlongX, x, y);
		iAlong = GetAlong(&psStation->cRect, bAlongX, x, y);
		if (((iAcross == LINE_LANE_WIDTH - 1) || (iAcross == gasLineKinds[LK_Railway].iWidth - LINE_LANE_WIDTH)) &&
			(iAlong >= PLATFORM_LENGTH) && (iAlong < PLATFORM_LENGTH + STATION_STAIRS))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What's along every edge of the ground that's over the canal's water.  Where the water has a corner the ground's only touches it, and has
// the one fine cell in which the railings to either side meet.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildQuays(void)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sStep;
	SInt32Vec2	sBefore;
	int32		iLevel;
	int32		iSide;
	int32		iPost;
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
				if (!IsCanalWater(mpcLayout, sCell.x + sStep.x, sCell.y + sStep.y))
				{
					sBefore = GetSideStep(GetSideBefore(iSide));
					if (!IsCanalWater(mpcLayout, sCell.x + sBefore.x, sCell.y + sBefore.y) && HasQuayRailing(sCell, sStep, sBefore) && HasQuayRailing(sCell, sBefore, sStep))
					{
						if (!bEdge)
						{
							Read(sCell, iLevel);
						}
						bEdge = true;
						FillSide(&msPattern, (ECitySide)iSide, 0, 1, 0, 1, PAVEMENT_SURFACE_Z + 4, PAVEMENT_SURFACE_Z + 5, FK_Railing);
						FillSide(&msPattern, (ECitySide)iSide, 0, 1, 0, 1, PAVEMENT_SURFACE_Z + 2, PAVEMENT_SURFACE_Z + 3, FK_Railing);
					}
					continue;
				}
				if (!bEdge)
				{
					Read(sCell, iLevel);
				}
				bEdge = true;
				if (IsDockWater(mpcLayout, sCell.x + sStep.x, sCell.y + sStep.y))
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
// Whether what's beside a game cell that way has a railing over the water that's the other way from it.
//
//////////////////////////////////////////////////////////////////////////
bool CLineBuilder::HasQuayRailing(SInt32Vec2 sCell, SInt32Vec2 sBeside, SInt32Vec2 sWater)
{
	SInt32Vec2	sNext;

	sNext.Init(sCell.x + sBeside.x, sCell.y + sBeside.y);
	return (mpcLayout->GetGround(sNext.x, sNext.y) != CG_Lot) && IsCanalWater(mpcLayout, sNext.x + sWater.x, sNext.y + sWater.y) && !IsDockWater(mpcLayout, sNext.x + sWater.x, sNext.y + sWater.y);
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
	return (GetLineHeight(eKind) - mpcGrid->GetBase(sCell.x, sCell.y)) / PATTERN_SIZE;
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
void CLineBuilder::BuildRailway(int32 iAcross, SInt32Vec2 sCell)
{
	int32	iWidth;
	int32	iLevel;
	bool	bMirror;
	bool	bEdge;

	iWidth = GetDeckWidth(LK_Railway);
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
	SLayoutLot*		psLot;
	SInt32Vec2		sBeside;
	SFinePattern	sBeams;
	int32			iWidth;
	int32			iLevel;
	int32			iFold;		//From the nearer side.
	bool			bMirror;

	iWidth = GetDeckWidth(LK_Motorway);
	if ((iAcross < 0) || (iAcross >= iWidth))
	{
		if ((iAcross >= -SLIP_WIDTH) && (iAcross < iWidth + SLIP_WIDTH))
		{
			BuildMerge((iAcross < 0) ? -1 - iAcross : iAcross - iWidth, iAlong, sCell, iAcross >= iWidth);
		}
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
	psLot = mpcLayout->GetLotAt(sCell.x, sCell.y);
	if ((iAlong % PIER_EVERY == PIER_EVERY / 2) && (psLot != NULL) && (psLot->eUse == LU_Undercroft))
	{
		Fill(0, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, 3, FK_ConcreteColumn);
		if (IsMotorwayPier(mpcLayout, sCell.x, sCell.y))
		{
			sBeams = msPattern;
			BuildPier(sCell, iLevel - 1);
			msPattern = sBeams;
		}
	}
	Put(sCell, iLevel - 1);

	ClearPattern(&msPattern);
	Fill(0, 0, ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_Asphalt);
	switch (iFold)
	{
	case 0:
		sBeside = GetCell(gasLineKinds[LK_Motorway].iMargin + (bMirror ? iWidth : -1), iAlong);
		if (IsMotorwayOpen(mpcLayout, sBeside, mbTurned))
		{
			BuildMergeLine(sBeside, bMirror);
			break;
		}
		Mirror(MOTORWAY_LINE, 0, ROAD_SURFACE_Z, MOTORWAY_LINE + 1, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_YellowRoadLine, bMirror);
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
// What's painted at the motorway's edge where a lane's beside it: dashes, or
// that lane's own line where it comes in to where the motorway's goes on.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildMergeLine(SInt32Vec2 sBeside, bool bMirror)
{
	int32	iLine;
	int32	i;
	bool	bAny;

	bAny = false;
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iLine = GetMergeLine(mpcLayout, sBeside, mbTurned, i);
		if (iLine >= 0)
		{
			Mirror(iLine, i, ROAD_SURFACE_Z, iLine + 1, i + 1, ROAD_SURFACE_Z + 1, FK_YellowRoadLine, bMirror);
			bAny = true;
		}
	}
	if (!bAny)
	{
		Mirror(0, 0, ROAD_SURFACE_Z, 1, PATTERN_SIZE / 2, ROAD_SURFACE_Z + 1, FK_PaintedRoadLine, bMirror);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lane that a slip road ends in, and its barrier, which comes in to the
// motorway's at the end.  iOut is how many game cells out from that it is.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildMerge(int32 iOut, int32 iAlong, SInt32Vec2 sCell, bool bMirror)
{
	SFinePattern	sRoad;
	int32			aiEdges[PATTERN_SIZE];		//Where it ends at each fine cell along it, which may not be in this game cell.
	int32			iLine;
	int32			iLevel;
	int32			iFrom;
	int32			i;
	bool			bAny;

	bAny = false;
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		aiEdges[i] = (iOut + 1) * PATTERN_SIZE - GetMergeWidth(mpcLayout, sCell, mbTurned, i);
		bAny = bAny || (aiEdges[i] < PATTERN_SIZE);
	}
	if (!bAny)
	{
		return;
	}

	iLevel = GetLineLevel(sCell, LK_Motorway);
	ClearPattern(&msPattern);
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iFrom = Greater(aiEdges[i], 0);
		Mirror(iFrom, i, ROAD_SURFACE_Z, PATTERN_SIZE, i + 1, ROAD_SURFACE_Z + 1, FK_Asphalt, bMirror);
		if ((aiEdges[i] >= 0) && (aiEdges[i] < PATTERN_SIZE))
		{
			Mirror(iFrom, i, 0, iFrom + 1, i + 1, 4, FK_ConcreteBarrier, bMirror);
		}
		iLine = (iOut + 1) * PATTERN_SIZE + GetMergeLine(mpcLayout, sCell, mbTurned, i);
		if ((iLine >= 0) && (iLine < PATTERN_SIZE))
		{
			Mirror(iLine, i, ROAD_SURFACE_Z, iLine + 1, i + 1, ROAD_SURFACE_Z + 1, FK_YellowRoadLine, bMirror);
		}
	}
	if ((iAlong % MOTORWAY_LIGHTS == 0) && (aiEdges[0] == 0) && (aiEdges[PATTERN_SIZE - 1] == 0))
	{
		Mirror(0, 3, 3, 1, 5, 5, FK_StreetLamp, bMirror);
	}
	sRoad = msPattern;

	if (IsMotorwayPier(mpcLayout, sCell.x, sCell.y))
	{
		for (i = mpcGrid->GetGroundLevel(sCell.x, sCell.y); i < iLevel - 1; i++)
		{
			Read(sCell, i);
			Mirror((iOut == 0) ? 0 : PATTERN_SIZE - PIER_LENGTH / 2, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, (iOut == 0) ? PIER_LENGTH / 2 : PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, PATTERN_SIZE, FK_ConcreteColumn, bMirror);
			Put(sCell, i);
		}
	}
	ClearPattern(&msPattern);
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iFrom = Greater(aiEdges[i], 0);
		Mirror(iFrom, i, 3, PATTERN_SIZE, i + 1, PATTERN_SIZE, FK_Concrete, bMirror);
		if ((aiEdges[i] >= 0) && (aiEdges[i] < PATTERN_SIZE))
		{
			Mirror(iFrom, i, 2, iFrom + 1, i + 1, PATTERN_SIZE, FK_ConcreteColumn, bMirror);
			Mirror(iFrom, i, 4, iFrom + 1, i + 1, 5, FK_Conduit, bMirror);
		}
	}
	if (IsMotorwayPier(mpcLayout, sCell.x, sCell.y))
	{
		Fill(0, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, 3, FK_ConcreteColumn);
	}
	Put(sCell, iLevel - 1);
	msPattern = sRoad;
	Put(sCell, iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// From the ground up to under the level of beams.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildPier(SInt32Vec2 sCell, int32 iLevels)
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
// The same, but iBottom and iHigh are from the ground, and it's only as
// much of it as is in a level.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::FillLevel(int32 iLevel, int32 iAcross, int32 iAlong, int32 iBottom, int32 iAcrossTo, int32 iAlongTo, int32 iHigh, uint16 uiKind, bool bMirror)
{
	Mirror(iAcross, iAlong, Greater(iBottom - iLevel * PATTERN_SIZE, 0), iAcrossTo, iAlongTo, Lesser(iHigh - iLevel * PATTERN_SIZE, PATTERN_SIZE), uiKind, bMirror);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildSlip(size uiLot)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sCell;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	mbTurned = IsAlongX(psLot->eFront);
	for (sCell.y = psLot->cRect.GetTop(); sCell.y < psLot->cRect.GetBottom(); sCell.y++)
	{
		for (sCell.x = psLot->cRect.GetLeft(); sCell.x < psLot->cRect.GetRight(); sCell.x++)
		{
			BuildSlipCell(psLot, sCell);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The slopes that go up away from a side.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetSlopeFrom(ECitySide eSide)
{
	switch (eSide)
	{
	case CS_North:	return SLOPE_SOUTH_EAST | SLOPE_SOUTH_WEST;
	case CS_East:	return SLOPE_NORTH_WEST | SLOPE_SOUTH_WEST;
	case CS_South:	return SLOPE_NORTH_WEST | SLOPE_NORTH_EAST;
	default:		return SLOPE_NORTH_EAST | SLOPE_SOUTH_EAST;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's on piers, as the motorway is, down to where nobody would fit under
// it, and from there on it's solid.  The barriers at its sides end where it
// joins the motorway.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildSlipCell(SLayoutLot* psLot, SInt32Vec2 sCell)
{
	SInt32Vec2	sBeside;
	ECitySide	eSide;
	uint8		uiLean;
	bool		bMirror;
	bool		bSolid;
	bool		bPier;
	bool		bBarrier;
	int32		iGround;	//Of the levels.
	int32		iRise;		//Of the road, at its lower end.
	int32		iClimb;		//In halves of a game cell.
	int32		iFirst;
	int32		iLean;		//The first that leans.  What's under the road where it's solid is level, so that it's level wherever it's cut.
	int32		iLevel;

	iClimb = GetSlipClimb(psLot, 2 * sCell.x + 1, 2 * sCell.y + 1, 2);
	uiLean = ((iClimb > 0) && (iClimb < 2 * gasLineKinds[LK_Motorway].iHeight)) ? GetSlopeFrom(psLot->eFront) : (uint8)SLOPE_FLAT;
	iRise = iClimb / 2;
	bMirror = mbTurned ? (sCell.y != psLot->cRect.GetTop()) : (sCell.x != psLot->cRect.GetLeft());
	eSide = mbTurned ? (bMirror ? CS_South : CS_North) : (bMirror ? CS_East : CS_West);
	sBeside = GetBeside(sCell.x, sCell.y, eSide);
	bBarrier = !IsSlipTop(mpcLayout, sCell) || (mpcLayout->GetGround(sBeside.x, sBeside.y) != CG_Lot);
	bSolid = iRise - SLIP_EDGE < SLIP_CLEAR;
	bPier = (iRise - SLIP_BEAM >= SLIP_CLEAR) && (iRise % PIER_EVERY == PIER_EVERY / 2);
	iGround = mpcGrid->GetGroundLevel(sCell.x, sCell.y);
	iFirst = bSolid ? 0 : (iRise - (bPier ? SLIP_BEAM : SLIP_EDGE)) / PATTERN_SIZE;
	iLean = bSolid ? iRise / PATTERN_SIZE : iFirst;

	for (iLevel = 0; bPier && (iLevel < iFirst); iLevel++)
	{
		Read(sCell, iGround + iLevel);
		Mirror(PATTERN_SIZE - PIER_LENGTH / 2, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, PATTERN_SIZE, FK_ConcreteColumn, bMirror);
		Put(sCell, iGround + iLevel);
	}
	for (iLevel = iFirst; iLevel * PATTERN_SIZE < iRise + (bBarrier ? 4 : 1); iLevel++)
	{
		ClearPattern(&msPattern);
		if (bSolid)
		{
			FillLevel(iLevel, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, iRise, FK_Concrete, bMirror);
		}
		else
		{
			FillLevel(iLevel, 0, 0, iRise - SLIP_SLAB, PATTERN_SIZE, PATTERN_SIZE, iRise, FK_Concrete, bMirror);
			FillLevel(iLevel, 0, 0, iRise - SLIP_EDGE, 1, PATTERN_SIZE, iRise, FK_ConcreteColumn, bMirror);
			FillLevel(iLevel, 0, 0, iRise - 4, 1, PATTERN_SIZE, iRise - 3, FK_Conduit, bMirror);
		}
		if (bPier)
		{
			FillLevel(iLevel, 0, (PATTERN_SIZE - PIER_LENGTH) / 2, iRise - SLIP_BEAM, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, iRise - SLIP_SLAB, FK_ConcreteColumn, bMirror);
			FillLevel(iLevel, PATTERN_SIZE - PIER_LENGTH / 2, (PATTERN_SIZE - PIER_LENGTH) / 2, 0, PATTERN_SIZE, (PATTERN_SIZE + PIER_LENGTH) / 2, iRise - SLIP_BEAM, FK_ConcreteColumn, bMirror);
		}
		FillLevel(iLevel, 0, 0, iRise + ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, iRise + ROAD_SURFACE_Z + 1, FK_Asphalt, bMirror);
		if (bBarrier)
		{
			FillLevel(iLevel, 0, 0, iRise, 1, PATTERN_SIZE, iRise + 4, FK_ConcreteBarrier, bMirror);
			FillLevel(iLevel, MOTORWAY_LINE, 0, iRise + ROAD_SURFACE_Z, MOTORWAY_LINE + 1, PATTERN_SIZE, iRise + ROAD_SURFACE_Z + 1, FK_YellowRoadLine, bMirror);
		}
		if ((uiLean == SLOPE_FLAT) || (iLevel < iLean))
		{
			Put(sCell, iGround + iLevel);
		}
		else
		{
			mpcGrid->SetPattern(sCell.x, sCell.y, iGround + iLevel, mpcGrid->GetPatterns()->AddLeaning(&msPattern, (uint8)(uiLean | (((iLevel == iLean) && (bSolid || bPier)) ? LEAN_DOWN : LEAN_OVER))));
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
	int32	iSide;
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
	for (iSide = 0; iSide < 2; iSide++)
	{
		iAcross = (iSide == 0) ? LINE_LANE_WIDTH - 1 : iWidth - LINE_LANE_WIDTH;
		for (i = 0; i < STATION_STAIRS; i++)
		{
			BuildStairs(iAcross, i, GetCell(iAcross, iFrom + PLATFORM_LENGTH + i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A slab over the lane, with a railing at its back and its ends but for the
// stairs at the last, and a roof on posts over its outer half.  The nearer
// platform has only the posts' lamps, so that who's on it can be seen.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildPlatform(int32 iAcross, int32 iAlong, SInt32Vec2 sCell)
{
	int32	iLevel;
	int32	iFromEnd;
	bool	bMirror;
	bool	bOuter;
	bool	bRailed;
	bool	bRoof;
	bool	bPost;

	iLevel = GetLineLevel(sCell, LK_Railway);
	bMirror = iAcross >= LINE_LANE_WIDTH;
	bOuter = (iAcross == 0) || (iAcross == gasLineKinds[LK_Railway].iWidth - 1);
	iFromEnd = Lesser(iAlong, PLATFORM_LENGTH - 1 - iAlong);
	bRailed = (iAlong == 0) || (bOuter && (iFromEnd == 0));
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
	}
	if (bRailed)
	{
		Fill(0, (iAlong == 0) ? 0 : PATTERN_SIZE - 1, PLATFORM_Z, PATTERN_SIZE, (iAlong == 0) ? 1 : PATTERN_SIZE, PATTERN_SIZE, FK_Railing);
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
	}
	if (bRailed)
	{
		Fill(0, (iAlong == 0) ? 0 : PATTERN_SIZE - 1, 0, PATTERN_SIZE, (iAlong == 0) ? 1 : PATTERN_SIZE, 2, FK_Railing);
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
// the platform.  They go down towards the line's end, a fine cell for each
// along as those indoors do, from a landing that's as long as is left over.
// They're as wide as the cell, with a banister up both sides, and open
// underneath.
//
//////////////////////////////////////////////////////////////////////////
void CLineBuilder::BuildStairs(int32 iAcross, int32 iStep, SInt32Vec2 sCell)
{
	uint16	uiRail;
	int32	iGround;
	int32	iHigh;
	int32	iFine;
	int32	iTread;
	int32	iLevel;
	int32	iBase;

	iGround = mpcGrid->GetGroundLevel(sCell.x, sCell.y);
	iHigh = (GetLineLevel(sCell, LK_Railway) - iGround) * PATTERN_SIZE + PLATFORM_Z;
	for (iLevel = iGround; iLevel <= iGround + iHigh / PATTERN_SIZE + 1; iLevel++)
	{
		Read(sCell, iLevel);
		iBase = (iLevel - iGround) * PATTERN_SIZE;
		for (iFine = 0; iFine < PATTERN_SIZE; iFine++)
		{
			//The top of the tread there, over the lane's own surface.
			iTread = Lesser(iHigh, PROP_FOOT + (STATION_STAIRS - iStep) * PATTERN_SIZE - 1 - iFine);
			uiRail = (iTread == iHigh) ? FK_Railing : FK_Banister;
			uiRail = (uint16)(((iTread == iHigh) && (iTread == PROP_FOOT + (STATION_STAIRS - iStep) * PATTERN_SIZE - 1 - iFine)) ? (uint16)FK_NewelPost : uiRail);	//Where the two meet.
			Fill(0, iFine, Greater(iTread - 1 - iBase, 0), PATTERN_SIZE, iFine + 1, Lesser(iTread - iBase, PATTERN_SIZE), FK_ConcreteTread);
			Fill(0, iFine, Greater(Greater(iTread - 4, PROP_FOOT) - iBase, 0), PATTERN_SIZE, iFine + 1, Lesser(iTread - 1 - iBase, PATTERN_SIZE), FK_ConcreteStair);
			Fill(0, iFine, Greater(iTread - iBase, 0), 1, iFine + 1, Lesser(iTread + STATION_BANISTER - iBase, PATTERN_SIZE), uiRail);
			Fill(PATTERN_SIZE - 1, iFine, Greater(iTread - iBase, 0), PATTERN_SIZE, iFine + 1, Lesser(iTread + STATION_BANISTER - iBase, PATTERN_SIZE), uiRail);
		}
		Put(sCell, iLevel);
	}
}

