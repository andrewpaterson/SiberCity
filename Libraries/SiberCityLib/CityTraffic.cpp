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
#include "CityMaker.h"
#include "VehicleColours.h"
#include "CityTraffic.h"


#define TRAFFIC_MAIN_SPEED		160		//A tick, of 20 a second: 11 m a second, and 8, and 3.5 round a corner.
#define TRAFFIC_STREET_SPEED	112
#define TRAFFIC_TURN_SPEED		52
#define TRAFFIC_QUICKEN			2		//How much faster it can be the tick after.
#define TRAFFIC_BRAKE			4
#define TRAFFIC_GAP				200		//Between two that are standing still.
#define TRAFFIC_STOP_GAP		150		//And in front of a crossing.
#define TRAFFIC_ASK_EARLY		600		//It asks to cross this much before it would have to brake.

#define TRAFFIC_MAIN_EVERY		22		//Game cells of a lane for each vehicle there is.
#define TRAFFIC_STREET_EVERY	75
#define TRAFFIC_COME_IN_MOST	2		//Vehicles that may come in on one tick.

#define LIGHTS_MAIN				320		//Ticks: green for the larger road, for the other, and for neither after each.
#define LIGHTS_OTHER			160
#define LIGHTS_CLEAR			50
#define LIGHTS_AMBER			30		//The first of the clear.
#define LIGHTS_WALK				60		//Then all vehicles stop: how long people may start to cross, and how long they have to finish.
#define LIGHTS_WALK_CLEAR		180
#define LIGHTS_ROUND			(LIGHTS_MAIN + LIGHTS_OTHER + 2 * LIGHTS_CLEAR + LIGHTS_WALK + LIGHTS_WALK_CLEAR)

#define PEOPLE_FORGET			5		//Ticks for each one of a wait that's lost again.
#define VEHICLES_GIVE_WAY		160		//How long one stands at a green light before the others let it go first.
#define PEOPLE_GIVE_WAY			100		//How long a vehicle that could go waits before they let it by.

#define WAY_PLACES				8		//Two ways across a junction are held to be apart if as many places on each, and its end, are.
#define WAY_APART				(TRAFFIC_CELL * 19 / 10)
#define STREET_LANE				(TRAFFIC_CELL * 9 / 16)		//From the middle of a street to a lane's, which leaves room to park by the kerb.


const SVehicleKind	gasVehicleKinds[] =
{
	{"car",				2 * TRAFFIC_CELL,	95,		22,	16, 8, 6},
	{"wedge saloon",	2 * TRAFFIC_CELL,	108,	34,	16, 8, 5},
	{"van",				2 * TRAFFIC_CELL,	94,		20,	16, 8, 8},
	{"truck",			2 * TRAFFIC_CELL,	82,		13,	16, 8, 9},
	{"police car",		2 * TRAFFIC_CELL,	108,	4,	16, 8, 7},
	{"bus",				3 * TRAFFIC_CELL,	84,		4,	24, 8, 12},
	{"ambulance",		2 * TRAFFIC_CELL,	106,	1,	16, 8, 11},
	{"rubbish truck",	2 * TRAFFIC_CELL,	72,		2,	16, 8, 10},
};


//////////////////////////////////////////////////////////////////////////
//
// The way of VEHICLE_HEADINGS nearest to that of x and y.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetNearestHeading(int32 x, int32 y)
{
	static const int32	aaiHeadings[VEHICLE_HEADINGS][2] =
	{
		{0, -1000}, {500, -866}, {866, -500}, {1000, 0}, {866, 500}, {500, 866},
		{0, 1000}, {-500, 866}, {-866, 500}, {-1000, 0}, {-866, -500}, {-500, -866},
	};

	int32	iBest;
	int32	i;

	iBest = 0;
	for (i = 1; i < VEHICLE_HEADINGS; i++)
	{
		if ((int64)x * aaiHeadings[i][0] + (int64)y * aaiHeadings[i][1] > (int64)x * aaiHeadings[iBest][0] + (int64)y * aaiHeadings[iBest][1])
		{
			iBest = i;
		}
	}
	return (uint8)iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The most that it can be when squared and still no more than iSquare.
//
//////////////////////////////////////////////////////////////////////////
int32 GetSquareRoot(int32 iSquare)
{
	int32	iRoot;
	int32	iBit;

	iRoot = 0;
	for (iBit = 1 << 14; iBit > 0; iBit >>= 1)
	{
		if ((iRoot + iBit) * (iRoot + iBit) <= iSquare)
		{
			iRoot += iBit;
		}
	}
	return iRoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsAlongX(uint8 uiSide)
{
	return (uiSide == CS_East) || (uiSide == CS_West);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Init(void)
{
	mpcCity = NULL;
	mpcPaths = NULL;
	mcRandom.Init(0);
	masLanes.Init();
	masJunctions.Init();
	masVehicles.Init();
	mauiCrossings.Init();
	mauiNodes.Init();
	miTick = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Kill(void)
{
	mauiNodes.Kill();
	mauiCrossings.Kill();
	masVehicles.Kill();
	masJunctions.Kill();
	masLanes.Kill();
	mcRandom.Kill();
	mpcPaths = NULL;
	mpcCity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The city and its paths outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Make(CCityMaker* pcCity, CFootPaths* pcPaths, size uiMost)
{
	size	ui;
	int32	iSide;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcPaths = pcPaths;
	mcRandom.Kill();
	mcRandom.Init(pcCity->muiSeed ^ 0x54524146);
	if (uiMost == 0)
	{
		return;
	}

	mauiCrossings.AddNum((size)pcCity->mcLayout.GetWidth() * pcCity->mcLayout.GetDepth());
	for (ui = 0; ui < mauiCrossings.NumElements(); ui++)
	{
		*mauiCrossings.Get(ui) = CITY_NONE;
	}
	AddJunctions();
	for (ui = 0; ui < pcCity->mcRoads.NumNodes(); ui++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			AddLanes(ui, (ECitySide)iSide);
		}
	}
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		MarkCrossings(ui);
	}
	AddVehicles(uiMost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityTraffic::NumVehicles(void) const { return masVehicles.NumElements(); }
bool CCityTraffic::IsOnCrossing(SInt32Vec2 sCell) { return GetCrossing(sCell) != CITY_NONE; }
SCityVehicle* CCityTraffic::GetVehicle(size uiVehicle) { return masVehicles.Get(uiVehicle); }
size CCityTraffic::NumLanes(void) const { return masLanes.NumElements(); }
STrafficLane* CCityTraffic::GetLane(size uiLane) { return masLanes.Get(uiLane); }
size CCityTraffic::NumJunctions(void) const { return masJunctions.NumElements(); }
STrafficJunction* CCityTraffic::GetJunction(size uiJunction) { return masJunctions.Get(uiJunction); }
uint16 CCityTraffic::GetIndex(SCityVehicle* psVehicle) { return (uint16)(psVehicle - masVehicles.Get(0)); }


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there's only an alley that way, or nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::GetDrivableEdge(size uiNode, ECitySide eSide)
{
	uint16	uiEdge;

	uiEdge = mpcCity->mcRoads.GetNode(uiNode)->auiEdges[eSide];
	return ((uiEdge != CITY_NONE) && (mpcCity->mcRoads.GetEdge(uiEdge)->uiKind <= CG_Street)) ? uiEdge : CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A node is a junction if vehicles can come to it by roads that are at
// right angles.  Where only an alley meets a road they go straight on.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddJunctions(void)
{
	STrafficJunction*	psJunction;
	SCityNode*			psNode;
	uint16				uiEdge;
	uint16				uiJunction;
	size				ui;
	int32				aiKinds[2];	//Of the roads along y, and along x.
	int32				iSide;
	int32				i;

	for (ui = 0; ui < mpcCity->mcRoads.NumNodes(); ui++)
	{
		aiKinds[0] = CG_Max;
		aiKinds[1] = CG_Max;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			uiEdge = GetDrivableEdge(ui, (ECitySide)iSide);
			if (uiEdge != CITY_NONE)
			{
				aiKinds[IsAlongX((uint8)iSide) ? 1 : 0] = mpcCity->mcRoads.GetEdge(uiEdge)->uiKind;
			}
		}

		uiJunction = CITY_NONE;
		if ((aiKinds[0] != CG_Max) && (aiKinds[1] != CG_Max))
		{
			uiJunction = (uint16)masJunctions.NumElements();
			psNode = mpcCity->mcRoads.GetNode(ui);
			psJunction = masJunctions.Add();
			memset(psJunction, 0, sizeof(STrafficJunction));
			psJunction->sMiddle.Init(psNode->uiX * TRAFFIC_CELL, psNode->uiY * TRAFFIC_CELL);
			psJunction->sHalf.Init(gasRoadKinds[aiKinds[0]].iWidth * TRAFFIC_CELL / 2, gasRoadKinds[aiKinds[1]].iWidth * TRAFFIC_CELL / 2);
			psJunction->bLights = (aiKinds[0] == CG_Arterial) || (aiKinds[1] == CG_Arterial);
			psJunction->bMainAlongX = aiKinds[1] <= aiKinds[0];
			psJunction->iLightsAt = uiJunction * 97 % LIGHTS_ROUND;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				for (i = 0; i < TRAFFIC_LANES; i++)
				{
					psJunction->aauiIn[iSide][i] = CITY_NONE;
					psJunction->aauiOut[iSide][i] = CITY_NONE;
				}
			}
		}
		mauiNodes.Add(&uiJunction);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lanes that start at the node and go to that side, as far as the next
// junction or out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddLanes(size uiNode, ECitySide eSide)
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

	psNode = mpcCity->mcRoads.GetNode(uiNode);
	uiFrom = *mauiNodes.Get(uiNode);
	uiEdge = GetDrivableEdge(uiNode, eSide);
	if ((uiEdge == CITY_NONE) || ((uiFrom == CITY_NONE) && ((psNode->uiFlags & CITY_NODE_WAY_OUT) == 0)))
	{
		return;
	}

	psEdge = mpcCity->mcRoads.GetEdge(uiEdge);
	uiEnd = uiNode;
	for (;;)
	{
		uiEnd = (mpcCity->mcRoads.GetEdge(uiEdge)->uiFrom == uiEnd) ? mpcCity->mcRoads.GetEdge(uiEdge)->uiTo : mpcCity->mcRoads.GetEdge(uiEdge)->uiFrom;
		uiEdge = GetDrivableEdge(uiEnd, eSide);
		if ((*mauiNodes.Get(uiEnd) != CITY_NONE) || (uiEdge == CITY_NONE))
		{
			break;
		}
	}

	//From side to side, a way out's side being the city's edge.
	psEnd = mpcCity->mcRoads.GetNode(uiEnd);
	sStep = GetSideStep(eSide);
	sMiddle.Init(psNode->uiX * TRAFFIC_CELL, psNode->uiY * TRAFFIC_CELL);
	iStart = IsAlongX((uint8)eSide) ? sMiddle.x : sMiddle.y;
	iStop = (IsAlongX((uint8)eSide) ? psEnd->uiX : psEnd->uiY) * TRAFFIC_CELL;
	if (uiFrom != CITY_NONE)
	{
		iStart += IsAlongX((uint8)eSide) ? sStep.x * masJunctions.Get(uiFrom)->sHalf.x : sStep.y * masJunctions.Get(uiFrom)->sHalf.y;
	}
	else if (iStart > 0)
	{
		iStart += TRAFFIC_CELL;
	}
	if (*mauiNodes.Get(uiEnd) != CITY_NONE)
	{
		iStop -= IsAlongX((uint8)eSide) ? sStep.x * masJunctions.Get(*mauiNodes.Get(uiEnd))->sHalf.x : sStep.y * masJunctions.Get(*mauiNodes.Get(uiEnd))->sHalf.y;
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
		psLane = masLanes.Add();
		memset(psLane, 0, sizeof(STrafficLane));
		psLane->uiFrom = uiFrom;
		psLane->uiTo = *mauiNodes.Get(uiEnd);
		psLane->uiSide = (uint8)eSide;
		psLane->uiKind = psEdge->uiKind;
		psLane->uiLane = (uint8)i;
		psLane->iLength = Absolute(iStop - iStart);
		psLane->sStart.Init((IsAlongX((uint8)eSide) ? iStart : sMiddle.x) + sStep.y * iAcross, (IsAlongX((uint8)eSide) ? sMiddle.y : iStart) - sStep.x * iAcross);
		psLane->uiFirst = CITY_NONE;
		psLane->uiLast = CITY_NONE;
		if (uiFrom != CITY_NONE)
		{
			masJunctions.Get(uiFrom)->aauiOut[eSide][i] = uiLane;
		}
		if (psLane->uiTo != CITY_NONE)
		{
			masJunctions.Get(psLane->uiTo)->aauiIn[(eSide + 2) & 3][i] = uiLane;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of the carriageway at each side, as deep as the pavement
// that people come to them by.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::MarkCrossings(size uiJunction)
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
			psCell = mpcCity->mcLayout.GetCell(x, y);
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
			*mauiCrossings.Get((size)y * mpcCity->mcLayout.GetWidth() + x) = (uint16)(uiJunction * CS_Max + iSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lights of a junction's road that goes that way.
//
//////////////////////////////////////////////////////////////////////////
ETrafficLight CCityTraffic::GetLight(STrafficJunction* psJunction, ECitySide eSide)
{
	int32	iTick;

	if (!psJunction->bLights)
	{
		return TL_Green;
	}
	iTick = (miTick + psJunction->iLightsAt) % LIGHTS_ROUND;
	if (IsAlongX((uint8)eSide) != psJunction->bMainAlongX)
	{
		iTick = (iTick + LIGHTS_ROUND - LIGHTS_MAIN - LIGHTS_CLEAR) % LIGHTS_ROUND;
		return (iTick < LIGHTS_OTHER) ? TL_Green : ((iTick < LIGHTS_OTHER + LIGHTS_AMBER) ? TL_Amber : TL_Red);
	}
	return (iTick < LIGHTS_MAIN) ? TL_Green : ((iTick < LIGHTS_MAIN + LIGHTS_AMBER) ? TL_Amber : TL_Red);
}


//////////////////////////////////////////////////////////////////////////
//
// The light for the road along eSide at the junction whose ground a game
// cell is part of.  False if it isn't at a junction with lights.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::FindLight(int32 x, int32 y, ECitySide eSide, ETrafficLight* peLight)
{
	STrafficJunction*	psJunction;
	size				ui;

	x = x * TRAFFIC_CELL + TRAFFIC_CELL / 2;
	y = y * TRAFFIC_CELL + TRAFFIC_CELL / 2;
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		psJunction = masJunctions.Get(ui);
		if (psJunction->bLights && (Absolute(x - psJunction->sMiddle.x) < psJunction->sHalf.x) && (Absolute(y - psJunction->sMiddle.y) < psJunction->sHalf.y))
		{
			*peLight = GetLight(psJunction, eSide);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ClearPeople(void)
{
	STrafficJunction*	psJunction;
	size				ui;

	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		psJunction = masJunctions.Get(ui);
		memset(psJunction->aaiPeople, 0, sizeof(psJunction->aaiPeople));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which junction's crossing a game cell is of, and which of its sides, or
// CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::GetCrossing(SInt32Vec2 sCell)
{
	return (!mauiCrossings.IsEmpty() && mpcCity->mcLayout.IsInside(sCell.x, sCell.y)) ? *mauiCrossings.Get((size)sCell.y * mpcCity->mcLayout.GetWidth() + sCell.x) : CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone is in the first game cell, on their way to the second.  On a
// crossing they're in the way of who comes in there and of who goes out,
// but no longer of those whose half of the road they've been over.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddPerson(SInt32Vec2 sCell, SInt32Vec2 sGoing)
{
	STrafficJunction*	psJunction;
	SInt32Vec2			sStep;
	uint16				uiCrossing;
	bool				bIn;
	int32				iTowardsIn;
	int32				iFromMiddle;

	uiCrossing = GetCrossing(sCell);
	if (uiCrossing == CITY_NONE)
	{
		uiCrossing = GetCrossing(sGoing);
		if (uiCrossing != CITY_NONE)
		{
			psJunction = masJunctions.Get(uiCrossing / CS_Max);
			psJunction->aaiPeople[uiCrossing % CS_Max][0]++;
			psJunction->aaiPeople[uiCrossing % CS_Max][1]++;
		}
		return;
	}

	//Who comes in is on the left, looking to the junction.
	psJunction = masJunctions.Get(uiCrossing / CS_Max);
	sStep = GetSideStep((ECitySide)(uiCrossing % CS_Max));
	iTowardsIn = (sGoing.y - sCell.y) * sStep.x - (sGoing.x - sCell.x) * sStep.y;
	iFromMiddle = (2 * sCell.y + 1 - 2 * psJunction->sMiddle.y / TRAFFIC_CELL) * sStep.x - (2 * sCell.x + 1 - 2 * psJunction->sMiddle.x / TRAFFIC_CELL) * sStep.y;
	bIn = iFromMiddle > 0;
	psJunction->aaiPeople[uiCrossing % CS_Max][0] += (bIn || (iTowardsIn >= 0)) ? 1 : 0;
	psJunction->aaiPeople[uiCrossing % CS_Max][1] += (!bIn || (iTowardsIn <= 0)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone may step from one game cell to the next: anywhere but
// from the pavement onto a crossing they may.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::CanCross(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	STrafficJunction*	psJunction;
	SCityVehicle*		psVehicle;
	STrafficLane*		psLane;
	uint16				uiCrossing;
	int32				iSide;
	int32				iTick;
	int32				iLeft;
	int32				i;

	uiCrossing = GetCrossing(sTo);
	if ((uiCrossing == CITY_NONE) || (GetCrossing(sFrom) != CITY_NONE))
	{
		return true;
	}

	psJunction = masJunctions.Get(uiCrossing / CS_Max);
	iSide = uiCrossing % CS_Max;
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		psVehicle = masVehicles.Get(psJunction->auiVehicles[i]);
		if (psVehicle->uiLeaving == uiCrossing / CS_Max)
		{
			if (masLanes.Get(psVehicle->uiLane)->uiSide == iSide)
			{
				return false;	//Its back is still on it.
			}
		}
		else if ((((masLanes.Get(psVehicle->uiLane)->uiSide + 2) & 3) == iSide) || (masLanes.Get(psVehicle->uiNext)->uiSide == iSide))
		{
			return false;
		}
	}

	if (psJunction->bLights)
	{
		iTick = (miTick + psJunction->iLightsAt) % LIGHTS_ROUND - LIGHTS_MAIN - LIGHTS_OTHER - 2 * LIGHTS_CLEAR;
		return (iTick >= 0) && (iTick < LIGHTS_WALK);
	}

	if (psJunction->aiWaited[iSide] > PEOPLE_GIVE_WAY)
	{
		return false;
	}
	for (i = 0; i < TRAFFIC_LANES; i++)
	{
		if ((psJunction->aauiIn[iSide][i] != CITY_NONE) && (masLanes.Get(psJunction->aauiIn[iSide][i])->uiFirst != CITY_NONE))
		{
			psLane = masLanes.Get(psJunction->aauiIn[iSide][i]);
			psVehicle = masVehicles.Get(psLane->uiFirst);
			iLeft = psLane->iLength - TRAFFIC_STOP_GAP - psVehicle->iAlong - gasVehicleKinds[psVehicle->uiKind].iLength / 2;
			if ((psVehicle->iSpeed > 0) && (iLeft < psVehicle->iSpeed * psVehicle->iSpeed / (2 * TRAFFIC_BRAKE) + psVehicle->iSpeed))
			{
				return false;	//It couldn't stop.
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As many as the lanes are long, along them all.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddVehicles(size uiMost)
{
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	size			ui;
	int32			iEvery;
	int32			iAlong;
	int32			iPicked;
	int32			iKind;

	for (ui = 0; ui < masLanes.NumElements(); ui++)
	{
		psLane = masLanes.Get(ui);
		iEvery = (psLane->uiKind == CG_Arterial) ? TRAFFIC_MAIN_EVERY : TRAFFIC_STREET_EVERY;
		iAlong = psLane->iLength - 2 * TRAFFIC_CELL - mcRandom.Next(0, 2 * iEvery) * TRAFFIC_CELL;
		for (; (iAlong > 2 * TRAFFIC_CELL) && (masVehicles.NumElements() < uiMost); iAlong -= (4 + mcRandom.Next(0, 2 * (iEvery - 4))) * TRAFFIC_CELL)
		{
			psVehicle = masVehicles.Add();
			memset(psVehicle, 0, sizeof(SCityVehicle));
			iPicked = mcRandom.Next(0, 99);
			for (iKind = 0; (iKind < VK_Max - 1) && (iPicked >= gasVehicleKinds[iKind].iPick); iKind++)
			{
				iPicked -= gasVehicleKinds[iKind].iPick;
			}
			psVehicle->uiKind = (uint8)iKind;
			psVehicle->uiColour = PickVehicleColour((uint8)iKind, mcRandom.Next(0, 99));
			psVehicle->iPace = gasVehicleKinds[iKind].iPace * mcRandom.Next(92, 108) / 100;
			AddVehicle(psVehicle, (uint16)ui, iAlong);
			psVehicle->iSpeed = TRAFFIC_TURN_SPEED;
			SetPlace(psVehicle);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Onto a lane, behind all that are on it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	STrafficLane*	psLane;
	uint16			uiVehicle;

	psLane = masLanes.Get(uiLane);
	uiVehicle = GetIndex(psVehicle);
	psVehicle->uiLane = uiLane;
	psVehicle->iAlong = iAlong;
	psVehicle->bCrossing = false;
	psVehicle->bLetIn = false;
	psVehicle->iWaited = 0;
	psVehicle->uiLeaving = CITY_NONE;
	psVehicle->uiAhead = psLane->uiLast;
	psVehicle->uiBehind = CITY_NONE;
	if (psLane->uiLast != CITY_NONE)
	{
		masVehicles.Get(psLane->uiLast)->uiBehind = uiVehicle;
	}
	else
	{
		psLane->uiFirst = uiVehicle;
	}
	psLane->uiLast = uiVehicle;
	PickNext(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the front of its lane.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::RemoveVehicle(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = masLanes.Get(psVehicle->uiLane);
	psLane->uiFirst = psVehicle->uiBehind;
	if (psVehicle->uiBehind != CITY_NONE)
	{
		masVehicles.Get(psVehicle->uiBehind)->uiAhead = CITY_NONE;
	}
	else
	{
		psLane->uiLast = CITY_NONE;
	}
	psVehicle->uiAhead = CITY_NONE;
	psVehicle->uiBehind = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// By one of the ways into the city, mostly the main roads', if there's
// room there now.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ComeIn(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	int32			iTotal;
	int32			iPicked;
	int32			iWeight;
	int32			iPass;
	size			ui;

	iTotal = 0;
	iPicked = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (ui = 0; ui < masLanes.NumElements(); ui++)
		{
			psLane = masLanes.Get(ui);
			iWeight = (psLane->uiFrom != CITY_NONE) ? 0 : ((psLane->uiKind == CG_Arterial) ? 8 : 1);
			if (iPass == 0)
			{
				iTotal += iWeight;
			}
			else if (iPicked < iWeight)
			{
				if (HasRoom((uint16)ui, gasVehicleKinds[psVehicle->uiKind].iLength))
				{
					AddVehicle(psVehicle, (uint16)ui, -gasVehicleKinds[psVehicle->uiKind].iLength / 2);
					psVehicle->iSpeed = TRAFFIC_STREET_SPEED / 2;
				}
				return;
			}
			else
			{
				iPicked -= iWeight;
			}
		}
		if (iTotal == 0)
		{
			return;
		}
		iPicked = (iPass == 0) ? mcRandom.Next(0, iTotal - 1) : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lane it takes after this one.  The kerb's lane turns left and the
// other right, and either goes straight on; where a lane has no such way
// it takes any but back.  Larger roads are likelier.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::PickNext(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	uint16				uiNext;
	int32				aiWeights[CS_Max];
	int32				iPass;
	int32				iTurn;		//1 is right, 3 left.
	int32				iSide;
	int32				iTotal;
	int32				iPicked;
	bool				bMain;

	psLane = masLanes.Get(psVehicle->uiLane);
	psVehicle->uiNext = CITY_NONE;
	if (psLane->uiTo == CITY_NONE)
	{
		return;
	}

	psJunction = masJunctions.Get(psLane->uiTo);
	bMain = psLane->uiKind == CG_Arterial;
	iTotal = 0;
	for (iPass = 0; (iPass < 2) && (iTotal == 0); iPass++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			iTurn = (iSide - psLane->uiSide + 4) & 3;
			uiNext = psJunction->aauiOut[iSide][0];
			aiWeights[iSide] = 0;
			if ((iTurn == 2) || (uiNext == CITY_NONE) || ((iPass == 0) && bMain && (iTurn == ((psLane->uiLane == 0) ? 1 : 3))))
			{
				continue;
			}
			aiWeights[iSide] = (masLanes.Get(uiNext)->uiKind == CG_Arterial) ? 10 : (bMain ? 2 : 5);
			aiWeights[iSide] *= (iTurn == 0) ? 2 : 1;
			aiWeights[iSide] = ((psVehicle->uiKind == VK_Bus) && (masLanes.Get(uiNext)->uiKind != CG_Arterial)) ? 1 : aiWeights[iSide];
			iTotal += aiWeights[iSide];
		}
	}
	if (iTotal == 0)
	{
		return;		//A road with no way on but back: none is laid out so.
	}

	iPicked = mcRandom.Next(0, iTotal - 1);
	for (iSide = 0; iPicked >= aiWeights[iSide]; iSide++)
	{
		iPicked -= aiWeights[iSide];
	}
	iTurn = (iSide - psLane->uiSide + 4) & 3;
	psVehicle->uiNext = psJunction->aauiOut[iSide][0];
	if (psJunction->aauiOut[iSide][1] != CITY_NONE)
	{
		//Straight on in its own lane; left into the kerb's, and right into the other.
		psVehicle->uiNext = psJunction->aauiOut[iSide][(iTurn == 0) ? psLane->uiLane : ((iTurn == 1) ? 1 : 0)];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityTraffic::GetLanePlace(uint16 uiLane, int32 iAlong)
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
int32 CCityTraffic::GetWayLength(uint16 uiFrom, uint16 uiTo)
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
// lane straight on and comes into the second the same.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityTraffic::GetWayPlace(uint16 uiFrom, uint16 uiTo, int32 iAlong, int32 iLength, SInt32Vec2* psHeading)
{
	STrafficLane*	psFrom;
	STrafficLane*	psTo;
	SInt32Vec2		sStart;
	SInt32Vec2		sCorner;
	SInt32Vec2		sEnd;
	SInt32Vec2		sPlace;
	int64			iLeft;
	int64			iSquare;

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
bool CCityTraffic::IsInTheWay(uint16 uiFrom, uint16 uiTo, uint16 uiOtherFrom, uint16 uiOtherTo)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sOther;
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
		sPlace = GetWayPlace(uiFrom, uiTo, i, WAY_PLACES, &sHeading);
		for (j = 0; j <= WAY_PLACES; j++)
		{
			sOther = GetWayPlace(uiOtherFrom, uiOtherTo, j, WAY_PLACES, &sHeading);
			if ((sPlace.x - sOther.x) * (sPlace.x - sOther.x) + (sPlace.y - sOther.y) * (sPlace.y - sOther.y) < WAY_APART * WAY_APART)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one more can come onto a lane, behind the last on it and those
// already let across a junction to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::HasRoom(uint16 uiLane, int32 iLength)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityVehicle*		psVehicle;
	int32				iRoom;
	int32				i;

	psLane = masLanes.Get(uiLane);
	iRoom = psLane->iLength;
	if (psLane->uiLast != CITY_NONE)
	{
		psVehicle = masVehicles.Get(psLane->uiLast);
		iRoom = psVehicle->iAlong - gasVehicleKinds[psVehicle->uiKind].iLength / 2;
	}
	if (psLane->uiFrom != CITY_NONE)
	{
		psJunction = masJunctions.Get(psLane->uiFrom);
		for (i = 0; i < psJunction->iVehicles; i++)
		{
			psVehicle = masVehicles.Get(psJunction->auiVehicles[i]);
			if ((psVehicle->uiLeaving != psLane->uiFrom) && (psVehicle->uiNext == uiLane))
			{
				iRoom -= gasVehicleKinds[psVehicle->uiKind].iLength + TRAFFIC_GAP;
			}
		}
	}
	return iRoom >= iLength + TRAFFIC_GAP;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the junction ahead gives it leave now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::AskToCross(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityVehicle*		psOther;
	int32				i;

	psLane = masLanes.Get(psVehicle->uiLane);
	psJunction = masJunctions.Get(psLane->uiTo);
	if ((psVehicle->uiNext == CITY_NONE) || (psJunction->iVehicles == TRAFFIC_CROSSING_VEHICLES) || (GetLight(psJunction, (ECitySide)psLane->uiSide) != TL_Green))
	{
		return false;
	}
	if ((psJunction->aaiPeople[(psLane->uiSide + 2) & 3][0] > 0) || (psJunction->aaiPeople[masLanes.Get(psVehicle->uiNext)->uiSide][1] > 0))
	{
		return false;
	}
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		//One that's leaving is only in the way of who goes the same way.
		psOther = masVehicles.Get(psJunction->auiVehicles[i]);
		if (psOther->uiLeaving == psLane->uiTo)
		{
			continue;
		}
		if (IsInTheWay(psVehicle->uiLane, psVehicle->uiNext, psOther->uiLane, psOther->uiNext))
		{
			return false;
		}
	}
	return HasRoom(psVehicle->uiNext, gasVehicleKinds[psVehicle->uiKind].iLength) && !IsTurnOfAnother(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one that has waited too long at the same junction, and longer
// than it has, could go if it didn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsTurnOfAnother(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	SCityVehicle*		psOther;
	uint16				uiLane;
	int32				i;

	psJunction = masJunctions.Get(masLanes.Get(psVehicle->uiLane)->uiTo);
	for (i = 0; i < CS_Max * TRAFFIC_LANES; i++)
	{
		uiLane = psJunction->aauiIn[i / TRAFFIC_LANES][i % TRAFFIC_LANES];
		if ((uiLane == CITY_NONE) || (uiLane == psVehicle->uiLane) || (masLanes.Get(uiLane)->uiFirst == CITY_NONE))
		{
			continue;
		}
		psOther = masVehicles.Get(masLanes.Get(uiLane)->uiFirst);
		if ((psOther->iWaited > VEHICLES_GIVE_WAY) && (psOther->iWaited > psVehicle->iWaited) && !psOther->bLetIn &&
			(GetLight(psJunction, (ECitySide)masLanes.Get(uiLane)->uiSide) == TL_Green) && IsInTheWay(psVehicle->uiLane, psVehicle->uiNext, uiLane, psOther->uiNext) &&
			HasRoom(psOther->uiNext, gasVehicleKinds[psOther->uiKind].iLength))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::LetIn(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;

	psJunction = masJunctions.Get(masLanes.Get(psVehicle->uiLane)->uiTo);
	psJunction->auiVehicles[psJunction->iVehicles] = GetIndex(psVehicle);
	psJunction->iVehicles++;
	psJunction->aiWaited[(masLanes.Get(psVehicle->uiLane)->uiSide + 2) & 3] = 0;
	psJunction->aiWaited[masLanes.Get(psVehicle->uiNext)->uiSide] = 0;
	psVehicle->bLetIn = true;
	psVehicle->iWaited = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Its back is out of the junction.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Leave(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	uint16				uiVehicle;
	int32				i;

	psJunction = masJunctions.Get(psVehicle->uiLeaving);
	uiVehicle = GetIndex(psVehicle);
	for (i = 0; psJunction->auiVehicles[i] != uiVehicle; i++)
	{
	}
	psJunction->iVehicles--;
	for (; i < psJunction->iVehicles; i++)
	{
		psJunction->auiVehicles[i] = psJunction->auiVehicles[i + 1];
	}
	psVehicle->uiLeaving = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it can go before its front is at the back of the one ahead of
// it, in its lane or across the junction, or at a crossing it hasn't leave
// to go over.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoom(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	STrafficLane*		psNext;
	SCityVehicle*		psOther;
	int32				iHalf;
	int32				iRoom;
	int32				iToEnd;
	int32				iWay;
	int32				iGap;
	int32				i;

	psLane = masLanes.Get(psVehicle->uiLane);
	iHalf = gasVehicleKinds[psVehicle->uiKind].iLength / 2;
	if (!psVehicle->bCrossing && (psVehicle->uiAhead != CITY_NONE))
	{
		psOther = masVehicles.Get(psVehicle->uiAhead);
		return psOther->iAlong - psVehicle->iAlong - iHalf - gasVehicleKinds[psOther->uiKind].iLength / 2 - TRAFFIC_GAP;
	}
	if (psLane->uiTo == CITY_NONE)
	{
		return 0x7fffffff;
	}
	if (!psVehicle->bLetIn && !psVehicle->bCrossing)
	{
		return psLane->iLength - psVehicle->iAlong - iHalf - TRAFFIC_STOP_GAP;
	}

	//Whoever went before it from this lane, and the last on the lane it's going to.
	iWay = GetWayLength(psVehicle->uiLane, psVehicle->uiNext);
	iToEnd = psVehicle->bCrossing ? -psVehicle->iAlong : psLane->iLength - psVehicle->iAlong;
	iRoom = 0x7fffffff;
	psJunction = masJunctions.Get(psLane->uiTo);
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		psOther = masVehicles.Get(psJunction->auiVehicles[i]);
		if ((psOther != psVehicle) && psOther->bCrossing && (psOther->uiLane == psVehicle->uiLane) && (iToEnd + psOther->iAlong > 0))
		{
			iGap = iToEnd + psOther->iAlong - iHalf - gasVehicleKinds[psOther->uiKind].iLength / 2 - TRAFFIC_GAP;
			iRoom = Lesser(iRoom, iGap);
		}
	}
	psNext = masLanes.Get(psVehicle->uiNext);
	if (psNext->uiLast != CITY_NONE)
	{
		psOther = masVehicles.Get(psNext->uiLast);
		iGap = iToEnd + iWay + psOther->iAlong - iHalf - gasVehicleKinds[psOther->uiKind].iLength / 2 - TRAFFIC_GAP;
		iRoom = Lesser(iRoom, iGap);
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second of driving: as fast as the road and what's ahead
// let it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Drive(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	int32				iMost;
	int32				iRoom;
	int32				iToTurn;
	int32				iSpeed;
	int32				iSide;
	bool				bTurns;

	psLane = masLanes.Get(psVehicle->uiLane);
	iMost = ((psLane->uiKind == CG_Arterial) ? TRAFFIC_MAIN_SPEED : TRAFFIC_STREET_SPEED) * psVehicle->iPace / 100;
	bTurns = (psVehicle->uiNext != CITY_NONE) && (masLanes.Get(psVehicle->uiNext)->uiSide != psLane->uiSide);
	if (!psVehicle->bCrossing && !psVehicle->bLetIn && (psVehicle->uiAhead == CITY_NONE) && (psLane->uiTo != CITY_NONE))
	{
		iRoom = GetRoom(psVehicle);
		if ((iRoom < psVehicle->iSpeed * psVehicle->iSpeed / (2 * TRAFFIC_BRAKE) + TRAFFIC_ASK_EARLY) && AskToCross(psVehicle))
		{
			LetIn(psVehicle);
		}
		else if (psVehicle->iSpeed == 0)
		{
			psJunction = masJunctions.Get(psLane->uiTo);
			if ((psVehicle->uiNext != CITY_NONE) && (GetLight(psJunction, (ECitySide)psLane->uiSide) == TL_Green))
			{
				psVehicle->iWaited++;
			}
			if ((psVehicle->uiNext != CITY_NONE) && !psJunction->bLights)
			{
				iSide = (psLane->uiSide + 2) & 3;
				psJunction->aiWaited[iSide] = Lesser(psJunction->aiWaited[iSide] + 1, 3 * PEOPLE_GIVE_WAY);
				iSide = masLanes.Get(psVehicle->uiNext)->uiSide;
				psJunction->aiWaited[iSide] = Lesser(psJunction->aiWaited[iSide] + 1, 3 * PEOPLE_GIVE_WAY);
			}
		}
	}

	if (bTurns)
	{
		iToTurn = psVehicle->bCrossing ? 0 : Greater(psLane->iLength - psVehicle->iAlong, 0);
		iMost = Lesser(iMost, GetSquareRoot(TRAFFIC_TURN_SPEED * TRAFFIC_TURN_SPEED + 2 * TRAFFIC_BRAKE * Lesser(iToTurn, 0x100000)));
	}
	iRoom = Greater(GetRoom(psVehicle), 0);
	iMost = Lesser(iMost, GetSquareRoot(2 * TRAFFIC_BRAKE * Lesser(iRoom, 0x100000)));
	iSpeed = Lesser(psVehicle->iSpeed + TRAFFIC_QUICKEN, iMost);
	iSpeed = Lesser(iSpeed, iRoom);
	psVehicle->bBraking = (iSpeed < psVehicle->iSpeed) || (iSpeed == 0);
	psVehicle->iSpeed = iSpeed;
	psVehicle->iAlong += iSpeed;
}


//////////////////////////////////////////////////////////////////////////
//
// Off the end of a lane into the junction, across it onto the next lane,
// or out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::MoveOn(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	uint16			uiJunction;
	int32			iWay;

	psLane = masLanes.Get(psVehicle->uiLane);
	if (psVehicle->bCrossing)
	{
		iWay = GetWayLength(psVehicle->uiLane, psVehicle->uiNext);
		if (psVehicle->iAlong >= iWay)
		{
			uiJunction = psLane->uiTo;
			AddVehicle(psVehicle, psVehicle->uiNext, psVehicle->iAlong - iWay);
			psVehicle->uiLeaving = uiJunction;
		}
	}
	else if ((psVehicle->uiLeaving != CITY_NONE) && (psVehicle->iAlong >= gasVehicleKinds[psVehicle->uiKind].iLength / 2))
	{
		Leave(psVehicle);
	}
	else if (psLane->uiTo == CITY_NONE)
	{
		if (psVehicle->iAlong >= psLane->iLength + gasVehicleKinds[psVehicle->uiKind].iLength / 2)
		{
			RemoveVehicle(psVehicle);
			psVehicle->uiLane = CITY_NONE;
		}
	}
	else if (psVehicle->bLetIn && (psVehicle->iAlong >= psLane->iLength))
	{
		RemoveVehicle(psVehicle);
		psVehicle->iAlong -= psLane->iLength;
		psVehicle->bCrossing = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::SetPlace(SCityVehicle* psVehicle)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	int32		x;
	int32		y;

	if (psVehicle->bCrossing)
	{
		sPlace = GetWayPlace(psVehicle->uiLane, psVehicle->uiNext, psVehicle->iAlong, GetWayLength(psVehicle->uiLane, psVehicle->uiNext), &sHeading);
	}
	else
	{
		sPlace = GetLanePlace(psVehicle->uiLane, psVehicle->iAlong);
		sHeading = GetSideStep((ECitySide)masLanes.Get(psVehicle->uiLane)->uiSide);
	}
	psVehicle->uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
	x = Greater(0, Lesser(sPlace.x, mpcCity->mcLayout.GetWidth() * TRAFFIC_CELL - 1));
	y = Greater(0, Lesser(sPlace.y, mpcCity->mcLayout.GetDepth() * TRAFFIC_CELL - 1));
	psVehicle->sPlace.Init(sPlace.x, sPlace.y, mpcPaths->GetSurface(x / WALK_UNITS, y / WALK_UNITS));
}


//////////////////////////////////////////////////////////////////////////
//
// The people are where ClearPeople and AddPerson say.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Tick(void)
{
	STrafficJunction*	psJunction;
	SCityVehicle*		psVehicle;
	size				ui;
	int32				iSide;
	int32				iCameIn;

	if (miTick % PEOPLE_FORGET == 0)
	{
		for (ui = 0; ui < masJunctions.NumElements(); ui++)
		{
			psJunction = masJunctions.Get(ui);
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				psJunction->aiWaited[iSide] = Greater(psJunction->aiWaited[iSide] - 1, 0);
			}
		}
	}

	iCameIn = 0;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (psVehicle->uiLane == CITY_NONE)
		{
			if (iCameIn < TRAFFIC_COME_IN_MOST)
			{
				iCameIn++;
				ComeIn(psVehicle);
			}
			if (psVehicle->uiLane == CITY_NONE)
			{
				continue;
			}
		}
		else
		{
			Drive(psVehicle);
			MoveOn(psVehicle);
		}
		if (psVehicle->uiLane != CITY_NONE)
		{
			SetPlace(psVehicle);
		}
	}
	miTick++;
}

