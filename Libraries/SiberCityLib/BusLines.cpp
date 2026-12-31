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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BusLines.h"
#include "CityNumbers.h"


#define BUS_MAIN_COST		20		//What a game cell of an arterial counts as, and of a street.
#define BUS_STREET_COST		23
#define BUS_TURN_COST		500		//And a turn.
#define BUS_LOST			0x40000000
#define BUS_NEAR			26		//How far from a line's road a lot has it.
#define BUS_SHORTEST		90		//Of 100 of the city's shorter side.
#define BUS_LENGTH_MORE		300		//So that a short line isn't always the better.
#define BUS_FIRST_WORTH		10		//What a lot that's near no line yet is worth to one, and one that's near one.
#define BUS_SECOND_WORTH	3
#define BUS_STOPS_EVERY		56		//Game cells.
#define BUS_STOP_AFTER		10		//The first that one can be from the middle of the road behind it,
#define BUS_STOP_BEFORE		13		//and the last before that of the road ahead.
#define BUS_LINES_AREA		(CITY_CELLS_IN_KILOMETRE * CITY_CELLS_IN_KILOMETRE)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::Init(void)
{
	mpcLayout = NULL;
	mpcRoads = NULL;
	masStops.Init();
	masLines.Init();
	mauiWays.Init();
	masRuns.Init();
	masLineRuns.Init();
	masPossible.Init();
	mauiNodes.Init();
	maiCosts.Init();
	mauiBefore.Init();
	mauiQueue.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::Kill(void)
{
	mauiQueue.Kill();
	mauiBefore.Kill();
	maiCosts.Kill();
	mauiNodes.Kill();
	masPossible.Kill();
	masLineRuns.Kill();
	masRuns.Kill();
	mauiWays.Kill();
	masLines.Kill();
	masStops.Kill();
	mpcRoads = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBusLines::NumRuns(void) const { return masRuns.NumElements(); }
SBusRun* CBusLines::GetRun(size uiRun) { return masRuns.Get(uiRun); }
size CBusLines::NumStops(void) const { return masStops.NumElements(); }
SCityBusStop* CBusLines::GetStop(size uiStop) { return masStops.Get(uiStop); }
size CBusLines::NumLines(void) const { return masLines.NumElements(); }
SCityBusLine* CBusLines::GetLine(size uiLine) { return masLines.Get(uiLine); }
uint16 CBusLines::GetNodeOf(size uiLine, int32 iNode) { return *mauiWays.Get((size)masLines.Get(uiLine)->uiFirst + iNode); }
uint16 CBusLines::GetStopOf(size uiLine, int32 iStop) { return *mauiWays.Get((size)masLines.Get(uiLine)->uiFirst + masLines.Get(uiLine)->uiNodes + iStop); }
CArrayTemplate<SCityBusStop>* CBusLines::GetStops(void) { return &masStops; }
CArrayTemplate<SCityBusLine>* CBusLines::GetLines(void) { return &masLines; }
CArrayTemplate<uint16>* CBusLines::GetWays(void) { return &mauiWays; }


//////////////////////////////////////////////////////////////////////////
//
// The road that way, CITY_NONE if there's only an alley or nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusLines::GetDrivable(uint16 uiNode, int32 iSide)
{
	uint16	uiEdge;

	uiEdge = mpcRoads->GetNode(uiNode)->auiEdges[iSide];
	return ((uiEdge != CITY_NONE) && (mpcRoads->GetEdge(uiEdge)->uiKind <= CG_Street)) ? uiEdge : CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A road's node that isn't this one.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusLines::GetOther(uint16 uiEdge, uint16 uiNode)
{
	SCityEdge*	psEdge;

	psEdge = mpcRoads->GetEdge(uiEdge);
	return (psEdge->uiFrom == uiNode) ? psEdge->uiTo : psEdge->uiFrom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether roads that aren't alleys cross or meet there, as a junction of the traffic's is.
//
//////////////////////////////////////////////////////////////////////////
bool CBusLines::IsMeeting(uint16 uiNode)
{
	return ((GetDrivable(uiNode, CS_North) != CITY_NONE) || (GetDrivable(uiNode, CS_South) != CITY_NONE)) &&
		((GetDrivable(uiNode, CS_East) != CITY_NONE) || (GetDrivable(uiNode, CS_West) != CITY_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// The way from a node to another that's straight on from it.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusLines::GetSideTo(uint16 uiNode, uint16 uiNext)
{
	SCityNode*	psNode;
	SCityNode*	psNext;

	psNode = mpcRoads->GetNode(uiNode);
	psNext = mpcRoads->GetNode(uiNext);
	return ::GetSideTo(SInt32Vec2(psNode->uiX, psNode->uiY), SInt32Vec2(psNext->uiX, psNext->uiY));
}


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::Plan(CCityLayout* pcLayout, CRoadGraph* pcRoads)
{
	uint16	uiStart;
	uint16	uiEnd;
	uint16	uiNodes;
	int32	iShortest;
	size	ui;

	mpcLayout = pcLayout;
	mpcRoads = pcRoads;
	if (pcRoads->NumNodes() * CS_Max >= CITY_NONE)
	{
		return;		//A node and a side are one 16 bit number while the lines are planned.
	}
	uiNodes = (uint16)pcRoads->NumNodes();
	maiCosts.AddNum((size)uiNodes * CS_Max);
	mauiBefore.AddNum((size)uiNodes * CS_Max);
	iShortest = Lesser(pcLayout->GetWidth(), pcLayout->GetDepth()) * BUS_SHORTEST / 100;
	for (uiStart = 0; uiStart < uiNodes; uiStart++)
	{
		if ((pcRoads->GetNode(uiStart)->uiFlags & CITY_NODE_WAY_OUT) == 0)
		{
			continue;
		}
		FindFrom(uiStart);
		for (uiEnd = (uint16)(uiStart + 1); uiEnd < uiNodes; uiEnd++)
		{
			if ((pcRoads->GetNode(uiEnd)->uiFlags & CITY_NODE_WAY_OUT) != 0)
			{
				AddPossible(uiStart, uiEnd, iShortest);
			}
		}
	}
	PickLines();
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		AddRuns(ui);
	}
	mauiQueue.ReInit();
	mauiBefore.ReInit();
	maiCosts.ReInit();
	mauiNodes.ReInit();
	masPossible.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The best way from one way out of the city to everywhere, without turning back or going out of it.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::FindFrom(uint16 uiStart)
{
	SCityEdge*	psEdge;
	size		ui;
	uint16		uiNode;
	uint16		uiAt;
	uint16		uiNext;
	uint16		uiEdge;
	int32		iFrom;		//The side that was gone, CS_Max at the start.
	int32		iCost;
	int32		iSide;

	for (ui = 0; ui < maiCosts.NumElements(); ui++)
	{
		*maiCosts.Get(ui) = BUS_LOST;
	}
	mauiQueue.ReInit();
	uiAt = CITY_NONE;
	mauiQueue.Add(&uiAt);
	for (ui = 0; ui < mauiQueue.NumElements(); ui++)
	{
		uiAt = *mauiQueue.Get(ui);
		uiNode = (uiAt == CITY_NONE) ? uiStart : (uint16)(uiAt / CS_Max);
		iFrom = (uiAt == CITY_NONE) ? CS_Max : uiAt % CS_Max;
		if ((uiAt != CITY_NONE) && ((mpcRoads->GetNode(uiNode)->uiFlags & CITY_NODE_WAY_OUT) != 0))
		{
			continue;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			uiEdge = GetDrivable(uiNode, iSide);
			if ((uiEdge == CITY_NONE) || ((iFrom != CS_Max) && (iSide == GetOppositeSide(iFrom))))
			{
				continue;
			}
			psEdge = mpcRoads->GetEdge(uiEdge);
			iCost = (uiAt == CITY_NONE) ? 0 : *maiCosts.Get(uiAt);
			iCost += psEdge->uiLength * ((psEdge->uiKind == CG_Arterial) ? BUS_MAIN_COST : BUS_STREET_COST);
			iCost += ((iFrom != CS_Max) && (iSide != iFrom)) ? BUS_TURN_COST : 0;
			uiNext = (uint16)(GetOther(uiEdge, uiNode) * CS_Max + iSide);
			if (iCost < *maiCosts.Get(uiNext))
			{
				*maiCosts.Get(uiNext) = iCost;
				*mauiBefore.Get(uiNext) = uiAt;
				mauiQueue.Add(&uiNext);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way that FindFrom found from one way out to another, if it's long enough and doesn't come to anywhere twice.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::AddPossible(uint16 uiStart, uint16 uiEnd, int32 iShortest)
{
	SBusWay*	psWay;
	SCityNode*	psNode;
	SCityNode*	psLast;
	size		uiFirst;
	size		ui;
	size		uiOther;
	uint16		uiNode;
	uint16		uiAt;
	int32		iBest;
	int32		iSide;
	int32		iLength;
	bool		bTwice;

	iBest = 0;
	for (iSide = 1; iSide < CS_Max; iSide++)
	{
		iBest = (*maiCosts.Get((size)uiEnd * CS_Max + iSide) < *maiCosts.Get((size)uiEnd * CS_Max + iBest)) ? iSide : iBest;
	}
	if (*maiCosts.Get((size)uiEnd * CS_Max + iBest) == BUS_LOST)
	{
		return;
	}

	//From its end back to its start: it's gone both ways.
	uiFirst = mauiNodes.NumElements();
	for (uiAt = (uint16)(uiEnd * CS_Max + iBest); uiAt != CITY_NONE; uiAt = *mauiBefore.Get(uiAt))
	{
		uiNode = (uint16)(uiAt / CS_Max);
		mauiNodes.Add(&uiNode);
	}
	mauiNodes.Add(&uiStart);
	iLength = 0;
	bTwice = false;
	for (ui = uiFirst + 1; ui < mauiNodes.NumElements(); ui++)
	{
		psNode = mpcRoads->GetNode(*mauiNodes.Get(ui));
		psLast = mpcRoads->GetNode(*mauiNodes.Get(ui - 1));
		iLength += abs(psNode->uiX - psLast->uiX) + abs(psNode->uiY - psLast->uiY);
		for (uiOther = uiFirst; uiOther < ui; uiOther++)
		{
			bTwice = bTwice || (*mauiNodes.Get(uiOther) == *mauiNodes.Get(ui));
		}
	}
	if (bTwice || (iLength < iShortest))
	{
		mauiNodes.RemoveRange(uiFirst, mauiNodes.NumElements());
		return;
	}
	psWay = masPossible.Add();
	psWay->uiFirst = uiFirst;
	psWay->uiNodes = (uint16)(mauiNodes.NumElements() - uiFirst);
	psWay->iLength = iLength;
	psWay->bPicked = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBusLines::IsNear(SBusWay* psWay, CInt32Rect* pcRect)
{
	SCityNode*	psNode;
	SCityNode*	psLast;
	int32		iAcross;
	int32		iDown;
	int32		i;

	for (i = 1; i < psWay->uiNodes; i++)
	{
		psNode = mpcRoads->GetNode(*mauiNodes.Get((size)psWay->uiFirst + i));
		psLast = mpcRoads->GetNode(*mauiNodes.Get((size)psWay->uiFirst + i - 1));
		iAcross = Greater(Lesser(psNode->uiX, psLast->uiX) - pcRect->GetRight(), pcRect->GetLeft() - Greater(psNode->uiX, psLast->uiX));
		iDown = Greater(Lesser(psNode->uiY, psLast->uiY) - pcRect->GetBottom(), pcRect->GetTop() - Greater(psNode->uiY, psLast->uiY));
		if (Greater(iAcross, 0) + Greater(iDown, 0) <= BUS_NEAR)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One after another, whichever has the most building near it for its length.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::PickLines(void)
{
	CArrayTemplate<uint8>	auiNear;	//By way and lot.
	CArrayTemplate<uint8>	auiLines;	//How many lines each lot has.
	SLayoutLot*				psLot;
	SBusWay*				psWay;
	SBusWay*				psBest;
	size					uiBest;
	size					uiLots;
	size					ui;
	size					uiLot;
	int64					iWorth;
	int64					iBest;
	uint8					uiNear;
	int32					iLines;
	int32					i;

	auiNear.Init();
	auiLines.Init();
	uiLots = mpcLayout->GetLots()->NumElements();
	uiNear = 0;
	for (uiLot = 0; uiLot < uiLots; uiLot++)
	{
		auiLines.Add(&uiNear);
	}
	for (ui = 0; ui < masPossible.NumElements(); ui++)
	{
		for (uiLot = 0; uiLot < uiLots; uiLot++)
		{
			uiNear = IsNear(masPossible.Get(ui), &mpcLayout->GetLots()->Get(uiLot)->cRect) ? 1 : 0;
			auiNear.Add(&uiNear);
		}
	}

	iLines = Greater(1, mpcLayout->GetWidth() * mpcLayout->GetDepth() * BUS_LINES_MOST / BUS_LINES_AREA);
	for (i = 0; i < iLines; i++)
	{
		psBest = NULL;
		uiBest = 0;
		iBest = 0;
		for (ui = 0; ui < masPossible.NumElements(); ui++)
		{
			psWay = masPossible.Get(ui);
			iWorth = 0;
			for (uiLot = 0; (uiLot < uiLots) && !psWay->bPicked; uiLot++)
			{
				if (*auiNear.Get(ui * uiLots + uiLot) != 0)
				{
					psLot = mpcLayout->GetLots()->Get(uiLot);
					iWorth += (int64)psLot->cRect.GetWidth() * psLot->cRect.GetHeight() * psLot->iStoreys * ((*auiLines.Get(uiLot) == 0) ? BUS_FIRST_WORTH : ((*auiLines.Get(uiLot) == 1) ? BUS_SECOND_WORTH : 0));
				}
			}
			iWorth = iWorth * 16 / (psWay->iLength + BUS_LENGTH_MORE);
			if (iWorth > iBest)
			{
				iBest = iWorth;
				psBest = psWay;
				uiBest = ui;
			}
		}
		if (psBest == NULL)
		{
			break;
		}
		psBest->bPicked = true;
		AddLine(psBest, false);
		AddLine(psBest, true);
		for (uiLot = 0; uiLot < uiLots; uiLot++)
		{
			*auiLines.Get(uiLot) += *auiNear.Get(uiBest * uiLots + uiLot);
		}
	}
	auiLines.Kill();
	auiNear.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One way along it.  Its stops aren't known yet.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::AddLine(SBusWay* psWay, bool bBack)
{
	SCityBusLine*	psLine;
	int32			i;

	psLine = masLines.Add();
	memset(psLine, 0, sizeof(SCityBusLine));
	psLine->uiFirst = (uint16)mauiWays.NumElements();
	psLine->uiNodes = psWay->uiNodes;
	for (i = 0; i < psWay->uiNodes; i++)
	{
		mauiWays.Add(mauiNodes.Get((size)psWay->uiFirst + (bBack ? psWay->uiNodes - 1 - i : i)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The roads it goes along, that another line may have too.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::AddRuns(size uiLine)
{
	SCityBusLine*	psLine;
	SBusLineRun		sLineRun;
	SBusRun*		psRun;
	SCityNode*		psStart;
	SCityNode*		psEnd;
	uint16			uiStart;
	uint16			uiNode;
	int32			iSide;
	int32			i;

	psLine = masLines.Get(uiLine);
	sLineRun.uiLine = uiLine;
	uiStart = *mauiWays.Get(psLine->uiFirst);
	for (i = 1; i < psLine->uiNodes; i++)
	{
		uiNode = *mauiWays.Get((size)psLine->uiFirst + i);
		if (!IsMeeting(uiNode) && (i < psLine->uiNodes - 1))
		{
			continue;
		}
		iSide = GetSideTo(uiStart, uiNode);
		sLineRun.uiRun = FindRun(uiStart, iSide);
		masLineRuns.Add(&sLineRun);
		if (sLineRun.uiRun == masRuns.NumElements())
		{
			psStart = mpcRoads->GetNode(uiStart);
			psEnd = mpcRoads->GetNode(uiNode);
			psRun = masRuns.Add();
			psRun->uiNode = uiStart;
			psRun->uiSide = (uint8)iSide;
			psRun->iLength = abs(psStart->uiX - psEnd->uiX) + abs(psStart->uiY - psEnd->uiY);
			psRun->uiFirst = 0;
			psRun->uiStops = 0;
		}
		uiStart = uiNode;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As many as there are if none starts there and goes that way.
//
//////////////////////////////////////////////////////////////////////////
size CBusLines::FindRun(uint16 uiNode, int32 iSide)
{
	size	ui;

	for (ui = 0; ui < masRuns.NumElements(); ui++)
	{
		if ((masRuns.Get(ui)->uiNode == uiNode) && (masRuns.Get(ui)->uiSide == iSide))
		{
			break;
		}
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBusLines::NumStopsWanted(size uiRun)
{
	int32	iLength;

	iLength = masRuns.Get(uiRun)->iLength;
	return (iLength <= BUS_STOP_AFTER + BUS_STOP_BEFORE) ? 0 : Greater(1, (iLength + BUS_STOPS_EVERY / 2) / BUS_STOPS_EVERY);
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell in the middle of the road that a stop would best be beside.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBusLines::GetStopAlong(size uiRun, int32 iStop)
{
	SBusRun*	psRun;
	SCityNode*	psNode;
	SInt32Vec2	sStep;
	int32		iAlong;

	psRun = masRuns.Get(uiRun);
	psNode = mpcRoads->GetNode(psRun->uiNode);
	sStep = GetSideStep((ECitySide)psRun->uiSide);
	iAlong = BUS_STOP_AFTER + (psRun->iLength - BUS_STOP_AFTER - BUS_STOP_BEFORE) * (2 * iStop + 1) / (2 * NumStopsWanted(uiRun));
	return SInt32Vec2(psNode->uiX + sStep.x * iAlong, psNode->uiY + sStep.y * iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// At a game cell of the pavement.  Each run's are added together, in order along it.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::AddStop(size uiRun, SInt32Vec2 sCell)
{
	SCityBusStop*	psStop;
	SBusRun*		psRun;

	psRun = masRuns.Get(uiRun);
	if (psRun->uiStops == 0)
	{
		psRun->uiFirst = (uint16)masStops.NumElements();
	}
	psStop = masStops.Add();
	if (psStop == NULL)
	{
		gcLogger.Error("CBusLines: a stop can't be added");
		return;
	}
	psRun->uiStops++;
	memset(psStop, 0, sizeof(SCityBusStop));
	psStop->uiX = (uint16)sCell.x;
	psStop->uiY = (uint16)sCell.y;
	psStop->uiSide = psRun->uiSide;
}


//////////////////////////////////////////////////////////////////////////
//
// Each line calls at every stop there is along it.
//
//////////////////////////////////////////////////////////////////////////
void CBusLines::Finish(void)
{
	CArrayTemplate<uint16>	auiNodes;
	SCityBusLine*			psLine;
	SBusRun*				psRun;
	size					ui;
	size					uiLineRun;
	uint16					uiStop;
	int32					iFirst;
	int32					i;

	auiNodes.Init();
	auiNodes.Copy(&mauiWays);
	mauiWays.ReInit();
	uiLineRun = 0;
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		psLine = masLines.Get(ui);
		iFirst = psLine->uiFirst;
		psLine->uiFirst = (uint16)mauiWays.NumElements();
		for (i = 0; i < psLine->uiNodes; i++)
		{
			mauiWays.Add(auiNodes.Get((size)iFirst + i));
		}
		for (; (uiLineRun < masLineRuns.NumElements()) && (masLineRuns.Get(uiLineRun)->uiLine == ui); uiLineRun++)
		{
			psRun = masRuns.Get(masLineRuns.Get(uiLineRun)->uiRun);
			for (uiStop = psRun->uiFirst; uiStop < psRun->uiFirst + psRun->uiStops; uiStop++)
			{
				mauiWays.Add(&uiStop);
				psLine->uiStops++;
			}
		}
	}
	auiNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing else may be put there: where people get on and off and wait, and the road beside it that a bus comes to
// the kerb in, stands in and goes out of again.
//
//////////////////////////////////////////////////////////////////////////
bool CBusLines::IsAtStop(SInt32Vec2 sCell)
{
	SCityBusStop*	psStop;
	SInt32Vec2		sStep;
	SInt32Vec2		sKerb;
	size			ui;
	int32			iBack;
	int32			iOut;

	for (ui = 0; ui < masStops.NumElements(); ui++)
	{
		psStop = masStops.Get(ui);
		sStep = GetSideStep((ECitySide)psStop->uiSide);
		sKerb = GetSideStep(GetSideAfter(psStop->uiSide));
		iBack = (psStop->uiX - sCell.x) * sStep.x + (psStop->uiY - sCell.y) * sStep.y;
		iOut = (sCell.x - psStop->uiX) * sKerb.x + (sCell.y - psStop->uiY) * sKerb.y;
		if (((iOut == 0) && (iBack >= -STOP_AHEAD) && (iBack <= 0)) || ((iOut == 1) && (iBack >= -STOP_BUS_AHEAD) && (iBack <= STOP_BUS_LONG)))
		{
			return true;
		}
	}
	return false;
}

