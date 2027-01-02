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
#include <stdlib.h>
#include "AreaMovers.h"
#include "CellLines.h"
#include "CityPlaces.h"
#include "CityUnits.h"
#include "FootPaths.h"
#include "IndoorWays.h"


#define CELL_LINE_MOST_ROWS		CELL_LINE_BAND		//None's as high as a band.
#define CELL_LINE_APART			DEPTH_BEHIND		//How far what's seen can be from a line that's on it.
#define CELL_BODY				4					//Fine cells over a floor where what's solid is in the way of somebody's legs.


static const uint32	gauiCellColours[CLM_Max] =
{
	0x8098a8,	//CLM_Tight
	0x50e078,	//CLM_Stand
	0xff5040,	//CLM_Solid
	0xffd838,	//CLM_Door
};


//////////////////////////////////////////////////////////////////////////
//
// Both outlive this.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::Init(CCityGrid* pcGrid, CIndoorWays* pcWays)
{
	mpcGrid = pcGrid;
	mpcWays = pcWays;
	mpcUnder = NULL;
	masFloors.Init();
	mauiFloors.Init();
	masFound.Init();
	masLines.Init();
	mauiFirst.Init();
	memset(mauiColours, 0, sizeof(mauiColours));
	msCorner.Init(0, 0);
	msNorth.Init(0, 0);
	msSize.Init(0, 0);
	miSide = 0;
	mbFound = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::Kill(void)
{
	mauiFirst.Kill();
	masLines.Kill();
	masFound.Kill();
	mauiFloors.Kill();
	masFloors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They're found again when they're next asked for.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::Forget(void) { mbFound = false; }


//////////////////////////////////////////////////////////////////////////
//
// Every line that's on the area, unless they've been found already.  There are none under the ground.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::Find(CCityArea* pcArea, CAreaOver* pcUnder)
{
	SInt32Vec2	sCell;
	size		ui;
	int32		iStorey;
	int32		iBottom;
	int32		iTop;
	int32		i;

	mpcUnder = pcUnder;
	if (mbFound)
	{
		return;
	}
	for (i = 0; i < CLM_Max; i++)
	{
		mauiColours[i] = GetOrderedColour(GetColour(gauiCellColours[i]), pcArea->GetDrawer()->IsBlueFirst());
	}
	miSide = pcArea->GetReach() * 2 + 1;
	msCorner.Init(pcArea->GetMiddle().x - pcArea->GetReach(), pcArea->GetMiddle().y - pcArea->GetReach());
	msNorth = pcArea->GetPlace(0, 0, 0);
	msSize.Init(pcArea->GetWidth(), pcArea->GetHeight());
	masFloors.ReInit();
	masFound.ReInit();
	mauiFloors.Resize((size)miSide * miSide);
	mauiFloors.Zero();
	for (sCell.y = Greater(0, msCorner.y); !pcArea->IsUnderGround() && (sCell.y < Lesser(mpcGrid->GetDepth(), msCorner.y + miSide)); sCell.y++)
	{
		for (sCell.x = Greater(0, msCorner.x); sCell.x < Lesser(mpcGrid->GetWidth(), msCorner.x + miSide); sCell.x++)
		{
			iStorey = GetStoreyShown(pcArea, sCell);
			if ((iStorey >= 0) && IsOnArea(pcArea, sCell, mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey), mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey) + PATTERN_SIZE))
			{
				FindFloor(sCell, iStorey);
			}
			iBottom = mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT;
			iTop = Lesser(mpcGrid->GetLevels(sCell.x, sCell.y), mpcGrid->GetGroundLevel(sCell.x, sCell.y) + pcArea->GetLevelsAt(sCell.x, sCell.y) + 1) * PATTERN_SIZE + mpcGrid->GetBase(sCell.x, sCell.y);
			if ((iTop > iBottom) && IsOnArea(pcArea, sCell, iBottom, iTop))
			{
				FindWalls(sCell, iBottom, iTop);
			}
		}
	}
	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		AddFloorLines(masFloors.Get(ui));
	}
	SortLines();
	mbFound = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The storey whose floor's looked down on, or the ground's where nothing's built over it.  -1 where that's a roof.
//
//////////////////////////////////////////////////////////////////////////
int32 CCellLines::GetStoreyShown(CCityArea* pcArea, SInt32Vec2 sCell)
{
	int32	iStorey;

	iStorey = (pcArea->GetLevelsAt(sCell.x, sCell.y) - 1) / LEVELS_IN_STOREY;
	if ((iStorey > 0) && (mpcWays->GetRooms()->GetKind(sCell.x, sCell.y, iStorey) != RK_None))
	{
		return iStorey;
	}
	if (mpcGrid->GetLevels(sCell.x, sCell.y) <= mpcGrid->GetGroundLevel(sCell.x, sCell.y) + 1)
	{
		return 0;
	}
	return (iStorey == 0) ? 0 : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a game cell between two heights could be.
//
//////////////////////////////////////////////////////////////////////////
bool CCellLines::IsOnArea(CCityArea* pcArea, SInt32Vec2 sCell, int32 iBottom, int32 iTop)
{
	SInt32Vec2	sLow;
	SInt32Vec2	sHigh;

	sLow = pcArea->GetPlace(sCell.x, sCell.y, iBottom);
	sHigh = pcArea->GetPlace(sCell.x, sCell.y, iTop);
	return (sLow.x > -CELL_HALF_WIDTH * 2) && (sLow.x < msSize.x + CELL_HALF_WIDTH * 2) && (sHigh.y < msSize.y) && (sLow.y > -CELL_HALF_HEIGHT * 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::FindFloor(SInt32Vec2 sCell, int32 iStorey)
{
	SCellFloor*	psFloor;
	SInt32Vec2	sFine;
	int32		i;

	psFloor = masFloors.Add();
	psFloor->sCell = sCell;
	*mauiFloors.Get((size)(sCell.y - msCorner.y) * miSide + (sCell.x - msCorner.x)) = (uint32)masFloors.NumElements();
	for (i = 0; i < CELL_MARKS; i++)
	{
		sFine.Init(sCell.x * PATTERN_SIZE + (i & (PATTERN_SIZE - 1)), sCell.y * PATTERN_SIZE + (i >> PATTERN_SHIFT));
		psFloor->aiHigh[i] = mpcWays->GetFloorHeight(sFine, iStorey);
		psFloor->auiMarks[i] = FindMark(sFine, iStorey, psFloor->aiHigh[i] / WALK_UNITS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody can be in a doorway, but it's the door that's shown.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCellLines::FindMark(SInt32Vec2 sFine, int32 iStorey, int32 iHigh)
{
	CFootRoom*	pcRoom;
	bool		bStand;

	if (IsSlidingDoorKind(mpcGrid->GetKind(sFine.x, sFine.y, iHigh + 1)) || IsRisingDoorKind(mpcGrid->GetKind(sFine.x, sFine.y, iHigh + 1)))
	{
		return CLM_Door;
	}
	pcRoom = mpcWays->GetPaths()->GetRoom();
	bStand = (iStorey == 0) && (pcRoom->CanStand(sFine) || pcRoom->CanStandInRoad(sFine));
	if (bStand || mpcWays->GetFloors()->CanStand(MakeCityPlace(sFine, iStorey)))
	{
		return CLM_Stand;
	}
	return mpcGrid->HasSolid(sFine.x, sFine.y, iHigh, CELL_BODY) ? CLM_Solid : CLM_Tight;
}


//////////////////////////////////////////////////////////////////////////
//
// CLM_None if that's not on a floor that's been found.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCellLines::GetFloorAt(SInt32Vec2 sFine, int32* piHigh)
{
	uint32	uiFloor;
	int32	x;
	int32	y;
	int32	i;

	x = (sFine.x >> PATTERN_SHIFT) - msCorner.x;
	y = (sFine.y >> PATTERN_SHIFT) - msCorner.y;
	if ((x < 0) || (y < 0) || (x >= miSide) || (y >= miSide))
	{
		return CLM_None;
	}
	uiFloor = *mauiFloors.Get((size)y * miSide + x);
	if (uiFloor == 0)
	{
		return CLM_None;
	}
	i = (sFine.y & (PATTERN_SIZE - 1)) * PATTERN_SIZE + (sFine.x & (PATTERN_SIZE - 1));
	*piHigh = masFloors.Get(uiFloor - 1)->aiHigh[i];
	return masFloors.Get(uiFloor - 1)->auiMarks[i];
}


//////////////////////////////////////////////////////////////////////////
//
// Each fine cell has its north and west edges, and the other two where what's beside them isn't at the same height.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::AddFloorLines(SCellFloor* psFloor)
{
	SInt32Vec2	sAt;
	uint8		uiMark;
	int32		iHigh;
	int32		i;

	for (i = 0; i < CELL_MARKS; i++)
	{
		sAt.Init(psFloor->sCell.x * PATTERN_SIZE + (i & (PATTERN_SIZE - 1)), psFloor->sCell.y * PATTERN_SIZE + (i >> PATTERN_SHIFT));
		uiMark = psFloor->auiMarks[i];
		iHigh = psFloor->aiHigh[i];
		AddFloorLine(uiMark, iHigh, SInt32Vec2(sAt.x, sAt.y - 1), sAt, SInt32Vec2(sAt.x + 1, sAt.y), true);
		AddFloorLine(uiMark, iHigh, SInt32Vec2(sAt.x - 1, sAt.y), sAt, SInt32Vec2(sAt.x, sAt.y + 1), true);
		AddFloorLine(uiMark, iHigh, SInt32Vec2(sAt.x, sAt.y + 1), SInt32Vec2(sAt.x, sAt.y + 1), SInt32Vec2(sAt.x + 1, sAt.y + 1), false);
		AddFloorLine(uiMark, iHigh, SInt32Vec2(sAt.x + 1, sAt.y), SInt32Vec2(sAt.x + 1, sAt.y), SInt32Vec2(sAt.x + 1, sAt.y + 1), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edge between a fine cell and the one that's beside it, which has it instead if it's as high and bBoth isn't set.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::AddFloorLine(uint8 uiMark, int32 iHigh, SInt32Vec2 sBeside, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bBoth)
{
	uint8	uiBeside;
	int32	iBeside;

	uiBeside = GetFloorAt(sBeside, &iBeside);
	if ((uiBeside != CLM_None) && (iBeside == iHigh))
	{
		if (!bBoth)
		{
			return;
		}
		uiMark = Greater(uiMark, uiBeside);
	}
	AddLine(SInt32Vec3(sFrom.x * WALK_UNITS, sFrom.y * WALK_UNITS, iHigh), SInt32Vec3(sTo.x * WALK_UNITS, sTo.y * WALK_UNITS, iHigh), uiMark);
}


//////////////////////////////////////////////////////////////////////////
//
// The faces of a game cell's walls that are towards whoever's looking, between two heights.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::FindWalls(SInt32Vec2 sCell, int32 iBottom, int32 iTop)
{
	int32	x;
	int32	y;
	int32	z;
	int32	iBase;
	int32	i;

	iBase = mpcGrid->GetBase(sCell.x, sCell.y);
	for (z = iBottom; z < iTop; z++)
	{
		if (mpcGrid->GetPattern(sCell.x, sCell.y, (z - iBase) >> PATTERN_SHIFT).uiPattern == PATTERN_AIR)
		{
			z = (((z - iBase) >> PATTERN_SHIFT) + 1) * PATTERN_SIZE + iBase - 1;
			continue;
		}
		for (i = 0; i < CELL_MARKS; i++)
		{
			x = sCell.x * PATTERN_SIZE + (i & (PATTERN_SIZE - 1));
			y = sCell.y * PATTERN_SIZE + (i >> PATTERN_SHIFT);
			if (GetWallMark(x, y, z) != CLM_None)
			{
				AddFace(x, y, z, SInt32Vec2(1, 0));
				AddFace(x, y, z, SInt32Vec2(0, 1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// CLM_None if it's neither a wall's, a window's nor a door's.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCellLines::GetWallMark(int32 x, int32 y, int32 z)
{
	EFineClass	eClass;

	eClass = GetFineKind(mpcGrid->GetPatternKind(x, y, z))->eClass;
	if (eClass == FC_Door)
	{
		return CLM_Door;
	}
	return ((eClass == FC_Wall) || (eClass == FC_Glass)) ? CLM_Solid : CLM_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of the side of it that's towards sOut, and CLM_None if there's more wall there.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCellLines::GetFaceMark(int32 x, int32 y, int32 z, SInt32Vec2 sOut) { return (GetWallMark(x + sOut.x, y + sOut.y, z) == CLM_None) ? GetWallMark(x, y, z) : (uint8)CLM_None; }


//////////////////////////////////////////////////////////////////////////
//
// A side has its lower edge and its farther one, and the other two where there's no more of it past them.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::AddFace(int32 x, int32 y, int32 z, SInt32Vec2 sOut)
{
	SInt32Vec3	sLow;
	SInt32Vec3	sAlong;
	uint8		uiMark;
	uint8		uiUnder;
	uint8		uiBefore;

	uiMark = GetFaceMark(x, y, z, sOut);
	if (uiMark == CLM_None)
	{
		return;
	}
	sLow.Init((x + sOut.x) * WALK_UNITS, (y + sOut.y) * WALK_UNITS, z * WALK_UNITS);
	sAlong.Init(sLow.x + sOut.y * WALK_UNITS, sLow.y + sOut.x * WALK_UNITS, sLow.z);
	uiUnder = GetFaceMark(x, y, z - 1, sOut);
	uiBefore = GetFaceMark(x - sOut.y, y - sOut.x, z, sOut);
	AddLine(sLow, sAlong, (uiUnder == CLM_None) ? uiMark : Greater(uiMark, uiUnder));
	AddLine(sLow, SInt32Vec3(sLow.x, sLow.y, sLow.z + WALK_UNITS), (uiBefore == CLM_None) ? uiMark : Greater(uiMark, uiBefore));
	if (GetFaceMark(x, y, z + 1, sOut) == CLM_None)
	{
		AddLine(SInt32Vec3(sLow.x, sLow.y, sLow.z + WALK_UNITS), SInt32Vec3(sAlong.x, sAlong.y, sLow.z + WALK_UNITS), uiMark);
	}
	if (GetFaceMark(x + sOut.y, y + sOut.x, z, sOut) == CLM_None)
	{
		AddLine(sAlong, SInt32Vec3(sAlong.x, sAlong.y, sLow.z + WALK_UNITS), uiMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unless it's off the area.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::AddLine(SInt32Vec3 sFrom, SInt32Vec3 sTo, uint8 uiMark)
{
	SCellLine*	psLine;
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;

	sOne = GetWalkScreenPlace(sFrom);
	sOther = GetWalkScreenPlace(sTo);
	sOne.Init(sOne.x + msNorth.x, sOne.y + msNorth.y);
	sOther.Init(sOther.x + msNorth.x, sOther.y + msNorth.y);
	if ((Greater(sOne.x, sOther.x) < 0) || (Lesser(sOne.x, sOther.x) >= msSize.x) || (Greater(sOne.y, sOther.y) < 0) || (Lesser(sOne.y, sOther.y) >= msSize.y))
	{
		return;
	}
	psLine = masFound.Add();
	psLine->iFromX = (int16)sOne.x;
	psLine->iFromY = (int16)sOne.y;
	psLine->iToX = (int16)sOther.x;
	psLine->iToY = (int16)sOther.y;
	psLine->iDepth = sFrom.x + sFrom.y;
	psLine->iNearer = (int16)(sTo.x + sTo.y - psLine->iDepth);
	psLine->uiMark = uiMark;
}


//////////////////////////////////////////////////////////////////////////
//
// Which band of rows the higher end of a line is in.
//
//////////////////////////////////////////////////////////////////////////
static size GetLineBand(const SCellLine* psLine) { return (size)(Greater(0, Lesser((int32)psLine->iFromY, (int32)psLine->iToY)) / CELL_LINE_BAND); }


//////////////////////////////////////////////////////////////////////////
//
// By their bands, so that whoever draws some of the rows needn't go through all of them.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::SortLines(void)
{
	SCellLine*	psLine;
	uint32		uiLines;
	uint32		uiBand;
	size		ui;

	mauiFirst.Resize((size)(msSize.y / CELL_LINE_BAND + 2));
	mauiFirst.Zero();
	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		(*mauiFirst.Get(GetLineBand(masFound.Get(ui))))++;
	}
	uiLines = 0;
	for (ui = 0; ui < mauiFirst.NumElements(); ui++)
	{
		uiBand = *mauiFirst.Get(ui);
		*mauiFirst.Get(ui) = uiLines + uiBand;		//Past its last, and back to its first as they're put in.
		uiLines += uiBand;
	}
	masLines.Resize(masFound.NumElements());
	for (ui = masFound.NumElements(); ui > 0; ui--)
	{
		psLine = masFound.Get(ui - 1);
		uiBand = --(*mauiFirst.Get(GetLineBand(psLine)));
		*masLines.Get(uiBand) = *psLine;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	uint32	ui;
	uint32	uiEnd;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	uiEnd = *mauiFirst.Get((psRows->iEnd - 1) / CELL_LINE_BAND + 1);
	for (ui = *mauiFirst.Get(Greater(0, psRows->iTop - CELL_LINE_MOST_ROWS) / CELL_LINE_BAND); ui < uiEnd; ui++)
	{
		DrawLine(psRows, masLines.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Halfway to its colour, those of its pixels that are in the rows, and that what's seen at is no nearer or further than they are.  Its last pixel's the first of the
// next one along.
//
//////////////////////////////////////////////////////////////////////////
void CCellLines::DrawLine(const SAreaRows* psRows, SCellLine* psLine)
{
	uint32	uiColour;
	size	uiPixel;
	int32	iSteps;
	int32	iDepth;
	int32	i;
	int32	x;
	int32	y;

	uiColour = (mauiColours[psLine->uiMark] >> 1) & 0x7f7f7f7f;
	iSteps = Greater(1, Greater(abs(psLine->iToX - psLine->iFromX), abs(psLine->iToY - psLine->iFromY)));
	for (i = 0; i < iSteps; i++)
	{
		x = psLine->iFromX + (psLine->iToX - psLine->iFromX) * i / iSteps;
		y = psLine->iFromY + (psLine->iToY - psLine->iFromY) * i / iSteps;
		if ((x < 0) || (x >= psRows->iWidth) || (y < psRows->iTop) || (y >= psRows->iEnd))
		{
			continue;
		}
		uiPixel = (size)y * psRows->iWidth + x;
		iDepth = psLine->iDepth + psLine->iNearer * i / iSteps;
		if (abs(iDepth - psRows->piDepths[uiPixel]) <= CELL_LINE_APART)
		{
			psRows->puiColours[uiPixel] = ((psRows->puiColours[uiPixel] >> 1) & 0x7f7f7f7f) + uiColour;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCellLines::NumLines(void) const { return masLines.NumElements(); }
SCellLine* CCellLines::GetLine(size uiLine) { return masLines.Get(uiLine); }
uint32 CCellLines::GetColourOf(uint8 uiMark) { return mauiColours[uiMark]; }


//////////////////////////////////////////////////////////////////////////
//
// An ECellMark: what a fine cell of the floor that's shown is.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCellLines::GetMark(SInt32Vec2 sFine)
{
	int32	iHigh;

	return GetFloorAt(sFine, &iHigh);
}

