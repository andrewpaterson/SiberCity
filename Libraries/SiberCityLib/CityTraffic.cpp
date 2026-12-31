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
#include "CityMaker.h"
#include "GroundMaker.h"
#include "LinePlanner.h"
#include "VehicleColours.h"
#include "CityChance.h"
#include "TableRows.h"
#include "CityTraffic.h"
#include "TrafficSpeeds.h"


#define TRAFFIC_MAIN_SPEED		160		//A tick, of 20 a second: 11 m a second, and 8, and 3.5 round a corner.
#define TRAFFIC_TURN_SPEED		52
#define TRAFFIC_MOTORWAY_SPEED	250		//18 m a second.
#define TRAFFIC_QUICKEN			2		//How much faster it can be the tick after.
#define TRAFFIC_SCOOTER_QUICKEN	3		//A scooter's away from a light before the cars are.
#define TRAFFIC_URGENT_QUICKEN	4		//The same with its lights on,
#define TRAFFIC_URGENT_TURN		80		//and how fast it goes round a corner.
#define TRAFFIC_SLIP_GAP	400		//And of a slip road, that's crossed so tightly that a tail swings back out.
#define TRAFFIC_ASK_EARLY		600		//It asks to cross this much before it would have to brake.

#define TRAFFIC_MAIN_EVERY		34		//Game cells of a lane for each vehicle there is.
#define TRAFFIC_STREET_EVERY	85
#define TRAFFIC_MOTORWAY_EVERY	13
#define LET_IN_LONG				(TRAFFIC_CELL * 5 / 2)	//Of whoever's let into a lane, with some to spare.
#define TRAFFIC_TURNING			TRAFFIC_CELL	//How much more room there is between two in a junction where either turns, as its back swings out.
#define TRAFFIC_COME_IN_MOST	2		//Vehicles that may come in on one tick.
#define TRAFFIC_NOON			(12 * 60)
#define BUS_ENDS				3		//Of a lane that a bus isn't put within.
#define BUS_STANDS				50		//Ticks at a stop.
#define BUS_STANDS_LONGER		90		//More, if the one before it has only just left.
#define BUS_JUST_LEFT			250
#define BUS_HELD_MOST			240		//The longest it stands while people get on.
#define BUS_HELD				8		//How long it waits for the next to.
#define BUS_AWAY				200		//Ticks from when it leaves the city until it comes back.
#define BUS_OUT_ENDS			6		//Game cells of a lane's ends that none's brought out within, so that whoever has leave to come into it has room.

#define LIGHTS_MAIN				320		//Ticks: green for the larger road, for the other, and for neither after each.
#define LIGHTS_OTHER			160
#define LIGHTS_EQUAL			240		//Or for each, where they're as large.
#define LIGHTS_BOTH				(LIGHTS_MAIN + LIGHTS_OTHER)
#define LIGHTS_CLEAR			50
#define LIGHTS_AMBER			36		//The first of the clear: as long as one that's let in as the green ends can take to reach the line, slowing down for a turn.
#define LIGHTS_WALK				60		//Then all vehicles stop, if somebody wants to cross: how long people may start to, and how long they have at most to finish.
#define LIGHTS_WALK_CLEAR		180
#define LIGHTS_NEAR				(25 * TRAFFIC_CELL)	//How far off a vehicle is when its lights know of it.
#define URGENT_NEAR				(10 * TRAFFIC_CELL)	//How far off one with its lights on is when nobody else goes into the junction before it.
#define LIGHTS_HURRY		3		//How much faster the other road's green goes by for it.
#define LIGHTS_BUS_HELD			160		//How much longer a bus's own can last.
#define LIGHTS_ROUND			(LIGHTS_BOTH + 2 * LIGHTS_CLEAR + LIGHTS_WALK + LIGHTS_WALK_CLEAR)

#define PEOPLE_FORGET			5		//Ticks for each one of a wait that's lost again.
#define VEHICLES_GIVE_WAY		160		//How long one stands at a green light before the others let it go first.
#define VEHICLES_GIVE_BUS_WAY	20
#define PEOPLE_GIVE_WAY			100		//How long a vehicle that could go waits before they let it by.
#define PEOPLE_CLEAR			100		//How far from the middle of somebody in the road a vehicle has to keep,
#define PEOPLE_BESIDE			50		//and one that drives by them.
#define PEOPLE_LOOK_FAR			(24 * TRAFFIC_CELL)		//Vehicles further off than this don't matter to them.
#define PEOPLE_LOOK_TICKS		4
#define PEOPLE_LOOK_STEP		384
#define PEOPLE_NEAR_LANE		200		//Whoever's nearer than this to what drives by would sooner be out of its way.

#define SLIP_LANE				(SLIP_LENGTH + SLIP_MERGE)	//Game cells that are driven along,
#define SLIP_TOP				(SLIP_LANE - SLIP_FOOT - gasLineKinds[LK_Motorway].iHeight)	//and those of them that are level with the motorway,
#define SLIP_OFF_BY				(SLIP_TOP - 8)				//of which it's left within the first so many, to be off it before the barrier between them.
#define SLIP_PICKED				40		//Of 100: how many leave the motorway by a slip road they come to.

#define WAY_PLACES				8		//Two ways across a junction are held to be apart if as many places on each, and its end, are.
#define WAY_APART				(TRAFFIC_CELL * 19 / 10)
#define WAY_ROUND_MOST			(3 * TRAFFIC_CELL)		//How far from the corner of a left turn that it begins and ends, at most.
#define LANE_WIDE				(2 * TRAFFIC_CELL)
#define PASSING_AT_NIGHT		20			//Of 100 that pass by on the motorway in the rush hours, how many do at night,
#define PASSING_BY_DAY			65			//and at any other time of day.
#define WAY_IN_MOTORWAY			20			//How often what comes into the city comes by the motorway,
#define WAY_IN_MAIN				8			//by a main road,
#define WAY_IN_STREET			1			//and by a street.
#define WAY_ON_SLIP				12			//How often what's at a junction takes a road up to the motorway,
#define WAY_ON_MAIN				10			//a main road,
#define WAY_ON_STREET			5			//a street from another,
#define WAY_ON_OFF_MAIN			2			//and a street from a main road:
#define WAY_ON_STRAIGHT			2			//so many times as often if it's straight on.
#define COVERING_FAR			(3 * TRAFFIC_CELL)	//Whoever's further from a vehicle's middle than this isn't under any of them.
#define STREET_LANE				(TRAFFIC_CELL * 9 / 16)		//From the middle of a street to a lane's, which leaves room to park by the kerb.


const SVehicleKind	gasVehicleKinds[] =
{
	{"car",				2 * TRAFFIC_CELL,	95,		24,	16, 8, 6},
	{"wedge saloon",	2 * TRAFFIC_CELL,	108,	34,	16, 8, 5},
	{"van",				2 * TRAFFIC_CELL,	94,		20,	16, 8, 8},
	{"truck",			2 * TRAFFIC_CELL,	82,		15,	16, 8, 9},
	{"police car",		2 * TRAFFIC_CELL,	108,	4,	16, 8, 7},
	{"bus",				3 * TRAFFIC_CELL,	84,		0,	24, 8, 12},
	{"ambulance",		2 * TRAFFIC_CELL,	106,	1,	16, 8, 11},
	{"rubbish truck",	2 * TRAFFIC_CELL,	72,		2,	16, 8, 10},
	{"armoured van",	2 * TRAFFIC_CELL,	96,		0,	16, 8, 10},
	{"scooter",			TRAFFIC_CELL,		100,	0,	8, 3, 9},		//As high as whoever's on it.
	{"train front",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train middle",	2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train end",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train start",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
	{"train back",		2 * TRAFFIC_CELL,	100,	0,	16, 12, 14},
};
static_assert(NUM_ROWS(gasVehicleKinds) == VK_Max, "A row for each kind of vehicle.");


//What a junction's lights are at, in the order that they go round.
enum ELightPhase
{
	LP_Main,		//The larger road goes,
	LP_MainClear,
	LP_Other,		//then the other,
	LP_OtherClear,
	LP_Walk,		//and then everybody on foot.
	LP_WalkClear,
	LP_Max,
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
// The most that it can be when squared and still no more than iSquare.  BaseLib's divides for every bit of it, and this is asked
// for a few times by every vehicle every tick.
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
	masInRoad.Init();
	mcRounds.Init();
	mcDriveWays.Init();
	masTrips.Init();
	mauiWeaving.Init();
	mauiDriven.Init();
	miTick = 0;
	muiFirstTrip = 0;
	miMinute = TRAFFIC_NOON;
	mbEverywhere = false;
	mbUrgent = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Kill(void)
{
	mauiDriven.Kill();
	mauiWeaving.Kill();
	masTrips.Kill();
	mcDriveWays.Kill();
	mcRounds.Kill();
	masInRoad.Kill();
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
void CCityTraffic::Make(CCityMaker* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute)
{
	size	ui;
	int32	iSide;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcPaths = pcPaths;
	miMinute = iMinute;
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
	for (ui = 0; ui < pcCity->mcLayout.GetLines()->NumElements(); ui++)
	{
		if (pcCity->mcLayout.GetLines()->Get(ui)->eKind == LK_Motorway)
		{
			AddMotorway(pcCity->mcLayout.GetLines()->Get(ui));
		}
	}
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		MarkCrossings(ui);
	}
	mcRounds.Make(pcCity, this);
	AddBuses(uiMost);
	AddVehicles(uiMost);
	mcDriveWays.Make(pcCity, this, pcPaths);
	AddTrips();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityTraffic::NumVehicles(void) const { return masVehicles.NumElements(); }
bool CCityTraffic::IsOnCrossing(SInt32Vec2 sCell) { return GetCrossing(sCell) != CITY_NONE; }
SCityVehicle* CCityTraffic::GetVehicle(size uiVehicle) { return masVehicles.Get(uiVehicle); }
bool CCityTraffic::IsAbout(const SCityVehicle* psVehicle) { return (psVehicle->uiLane != CITY_NONE) || psVehicle->bOffRoad; }
size CCityTraffic::NumLanes(void) const { return masLanes.NumElements(); }
STrafficLane* CCityTraffic::GetLane(size uiLane) { return masLanes.Get(uiLane); }
size CCityTraffic::NumJunctions(void) const { return masJunctions.NumElements(); }
STrafficJunction* CCityTraffic::GetJunction(size uiJunction) { return masJunctions.Get(uiJunction); }
CBusRounds* CCityTraffic::GetRounds(void) { return &mcRounds; }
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
STrafficJunction* CCityTraffic::AddJunction(SInt32Vec2 sMiddle, SInt32Vec2 sHalf)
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
STrafficLane* CCityTraffic::AddLane(ECitySide eSide, uint8 uiKind, int32 iLane, ETrafficRoad eRoad)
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
	bool			bAlongX;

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
void CCityTraffic::AddMotorway(SLayoutLine* psLine)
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
	for (ui = 0; ui < mpcCity->mcLayout.GetLots()->NumElements(); ui++)
	{
		if (mpcCity->mcLayout.GetLots()->Get(ui)->eUse == LU_Slip)
		{
			AddSlip(psLine, mpcCity->mcLayout.GetLots()->Get(ui), uiFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It goes the way of the half of the motorway it's beside: up from its foot
// at the arterial, or down to it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddSlip(SLayoutLine* psLine, SLayoutLot* psLot, size uiFirstLane)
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
uint16 CCityTraffic::AddSlipJunction(SLayoutLine* psLine, SLayoutLot* psLot)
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
	pcRoad = &mpcCity->mcLayout.GetRoads()->Get(mpcCity->mcLayout.GetCell(sFoot.x, sFoot.y)->uiRoad)->cRect;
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
void CCityTraffic::SplitLanes(uint16 uiJunction, bool bAlongX)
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
			*mauiCrossings.Get(mpcCity->mcLayout.GetCellIndex(x, y)) = (uint16)(uiJunction * CS_Max + iSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And how many ticks are left of it, with this one.
//
//////////////////////////////////////////////////////////////////////////
static ELightPhase GetPhase(STrafficJunction* psJunction, int32 iTick, int32* piLeft)
{
	const int32	aiLong[LP_Max] = {psJunction->iMain, LIGHTS_CLEAR, LIGHTS_BOTH - psJunction->iMain, LIGHTS_CLEAR, LIGHTS_WALK, LIGHTS_WALK_CLEAR};
	int32		iPhase;

	*piLeft = aiLong[0] - (iTick + psJunction->iLightsAt) % LIGHTS_ROUND;
	for (iPhase = 0; *piLeft <= 0; iPhase++)
	{
		*piLeft += aiLong[iPhase + 1];
	}
	return (ELightPhase)iPhase;
}


//////////////////////////////////////////////////////////////////////////
//
// The lights of a junction's road that goes that way.
//
//////////////////////////////////////////////////////////////////////////
ETrafficLight CCityTraffic::GetLight(STrafficJunction* psJunction, ECitySide eSide)
{
	ELightPhase	ePhase;
	ELightPhase	eGreen;
	int32		iLeft;

	if (!psJunction->bLights)
	{
		return TL_Green;
	}
	ePhase = GetPhase(psJunction, miTick, &iLeft);
	eGreen = (IsAlongX((uint8)eSide) == psJunction->bMainAlongX) ? LP_Main : LP_Other;
	if (ePhase == eGreen)
	{
		return TL_Green;
	}
	return ((ePhase == eGreen + 1) && (iLeft > LIGHTS_CLEAR - LIGHTS_AMBER)) ? TL_Amber : TL_Red;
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
	masInRoad.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Which junction's crossing a game cell is of, and which of its sides, or
// CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::GetCrossing(SInt32Vec2 sCell)
{
	return (!mauiCrossings.IsEmpty() && mpcCity->mcLayout.IsInside(sCell.x, sCell.y)) ? *mauiCrossings.Get(mpcCity->mcLayout.GetCellIndex(sCell.x, sCell.y)) : CITY_NONE;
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
	int32				iLeft;
	int32				i;

	uiCrossing = GetCrossing(sTo);
	if ((uiCrossing == CITY_NONE) || (GetCrossing(sFrom) != CITY_NONE))
	{
		return true;
	}

	psJunction = masJunctions.Get(uiCrossing / CS_Max);
	if (psJunction->uiUrgentNear != 0)
	{
		return false;
	}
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
		else if ((GetSideIn(psVehicle) == iSide) || (GetSideOut(psVehicle) == iSide))
		{
			return false;
		}
	}

	if (psJunction->bLights)
	{
		return GetPhase(psJunction, miTick, &iLeft) == LP_Walk;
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
			if ((psVehicle->iSpeed > 0) && (iLeft < GetBrakingFar(psVehicle->iSpeed) + psVehicle->iSpeed))
			{
				return false;	//It couldn't stop.
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone waits to step onto a game cell.  If it's a crossing's, its lights stop all vehicles when they come round to it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AskToWalk(SInt32Vec2 sCell)
{
	uint16	uiCrossing;

	uiCrossing = GetCrossing(sCell);
	if (uiCrossing != CITY_NONE)
	{
		masJunctions.Get(uiCrossing / CS_Max)->bAsked = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of those that are only passing by on the motorway, how many of 100 are about at a minute of the day.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPassing(int32 iMinute)
{
	int32	iHour;

	iHour = iMinute / 60;
	if ((iHour < 5) || (iHour >= 23))
	{
		return PASSING_AT_NIGHT;
	}
	return (((iHour >= 7) && (iHour < 10)) || ((iHour >= 16) && (iHour < 19))) ? 100 : PASSING_BY_DAY;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::SetMinute(int32 iMinute) { miMinute = iMinute; }
bool CCityTraffic::IsPassing(SCityVehicle* psVehicle) { return !IsBus(psVehicle) && (psVehicle->uiTrip == CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// How many more may come into the city now of those that nobody's sent anywhere.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::NumMayComeIn(void)
{
	size	ui;
	int32	iAll;
	int32	iAbout;

	iAll = 0;
	iAbout = 0;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		if (IsPassing(masVehicles.Get(ui)))
		{
			iAll++;
			iAbout += (masVehicles.Get(ui)->uiLane != CITY_NONE) ? 1 : 0;
		}
	}
	return mbEverywhere ? iAll - iAbout : iAll * GetPassing(miMinute) / 100 - iAbout;
}


//////////////////////////////////////////////////////////////////////////
//
// Along every road, going nowhere, as the tests of junctions and lights want.  Nobody in a city that's lived in drives for no reason.
// It's before the rides are made, as the trains are numbered after these.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::FillStreets(size uiMost)
{
	mbEverywhere = true;
	AddVehicles(uiMost);
}


//////////////////////////////////////////////////////////////////////////
//
// As many as the lanes are long, along the motorway's, or along all the others if they're to be everywhere.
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
		if ((psLane->uiRoad == TR_Motorway) == mbEverywhere)
		{
			continue;
		}
		iEvery = (psLane->uiRoad == TR_Motorway) ? TRAFFIC_MOTORWAY_EVERY : ((psLane->uiKind == CG_Arterial) ? TRAFFIC_MAIN_EVERY : TRAFFIC_STREET_EVERY);
		iAlong = psLane->iLength - 2 * TRAFFIC_CELL - mcRandom.Next(0, 2 * iEvery) * TRAFFIC_CELL;
		for (; (iAlong > 2 * TRAFFIC_CELL) && (masVehicles.NumElements() < uiMost); iAlong -= (4 + mcRandom.Next(0, 2 * (iEvery - 4))) * TRAFFIC_CELL)
		{
			iPicked = mcRandom.Next(0, 99);
			for (iKind = 0; (iKind < VK_Max - 1) && (iPicked >= gasVehicleKinds[iKind].iPick); iKind++)
			{
				iPicked -= gasVehicleKinds[iKind].iPick;
			}
			if (!IsClearAt((uint16)ui, iAlong, (uint8)iKind))
			{
				continue;
			}
			psVehicle = masVehicles.Add();
			if (psVehicle == NULL)
			{
				gcLogger.Error("CCityTraffic: a vehicle can't be added");
				return;
			}
			memset(psVehicle, 0, sizeof(SCityVehicle));
			psVehicle->uiLine = CITY_NONE;
			psVehicle->uiTrip = CITY_NONE;
			psVehicle->uiKind = (uint8)iKind;
			psVehicle->uiColour = PickVehicleColour((uint8)iKind, mcRandom.Next(0, 99));
			psVehicle->iPace = gasVehicleKinds[iKind].iPace * mcRandom.Next(92, 108) / 100;
			AddVehicle(psVehicle, (uint16)ui, iAlong);
			psVehicle->iSpeed = TRAFFIC_TURN_SPEED;
			SetPlace(psVehicle);
			if (!mbEverywhere && (mcRandom.Next(0, 99) >= GetPassing(miMinute)))
			{
				RemoveVehicle(psVehicle);
				psVehicle->uiLane = CITY_NONE;		//It comes by later.
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room between those on a lane for one more to have its middle there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsClearAt(uint16 uiLane, int32 iAlong, uint8 uiKind)
{
	SCityVehicle*	psOther;
	uint16			uiOther;

	for (uiOther = masLanes.Get(uiLane)->uiFirst; uiOther != CITY_NONE; uiOther = psOther->uiBehind)
	{
		psOther = masVehicles.Get(uiOther);
		if (GetGap(uiKind, psOther->uiKind, Absolute(psOther->iAlong - iAlong)) < 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As far apart as each other along each line, both ways.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddBuses(size uiMost)
{
	SCityVehicle*	psBus;
	uint16			uiLine;
	uint16			uiLane;
	size			ui;
	int32			iNext;		//How far it is to where the next one's to be, from the start of the lane.
	int32			iAlong;

	for (uiLine = 0; uiLine < mcRounds.NumLines(); uiLine++)
	{
		iNext = mcRandom.Next(0, BUSES_APART - 1) * TRAFFIC_CELL;
		for (ui = 0; ui < mcRounds.NumLanes(uiLine); ui++)
		{
			uiLane = mcRounds.GetLane(uiLine, ui);
			while (iNext < masLanes.Get(uiLane)->iLength)
			{
				iAlong = Greater(BUS_ENDS * TRAFFIC_CELL, Lesser(iNext, masLanes.Get(uiLane)->iLength - BUS_ENDS * TRAFFIC_CELL));
				if ((masVehicles.NumElements() < uiMost) && (masLanes.Get(uiLane)->iLength > 2 * BUS_ENDS * TRAFFIC_CELL) && IsClearAt(uiLane, iAlong, VK_Bus))
				{
					psBus = masVehicles.Add();
					if (psBus == NULL)
					{
						gcLogger.Error("CCityTraffic: a bus can't be added");
						return;
					}
					memset(psBus, 0, sizeof(SCityVehicle));
					psBus->uiKind = VK_Bus;
					psBus->uiTrip = CITY_NONE;
					psBus->uiColour = PickVehicleColour(VK_Bus, uiLine / 2 * 37 % 100);
					psBus->iPace = gasVehicleKinds[VK_Bus].iPace;
					psBus->uiLine = uiLine;
					psBus->uiCallOnly = CITY_NONE;
					psBus->uiCall = mcRounds.FindCallAfter(uiLine, uiLane, iAlong);
					AddVehicle(psBus, uiLane, iAlong);
					psBus->iSpeed = 0;
					SetPlace(psBus);
				}
				iNext += BUSES_APART * TRAFFIC_CELL;
			}
			iNext -= masLanes.Get(uiLane)->iLength;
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
	if ((psVehicle->uiWeaves == PW_None) || (masLanes.Get(psVehicle->uiLane)->uiSide != masLanes.Get(uiLane)->uiSide))
	{
		psVehicle->iAside = 0;
		psVehicle->uiWeaves = PW_None;
	}
	psVehicle->bMakesWay = false;
	psVehicle->uiLetBefore = 0;
	InsertVehicle(psVehicle, uiLane, iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// Onto a lane, behind those on it that are further along.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::InsertVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	STrafficLane*	psLane;
	uint16			uiVehicle;
	uint16			uiBehind;

	psLane = masLanes.Get(uiLane);
	uiVehicle = GetIndex(psVehicle);
	psVehicle->uiAhead = psLane->uiLast;
	uiBehind = CITY_NONE;
	while ((psVehicle->uiAhead != CITY_NONE) && (masVehicles.Get(psVehicle->uiAhead)->iAlong < iAlong))
	{
		uiBehind = psVehicle->uiAhead;
		psVehicle->uiAhead = masVehicles.Get(uiBehind)->uiAhead;
	}
	psVehicle->uiBehind = uiBehind;
	psVehicle->uiLane = uiLane;
	psVehicle->iAlong = iAlong;
	psVehicle->bCrossing = false;
	psVehicle->bLetIn = false;
	psVehicle->iWaited = 0;
	psVehicle->uiLeaving = CITY_NONE;
	if (psVehicle->uiAhead != CITY_NONE)
	{
		masVehicles.Get(psVehicle->uiAhead)->uiBehind = uiVehicle;
	}
	else
	{
		psLane->uiFirst = uiVehicle;
	}
	if (uiBehind != CITY_NONE)
	{
		masVehicles.Get(uiBehind)->uiAhead = uiVehicle;
		GiveLeaveBack(masVehicles.Get(uiBehind));
	}
	else
	{
		psLane->uiLast = uiVehicle;
	}
	PickNext(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone's in the road who hasn't asked, until ClearPeople.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddInRoad(SInt32Vec2 sPlace)
{
	masInRoad.Add(&sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a vehicle's middle will be when it has gone so much further, and the way it points there.  One that hasn't leave to cross
// goes no further than the end of its lane.  iWay is what GetWayAhead says.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityTraffic::GetPlaceAhead(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2* psHeading)
{
	STrafficLane*	psLane;
	SCityTrip*		psTrip;
	SInt32Vec2		sPlace;

	if (psVehicle->bOffRoad)
	{
		psTrip = masTrips.Get(psVehicle->uiTrip);
		mcDriveWays.GetSpot(&psTrip->sWay, psTrip->iGone + iFar, &sPlace, psHeading);
		return sPlace;
	}
	psLane = masLanes.Get(psVehicle->uiLane);
	iFar += psVehicle->iAlong;
	if (!psVehicle->bCrossing)
	{
		if ((iFar <= psLane->iLength) || !psVehicle->bLetIn)
		{
			iFar = (psLane->uiTo != CITY_NONE) ? Lesser(iFar, psLane->iLength) : iFar;
			*psHeading = GetSideStep((ECitySide)psLane->uiSide);
			return GetLanePlace(psVehicle->uiLane, iFar);
		}
		iFar -= psLane->iLength;
	}
	if (iFar <= iWay)
	{
		return GetWayPlace(psVehicle->uiLane, psVehicle->uiNext, iFar, iWay, psHeading);
	}
	*psHeading = GetSideStep((ECitySide)masLanes.Get(psVehicle->uiNext)->uiSide);
	return GetLanePlace(psVehicle->uiNext, iFar - iWay);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes along a line and stops for people, or else it goes where it likes.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsBus(SCityVehicle* psVehicle) { return psVehicle->uiLine != CITY_NONE; }
bool CCityTraffic::IsUrgent(const SCityVehicle* psVehicle) { return (psVehicle->uiTrip != CITY_NONE) && (psVehicle->bFlees || (HasBeacons(psVehicle->uiKind) && (psVehicle->uiColour != BEACON_OUT))) && !IsStanding(psVehicle); }
int32 CCityTraffic::GetQuicken(const SCityVehicle* psVehicle) { return IsUrgent(psVehicle) ? TRAFFIC_URGENT_QUICKEN : ((psVehicle->uiKind == VK_Scooter) ? TRAFFIC_SCOOTER_QUICKEN : TRAFFIC_QUICKEN); }
int32 CCityTraffic::GetTurnSpeed(const SCityVehicle* psVehicle) { return IsUrgent(psVehicle) ? TRAFFIC_URGENT_TURN : TRAFFIC_TURN_SPEED; }
uint8 CCityTraffic::GetRoadBit(STrafficJunction* psJunction, STrafficLane* psLane) { return (uint8)((IsAlongX(psLane->uiSide) == psJunction->bMainAlongX) ? 1 : 2); }


//////////////////////////////////////////////////////////////////////////
//
// How long its way across the junction it's in or let into is, or 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetWayAhead(SCityVehicle* psVehicle) { return (psVehicle->bLetIn || psVehicle->bCrossing) ? psVehicle->iWay : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it'll be over somebody, or nearer to them than iBeside, when it has gone so much further.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsCovering(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2 sPlace, int32 iBeside)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHeading;
	int32		iLong;
	int32		iForward;
	int32		iAside;

	sMiddle = GetPlaceAhead(psVehicle, iFar, iWay, &sHeading);
	sPlace.Init(sPlace.x - sMiddle.x, sPlace.y - sMiddle.y);
	if ((abs(sPlace.x) > COVERING_FAR) || (abs(sPlace.y) > COVERING_FAR))
	{
		return false;
	}
	iLong = Greater(GetSquareRoot(sHeading.x * sHeading.x + sHeading.y * sHeading.y), 1);
	iForward = (sPlace.x * sHeading.x + sPlace.y * sHeading.y) / iLong;
	iAside = (sPlace.x * sHeading.y - sPlace.y * sHeading.x) / iLong;
	iAside -= (psVehicle->bMakesWay || (psVehicle->uiWeaves != PW_None)) ? psVehicle->iAside : 0;
	return (abs(iForward) < gasVehicleKinds[psVehicle->uiKind].iLength / 2 + iBeside) && (abs(iAside) < gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS / 2 + iBeside);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who sets off in iAfter ticks from one place to another would be hit by a vehicle, however fast or slowly it goes on
// until they're in front of it.  From then on it stops as soon as it can.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::WouldHit(SCityVehicle* psVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter)
{
	SInt32Vec2	sPlace;
	int32		iWay;
	int32		iFar;
	int32		iGone;
	int32		iTicks;
	int32		iTick;
	int32		iTop;
	int32		iTurns;
	int32		iFastest;
	int32		iMost;
	int32		iLeast;
	int32		iStops;
	int32		iAt;
	int32		i;

	iWay = GetWayAhead(psVehicle);
	iTop = psVehicle->bOffRoad ? TRAFFIC_TURN_SPEED : GetLaneSpeed(masLanes.Get(psVehicle->uiLane));
	iTop = ((iWay > 0) ? Greater(iTop, GetLaneSpeed(masLanes.Get(psVehicle->uiNext))) : iTop) * psVehicle->iPace / 100;

	//How far it goes until it's at a corner, which it goes round slowly.
	iTurns = -1;
	if ((iWay > 0) && (masLanes.Get(psVehicle->uiNext)->uiSide != masLanes.Get(psVehicle->uiLane)->uiSide))
	{
		iTurns = psVehicle->bCrossing ? 0 : Greater(masLanes.Get(psVehicle->uiLane)->iLength - psVehicle->iAlong, 0);
	}
	iFar = Greater(GetLongerWay(sTo, sFrom), 1);
	iTicks = iFar / Greater(iPace, 1) + PEOPLE_LOOK_TICKS;
	iStops = INT32_MAX;
	iMost = 0;
	iFastest = psVehicle->iSpeed;
	iTick = 0;
	for (i = 0; i <= iTicks; i += PEOPLE_LOOK_TICKS)
	{
		iGone = Lesser(i * iPace, iFar);
		sPlace.Init(sFrom.x + (sTo.x - sFrom.x) * iGone / iFar, sFrom.y + (sTo.y - sFrom.y) * iGone / iFar);
		for (; iTick < i + iAfter; iTick++)
		{
			iFastest = Lesser(iFastest + GetQuicken(psVehicle), iTop);
			iFastest = (iTurns >= 0) ? Lesser(iFastest, GetSpeedFor(GetTurnSpeed(psVehicle), iTurns - iMost)) : iFastest;
			iMost += iFastest;
		}
		iLeast = Lesser(psVehicle->iSpeed, TRAFFIC_TURN_SPEED) * iTick / 2;
		iLeast = psVehicle->bSlows ? Lesser(iLeast, GetBrakingFar(psVehicle->iSpeed)) : iLeast;		//It may be about to stand there.
		for (iAt = iLeast; iAt < Greater(iMost, iLeast) + PEOPLE_LOOK_FAR / 2; iAt += PEOPLE_LOOK_STEP)
		{
			if (IsCovering(psVehicle, iAt, iWay, sPlace, PEOPLE_CLEAR))
			{
				iStops = (iStops == INT32_MAX) ? iMost + GetBrakingFar(iFastest) : iStops;
				if (iAt < Lesser(iMost, iStops) + PEOPLE_LOOK_STEP)
				{
					return true;
				}
				break;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that stands in the road is in the way of somebody who goes straight from one place to another.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsStandingBetween(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SCityVehicle*	psVehicle;
	SInt32Vec2		sPlace;
	size			ui;
	int32			iFar;
	int32			iAt;

	iFar = Greater(GetLongerWay(sTo, sFrom), 1);
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (!IsAbout(psVehicle) || (psVehicle->iSpeed != 0) || IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sFrom.x) > iFar + COVERING_FAR) || (abs(psVehicle->sPlace.y - sFrom.y) > iFar + COVERING_FAR))
		{
			continue;
		}
		for (iAt = 0; iAt <= iFar; iAt += PEOPLE_CLEAR)
		{
			sPlace.Init(sFrom.x + (sTo.x - sFrom.x) * iAt / iFar, sFrom.y + (sTo.y - sFrom.y) * iAt / iFar);
			if (IsCovering(psVehicle, 0, GetWayAhead(psVehicle), sPlace, 0))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who sets off in iAfter ticks from one place to another isn't hit by anything that's on its way across a junction
// already, or if bAnywhere by anything at all.  With bStandingWait those that stand let them by, as they do whoever's before them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsClear(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter, bool bAnywhere, bool bStandingWait)
{
	SCityVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (!IsAbout(psVehicle) || IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sFrom.x) > PEOPLE_LOOK_FAR) || (abs(psVehicle->sPlace.y - sFrom.y) > PEOPLE_LOOK_FAR) ||
			(!bAnywhere && !psVehicle->bOffRoad && !psVehicle->bLetIn && !psVehicle->bCrossing && (psVehicle->uiLeaving == CITY_NONE)))
		{
			continue;
		}
		if (bStandingWait && (psVehicle->iSpeed == 0) && !psVehicle->bOffRoad)
		{
			continue;
		}
		if (WouldHit(psVehicle, sFrom, sTo, iPace, iAfter))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a vehicle still goes along a lane until its front's by a place beside it, with iBefore until it's at the lane's start.
// Less than 0 if it doesn't come by there, or has.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetFarAhead(SCityVehicle* psVehicle, uint16 uiLane, int32 iBefore, SInt32Vec2 sPlace)
{
	STrafficLane*		psLane;
	const SVehicleKind*	psKind;
	SInt32Vec2			sStep;
	int32				iAlong;
	int32				iAside;
	int32				iFar;

	psLane = masLanes.Get(uiLane);
	psKind = &gasVehicleKinds[psVehicle->uiKind];
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	iAlong = (sPlace.x - psLane->sStart.x) * sStep.x + (sPlace.y - psLane->sStart.y) * sStep.y;
	iAside = (sPlace.x - psLane->sStart.x) * sStep.y - (sPlace.y - psLane->sStart.y) * sStep.x;
	iFar = iBefore + iAlong;
	if ((iAlong < 0) || (iAlong > psLane->iLength) || (abs(iAside) >= psKind->iWide * WALK_UNITS / 2 + PEOPLE_NEAR_LANE) || (iFar < -psKind->iLength / 2))
	{
		return -1;
	}
	return Greater(iFar - psKind->iLength / 2, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Until the next vehicle's by somebody who's at the edge of the road, if it doesn't have to stop.  iMost if none is for as long as
// that.  puiKind is what it is.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetTicksUntilBy(SInt32Vec2 sPlace, int32 iMost, uint8* puiKind)
{
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	size			ui;
	int32			iFar;
	int32			iTicks;
	int32			iSoonest;

	iSoonest = iMost;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if ((psVehicle->uiLane == CITY_NONE) || psVehicle->bOffRoad || IsStanding(psVehicle) || IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sPlace.x) + abs(psVehicle->sPlace.y - sPlace.y) > iMost * TRAFFIC_MAIN_SPEED * 5 / 4 + 4 * TRAFFIC_CELL))
		{
			continue;
		}
		psLane = masLanes.Get(psVehicle->uiLane);
		iFar = psVehicle->bCrossing ? -1 : GetFarAhead(psVehicle, psVehicle->uiLane, -psVehicle->iAlong, sPlace);
		if ((iFar < 0) && (psVehicle->uiNext != CITY_NONE) && (psLane->uiTo != CITY_NONE))
		{
			//Into the lane by a junction, which it may not have to stop at.
			iFar = psVehicle->iWay - psVehicle->iAlong + (psVehicle->bCrossing ? 0 : psLane->iLength);
			iFar = GetFarAhead(psVehicle, psVehicle->uiNext, iFar, sPlace);
		}
		if (iFar >= 0)
		{
			iTicks = iFar / Greater(Greater(psVehicle->iSpeed, GetLaneSpeed(psLane) * 2 / 3), 1);		//It may only have been held up.
			if (iTicks < iSoonest)
			{
				iSoonest = iTicks;
				*puiKind = psVehicle->uiKind;
			}
		}
	}
	return iSoonest;
}


//////////////////////////////////////////////////////////////////////////
//
// Off its lane.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::RemoveVehicle(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = masLanes.Get(psVehicle->uiLane);
	if (psVehicle->uiAhead != CITY_NONE)
	{
		masVehicles.Get(psVehicle->uiAhead)->uiBehind = psVehicle->uiBehind;
	}
	else
	{
		psLane->uiFirst = psVehicle->uiBehind;
	}
	if (psVehicle->uiBehind != CITY_NONE)
	{
		masVehicles.Get(psVehicle->uiBehind)->uiAhead = psVehicle->uiAhead;
	}
	else
	{
		psLane->uiLast = psVehicle->uiAhead;
	}
	psVehicle->uiAhead = CITY_NONE;
	psVehicle->uiBehind = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for it beside where it is on another lane, for whoever
// comes up behind it there to slow down.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::CanMoveOver(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	SCityVehicle*	psOther;
	uint16			ui;
	int32			iRoom;

	for (ui = masLanes.Get(uiLane)->uiLast; ui != CITY_NONE; ui = psOther->uiAhead)
	{
		psOther = masVehicles.Get(ui);
		if (psOther == psVehicle)
		{
			continue;
		}
		iRoom = GetGap(psVehicle->uiKind, psOther->uiKind, (psOther->iAlong < iAlong) ? iAlong - psOther->iAlong : Lesser(psOther->iAlong, GetTail(psOther)) - iAlong);
		if (psOther->iAlong < iAlong)
		{
			iRoom -= Greater(psOther->iSpeed * psOther->iSpeed - psVehicle->iSpeed * psVehicle->iSpeed, 0) / (2 * TRAFFIC_BRAKE);
		}
		if (iRoom < 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// From a slip road's top onto the motorway, or off the motorway onto the one
// it's to leave by, if it's beside it and has room.  False if it stays where
// it is, as one behind another on a slip road does.  One that misses its slip road takes a later one or none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::MoveOver(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	STrafficLane*	psSlip;
	uint16			uiLane;
	int32			iAlong;
	bool			bUp;

	psLane = masLanes.Get(psVehicle->uiLane);
	bUp = psLane->uiRoad == TR_SlipUp;
	if (bUp)
	{
		uiLane = psLane->uiJoins;
		iAlong = psLane->iJoinsAt + psVehicle->iAlong;
		if ((psVehicle->uiAhead != CITY_NONE) || (psVehicle->uiLeaving != CITY_NONE) || (psVehicle->iAlong < psLane->iLength - (SLIP_TOP - 1) * TRAFFIC_CELL))
		{
			return false;
		}
	}
	else
	{
		uiLane = psVehicle->uiNext;
		if ((psLane->uiRoad != TR_Motorway) || (uiLane == CITY_NONE))
		{
			return false;
		}
		psSlip = masLanes.Get(uiLane);
		iAlong = psVehicle->iAlong - psSlip->iJoinsAt;
		if (iAlong < TRAFFIC_CELL)
		{
			return false;
		}
		if (iAlong > SLIP_OFF_BY * TRAFFIC_CELL)
		{
			psVehicle->uiNext = PickSlip(psVehicle->uiLane, psVehicle->iAlong);
			return false;
		}
	}
	if (!CanMoveOver(psVehicle, uiLane, iAlong))
	{
		return false;
	}
	RemoveVehicle(psVehicle);
	InsertVehicle(psVehicle, uiLane, iAlong);
	psVehicle->iAside = bUp ? LANE_WIDE : -LANE_WIDE;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The slip road that one on the motorway leaves by, of those still ahead of
// it: most often the first.  CITY_NONE if it stays on.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::PickSlip(uint16 uiLane, int32 iAlong)
{
	STrafficLane*	psLane;
	size			ui;
	uint16			uiPicked;
	int32			iNearest;
	int32			iPassed;

	iPassed = iAlong;
	do
	{
		uiPicked = CITY_NONE;
		iNearest = 0;
		for (ui = 0; ui < masLanes.NumElements(); ui++)
		{
			psLane = masLanes.Get(ui);
			if ((psLane->uiRoad == TR_SlipDown) && (psLane->uiJoins == uiLane) && (psLane->iJoinsAt > iPassed) && ((uiPicked == CITY_NONE) || (psLane->iJoinsAt < iNearest)))
			{
				uiPicked = (uint16)ui;
				iNearest = psLane->iJoinsAt;
			}
		}
		iPassed = iNearest;
	}
	while ((uiPicked != CITY_NONE) && (mcRandom.Next(0, 99) >= SLIP_PICKED));
	return uiPicked;
}


//////////////////////////////////////////////////////////////////////////
//
// How often what comes into the city comes by a lane.  0 if it isn't from outside, or only the motorway's to be used.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetWayInWeight(STrafficLane* psLane)
{
	if ((psLane->uiFrom != CITY_NONE) || (psLane->uiRoad == TR_SlipDown) || (!mbEverywhere && (psLane->uiRoad != TR_Motorway)))
	{
		return 0;
	}
	return (psLane->uiRoad == TR_Motorway) ? WAY_IN_MOTORWAY : ((psLane->uiKind == CG_Arterial) ? WAY_IN_MAIN : WAY_IN_STREET);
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
	size			ui;

	iTotal = 0;
	for (ui = 0; ui < masLanes.NumElements(); ui++)
	{
		iTotal += GetWayInWeight(masLanes.Get(ui));
	}
	if (iTotal == 0)
	{
		return;
	}

	iPicked = mcRandom.Next(0, iTotal - 1);
	for (ui = 0; iPicked >= GetWayInWeight(masLanes.Get(ui)); ui++)
	{
		iPicked -= GetWayInWeight(masLanes.Get(ui));
	}
	if (HasRoom((uint16)ui, gasVehicleKinds[psVehicle->uiKind].iLength))
	{
		psLane = masLanes.Get(ui);
		AddVehicle(psVehicle, (uint16)ui, -gasVehicleKinds[psVehicle->uiKind].iLength / 2);
		psVehicle->iSpeed = (psLane->uiRoad == TR_Motorway) ? GetLaneSpeed(psLane) * 3 / 4 : TRAFFIC_STREET_SPEED / 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bus that left the city by the end of its line, along it the other way.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ComeBack(SCityVehicle* psBus)
{
	uint16	uiLane;

	if (psBus->uiService == SV_In)
	{
		return;
	}
	if (psBus->iStands > 0)
	{
		psBus->iStands--;
		return;
	}
	uiLane = mcRounds.GetLane(psBus->uiLine, 0);
	if (HasRoom(uiLane, gasVehicleKinds[VK_Bus].iLength))
	{
		psBus->uiCall = 0;
		AddVehicle(psBus, uiLane, -gasVehicleKinds[VK_Bus].iLength / 2);
		psBus->iSpeed = TRAFFIC_STREET_SPEED / 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lane it takes after this one.  The kerb's lane turns left and the
// other right, and either goes straight on; where a lane has no such way
// it takes any but back.  Larger roads are likelier.  Buses keep to their
// lines, and whoever's on a trip to its lanes.  What's only passing by on
// the motorway stays on it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::PickNext(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityTrip*			psTrip;
	uint16				uiNext;
	int32				aiWeights[CS_Max];
	int32				iPass;
	int32				iTurn;		//1 is right, 3 left.
	int32				iSide;
	int32				iTotal;
	bool				bMain;

	psLane = masLanes.Get(psVehicle->uiLane);
	psVehicle->uiNext = CITY_NONE;
	if (IsBus(psVehicle))
	{
		psVehicle->uiNext = mcRounds.GetLaneAfter(psVehicle->uiLine, psVehicle->uiLane);
		return;
	}
	if (psVehicle->uiTrip != CITY_NONE)
	{
		psTrip = masTrips.Get(psVehicle->uiTrip);
		psTrip->uiAt += (psTrip->auiLanes[psTrip->uiAt + 1] == psVehicle->uiLane) ? 1 : 0;
		psVehicle->uiNext = psTrip->auiLanes[psTrip->uiAt + 1];
		return;
	}
	if (psLane->uiTo == CITY_NONE)
	{
		psVehicle->uiNext = ((psLane->uiRoad == TR_Motorway) && mbEverywhere) ? PickSlip(psVehicle->uiLane, psVehicle->iAlong) : CITY_NONE;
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
			aiWeights[iSide] = (masLanes.Get(uiNext)->uiRoad == TR_SlipUp) ? WAY_ON_SLIP : ((masLanes.Get(uiNext)->uiKind == CG_Arterial) ? WAY_ON_MAIN : (bMain ? WAY_ON_OFF_MAIN : WAY_ON_STREET));
			aiWeights[iSide] *= (iTurn == 0) ? WAY_ON_STRAIGHT : 1;
			iTotal += aiWeights[iSide];
		}
	}
	if (iTotal == 0)
	{
		return;		//A road with no way on but back: none is laid out so.
	}

	iSide = (int32)PickWeighted(aiWeights, CS_Max, mcRandom.Next(0, iTotal - 1));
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
// lane straight on and comes into the second the same.  To the left it only
// starts once it's near enough to the corner not to go over the pavement there, however wide that is.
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
bool CCityTraffic::IsInTheWay(uint16 uiFrom, uint16 uiTo, uint16 uiOtherFrom, uint16 uiOtherTo)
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
				iRoom -= gasVehicleKinds[psVehicle->uiKind].iLength + TRAFFIC_GAP + TRAFFIC_GAP_MORE;
			}
		}
	}
	return iRoom >= iLength + TRAFFIC_GAP + TRAFFIC_GAP_MORE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one with its lights on is about to come into a junction by its other road, so that nobody goes in from this one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsHeldUp(STrafficJunction* psJunction, STrafficLane* psLane) { return (psJunction->uiUrgentNear != 0) && ((psJunction->uiUrgentNear & GetRoadBit(psJunction, psLane)) == 0); }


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
	bool				bUrgent;

	psLane = masLanes.Get(psVehicle->uiLane);
	psJunction = masJunctions.Get(psLane->uiTo);
	bUrgent = IsUrgent(psVehicle);
	if ((psVehicle->uiNext == CITY_NONE) || (psJunction->iVehicles == TRAFFIC_CROSSING_VEHICLES) || (IsBus(psVehicle) && IsTurning(psVehicle) && IsByWeaving(psVehicle, -TRAFFIC_CELL)))
	{
		return false;
	}
	if (!bUrgent && ((GetLight(psJunction, (ECitySide)psLane->uiSide) != TL_Green) || IsHeldUp(psJunction, psLane)))
	{
		return false;
	}
	if ((psJunction->aaiPeople[GetSideIn(psVehicle)][0] > 0) || (psJunction->aaiPeople[GetSideOut(psVehicle)][1] > 0))
	{
		return false;
	}
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		//One that's leaving is only in the way of who goes the same way.  The turn onto or off a slip road is so tight that
		//nobody follows one that's making it.
		psOther = masVehicles.Get(psJunction->auiVehicles[i]);
		if (psOther->uiLeaving == psLane->uiTo)
		{
			continue;
		}
		if (IsInTheWay(psVehicle->uiLane, psVehicle->uiNext, psOther->uiLane, psOther->uiNext) ||
			((psOther->uiLane == psVehicle->uiLane) && ((psLane->uiRoad != TR_Street) || (masLanes.Get(psOther->uiNext)->uiRoad != TR_Street))))
		{
			return false;
		}
		if ((psOther->uiLane == psVehicle->uiLane) && (IsTurning(psOther) || IsTurning(psVehicle)) && (psOther->iAlong < gasVehicleKinds[psOther->uiKind].iLength / 2 + TRAFFIC_GAP + TRAFFIC_TURNING))
		{
			return false;		//It'd have to slow down for it at the line, and the lights might've changed by then.
		}
	}
	return HasRoom(psVehicle->uiNext, gasVehicleKinds[psVehicle->uiKind].iLength + GetRoomKept(psVehicle)) && (bUrgent || !IsTurnOfAnother(psVehicle));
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
		if ((uiLane == CITY_NONE) || (uiLane == psVehicle->uiLane) || (masLanes.Get(uiLane)->uiFirst == CITY_NONE) || IsHeldUp(psJunction, masLanes.Get(uiLane)))
		{
			continue;
		}
		psOther = masVehicles.Get(masLanes.Get(uiLane)->uiFirst);
		if ((psOther->iWaited > ((IsBus(psOther)) ? VEHICLES_GIVE_BUS_WAY : VEHICLES_GIVE_WAY)) && (psOther->iWaited > psVehicle->iWaited) && !psOther->bLetIn &&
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
// How much of the lane that it's to go on to is left for one that has stood through a green light because that was full.  The other
// road's green would fill it again each time, and it'd never go.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoomKept(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	SCityVehicle*		psOther;
	uint16				uiLane;
	int32				i;
	int32				iKept;

	iKept = 0;
	psJunction = masJunctions.Get(masLanes.Get(psVehicle->uiLane)->uiTo);
	for (i = 0; i < CS_Max * TRAFFIC_LANES; i++)
	{
		uiLane = psJunction->aauiIn[i / TRAFFIC_LANES][i % TRAFFIC_LANES];
		if ((uiLane == CITY_NONE) || (uiLane == psVehicle->uiLane) || (masLanes.Get(uiLane)->uiFirst == CITY_NONE))
		{
			continue;
		}
		psOther = masVehicles.Get(masLanes.Get(uiLane)->uiFirst);
		if ((psOther->uiNext == psVehicle->uiNext) && !psOther->bLetIn && (psOther->iWaited > VEHICLES_GIVE_WAY / 2) && (psOther->iWaited > psVehicle->iWaited))
		{
			iKept = Greater(iKept, gasVehicleKinds[psOther->uiKind].iLength + TRAFFIC_GAP + TRAFFIC_GAP_MORE);
		}
	}
	return iKept;
}


//////////////////////////////////////////////////////////////////////////
//
// The sides of the junction ahead whose crossings it goes over: where it comes in and where it's to go out.
//
//////////////////////////////////////////////////////////////////////////
ECitySide CCityTraffic::GetSideIn(SCityVehicle* psVehicle) { return GetOppositeSide(masLanes.Get(psVehicle->uiLane)->uiSide); }
ECitySide CCityTraffic::GetSideOut(SCityVehicle* psVehicle) { return (ECitySide)masLanes.Get(psVehicle->uiNext)->uiSide; }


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
	psJunction->aiWaited[GetSideIn(psVehicle)] = 0;
	psJunction->aiWaited[GetSideOut(psVehicle)] = 0;
	psVehicle->bLetIn = true;
	psVehicle->iWay = GetWayLength(psVehicle->uiLane, psVehicle->uiNext);
	psVehicle->iWaited = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Its back is out of the junction.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Leave(SCityVehicle* psVehicle)
{
	TakeOut(psVehicle->uiLeaving, psVehicle);
	psVehicle->uiLeaving = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Something's come out in front of it before it got to the junction.  If it kept its leave the junction would wait for it, it'd wait
// for the one in front, and that for the junction, for ever.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::GiveLeaveBack(SCityVehicle* psVehicle)
{
	if (psVehicle->bLetIn && !psVehicle->bCrossing)
	{
		TakeOut(masLanes.Get(psVehicle->uiLane)->uiTo, psVehicle);
		psVehicle->bLetIn = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of those that a junction has let in.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::TakeOut(uint16 uiJunction, SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	uint16				uiVehicle;
	int32				i;

	psJunction = masJunctions.Get(uiJunction);
	uiVehicle = GetIndex(psVehicle);
	for (i = 0; psJunction->auiVehicles[i] != uiVehicle; i++)
	{
	}
	psJunction->iVehicles--;
	for (; i < psJunction->iVehicles; i++)
	{
		psJunction->auiVehicles[i] = psJunction->auiVehicles[i + 1];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes on by a road to one side at the junction ahead of it, or that it's in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsTurning(SCityVehicle* psVehicle) { return (psVehicle->uiNext != CITY_NONE) && (masLanes.Get(psVehicle->uiNext)->uiSide != masLanes.Get(psVehicle->uiLane)->uiSide); }


//////////////////////////////////////////////////////////////////////////
//
// How far it can go before its front is at the back of the one ahead of
// it, in its lane or across the junction, or at a crossing it hasn't leave
// to go over.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoomAhead(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	STrafficLane*		psNext;
	SCityVehicle*		psOther;
	int32				iHalf;
	int32				iRoom;
	int32				iToEnd;
	uint16				uiOther;
	int32				iGap;
	int32				i;

	psLane = masLanes.Get(psVehicle->uiLane);
	iHalf = gasVehicleKinds[psVehicle->uiKind].iLength / 2;
	uiOther = GetNextAhead(psVehicle);
	if (!psVehicle->bCrossing && (uiOther != CITY_NONE))
	{
		psOther = masVehicles.Get(uiOther);
		iRoom = GetGap(psVehicle->uiKind, psOther->uiKind, GetTail(psOther) - psVehicle->iAlong);
		if (psOther->uiAhead != CITY_NONE)
		{
			//Something long that has only just gone by a scooter still has its back behind that one's.
			psOther = masVehicles.Get(psOther->uiAhead);
			iGap = GetGap(psVehicle->uiKind, psOther->uiKind, GetTail(psOther) - psVehicle->iAlong);
			iRoom = (IsUrgent(psOther) || (psOther->iAside < 0)) ? Lesser(iRoom, iGap) : iRoom;
		}
		return iRoom - GetGapMore(GetIndex(psVehicle));
	}
	if (psLane->uiTo == CITY_NONE)
	{
		if (psLane->uiRoad != TR_SlipUp)
		{
			return INT32_MAX;
		}

		//To the end of the slip road, or to one that's still moving over from it.
		iRoom = psLane->iLength - psVehicle->iAlong - iHalf;
		for (uiOther = masLanes.Get(psLane->uiJoins)->uiLast; uiOther != CITY_NONE; uiOther = psOther->uiAhead)
		{
			psOther = masVehicles.Get(uiOther);
			if ((psOther->iAside > 0) && (psOther->iAlong - psLane->iJoinsAt > psVehicle->iAlong))
			{
				iGap = GetGap(psVehicle->uiKind, psOther->uiKind, psOther->iAlong - psLane->iJoinsAt - psVehicle->iAlong);
				iRoom = Lesser(iRoom, iGap);
			}
		}
		return iRoom;
	}

	//Whoever went before it from this lane, and then the line it stops at, or the last on the lane it's going to.
	iToEnd = psVehicle->bCrossing ? -psVehicle->iAlong : psLane->iLength - psVehicle->iAlong;
	iRoom = INT32_MAX;
	psJunction = masJunctions.Get(psLane->uiTo);
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		psOther = masVehicles.Get(psJunction->auiVehicles[i]);
		if ((psOther != psVehicle) && psOther->bCrossing && (psOther->uiLane == psVehicle->uiLane) && (iToEnd + psOther->iAlong > 0))
		{
			iGap = GetGap(psVehicle->uiKind, psOther->uiKind, iToEnd + psOther->iAlong) - ((IsTurning(psOther) || IsTurning(psVehicle)) ? TRAFFIC_TURNING : 0);
			iRoom = Lesser(iRoom, iGap);
		}
	}
	if (!psVehicle->bLetIn && !psVehicle->bCrossing)
	{
		return Lesser(iRoom, iToEnd - iHalf - (psJunction->bSlip ? TRAFFIC_SLIP_GAP : TRAFFIC_STOP_GAP) - ((psVehicle->uiWeaves == PW_Back) ? WEAVE_STOP_SHORT : 0));
	}
	psNext = masLanes.Get(psVehicle->uiNext);
	if (psNext->uiLast != CITY_NONE)
	{
		psOther = masVehicles.Get(psNext->uiLast);
		iGap = GetGap(psVehicle->uiKind, psOther->uiKind, iToEnd + psVehicle->iWay + psOther->iAlong);
		iGap -= ((psOther->uiLeaving == psLane->uiTo) && IsTurning(psVehicle)) ? TRAFFIC_TURNING : 0;
		iRoom = Lesser(iRoom, iGap);
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it can go and stay behind whoever's let into its lane from the side, if it isn't by them yet and can stop.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoomToLetIn(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	int32			iRoom;

	psLane = masLanes.Get(psVehicle->uiLane);
	if ((psLane->iLetIn == INT32_MAX) || psVehicle->bCrossing || psVehicle->bOffRoad || IsUrgent(psVehicle) || (psVehicle->uiWeaves == PW_Back))
	{
		return INT32_MAX;
	}
	iRoom = psLane->iLetIn - psVehicle->iAlong - (gasVehicleKinds[psVehicle->uiKind].iLength + LET_IN_LONG) / 2 - TRAFFIC_GAP;
	return (iRoom >= GetBrakingFar(psVehicle->iSpeed) - psVehicle->iSpeed) ? iRoom : INT32_MAX;		//One that slows down for them already has gone a tick's way since.
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoom(SCityVehicle* psVehicle) { return Lesser(GetRoomAhead(psVehicle), GetRoomToLetIn(psVehicle)); }


//////////////////////////////////////////////////////////////////////////
//
// How far it can go before it's in front of the first person in the road ahead of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoomToPeople(SCityVehicle* psVehicle)
{
	SInt32Vec2*	psPlace;
	size		ui;
	int32		iRoom;
	int32		iFar;
	int32		iLook;
	int32		iWay;

	if (IsOnMotorway(psVehicle))
	{
		return INT32_MAX;
	}
	iWay = GetWayAhead(psVehicle);
	iRoom = INT32_MAX;
	iLook = GetBrakingFar(psVehicle->iSpeed) + 2 * TRAFFIC_CELL;
	for (ui = 0; ui < masInRoad.NumElements(); ui++)
	{
		psPlace = masInRoad.Get(ui);
		if ((abs(psVehicle->sPlace.x - psPlace->x) > PEOPLE_LOOK_FAR) || (abs(psVehicle->sPlace.y - psPlace->y) > PEOPLE_LOOK_FAR))
		{
			continue;
		}
		for (iFar = 0; iFar < Lesser(iRoom, iLook); iFar += PEOPLE_CLEAR)
		{
			if (IsCovering(psVehicle, iFar, iWay, *psPlace, PEOPLE_BESIDE))
			{
				iRoom = Greater(iFar - PEOPLE_CLEAR, 0);
				break;
			}
		}
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// How fast most go on it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetLaneSpeed(STrafficLane* psLane)
{
	if (psLane->uiRoad == TR_Motorway)
	{
		return TRAFFIC_MOTORWAY_SPEED;
	}
	return ((psLane->uiKind == CG_Arterial) || (psLane->uiRoad == TR_SlipUp)) ? TRAFFIC_MAIN_SPEED : TRAFFIC_STREET_SPEED;
}


//////////////////////////////////////////////////////////////////////////
//
// The stop that's ahead of it on the lane it's on, NULL if there isn't one or it's going by it.
//
//////////////////////////////////////////////////////////////////////////
SBusCall* CCityTraffic::GetNextCall(SCityVehicle* psVehicle)
{
	SBusCall*	psCall;

	if ((psVehicle->uiLine == CITY_NONE) || psVehicle->bCrossing || (psVehicle->uiCall == mcRounds.NumCalls(psVehicle->uiLine)) || IsPassedBy(psVehicle))
	{
		return NULL;
	}
	psCall = mcRounds.GetCall(psVehicle->uiLine, psVehicle->uiCall);
	return (psCall->uiLane == psVehicle->uiLane) ? psCall : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the call that it comes to next.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsPassedBy(SCityVehicle* psBus) { return (psBus->uiService == SV_Empty) && (psBus->uiCall != psBus->uiCallOnly); }


//////////////////////////////////////////////////////////////////////////
//
// One that's empty doesn't stand at those it has gone by.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::PassCalls(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	while (!psBus->bCrossing && (psBus->uiCall < mcRounds.NumCalls(psBus->uiLine)) && IsPassedBy(psBus))
	{
		psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
		if ((psCall->uiLane != psBus->uiLane) || (psBus->iAlong < psCall->iAlong))
		{
			return;
		}
		psBus->uiCall++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before anybody's in one.  From then on there are only those that are brought out.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::StoreBuses(void)
{
	size	ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		if (IsBus(masVehicles.Get(ui)))
		{
			StoreBus((uint16)ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's in and has the colours of a line, whichever way along it.  CITY_NONE if they're all out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::FindStoredBus(uint16 uiLine)
{
	SCityVehicle*	psBus;
	size			ui;

	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psBus = masVehicles.Get(ui);
		if (IsBus(psBus) && (psBus->uiService == SV_In) && (psBus->uiLine / 2 == uiLine / 2))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Onto one of its line's lanes, empty.  False if there's no room for it there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::BringOut(uint16 uiBus, uint16 uiLine, uint16 uiLane, int32 iAlong)
{
	SCityVehicle*	psBus;

	psBus = masVehicles.Get(uiBus);
	psBus->iSpeed = 0;
	if ((iAlong < BUS_OUT_ENDS * TRAFFIC_CELL) || (iAlong > masLanes.Get(uiLane)->iLength - BUS_OUT_ENDS * TRAFFIC_CELL) || !CanMoveOver(psBus, uiLane, iAlong))
	{
		return false;
	}
	psBus->uiLine = uiLine;
	psBus->uiCall = mcRounds.FindCallAfter(uiLine, uiLane, iAlong);
	psBus->uiService = SV_Empty;
	psBus->uiCallOnly = CITY_NONE;
	AddVehicle(psBus, uiLane, iAlong);
	SetPlace(psBus);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the end of its line, from outside the city, empty.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::BringIn(uint16 uiBus, uint16 uiLine)
{
	SCityVehicle*	psBus;

	psBus = masVehicles.Get(uiBus);
	psBus->uiLine = uiLine;
	psBus->uiCall = 0;
	psBus->iStands = 0;
	psBus->uiService = SV_Empty;
	psBus->uiCallOnly = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's out of the city by the end of its line, or it could go from where it is with nothing left waiting for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::CanStoreBus(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = masVehicles.Get(uiBus);
	return (psBus->uiLane == CITY_NONE) || (!psBus->bCrossing && !psBus->bLetIn && (psBus->uiLeaving == CITY_NONE) && (psBus->iStands == 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::StoreBus(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = masVehicles.Get(uiBus);
	if (psBus->uiLane != CITY_NONE)
	{
		RemoveVehicle(psBus);
		psBus->uiLane = CITY_NONE;
	}
	psBus->iSpeed = 0;
	psBus->iStands = 0;
	psBus->uiService = SV_In;
	psBus->uiCallOnly = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityTraffic::GetLaneCell(uint16 uiLane, int32 iAlong)
{
	SInt32Vec2	sPlace;

	sPlace = GetLanePlace(uiLane, iAlong);
	sPlace.Init(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// From where a line begins to one of its calls.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetFarAlong(uint16 uiLine, uint16 uiCall)
{
	SBusCall*	psCall;
	size		ui;
	int32		iFar;

	psCall = mcRounds.GetCall(uiLine, uiCall);
	iFar = psCall->iAlong;
	for (ui = 0; mcRounds.GetLane(uiLine, ui) != psCall->uiLane; ui++)
	{
		iFar += masLanes.Get(mcRounds.GetLane(uiLine, ui))->iLength;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// One way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetLineLength(uint16 uiLine)
{
	size	ui;
	int32	iFar;

	iFar = 0;
	for (ui = 0; ui < mcRounds.NumLanes(uiLine); ui++)
	{
		iFar += masLanes.Get(mcRounds.GetLane(uiLine, ui))->iLength;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// The bus that stands at one of a line's stops with its doors open, CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::FindBusAt(uint16 uiLine, uint16 uiCall) { return mcRounds.GetCall(uiLine, uiCall)->uiBus; }


//////////////////////////////////////////////////////////////////////////
//
// Someone's still getting on or off.  It doesn't wait for ever.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::HoldBus(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = masVehicles.Get(uiBus);
	if ((psBus->iStands > 0) && (psBus->iStood < BUS_HELD_MOST))
	{
		psBus->iStands = Greater(psBus->iStands, BUS_HELD);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that comes soon after another waits, so that they don't go about in twos.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ArriveAtStop(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
	psCall->uiBus = GetIndex(psBus);
	psBus->iSpeed = 0;
	psBus->iStood = 0;
	psBus->iStands = BUS_STANDS + ((miTick - psCall->iLeft < BUS_JUST_LEFT) ? BUS_STANDS_LONGER : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::StandAtStop(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	psBus->iSpeed = 0;
	psBus->iStood++;
	psBus->iStands--;
	if (psBus->iStands == 0)
	{
		psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
		psCall->uiBus = CITY_NONE;
		psCall->iLeft = miTick;
		psBus->uiCall++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something has waited a tick more for those on a crossing, up to as long as is minded.
//
//////////////////////////////////////////////////////////////////////////
static void AddWaited(STrafficJunction* psJunction, ECitySide eSide) { psJunction->aiWaited[eSide] = Lesser(psJunction->aiWaited[eSide] + 1, 3 * PEOPLE_GIVE_WAY); }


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
	int32				iSpeed;
	int32				iSideways;
	int32				iWayMade;
	bool				bTurns;
	SBusCall*			psCall;

	if (psVehicle->iStands > 0)
	{
		if (mbUrgent)
		{
			MoveAside(psVehicle, FindWayMade(psVehicle));
		}
		StandAtStop(psVehicle);
		return;
	}
	if (IsBus(psVehicle))
	{
		PassCalls(psVehicle);
	}
	psCall = GetNextCall(psVehicle);
	psLane = masLanes.Get(psVehicle->uiLane);
	iWayMade = (mbUrgent && (psVehicle->uiWeaves == PW_None)) ? FindWayMade(psVehicle) : 0;
	iWayMade = ((iWayMade < 0) && IsByWeaving(psVehicle, iWayMade)) ? psVehicle->iAside : iWayMade;
	iMost = GetLaneSpeed(psLane) * psVehicle->iPace / 100;
	bTurns = IsTurning(psVehicle);
	if (!psVehicle->bCrossing && !psVehicle->bLetIn && (psVehicle->uiAhead == CITY_NONE) && (psLane->uiTo != CITY_NONE) && (psCall == NULL) && (iWayMade <= 0))
	{
		iRoom = GetRoom(psVehicle);
		if ((iRoom < GetBrakingFar(psVehicle->iSpeed) + TRAFFIC_ASK_EARLY) && AskToCross(psVehicle))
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
				AddWaited(psJunction, GetSideIn(psVehicle));
				AddWaited(psJunction, GetSideOut(psVehicle));
			}
		}
	}

	if ((psLane->uiRoad == TR_Motorway) && (psVehicle->uiNext != CITY_NONE))
	{
		iMost = Lesser(iMost, GetSpeedFor(TRAFFIC_STREET_SPEED, masLanes.Get(psVehicle->uiNext)->iJoinsAt - psVehicle->iAlong));
	}
	if (bTurns)
	{
		iMost = Lesser(iMost, GetSpeedFor(GetTurnSpeed(psVehicle), psVehicle->bCrossing ? 0 : psLane->iLength - psVehicle->iAlong));
	}
	iRoom = Greater(GetRoom(psVehicle), 0);
	iRoom = (psCall != NULL) ? Lesser(iRoom, Greater(psCall->iAlong - psVehicle->iAlong, 0)) : iRoom;
	iRoom = IsOnLastLane(psVehicle) ? Lesser(iRoom, Greater(GetTripStop(psVehicle, masTrips.Get(psVehicle->uiTrip)) - psVehicle->iAlong, 0)) : iRoom;
	iRoom = ((psVehicle->uiWeaves == PW_Back) && IsOnLastLane(psVehicle)) ? Lesser(iRoom, Greater(GetTripStop(psVehicle, masTrips.Get(psVehicle->uiTrip)) - (IsBesideLine(psVehicle) ? WEAVE_BACK_BY : 2 * WEAVE_BACK_BY) - psVehicle->iAlong, 0)) : iRoom;
	iRoom = ((psVehicle->uiWeaves == PW_Back) && !psVehicle->bCrossing) ? Lesser(iRoom, Greater(GetRoomBeside(psVehicle, psVehicle->iAside), 0)) : iRoom;
	iRoom = masInRoad.IsEmpty() ? iRoom : Lesser(iRoom, GetRoomToPeople(psVehicle));
	iRoom = mauiWeaving.IsEmpty() ? iRoom : Greater(Lesser(iRoom, GetRoomToWeaving(psVehicle, IsGoingToKerb(psVehicle) ? psVehicle->iAside : iWayMade)), 0);
	iMost = Lesser(iMost, GetSpeedFor(0, iRoom));
	iMost = (iWayMade > 0) ? Lesser(iMost, GetSpeedMakingWay(psVehicle, iWayMade)) : iMost;
	iSpeed = Lesser(psVehicle->iSpeed + GetQuicken(psVehicle), iMost);
	iSpeed = Lesser(iSpeed, iRoom);
	psVehicle->bSlows = iSpeed < psVehicle->iSpeed;
	psVehicle->iSpeed = iSpeed;
	psVehicle->iAlong += iSpeed;
	if (psVehicle->uiWeaves == PW_Back)
	{
		GetBackInLine(psVehicle);
		GetBy(psVehicle);
	}
	else if ((iWayMade != 0) || psVehicle->bMakesWay)
	{
		MoveAside(psVehicle, iWayMade);
		GetBy(psVehicle);
	}
	else
	{
		iSideways = (psLane->uiRoad == TR_Street) ? iSpeed * 2 / 3 : iSpeed / 3;		//Out from a kerb there's less room than on the motorway.
		psVehicle->iAside = (psVehicle->iAside > 0) ? Greater(psVehicle->iAside - iSideways, 0) : Lesser(psVehicle->iAside + iSideways, 0);
	}
	if ((psCall != NULL) && (psVehicle->iAlong >= psCall->iAlong))
	{
		ArriveAtStop(psVehicle);
	}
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

	psLane = masLanes.Get(psVehicle->uiLane);
	if (psVehicle->bCrossing)
	{
		if (psVehicle->iAlong >= psVehicle->iWay)
		{
			uiJunction = psLane->uiTo;
			AddVehicle(psVehicle, psVehicle->uiNext, psVehicle->iAlong - psVehicle->iWay);
			psVehicle->uiLeaving = uiJunction;
		}
	}
	else if ((psVehicle->uiLeaving != CITY_NONE) && (psVehicle->iAlong >= gasVehicleKinds[psVehicle->uiKind].iLength / 2))
	{
		Leave(psVehicle);
	}
	else if (MoveOver(psVehicle))
	{
		return;
	}
	else if (psLane->uiTo == CITY_NONE)
	{
		if (psVehicle->iAlong >= psLane->iLength + gasVehicleKinds[psVehicle->uiKind].iLength / 2)
		{
			RemoveVehicle(psVehicle);
			psVehicle->uiLane = CITY_NONE;
			if (IsBus(psVehicle))
			{
				psVehicle->uiLine ^= 1;		//The same line, back again.
				psVehicle->iStands = BUS_AWAY;
			}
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
// Or in the lane beside it that a slip road ends in, which is as high: over
// whoever's on foot.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsOnMotorway(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	if (psVehicle->bOffRoad || psVehicle->bCrossing || (psVehicle->uiLane == CITY_NONE))
	{
		return false;
	}
	psLane = masLanes.Get(psVehicle->uiLane);
	switch (psLane->uiRoad)
	{
	case TR_Motorway:	return true;
	case TR_SlipUp:		return psVehicle->iAlong >= SLIP_LENGTH * TRAFFIC_CELL;
	case TR_SlipDown:	return psVehicle->iAlong <= SLIP_MERGE * TRAFFIC_CELL;
	default:			return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of what's driven on there, in WALK_UNITS: a slip road's over the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetRoadHeight(SInt32Vec2 sPlace)
{
	SLayoutLot*	psLot;

	psLot = mpcCity->mcLayout.GetLotAt(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
	if ((psLot != NULL) && (psLot->eUse == LU_Slip))
	{
		return (GROUND_LOWEST + 1) * WALK_UNITS + GetSlipClimb(psLot, sPlace.x, sPlace.y, TRAFFIC_CELL) / PATTERN_SIZE;
	}
	return mpcPaths->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::SetPlace(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityTrip*		psTrip;
	uint16			uiLane;
	SInt32Vec2		sPlace;
	SInt32Vec2		sHeading;
	SInt32Vec2		sStep;
	int32			x;
	int32			y;

	if (psVehicle->bOffRoad)
	{
		sPlace = GetPlaceAhead(psVehicle, 0, 0, &sHeading);
		psVehicle->uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
		psVehicle->sPlace.Init(sPlace.x, sPlace.y, mpcPaths->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS));
		psTrip = masTrips.Get(psVehicle->uiTrip);
		uiLane = mcDriveWays.GetEnd((psTrip->uiState == TS_ComingOut) ? psTrip->uiFrom : psTrip->uiTo)->uiLane;
		if ((uiLane != CITY_NONE) && IsStraight(psVehicle, uiLane))
		{
			psVehicle->uiHeading = (uint8)(masLanes.Get(uiLane)->uiSide * VEHICLE_HEADINGS_A_SIDE);
		}
		return;
	}
	psLane = masLanes.Get(psVehicle->uiLane);
	if (psVehicle->bCrossing)
	{
		sPlace = GetWayPlace(psVehicle->uiLane, psVehicle->uiNext, psVehicle->iAlong, psVehicle->iWay, &sHeading);
	}
	else
	{
		sPlace = GetLanePlace(psVehicle->uiLane, psVehicle->iAlong);
		sHeading = GetSideStep((ECitySide)psLane->uiSide);
	}
	psVehicle->uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
	x = Greater(0, Lesser(sPlace.x, mpcCity->mcLayout.GetWidth() * TRAFFIC_CELL - 1));
	y = Greater(0, Lesser(sPlace.y, mpcCity->mcLayout.GetDepth() * TRAFFIC_CELL - 1));
	psVehicle->sPlace.Init(sPlace.x, sPlace.y, IsOnMotorway(psVehicle) ? (GetLineHeight(LK_Motorway) + 1) * WALK_UNITS : GetRoadHeight(SInt32Vec2(x, y)));
	if (psVehicle->iAside != 0)
	{
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		psVehicle->sPlace.x += sStep.y * psVehicle->iAside;
		psVehicle->sPlace.y -= sStep.x * psVehicle->iAside;
		if ((psVehicle->uiTrip != CITY_NONE) && (psLane->uiRoad == TR_Street) && !psVehicle->bMakesWay && !IsStraight(psVehicle, psVehicle->uiLane))
		{
			//Its nose is towards the road when it comes out from a kerb, and towards that when it comes to it.
			psVehicle->uiHeading = (uint8)((psVehicle->uiHeading + (IsOnLastLane(psVehicle) ? VEHICLE_HEADINGS - 1 : 1)) % VEHICLE_HEADINGS);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that leaves a lane, or comes into it, points along it still.  A heading further round has a corner of it out over the
// middle of the road, where something may be coming the other way, until it's far enough aside.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsStraight(SCityVehicle* psVehicle, uint16 uiLane)
{
	const SVehicleKind*	psKind;
	STrafficLane*		psLane;
	SInt32Vec2			sStep;
	int32				iAside;
	int32				iRound;

	psLane = masLanes.Get(uiLane);
	psKind = &gasVehicleKinds[psVehicle->uiKind];
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	iAside = (psVehicle->sPlace.x - psLane->sStart.x) * sStep.y - (psVehicle->sPlace.y - psLane->sStart.y) * sStep.x;
	iRound = (psVehicle->uiHeading + VEHICLE_HEADINGS - psLane->uiSide * VEHICLE_HEADINGS_A_SIDE) % VEHICLE_HEADINGS;
	return ((iRound <= 2) || (iRound >= VEHICLE_HEADINGS - 2)) && (iAside < psKind->iLength / 4 - psKind->iWide * WALK_UNITS / 15);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's on one of its crossings.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWalkedOver(STrafficJunction* psJunction)
{
	int32	iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psJunction->aaiPeople[iSide][0] > 0) || (psJunction->aaiPeople[iSide][1] > 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The time when all vehicles stand for whoever's on foot is left out if nobody has asked for it, and is over once everybody has crossed.
// It's left out a tick before it would begin, so that nobody steps out on its first.
//
//////////////////////////////////////////////////////////////////////////
static void PassWalk(STrafficJunction* psJunction, ELightPhase ePhase, int32 iLeft)
{
	if ((ePhase == LP_OtherClear) && (iLeft == 1) && !psJunction->bAsked)
	{
		psJunction->iLightsAt = (psJunction->iLightsAt + LIGHTS_WALK + LIGHTS_WALK_CLEAR) % LIGHTS_ROUND;
	}
	else if (ePhase == LP_WalkClear)
	{
		psJunction->bAsked = false;
		if (!IsWalkedOver(psJunction))
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + iLeft - 1) % LIGHTS_ROUND;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lights are quicker to change for a bus and slower to change against it, and quicker for anything that comes when nothing does by the
// road that's green.  Only what's green is longer or shorter for them, and never the time that people have to cross.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::NoticeWhoComes(void)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityVehicle*		psVehicle;
	size				ui;
	ELightPhase			ePhase;
	int32				iLeft;
	uint8				uiGreen;
	uint8				uiRoad;
	bool				bHurry;

	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		masJunctions.Get(ui)->uiBuses = 0;
		masJunctions.Get(ui)->uiComing = 0;
		masJunctions.Get(ui)->uiUrgent = 0;
		masJunctions.Get(ui)->uiUrgentNear = 0;
	}
	mbUrgent = false;
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		mbUrgent = mbUrgent || ((psVehicle->uiLane != CITY_NONE) && (IsUrgent(psVehicle) || psVehicle->bMakesWay));
		if ((psVehicle->uiLane == CITY_NONE) || psVehicle->bCrossing || IsStanding(psVehicle))
		{
			continue;
		}
		psLane = masLanes.Get(psVehicle->uiLane);
		if ((psLane->uiTo != CITY_NONE) && (psLane->iLength - psVehicle->iAlong < LIGHTS_NEAR) && (GetNextCall(psVehicle) == NULL))
		{
			psJunction = masJunctions.Get(psLane->uiTo);
			uiRoad = GetRoadBit(psJunction, psLane);
			psJunction->uiComing |= uiRoad;
			psJunction->uiBuses |= IsBus(psVehicle) ? uiRoad : (uint8)0;
			if (IsUrgent(psVehicle))
			{
				psJunction->uiUrgent |= uiRoad;
				psJunction->uiUrgentNear |= (psLane->iLength - psVehicle->iAlong < URGENT_NEAR) ? uiRoad : (uint8)0;
			}
		}
	}
	for (ui = 0; ui < masJunctions.NumElements(); ui++)
	{
		psJunction = masJunctions.Get(ui);
		if (!psJunction->bLights)
		{
			continue;
		}
		psJunction->uiBuses = (psJunction->uiUrgent != 0) ? psJunction->uiUrgent : psJunction->uiBuses;
		ePhase = GetPhase(psJunction, miTick, &iLeft);
		uiGreen = (ePhase == LP_Main) ? 1 : ((ePhase == LP_Other) ? 2 : 0);
		if (uiGreen == 0)
		{
			psJunction->iHeld = 0;
			PassWalk(psJunction, ePhase, iLeft);
			continue;
		}
		bHurry = (psJunction->uiBuses != 0) ? ((psJunction->uiBuses & uiGreen) == 0) : ((psJunction->uiComing != 0) && ((psJunction->uiComing & uiGreen) == 0));
		if (bHurry)
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + Lesser(iLeft, LIGHTS_HURRY) - 1) % LIGHTS_ROUND;
		}
		else if ((psJunction->uiBuses == uiGreen) && (iLeft == 1) && (psJunction->iHeld < LIGHTS_BUS_HELD))
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + LIGHTS_ROUND - 1) % LIGHTS_ROUND;
			psJunction->iHeld++;
		}
	}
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
	int32				iMayComeIn;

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

	NoticeWhoComes();
	FindWeaving();
	iMayComeIn = Lesser(NumMayComeIn(), TRAFFIC_COME_IN_MOST);
	for (ui = 0; ui < masVehicles.NumElements(); ui++)
	{
		psVehicle = masVehicles.Get(ui);
		if (psVehicle->uiTrip != CITY_NONE)
		{
			DriveTrip(psVehicle);
		}
		else if (psVehicle->uiLane == CITY_NONE)
		{
			if (IsBus(psVehicle))
			{
				ComeBack(psVehicle);
			}
			else if (iMayComeIn > 0)
			{
				iMayComeIn--;
				ComeIn(psVehicle);
			}
		}
		else
		{
			Drive(psVehicle);
			MoveOn(psVehicle);
		}
		if (IsAbout(psVehicle))
		{
			SetPlace(psVehicle);
		}
	}
	miTick++;
}

