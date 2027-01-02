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
#include <math.h>
#include "AreaMover.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CitySimulation.h"
#include "CityTraffic.h"
#include "WayLines.h"


#define WAY_NEARER			(WALK_UNITS / 2)	//How much nearer than the ground that it's along it's taken to be, so as to be seen on that.
#define WAY_DOTS			8					//Pixels from one dot to the next,
#define WAY_DOT				3					//and how long each is.
#define WAY_THICK			2					//Pixels.
#define WAY_RING_WIDE		9					//Pixels, half of it: as flat as the ground looks.
#define WAY_RING_HIGH		5
#define WAY_RING_SIDES		16
#define WAY_END_WIDE		4
#define WAY_CROSS_WIDE		8

#define WAY_STREET_COLOUR	GetColour(0x50ff60)
#define WAY_INDOORS_COLOUR	GetColour(0xffe040)
#define WAY_CLIMB_COLOUR	GetColour(0xff9030)
#define WAY_RIDE_COLOUR		GetColour(0x50b0ff)
#define WAY_DRIVE_COLOUR	GetColour(0xff60d8)
#define WAY_UNKNOWN_COLOUR	GetColour(0xc0c0c0)
#define WAY_MARK_COLOUR		GetColour(0xffffff)
#define WAY_EDGE_COLOUR		GetColour(0x181010)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::Init(CCitySimulation* pcSimulation)
{
	mpcGrid = pcSimulation->GetWays()->GetGrid();
	mpcUnder = NULL;
	mcPoints.Init(pcSimulation);
	masLines.Init();
	masMarks.Init();
	muiEdge = 0;
	SetWhose(BEHAVIOUR_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::Kill(void)
{
	masMarks.Kill();
	masLines.Kill();
	mcPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of them that there is.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::SetWhose(uint16 uiWho, uint16 uiVehicle, uint16 uiTraffic)
{
	muiWho = uiWho;
	muiVehicle = uiVehicle;
	muiTraffic = uiTraffic;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it is now.  Under the ground there's nothing to see of it.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::Find(CCityArea* pcArea, CAreaOver* pcUnder)
{
	size	ui;

	mpcUnder = pcUnder;
	muiEdge = GetOrderedColour(WAY_EDGE_COLOUR, pcArea->GetDrawer()->IsBlueFirst());
	masLines.ReInit();
	masMarks.ReInit();
	FindPoints();
	if (pcArea->IsUnderGround() || (mcPoints.NumPoints() < 2))
	{
		return;
	}
	for (ui = 1; ui < mcPoints.NumPoints(); ui++)
	{
		if (!mcPoints.GetPoint(ui)->bAway)
		{
			AddLine(pcArea, mcPoints.GetPoint(ui - 1), mcPoints.GetPoint(ui));
		}
	}
	for (ui = 0; ui + 1 < mcPoints.NumParts(); ui++)
	{
		AddMark(pcArea, mcPoints.GetPoint(mcPoints.GetPart(ui)->uiTo), WM_PartEnd);
	}
	if ((mcPoints.GetPoint(1)->uiKind != WY_Ride) && (mcPoints.GetPoint(1)->uiKind != WY_Drive) && (mcPoints.GetPoint(1)->uiKind != WY_Unknown))
	{
		AddMark(pcArea, mcPoints.GetPoint(1), WM_Next);
	}
	AddMark(pcArea, mcPoints.GetPoint(mcPoints.NumPoints() - 1), WM_Goal);
}
void CWayLines::FindPoints(void)
{
	mcPoints.Clear();
	if (muiWho != BEHAVIOUR_NONE)
	{
		mcPoints.FindPerson(muiWho);
	}
	else if (muiVehicle != BEHAVIOUR_NONE)
	{
		mcPoints.FindOwned(muiVehicle);
	}
	else if (muiTraffic != BEHAVIOUR_NONE)
	{
		mcPoints.FindVehicle(muiTraffic);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a point is higher than what the area shows of the city there, and nothing's drawn that it's on.
//
//////////////////////////////////////////////////////////////////////////
bool CWayLines::IsOverShown(CCityArea* pcArea, SWayPoint* psPoint)
{
	SInt32Vec2	sCell;
	int32		iLevels;

	sCell = GetWalkCell(psPoint->sPlace);
	if (!mpcGrid->IsInside(sCell.x, sCell.y))
	{
		return false;
	}
	iLevels = pcArea->GetLevelsAt(sCell.x, sCell.y);
	if (psPoint->iStorey > 0)
	{
		return psPoint->iStorey > (iLevels - 1) / LEVELS_IN_STOREY;
	}
	return psPoint->sPlace.z > (mpcGrid->GetGroundLevel(sCell.x, sCell.y) + iLevels) * PATTERN_SIZE * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// Unless all of it's off the area.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::AddLine(CCityArea* pcArea, SWayPoint* psFrom, SWayPoint* psTo)
{
	SWayLine	sLine;

	sLine.sFrom = GetMoverPlace(pcArea, psFrom->sPlace);
	sLine.sTo = GetMoverPlace(pcArea, psTo->sPlace);
	if ((Greater(sLine.sFrom.x, sLine.sTo.x) < 0) || (Lesser(sLine.sFrom.x, sLine.sTo.x) >= pcArea->GetWidth()) ||
		(Greater(sLine.sFrom.y, sLine.sTo.y) < -WAY_THICK) || (Lesser(sLine.sFrom.y, sLine.sTo.y) > pcArea->GetHeight()))
	{
		return;
	}
	sLine.iDepthFrom = psFrom->sPlace.x + psFrom->sPlace.y + WAY_NEARER;
	sLine.iDepthTo = psTo->sPlace.x + psTo->sPlace.y + WAY_NEARER;
	sLine.uiColour = GetOrderedColour(GetWayColour(psTo->uiKind), pcArea->GetDrawer()->IsBlueFirst());
	sLine.bHidden = IsOverShown(pcArea, psFrom) || IsOverShown(pcArea, psTo);
	masLines.Add(&sLine);
}
void CWayLines::AddMark(CCityArea* pcArea, SWayPoint* psPoint, EWayMark eMark)
{
	SWayMark	sMark;

	sMark.uiMark = (uint8)eMark;
	sMark.sPlace = GetMoverPlace(pcArea, psPoint->sPlace);
	sMark.uiColour = GetOrderedColour((eMark == WM_PartEnd) ? GetWayColour(psPoint->uiKind) : WAY_MARK_COLOUR, pcArea->GetDrawer()->IsBlueFirst());
	masMarks.Add(&sMark);
}


//////////////////////////////////////////////////////////////////////////
//
// All of the edges come first, so that no line has the edge of another over it.  The marks are seen through whatever's in front of them.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;
	int32	i;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		DrawLine(psRows, masLines.Get(ui), muiEdge, -1, false);
		DrawLine(psRows, masLines.Get(ui), muiEdge, WAY_THICK, false);
	}
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		for (i = 0; i < WAY_THICK; i++)
		{
			DrawLine(psRows, masLines.Get(ui), masLines.Get(ui)->uiColour, i, true);
		}
	}
	for (ui = 0; ui < masMarks.NumElements(); ui++)
	{
		DrawMark(psRows, masMarks.Get(ui), muiEdge, SInt32Vec2(0, 1));
		DrawMark(psRows, masMarks.Get(ui), muiEdge, SInt32Vec2(1, 0));
		DrawMark(psRows, masMarks.Get(ui), masMarks.Get(ui)->uiColour, SInt32Vec2(0, 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So many pixels lower.  Where it isn't seen there's nothing of it, or dots, which stay where they are on the area as the line gets shorter.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::DrawLine(const SAreaRows* psRows, SWayLine* psLine, uint32 uiColour, int32 iDown, bool bDots)
{
	size	uiPixel;
	int32	iWide;
	int32	iHigh;
	int32	iSteps;
	int32	i;
	int32	x;
	int32	y;

	if ((Greater(psLine->sFrom.y, psLine->sTo.y) + iDown < psRows->iTop) || (Lesser(psLine->sFrom.y, psLine->sTo.y) + iDown >= psRows->iEnd))
	{
		return;
	}
	iWide = psLine->sTo.x - psLine->sFrom.x;
	iHigh = psLine->sTo.y - psLine->sFrom.y;
	iSteps = Greater(1, Greater(abs(iWide), abs(iHigh)));
	for (i = 0; i <= iSteps; i++)
	{
		x = psLine->sFrom.x + (int32)((int64)iWide * i / iSteps);
		y = psLine->sFrom.y + (int32)((int64)iHigh * i / iSteps) + iDown;
		if ((x < 0) || (x >= psRows->iWidth) || (y < psRows->iTop) || (y >= psRows->iEnd))
		{
			continue;
		}
		uiPixel = (size)y * psRows->iWidth + x;
		if ((!psLine->bHidden && (psLine->iDepthFrom + (int32)((int64)(psLine->iDepthTo - psLine->iDepthFrom) * i / iSteps) >= psRows->piDepths[uiPixel])) ||
			(bDots && (((abs(iWide) >= abs(iHigh)) ? x : y - iDown) % WAY_DOTS < WAY_DOT)))
		{
			psRows->puiColours[uiPixel] = uiColour;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its lines, so far aside of where it is.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::DrawMark(const SAreaRows* psRows, SWayMark* psMark, uint32 uiColour, SInt32Vec2 sOff)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		i;

	sAt.Init(psMark->sPlace.x + sOff.x, psMark->sPlace.y + sOff.y);
	if ((sAt.y + WAY_CROSS_WIDE < psRows->iTop) || (sAt.y - WAY_CROSS_WIDE >= psRows->iEnd))
	{
		return;
	}
	switch (psMark->uiMark)
	{
	case WM_Next:
		sFrom.Init(sAt.x + WAY_RING_WIDE, sAt.y);
		for (i = 1; i <= WAY_RING_SIDES; i++)
		{
			sTo.Init(sAt.x + (int32)lroundf(cosf(i * 2.0f * (float32)M_PI / WAY_RING_SIDES) * WAY_RING_WIDE), sAt.y + (int32)lroundf(sinf(i * 2.0f * (float32)M_PI / WAY_RING_SIDES) * WAY_RING_HIGH));
			DrawFlat(psRows, sFrom, sTo, uiColour);
			sFrom = sTo;
		}
		return;
	case WM_PartEnd:
		for (i = -WAY_END_WIDE; i <= WAY_END_WIDE; i++)
		{
			DrawFlat(psRows, SInt32Vec2(sAt.x - WAY_END_WIDE + abs(i), sAt.y + i), SInt32Vec2(sAt.x + WAY_END_WIDE - abs(i), sAt.y + i), uiColour);
		}
		return;
	default:
		for (i = 0; i < WAY_THICK; i++)
		{
			DrawFlat(psRows, SInt32Vec2(sAt.x - WAY_CROSS_WIDE + i, sAt.y - WAY_CROSS_WIDE / 2), SInt32Vec2(sAt.x + WAY_CROSS_WIDE + i, sAt.y + WAY_CROSS_WIDE / 2), uiColour);
			DrawFlat(psRows, SInt32Vec2(sAt.x - WAY_CROSS_WIDE + i, sAt.y + WAY_CROSS_WIDE / 2), SInt32Vec2(sAt.x + WAY_CROSS_WIDE + i, sAt.y - WAY_CROSS_WIDE / 2), uiColour);
		}
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over anything.
//
//////////////////////////////////////////////////////////////////////////
void CWayLines::DrawFlat(const SAreaRows* psRows, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint32 uiColour)
{
	int32	iSteps;
	int32	i;
	int32	x;
	int32	y;

	iSteps = Greater(1, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)));
	for (i = 0; i <= iSteps; i++)
	{
		x = sFrom.x + (sTo.x - sFrom.x) * i / iSteps;
		y = sFrom.y + (sTo.y - sFrom.y) * i / iSteps;
		if ((x >= 0) && (x < psRows->iWidth) && (y >= psRows->iTop) && (y < psRows->iEnd))
		{
			psRows->puiColours[(size)y * psRows->iWidth + x] = uiColour;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CWayPoints* CWayLines::GetPoints(void) { return &mcPoints; }
size CWayLines::NumLines(void) const { return masLines.NumElements(); }
SWayLine* CWayLines::GetLine(size uiLine) { return masLines.Get(uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// By EWayKind, over the area and on the map.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetWayColour(uint8 uiKind)
{
	switch (uiKind)
	{
	case WY_Street:		return WAY_STREET_COLOUR;
	case WY_Indoors:	return WAY_INDOORS_COLOUR;
	case WY_Climb:		return WAY_CLIMB_COLOUR;
	case WY_Ride:		return WAY_RIDE_COLOUR;
	case WY_Drive:		return WAY_DRIVE_COLOUR;
	default:			return WAY_UNKNOWN_COLOUR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One for each game cell that it turns in, or that it's gone another way from.  None for nobody's.
//
//////////////////////////////////////////////////////////////////////////
void FindMapWay(CArrayTemplate<SMapWay>* pasDest, CWayPoints* pcPoints)
{
	SWayPoint*	psPoint;
	SMapWay		sWay;
	size		ui;

	pasDest->ReInit();
	for (ui = 0; (pcPoints->NumPoints() > 1) && (ui < pcPoints->NumPoints()); ui++)
	{
		psPoint = pcPoints->GetPoint(ui);
		sWay.sCell = GetWalkCell(psPoint->sPlace);
		sWay.sColour = GetWayColour(psPoint->uiKind);
		sWay.bAway = psPoint->bAway;
		if (pasDest->IsEmpty() || (pasDest->Tail()->sCell.x != sWay.sCell.x) || (pasDest->Tail()->sCell.y != sWay.sCell.y) || sWay.bAway)
		{
			pasDest->Add(&sWay);
		}
	}
}

