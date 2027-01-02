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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "City.h"
#include "SlipRoads.h"
#include "CityTraffic.h"
#include "TrafficNetwork.h"
#include "SavedItems.h"
#include "TrafficSpeeds.h"
#include "CityUnits.h"


#define TRAFFIC_MOTORWAY_SPEED	250		//18 m a second.
#define LIGHTS_EQUAL			240		//Or for each, where they're as large.
#define WAY_PLACES				8		//Two ways across a junction are held to be apart if as many places on each, and its end, are.
#define WAY_APART				(TRAFFIC_CELL * 19 / 10)
#define WAY_ROUND_MOST			(3 * TRAFFIC_CELL)		//How far from the corner of a left turn that it begins and ends, at most.
#define STREET_LANE				(TRAFFIC_CELL * 9 / 16)		//From the middle of a street to a lane's, which leaves room to park by the kerb.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::Init(void)
{
	mpcCity = NULL;
	masLanes.Init();
	masJunctions.Init();
	mauiCrossings.Init();
	mauiNodes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::Kill(void)
{
	mauiNodes.Kill();
	mauiCrossings.Kill();
	masJunctions.Kill();
	masLanes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Who's in each lane and junction, and how the lights are.  The roads come with them, as they were made.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficNetwork::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masLanes) && WriteItems(pcFile, &masJunctions); }
bool CTrafficNetwork::Read(CFileReader* pcFile) { return ReadAllItems(pcFile, &masLanes) && ReadAllItems(pcFile, &masJunctions); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficNetwork::IsOnCrossing(SInt32Vec2 sCell) { return GetCrossing(sCell) != CITY_NONE; }
size CTrafficNetwork::NumLanes(void) const { return masLanes.NumElements(); }
STrafficLane* CTrafficNetwork::GetLane(size uiLane) { return masLanes.Get(uiLane); }
size CTrafficNetwork::NumJunctions(void) const { return masJunctions.NumElements(); }
STrafficJunction* CTrafficNetwork::GetJunction(size uiJunction) { return masJunctions.Get(uiJunction); }


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there's only an alley that way, or nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficNetwork::GetDrivableEdge(size uiNode, ECitySide eSide)
{
	uint16	uiEdge;

	uiEdge = mpcCity->GetRoads()->GetNode(uiNode)->auiEdges[eSide];
	return ((uiEdge != CITY_NONE) && (mpcCity->GetRoads()->GetEdge(uiEdge)->uiKind <= CG_Street)) ? uiEdge : CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A node is a junction if vehicles can come to it by roads that are at
// right angles.  Where only an alley meets a road they go straight on.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::AddJunctions(void)
{
	STrafficJunction*	psJunction;
	SCityNode*			psNode;
	uint16				uiEdge;
	uint16				uiJunction;
	size				ui;
	int32				aiKinds[2];	//Of the roads along y, and along x.
	int32				iSide;

	for (ui = 0; ui < mpcCity->GetRoads()->NumNodes(); ui++)
	{
		aiKinds[0] = CG_Max;
		aiKinds[1] = CG_Max;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			uiEdge = GetDrivableEdge(ui, (ECitySide)iSide);
			if (uiEdge != CITY_NONE)
			{
				aiKinds[IsAlongX((uint8)iSide) ? 1 : 0] = mpcCity->GetRoads()->GetEdge(uiEdge)->uiKind;
			}
		}

		uiJunction = CITY_NONE;
		if ((aiKinds[0] != CG_Max) && (aiKinds[1] != CG_Max))
		{
			uiJunction = (uint16)masJunctions.NumElements();
			psNode = mpcCity->GetRoads()->GetNode(ui);
			psJunction = AddJunction(SInt32Vec2(psNode->uiX * TRAFFIC_CELL, psNode->uiY * TRAFFIC_CELL), SInt32Vec2(gasRoadKinds[aiKinds[0]].iWidth * TRAFFIC_CELL / 2, gasRoadKinds[aiKinds[1]].iWidth * TRAFFIC_CELL / 2));
			psJunction->bLights = (aiKinds[0] == CG_Arterial) || (aiKinds[1] == CG_Arterial);
			psJunction->bMainAlongX = aiKinds[1] <= aiKinds[0];
			psJunction->iMain = (aiKinds[0] == aiKinds[1]) ? LIGHTS_EQUAL : LIGHTS_MAIN;
			psJunction->iLightsAt = uiJunction * 97 % LIGHTS_ROUND;
		}
		mauiNodes.Add(&uiJunction);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With no lanes yet.
//
//////////////////////////////////////////////////////////////////////////
STrafficJunction* CTrafficNetwork::AddJunction(SInt32Vec2 sMiddle, SInt32Vec2 sHalf)
{
	STrafficJunction*	psJunction;
	int32				iSide;
	int32				i;

	psJunction = masJunctions.Add();
	memset(psJunction, 0, sizeof(STrafficJunction));
	psJunction->sMiddle = sMiddle;
	psJunction->sHalf = sHalf;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		for (i = 0; i < TRAFFIC_LANES; i++)
		{
			psJunction->aauiIn[iSide][i] = CITY_NONE;
			psJunction->aauiOut[iSide][i] = CITY_NONE;
		}
	}
	return psJunction;
}


//////////////////////////////////////////////////////////////////////////
//
// From no junction and to none, with nothing on it.  NULL if it can't be added.
//
//////////////////////////////////////////////////////////////////////////
STrafficLane* CTrafficNetwork::AddLane(ECitySide eSide, uint8 uiKind, int32 iLane, ETrafficRoad eRoad)
{
	STrafficLane*	psLane;

	psLane = masLanes.Add();
	if (psLane == NULL)
	{
		gcLogger.Error("CCityTraffic: a lane can't be added");
		return NULL;
	}
	memset(psLane, 0, sizeof(STrafficLane));
	psLane->uiFrom = CITY_NONE;
	psLane->uiTo = CITY_NONE;
	psLane->uiSide = (uint8)eSide;
	psLane->uiKind = uiKind;
	psLane->uiLane = (uint8)iLane;
	psLane->uiRoad = (uint8)eRoad;
	psLane->uiBeside = CITY_NONE;
	psLane->uiJoins = CITY_NONE;
	psLane->uiFirst = CITY_NONE;
	psLane->uiLast = CITY_NONE;
	psLane->iLetIn = INT32_MAX;
	return psLane;
}


//////////////////////////////////////////////////////////////////////////
//
// The lanes that start at the node and go to that side, as far as the next
// junction or out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::AddLanes(size uiNode, ECitySide eSide)
{
	STrafficLane*	psLane;
	SCityNode*		psNode;
	SCityNode*		psEnd;
	SCityEdge*		psEdge;
	SInt32Vec2		sStep;
	SInt32Vec2		sMiddle;
	uint16			uiFrom;
	uint16			uiEdge;
	uint16			uiLane;
	size			uiEnd;
	int32			iAcross;
	int32			iStart;
	int32			iStop;
	int32			i;
	bool			bAlongX;

	psNode = mpcCity->GetRoads()->GetNode(uiNode);
	uiFrom = *mauiNodes.Get(uiNode);
	uiEdge = GetDrivableEdge(uiNode, eSide);
	if ((uiEdge == CITY_NONE) || ((uiFrom == CITY_NONE) && ((psNode->uiFlags & CITY_NODE_WAY_OUT) == 0)))
	{
		return;
	}

	psEdge = mpcCity->GetRoads()->GetEdge(uiEdge);
	uiEnd = uiNode;
	for (;;)
	{
		uiEnd = (mpcCity->GetRoads()->GetEdge(uiEdge)->uiFrom == uiEnd) ? mpcCity->GetRoads()->GetEdge(uiEdge)->uiTo : mpcCity->GetRoads()->GetEdge(uiEdge)->uiFrom;
		uiEdge = GetDrivableEdge(uiEnd, eSide);
		if ((*mauiNodes.Get(uiEnd) != CITY_NONE) || (uiEdge == CITY_NONE))
		{
			break;
		}
	}

	//From side to side, a way out's side being the city's edge.
	psEnd = mpcCity->GetRoads()->GetNode(uiEnd);
	sStep = GetSideStep(eSide);
	sMiddle.Init(psNode->uiX * TRAFFIC_CELL, psNode->uiY * TRAFFIC_CELL);
	bAlongX = IsAlongX(eSide);
	iStart = GetAlongOf(sMiddle, bAlongX);
	iStop = GetAlongOf(SInt32Vec2(psEnd->uiX, psEnd->uiY), bAlongX) * TRAFFIC_CELL;
	if (uiFrom != CITY_NONE)
	{
		iStart += GetAlongOf(sStep, bAlongX) * GetAlongOf(masJunctions.Get(uiFrom)->sHalf, bAlongX);
	}
	else if (iStart > 0)
	{
		iStart += TRAFFIC_CELL;
	}
	if (*mauiNodes.Get(uiEnd) != CITY_NONE)
	{
		iStop -= GetAlongOf(sStep, bAlongX) * GetAlongOf(masJunctions.Get(*mauiNodes.Get(uiEnd))->sHalf, bAlongX);
	}
	else if (iStop > 0)
	{
		iStop += TRAFFIC_CELL;
	}

	for (i = 0; i < psEdge->uiLanes; i++)
	{
		//Left of the road's middle: what's left of east is north.
		iAcross = (psEdge->uiKind == CG_Street) ? STREET_LANE : (2 * (psEdge->uiLanes - i) - 1) * TRAFFIC_CELL;
		uiLane = (uint16)masLanes.NumElements();
		psLane = AddLane(eSide, psEdge->uiKind, i, TR_Street);
		if (psLane == NULL)
		{
			return;
		}
		psLane->uiFrom = uiFrom;
		psLane->uiTo = *mauiNodes.Get(uiEnd);
		psLane->iLength = Absolute(iStop - iStart);
		psLane->sStart = GetPlaceAlong(bAlongX, iStart, GetAlongOf(sMiddle, !bAlongX));
		psLane->sStart.x += sStep.y * iAcross;
		psLane->sStart.y -= sStep.x * iAcross;
		if (uiFrom != CITY_NONE)
		{
			masJunctions.Get(uiFrom)->aauiOut[eSide][i] = uiLane;
		}
		if (psLane->uiTo != CITY_NONE)
		{
			masJunctions.Get(psLane->uiTo)->aauiIn[GetOppositeSide(eSide)][i] = uiLane;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two lanes each way right across the city, the first of each way the outer
// one, and its slip roads'.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::AddMotorway(SLayoutLine* psLine)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	ECitySide		eSide;
	size			uiFirst;
	size			ui;
	int32			iMiddle;
	int32			iLength;
	int32			iAcross;
	int32			i;

	uiFirst = masLanes.NumElements();
	iMiddle = (GetStart(&psLine->cRect, !psLine->bAlongX) + GetEnd(&psLine->cRect, !psLine->bAlongX)) * TRAFFIC_CELL / 2;
	iLength = GetLength(&psLine->cRect, psLine->bAlongX) * TRAFFIC_CELL;
	for (i = 0; i < 2 * TRAFFIC_LANES; i++)
	{
		eSide = GetSideOn(psLine->bAlongX, i >= TRAFFIC_LANES);
		sStep = GetSideStep(eSide);
		iAcross = (2 * (TRAFFIC_LANES - i % TRAFFIC_LANES) - 1) * TRAFFIC_CELL;
		psLane = AddLane(eSide, CG_Arterial, i % TRAFFIC_LANES, TR_Motorway);
		if (psLane == NULL)
		{
			return;
		}
		psLane->iLength = iLength;
		psLane->sStart = GetPlaceAlong(psLine->bAlongX, (i < TRAFFIC_LANES) ? 0 : iLength, iMiddle);
		psLane->sStart.x += sStep.y * iAcross;
		psLane->sStart.y -= sStep.x * iAcross;
	}
	for (ui = 0; ui < mpcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		if (mpcCity->GetLayout()->GetLots()->Get(ui)->eUse == LU_Slip)
		{
			AddSlip(psLine, mpcCity->GetLayout()->GetLots()->Get(ui), uiFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It goes the way of the half of the motorway it's beside: up from its foot
// at the arterial, or down to it.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::AddSlip(SLayoutLine* psLine, SLayoutLot* psLot, size uiFirstLane)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sMiddle;
	uint16			uiJunction;
	uint16			uiLane;
	uint16			uiJoins;
	ECitySide		eSide;
	bool			bFirstWay;
	int32			iFrom;

	uiJunction = AddSlipJunction(psLine, psLot);
	sMiddle.Init((psLot->cRect.GetLeft() + psLot->cRect.GetRight()) * TRAFFIC_CELL / 2, (psLot->cRect.GetTop() + psLot->cRect.GetBottom()) * TRAFFIC_CELL / 2);
	bFirstWay = psLine->bAlongX ? (sMiddle.y < masLanes.Get(uiFirstLane)->sStart.y) : (sMiddle.x > masLanes.Get(uiFirstLane)->sStart.x);

	uiLane = (uint16)masLanes.NumElements();
	uiJoins = (uint16)(uiFirstLane + (bFirstWay ? 0 : TRAFFIC_LANES));
	eSide = (ECitySide)masLanes.Get(uiJoins)->uiSide;
	psLane = AddLane(eSide, CG_Street, 0, (eSide == psLot->eFront) ? TR_SlipDown : TR_SlipUp);
	if (psLane == NULL)
	{
		return;
	}
	psLane->uiJoins = uiJoins;
	psLane->uiFrom = (psLane->uiRoad == TR_SlipUp) ? uiJunction : CITY_NONE;
	psLane->uiTo = (psLane->uiRoad == TR_SlipDown) ? uiJunction : CITY_NONE;

	//Its foot is the pavement it goes over, which is part of the junction.
	sStep = GetSideStep(eSide);
	psLane->iLength = SLIP_LANE * TRAFFIC_CELL;
	psLane->sStart.x = psLine->bAlongX ? ((sStep.x > 0) ? psLot->cRect.GetLeft() : psLot->cRect.GetRight()) * TRAFFIC_CELL : sMiddle.x;
	psLane->sStart.y = psLine->bAlongX ? sMiddle.y : ((sStep.y > 0) ? psLot->cRect.GetTop() : psLot->cRect.GetBottom()) * TRAFFIC_CELL;
	if (psLane->uiRoad == TR_SlipDown)
	{
		psLane->sStart.x -= sStep.x * SLIP_MERGE * TRAFFIC_CELL;
		psLane->sStart.y -= sStep.y * SLIP_MERGE * TRAFFIC_CELL;
	}
	iFrom = GetAlongOf(masLanes.Get(psLane->uiJoins)->sStart, psLine->bAlongX);
	psLane->iJoinsAt = Absolute(GetAlongOf(psLane->sStart, psLine->bAlongX) - iFrom);
	if (psLane->uiRoad == TR_SlipUp)
	{
		masJunctions.Get(uiJunction)->aauiOut[psLane->uiSide][0] = uiLane;
	}
	else
	{
		masJunctions.Get(uiJunction)->aauiIn[GetOppositeSide(psLane->uiSide)][0] = uiLane;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the slip road meets its arterial, which another may from the other
// side.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficNetwork::AddSlipJunction(SLayoutLine* psLine, SLayoutLot* psLot)
{
	STrafficJunction*	psJunction;
	CInt32Rect*			pcRoad;
	SInt32Vec2			sFoot;
	SInt32Vec2			sStep;
	SInt32Vec2			sMiddle;
	uint16				ui;
	uint16				uiJunction;

	sStep = GetSideStep(psLot->eFront);
	sFoot.x = (sStep.x > 0) ? psLot->cRect.GetRight() : psLot->cRect.GetLeft() + sStep.x;
	sFoot.y = (sStep.y > 0) ? psLot->cRect.GetBottom() : psLot->cRect.GetTop() + sStep.y;
	pcRoad = &mpcCity->GetLayout()->GetRoads()->Get(mpcCity->GetLayout()->GetCell(sFoot.x, sFoot.y)->uiRoad)->cRect;
	sMiddle.x = (psLine->bAlongX ? pcRoad->GetLeft() + pcRoad->GetRight() : psLot->cRect.GetLeft() + psLot->cRect.GetRight()) * TRAFFIC_CELL / 2;
	sMiddle.y = (psLine->bAlongX ? psLot->cRect.GetTop() + psLot->cRect.GetBottom() : pcRoad->GetTop() + pcRoad->GetBottom()) * TRAFFIC_CELL / 2;
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		psJunction = masJunctions.Get(ui);
		if ((psJunction->sMiddle.x == sMiddle.x) && (psJunction->sMiddle.y == sMiddle.y))
		{
			return ui;
		}
	}

	uiJunction = (uint16)masJunctions.NumElements();
	psJunction = AddJunction(sMiddle, SInt32Vec2(gasRoadKinds[CG_Arterial].iWidth * TRAFFIC_CELL / 2, SLIP_WIDTH * TRAFFIC_CELL / 2));
	if (!psLine->bAlongX)
	{
		psJunction->sHalf.Init(psJunction->sHalf.y, psJunction->sHalf.x);
	}
	psJunction->bMainAlongX = !psLine->bAlongX;
	psJunction->bSlip = true;
	SplitLanes(uiJunction, !psLine->bAlongX);
	return uiJunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Every lane that way that goes through the junction ends at it, and another
// goes on from it to where that ended.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::SplitLanes(uint16 uiJunction, bool bAlongX)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	STrafficLane		sRest;
	SInt32Vec2			sStep;
	size				ui;
	size				uiLanes;
	uint16				uiRest;
	int32				iMiddle;
	int32				iHalf;
	int32				iAway;

	psJunction = masJunctions.Get(uiJunction);
	uiLanes = masLanes.NumElements();
	for (ui = 0; ui < uiLanes; ui++)
	{
		psLane = masLanes.Get(ui);
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		iMiddle = (psJunction->sMiddle.x - psLane->sStart.x) * sStep.x + (psJunction->sMiddle.y - psLane->sStart.y) * sStep.y;
		iAway = Absolute(GetAlongOf(psLane->sStart, !bAlongX) - GetAlongOf(psJunction->sMiddle, !bAlongX));
		if ((psLane->uiRoad != TR_Street) || (IsAlongX(psLane->uiSide) != bAlongX) || (iAway >= GetAlongOf(psJunction->sHalf, !bAlongX)) || (iMiddle <= 0) || (iMiddle >= psLane->iLength))
		{
			continue;
		}

		iHalf = GetAlongOf(psJunction->sHalf, bAlongX);
		sRest = *psLane;
		sRest.uiFrom = uiJunction;
		sRest.sStart.Init(psLane->sStart.x + sStep.x * (iMiddle + iHalf), psLane->sStart.y + sStep.y * (iMiddle + iHalf));
		sRest.iLength = psLane->iLength - iMiddle - iHalf;
		psLane->uiTo = uiJunction;
		psLane->iLength = iMiddle - iHalf;
		psJunction->aauiIn[GetOppositeSide(psLane->uiSide)][psLane->uiLane] = (uint16)ui;
		uiRest = (uint16)masLanes.NumElements();
		masLanes.Add(&sRest);
		psJunction->aauiOut[sRest.uiSide][sRest.uiLane] = uiRest;
		if (sRest.uiTo != CITY_NONE)
		{
			masJunctions.Get(sRest.uiTo)->aauiIn[GetOppositeSide(sRest.uiSide)][sRest.uiLane] = uiRest;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of the carriageway at each side, as deep as the pavement
// that people come to them by.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::MarkCrossings(size uiJunction)
{
	STrafficJunction*	psJunction;
	SLayoutCell*		psCell;
	SInt32Vec2			sFrom;
	SInt32Vec2			sTo;
	int32				iSide;
	int32				x;
	int32				y;

	psJunction = masJunctions.Get(uiJunction);
	sFrom.Init((psJunction->sMiddle.x - psJunction->sHalf.x) / TRAFFIC_CELL, (psJunction->sMiddle.y - psJunction->sHalf.y) / TRAFFIC_CELL);
	sTo.Init((psJunction->sMiddle.x + psJunction->sHalf.x) / TRAFFIC_CELL, (psJunction->sMiddle.y + psJunction->sHalf.y) / TRAFFIC_CELL);
	for (y = sFrom.y; y < sTo.y; y++)
	{
		for (x = sFrom.x; x < sTo.x; x++)
		{
			psCell = mpcCity->GetLayout()->GetCell(x, y);
			if ((psCell == NULL) || ((psCell->uiMarks & LAYOUT_CROSSING) == 0))
			{
				continue;
			}
			if ((psCell->uiMarks & LAYOUT_ALONG_X) != 0)
			{
				iSide = (x * TRAFFIC_CELL < psJunction->sMiddle.x) ? CS_West : CS_East;
			}
			else
			{
				iSide = (y * TRAFFIC_CELL < psJunction->sMiddle.y) ? CS_North : CS_South;
			}
			*mauiCrossings.Get(mpcCity->GetLayout()->GetCellIndex(x, y)) = (uint16)(uiJunction * CS_Max + iSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which junction's crossing a game cell is of, and which of its sides, or
// CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficNetwork::GetCrossing(SInt32Vec2 sCell)
{
	return (!mauiCrossings.IsEmpty() && mpcCity->GetLayout()->IsInside(sCell.x, sCell.y)) ? *mauiCrossings.Get(mpcCity->GetLayout()->GetCellIndex(sCell.x, sCell.y)) : CITY_NONE;
}
uint8 CTrafficNetwork::GetRoadBit(STrafficJunction* psJunction, STrafficLane* psLane) { return (uint8)((IsAlongX(psLane->uiSide) == psJunction->bMainAlongX) ? 1 : 2); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CTrafficNetwork::GetLanePlace(uint16 uiLane, int32 iAlong)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;

	psLane = masLanes.Get(uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	sPlace.Init(psLane->sStart.x + sStep.x * iAlong, psLane->sStart.y + sStep.y * iAlong);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is across a junction from the end of one lane to the start of
// another, near enough: straight, or round the corner the two make.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficNetwork::GetWayLength(uint16 uiFrom, uint16 uiTo)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sLast;
	SInt32Vec2	sHeading;
	int32		iLength;
	int32		i;

	iLength = 0;
	sLast = GetWayPlace(uiFrom, uiTo, 0, WAY_PLACES, &sHeading);
	for (i = 1; i <= WAY_PLACES; i++)
	{
		sPlace = GetWayPlace(uiFrom, uiTo, i, WAY_PLACES, &sHeading);
		iLength += GetSquareRoot((sPlace.x - sLast.x) * (sPlace.x - sLast.x) + (sPlace.y - sLast.y) * (sPlace.y - sLast.y));
		sLast = sPlace;
	}
	return Greater(iLength, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// iAlong out of iLength of the way across: a curve that leaves the first
// lane straight on and comes into the second the same.  To the left it only
// starts once it's near enough to the corner not to go over the pavement there, however wide that is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CTrafficNetwork::GetWayPlace(uint16 uiFrom, uint16 uiTo, int32 iAlong, int32 iLength, SInt32Vec2* psHeading)
{
	STrafficLane*	psFrom;
	STrafficLane*	psTo;
	SInt32Vec2		sStart;
	SInt32Vec2		sCorner;
	SInt32Vec2		sEnd;
	SInt32Vec2		sPlace;
	SInt32Vec2		sIn;
	SInt32Vec2		sOut;
	int64			iLeft;
	int64			iSquare;
	int32			iBefore;	//Straight on before the curve,
	int32			iAfter;		//and after it.
	int32			iRound;

	psFrom = masLanes.Get(uiFrom);
	psTo = masLanes.Get(uiTo);
	sStart = GetLanePlace(uiFrom, psFrom->iLength);
	sEnd = psTo->sStart;
	if (IsAlongX(psFrom->uiSide) == IsAlongX(psTo->uiSide))
	{
		sCorner.Init((sStart.x + sEnd.x) / 2, (sStart.y + sEnd.y) / 2);
	}
	else if (IsAlongX(psFrom->uiSide))
	{
		sCorner.Init(sEnd.x, sStart.y);
	}
	else
	{
		sCorner.Init(sStart.x, sEnd.y);
	}

	if (((psTo->uiSide - psFrom->uiSide) & 3) == 3)
	{
		iBefore = Greater(abs(sCorner.x - sStart.x) + abs(sCorner.y - sStart.y) - WAY_ROUND_MOST, 0);
		iAfter = Greater(abs(sEnd.x - sCorner.x) + abs(sEnd.y - sCorner.y) - WAY_ROUND_MOST, 0);
		iRound = (abs(sEnd.x - sStart.x) + abs(sEnd.y - sStart.y) - iBefore - iAfter) * 4 / 5;		//A curve's as much shorter than its two sides.
		iAlong = (int32)((int64)iAlong * (iBefore + iRound + iAfter) / iLength);
		iLength = iRound;
		sIn = GetSideStep((ECitySide)psFrom->uiSide);
		sOut = GetSideStep((ECitySide)psTo->uiSide);
		if (iAlong < iBefore)
		{
			*psHeading = sIn;
			return SInt32Vec2(sStart.x + sIn.x * iAlong, sStart.y + sIn.y * iAlong);
		}
		iAlong -= iBefore;
		if (iAlong > iRound)
		{
			*psHeading = sOut;
			iAlong = iRound + iAfter - iAlong;		//What's left.
			return SInt32Vec2(sEnd.x - sOut.x * iAlong, sEnd.y - sOut.y * iAlong);
		}
		sStart.Init(sStart.x + sIn.x * iBefore, sStart.y + sIn.y * iBefore);
		sEnd.Init(sEnd.x - sOut.x * iAfter, sEnd.y - sOut.y * iAfter);
	}

	iLeft = iLength - iAlong;
	iSquare = (int64)iLength * iLength;
	sPlace.x = (int32)((iLeft * iLeft * sStart.x + 2 * iLeft * iAlong * sCorner.x + (int64)iAlong * iAlong * sEnd.x) / iSquare);
	sPlace.y = (int32)((iLeft * iLeft * sStart.y + 2 * iLeft * iAlong * sCorner.y + (int64)iAlong * iAlong * sEnd.y) / iSquare);
	psHeading->x = (int32)((iLeft * (sCorner.x - sStart.x) + iAlong * (int64)(sEnd.x - sCorner.x)) / iLength);
	psHeading->y = (int32)((iLeft * (sCorner.y - sStart.y) + iAlong * (int64)(sEnd.y - sCorner.y)) / iLength);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two ways across a junction come too near each other for two
// vehicles.  Those from one lane follow one another, so they don't.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficNetwork::IsInTheWay(uint16 uiFrom, uint16 uiTo, uint16 uiOtherFrom, uint16 uiOtherTo)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	asOther[WAY_PLACES + 1];
	SInt32Vec2	sHeading;
	int32		i;
	int32		j;

	if (uiFrom == uiOtherFrom)
	{
		return false;
	}
	if (uiTo == uiOtherTo)
	{
		return true;
	}
	for (i = 0; i <= WAY_PLACES; i++)
	{
		asOther[i] = GetWayPlace(uiOtherFrom, uiOtherTo, i, WAY_PLACES, &sHeading);
	}
	for (i = 0; i <= WAY_PLACES; i++)
	{
		sPlace = GetWayPlace(uiFrom, uiTo, i, WAY_PLACES, &sHeading);
		for (j = 0; j <= WAY_PLACES; j++)
		{
			if ((sPlace.x - asOther[j].x) * (sPlace.x - asOther[j].x) + (sPlace.y - asOther[j].y) * (sPlace.y - asOther[j].y) < WAY_APART * WAY_APART)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How fast most go on it.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficNetwork::GetLaneSpeed(STrafficLane* psLane)
{
	if (psLane->uiRoad == TR_Motorway)
	{
		return (psLane->uiLane == 0) ? TRAFFIC_MOTORWAY_SPEED : TRAFFIC_MOTORWAY_SPEED * TRAFFIC_MIDDLE_FASTER / 100;
	}
	if ((psLane->uiKind == CG_Arterial) && (psLane->uiLane != 0))
	{
		return TRAFFIC_MIDDLE_SPEED;
	}
	return ((psLane->uiKind == CG_Arterial) || (psLane->uiRoad == TR_SlipUp)) ? TRAFFIC_MAIN_SPEED : TRAFFIC_STREET_SPEED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CTrafficNetwork::GetLaneCell(uint16 uiLane, int32 iAlong)
{
	SInt32Vec2	sPlace;

	sPlace = GetLanePlace(uiLane, iAlong);
	sPlace.Init(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a city's roads, once.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::Make(CCity* pcCity)
{
	size	ui;
	int32	iSide;

	mpcCity = pcCity;
	mauiCrossings.AddNum((size)mpcCity->GetLayout()->GetWidth() * mpcCity->GetLayout()->GetDepth());
	for (ui = 0; ui < mauiCrossings.NumElements(); ui++)
	{
		*mauiCrossings.Get(ui) = CITY_NONE;
	}
	AddJunctions();
	for (ui = 0; ui < mpcCity->GetRoads()->NumNodes(); ui++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			AddLanes(ui, (ECitySide)iSide);
		}
	}
	for (ui = 0; ui < mpcCity->GetLayout()->GetLines()->NumElements(); ui++)
	{
		if (mpcCity->GetLayout()->GetLines()->Get(ui)->eKind == LK_Motorway)
		{
			AddMotorway(mpcCity->GetLayout()->GetLines()->Get(ui));
		}
	}
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		MarkCrossings(ui);
	}
	FindBeside();
}


//////////////////////////////////////////////////////////////////////////
//
// The two lanes that go the same way along each main road, from one junction to the next, and along a motorway.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficNetwork::FindBeside(void)
{
	STrafficLane*	psLane;
	STrafficLane*	psOther;
	size			ui;
	size			uiOther;

	for (ui = 0; ui < masLanes.NumElements(); ui++)
	{
		psLane = masLanes.Get(ui);
		for (uiOther = ui + 1; (uiOther < masLanes.NumElements()) && (psLane->uiBeside == CITY_NONE); uiOther++)
		{
			psOther = masLanes.Get(uiOther);
			if ((psOther->uiSide == psLane->uiSide) && (psOther->uiRoad == psLane->uiRoad) && (psOther->uiLane != psLane->uiLane) && (psOther->uiFrom == psLane->uiFrom) && (psOther->uiTo == psLane->uiTo) && (psOther->iLength == psLane->iLength) &&
				(Absolute(psOther->sStart.x - psLane->sStart.x) + Absolute(psOther->sStart.y - psLane->sStart.y) == LANE_WIDE))
			{
				psLane->uiBeside = (uint16)uiOther;
				psOther->uiBeside = (uint16)ui;
			}
		}
	}
}

