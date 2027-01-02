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
#include "City.h"
#include "CityTraffic.h"
#include "BusRounds.h"
#include "SavedItems.h"
#include "CityUnits.h"


#define BUS_KERB_FAR	(4 * TRAFFIC_CELL)	//The furthest that a stop can be from the middle of the lane beside it.
#define BUS_NEVER_LEFT	-1000000


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusRounds::Init(void)
{
	mpcLines = NULL;
	masRounds.Init();
	mauiLanes.Init();
	masCalls.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusRounds::Kill(void)
{
	masCalls.Kill();
	mauiLanes.Kill();
	masRounds.Kill();
	mpcLines = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Which bus stands at each stop, and when the last one left.
//
//////////////////////////////////////////////////////////////////////////
bool CBusRounds::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masCalls); }
bool CBusRounds::Read(CFileReader* pcFile) { return ReadAllItems(pcFile, &masCalls); }


//////////////////////////////////////////////////////////////////////////
//
// The city outlives it, and the traffic has all its lanes.
//
//////////////////////////////////////////////////////////////////////////
void CBusRounds::Make(CCity* pcCity, CCityTraffic* pcTraffic)
{
	SBusRound*	psRound;
	size		ui;

	mpcLines = pcCity->GetBuses();
	for (ui = 0; ui < mpcLines->NumLines(); ui++)
	{
		psRound = masRounds.Add();
		psRound->uiFirstLane = mauiLanes.NumElements();
		psRound->uiLanes = 0;
		psRound->uiFirstCall = masCalls.NumElements();
		AddLanes(pcCity, pcTraffic, (uint16)ui);
		AddCalls(pcTraffic, (uint16)ui);
		psRound->uiCalls = (uint16)(masCalls.NumElements() - psRound->uiFirstCall);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the lane that comes in by the line's first node, across each junction to where its next node is, and out of the
// city.  A slip road's junction isn't one of the nodes, and they go straight on over it.
//
//////////////////////////////////////////////////////////////////////////
void CBusRounds::AddLanes(CCity* pcCity, CCityTraffic* pcTraffic, uint16 uiLine)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityNode*			psNode;
	SCityNode*			psNext;
	SInt32Vec2			sStep;
	SInt32Vec2			sStart;
	uint16				uiLane;
	int32				iSide;
	int32				iNode;
	int32				iNodes;
	int32				iFound;

	iNodes = mpcLines->GetLine(uiLine)->uiNodes;
	psNode = pcCity->GetRoads()->GetNode(mpcLines->GetNodeOf(uiLine, 0));
	psNext = pcCity->GetRoads()->GetNode(mpcLines->GetNodeOf(uiLine, 1));
	for (uiLane = 0; uiLane < pcTraffic->GetNetwork()->NumLanes(); uiLane++)
	{
		psLane = pcTraffic->GetNetwork()->GetLane(uiLane);
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		sStart.Init(psLane->sStart.x / TRAFFIC_CELL, psLane->sStart.y / TRAFFIC_CELL);
		if ((psLane->uiFrom == CITY_NONE) && (psLane->uiLane == 0) && (psLane->uiRoad == TR_Street) &&
			(psLane->uiSide == GetSideTo(SInt32Vec2(psNode->uiX, psNode->uiY), SInt32Vec2(psNext->uiX, psNext->uiY))) &&
			(Absolute((sStep.x == 0) ? sStart.x - psNode->uiX : sStart.y - psNode->uiY) <= BUS_KERB_FAR / TRAFFIC_CELL) &&
			(Absolute((sStep.x == 0) ? sStart.y - psNode->uiY : sStart.x - psNode->uiX) <= 1))
		{
			break;
		}
	}
	if (uiLane == pcTraffic->GetNetwork()->NumLanes())
	{
		return;
	}

	iNode = 0;
	while (uiLane != CITY_NONE)
	{
		mauiLanes.Add(&uiLane);
		masRounds.Get(uiLine)->uiLanes++;
		psLane = pcTraffic->GetNetwork()->GetLane(uiLane);
		uiLane = CITY_NONE;
		if (psLane->uiTo != CITY_NONE)
		{
			psJunction = pcTraffic->GetNetwork()->GetJunction(psLane->uiTo);
			iSide = psLane->uiSide;
			for (iFound = iNode; iFound < iNodes - 1; iFound++)
			{
				psNode = pcCity->GetRoads()->GetNode(mpcLines->GetNodeOf(uiLine, iFound));
				if (((int32)psNode->uiX * TRAFFIC_CELL == psJunction->sMiddle.x) && ((int32)psNode->uiY * TRAFFIC_CELL == psJunction->sMiddle.y))
				{
					psNext = pcCity->GetRoads()->GetNode(mpcLines->GetNodeOf(uiLine, iFound + 1));
					iSide = GetSideTo(SInt32Vec2(psNode->uiX, psNode->uiY), SInt32Vec2(psNext->uiX, psNext->uiY));
					iNode = iFound;
					break;
				}
			}
			uiLane = psJunction->aauiOut[iSide][0];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line's stops are in order along its lanes.
//
//////////////////////////////////////////////////////////////////////////
void CBusRounds::AddCalls(CCityTraffic* pcTraffic, uint16 uiLine)
{
	SCityBusStop*	psStop;
	STrafficLane*	psLane;
	SBusCall*		psCall;
	SInt32Vec2		sStep;
	SInt32Vec2		sAway;
	size			uiLane;
	int32			iStop;
	int32			iAlong;

	iStop = 0;
	for (uiLane = 0; uiLane < masRounds.Get(uiLine)->uiLanes; uiLane++)
	{
		psLane = pcTraffic->GetNetwork()->GetLane(GetLane(uiLine, uiLane));
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		for (; iStop < mpcLines->GetLine(uiLine)->uiStops; iStop++)
		{
			psStop = mpcLines->GetStop(mpcLines->GetStopOf(uiLine, iStop));
			sAway.Init(psStop->uiX * TRAFFIC_CELL + TRAFFIC_CELL / 2 - psLane->sStart.x, psStop->uiY * TRAFFIC_CELL + TRAFFIC_CELL / 2 - psLane->sStart.y);
			iAlong = sAway.x * sStep.x + sAway.y * sStep.y;
			if ((psStop->uiSide != psLane->uiSide) || (iAlong < 0) || (iAlong > psLane->iLength) || (Absolute(sAway.x * sStep.y) + Absolute(sAway.y * sStep.x) > BUS_KERB_FAR))
			{
				break;
			}
			psCall = masCalls.Add();
			psCall->uiStop = mpcLines->GetStopOf(uiLine, iStop);
			psCall->uiLane = GetLane(uiLine, uiLane);
			psCall->iAlong = iAlong - gasVehicleKinds[VK_Bus].iLength / 2 + TRAFFIC_CELL / 2;
			psCall->uiBus = CITY_NONE;
			psCall->uiPad = 0;
			psCall->iLeft = BUS_NEVER_LEFT;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBusRounds::NumLines(void) const { return masRounds.NumElements(); }
size CBusRounds::NumLanes(uint16 uiLine) { return masRounds.Get(uiLine)->uiLanes; }
uint16 CBusRounds::GetLane(uint16 uiLine, size uiLane) { return *mauiLanes.Get(masRounds.Get(uiLine)->uiFirstLane + uiLane); }
uint16 CBusRounds::NumCalls(uint16 uiLine) { return masRounds.Get(uiLine)->uiCalls; }
SBusCall* CBusRounds::GetCall(uint16 uiLine, uint16 uiCall) { return masCalls.Get(masRounds.Get(uiLine)->uiFirstCall + uiCall); }


//////////////////////////////////////////////////////////////////////////
//
// As many as there are if the line doesn't have it.  It never comes to the same one twice.
//
//////////////////////////////////////////////////////////////////////////
size CBusRounds::FindLane(uint16 uiLine, uint16 uiLane)
{
	size	ui;

	for (ui = 0; (ui < NumLanes(uiLine)) && (GetLane(uiLine, ui) != uiLane); ui++)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE where it leaves the city.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusRounds::GetLaneAfter(uint16 uiLine, uint16 uiLane)
{
	size	ui;

	ui = FindLane(uiLine, uiLane) + 1;
	return (ui < NumLanes(uiLine)) ? GetLane(uiLine, ui) : CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The first call of a bus that's somewhere along a lane, or as many as there are if it has made them all.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusRounds::FindCallAfter(uint16 uiLine, uint16 uiLane, int32 iAlong)
{
	SBusCall*	psCall;
	size		uiAt;
	size		uiCallAt;
	uint16		uiCall;

	uiAt = FindLane(uiLine, uiLane);
	for (uiCall = 0; uiCall < NumCalls(uiLine); uiCall++)
	{
		psCall = GetCall(uiLine, uiCall);
		uiCallAt = FindLane(uiLine, psCall->uiLane);
		if ((uiCallAt > uiAt) || ((uiCallAt == uiAt) && (psCall->iAlong >= iAlong)))
		{
			break;
		}
	}
	return uiCall;
}

