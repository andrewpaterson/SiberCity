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
#include "VehicleColours.h"
#include "CityChance.h"
#include "CityTraffic.h"
#include "SavedItems.h"
#include "TrafficSpeeds.h"
#include "CityUnits.h"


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
#define BUS_AWAY				200		//Ticks from when it leaves the city until it comes back.


#define VEHICLES_GIVE_WAY		160		//How long one stands at a green light before the others let it go first.
#define VEHICLES_GIVE_BUS_WAY	20

#define SLIP_TOP				(SLIP_LANE - SLIP_FOOT - gasLineKinds[LK_Motorway].iHeight)	//and those of them that are level with the motorway,
#define SLIP_OFF_BY				(SLIP_TOP - 8)				//of which it's left within the first so many, to be off it before the barrier between them.
#define SLIP_PICKED				40		//Of 100: how many leave the motorway by a slip road they come to.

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
	masVehicles.Init();
	miTick = 0;
	miMinute = TRAFFIC_NOON;
	mbEverywhere = false;
	mcNetwork.Init();
	mcLights.Init(this);
	mcPeople.Init(this);
	mcBuses.Init(this);
	mcTrips.Init(this);
	mcUrgent.Init(this);
	mcWeaving.Init(this);
	mcOvertaking.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Kill(void)
{
	mcOvertaking.Kill();
	mcWeaving.Kill();
	mcTrips.Kill();
	mcBuses.Kill();
	mcPeople.Kill();
	mcNetwork.Kill();
	masVehicles.Kill();
	mcRandom.Kill();
	mpcPaths = NULL;
	mpcCity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The city and its paths outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Make(CCity* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute)
{
	Kill();
	Init();
	mpcCity = pcCity;
	mpcPaths = pcPaths;
	miMinute = iMinute;
	mcRandom.Kill();
	mcRandom.Init(pcCity->GetSeed() ^ 0x54524146);
	if (uiMost == 0)
	{
		return;
	}

	mcNetwork.Make(pcCity);
	mcBuses.Make(uiMost);
	AddVehicles(uiMost);
	mcTrips.Make();
}


//////////////////////////////////////////////////////////////////////////
//
// The same, after ReadChance.  Its vehicles aren't taken from the saved city yet and come in afresh, but chance goes on from where it was, and the lights with
// the ticks there have been.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::GoOn(CCity* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute, int32 iTick)
{
	CRandom	cRandom;

	cRandom = mcRandom;
	Make(pcCity, pcPaths, uiMost, iMinute);
	mcRandom = cRandom;
	miTick = iTick;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::WriteChance(CFileWriter* pcFile) { return mcRandom.Write(pcFile); }
bool CCityTraffic::ReadChance(CFileReader* pcFile) { return mcRandom.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle, where it is and where it goes, and who waits for whom.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(mcRandom.Write(pcFile));
	ReturnOnFalse(pcFile->WriteInt32(miTick));
	ReturnOnFalse(pcFile->WriteInt32(miMinute));
	ReturnOnFalse(pcFile->WriteBool(mbEverywhere));
	ReturnOnFalse(WriteItems(pcFile, &masVehicles));
	ReturnOnFalse(mcNetwork.Write(pcFile));
	ReturnOnFalse(mcLights.Write(pcFile));
	ReturnOnFalse(mcPeople.Write(pcFile));
	ReturnOnFalse(mcBuses.Write(pcFile));
	ReturnOnFalse(mcTrips.Write(pcFile));
	ReturnOnFalse(mcWeaving.Write(pcFile));
	return mcOvertaking.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// In place of those that it was made with, of which there have to be as many.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::Read(CFileReader* pcFile)
{
	ReturnOnFalse(mcRandom.Read(pcFile));
	ReturnOnFalse(pcFile->ReadInt32(&miTick));
	ReturnOnFalse(pcFile->ReadInt32(&miMinute));
	ReturnOnFalse(pcFile->ReadBool(&mbEverywhere));
	ReturnOnFalse(ReadAllItems(pcFile, &masVehicles));
	ReturnOnFalse(mcNetwork.Read(pcFile));
	ReturnOnFalse(mcLights.Read(pcFile));
	ReturnOnFalse(mcPeople.Read(pcFile));
	ReturnOnFalse(mcBuses.Read(pcFile));
	ReturnOnFalse(mcTrips.Read(pcFile));
	ReturnOnFalse(mcWeaving.Read(pcFile));
	return mcOvertaking.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityTraffic::NumVehicles(void) const { return masVehicles.NumElements(); }
SCityVehicle* CCityTraffic::GetVehicle(size uiVehicle) { return masVehicles.Get(uiVehicle); }
bool CCityTraffic::IsAbout(const SCityVehicle* psVehicle) { return (psVehicle->uiLane != CITY_NONE) || psVehicle->bOffRoad; }
uint16 CCityTraffic::GetIndex(SCityVehicle* psVehicle) { return (uint16)(psVehicle - masVehicles.Get(0)); }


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
	for (ui = 0; ui < NumVehicles(); ui++)
	{
		if (IsPassing(GetVehicle(ui)))
		{
			iAll++;
			iAbout += (GetVehicle(ui)->uiLane != CITY_NONE) ? 1 : 0;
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

	for (ui = 0; ui < mcNetwork.NumLanes(); ui++)
	{
		psLane = mcNetwork.GetLane(ui);
		if ((psLane->uiRoad == TR_Motorway) == mbEverywhere)
		{
			continue;
		}
		iEvery = (psLane->uiRoad == TR_Motorway) ? TRAFFIC_MOTORWAY_EVERY : ((psLane->uiKind == CG_Arterial) ? TRAFFIC_MAIN_EVERY : TRAFFIC_STREET_EVERY);
		iAlong = psLane->iLength - 2 * TRAFFIC_CELL - mcRandom.Next(0, 2 * iEvery) * TRAFFIC_CELL;
		for (; (iAlong > 2 * TRAFFIC_CELL) && (NumVehicles() < uiMost); iAlong -= (4 + mcRandom.Next(0, 2 * (iEvery - 4))) * TRAFFIC_CELL)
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
			psVehicle = NewVehicle();
			if (psVehicle == NULL)
			{
				return;
			}
			psVehicle->uiLine = CITY_NONE;
			psVehicle->uiTrip = CITY_NONE;
			psVehicle->uiKind = (uint8)iKind;
			psVehicle->uiColour = PickVehicleColour((uint8)iKind, mcRandom.Next(0, 99));
			psVehicle->iPace = gasVehicleKinds[iKind].iPace * mcRandom.Next(DRIVER_SLOWEST, DRIVER_FASTEST) / 100;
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

	for (uiOther = mcNetwork.GetLane(uiLane)->uiFirst; uiOther != CITY_NONE; uiOther = psOther->uiBehind)
	{
		psOther = GetVehicle(uiOther);
		if (GetGap(uiKind, psOther->uiKind, Absolute(psOther->iAlong - iAlong)) < 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Onto a lane, behind all that are on it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	if ((psVehicle->uiWeaves == PW_None) || (mcNetwork.GetLane(psVehicle->uiLane)->uiSide != mcNetwork.GetLane(uiLane)->uiSide))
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
	PutInLine(psVehicle, uiLane, iAlong);
	PickNext(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, without a thought of where it goes from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::PutInLine(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	STrafficLane*	psLane;
	uint16			uiVehicle;
	uint16			uiBehind;

	psLane = mcNetwork.GetLane(uiLane);
	uiVehicle = GetIndex(psVehicle);
	psVehicle->uiAhead = psLane->uiLast;
	uiBehind = CITY_NONE;
	while ((psVehicle->uiAhead != CITY_NONE) && (GetVehicle(psVehicle->uiAhead)->iAlong < iAlong))
	{
		uiBehind = psVehicle->uiAhead;
		psVehicle->uiAhead = GetVehicle(uiBehind)->uiAhead;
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
		GetVehicle(psVehicle->uiAhead)->uiBehind = uiVehicle;
	}
	else
	{
		psLane->uiFirst = uiVehicle;
	}
	if (uiBehind != CITY_NONE)
	{
		GetVehicle(uiBehind)->uiAhead = uiVehicle;
		GiveLeaveBack(GetVehicle(uiBehind));
	}
	else
	{
		psLane->uiLast = uiVehicle;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes along a line and stops for people, or else it goes where it likes.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsBus(SCityVehicle* psVehicle) { return psVehicle->uiLine != CITY_NONE; }
bool CCityTraffic::IsUrgent(const SCityVehicle* psVehicle) { return (psVehicle->uiTrip != CITY_NONE) && (psVehicle->bFlees || (HasBeacons(psVehicle->uiKind) && (psVehicle->uiColour != BEACON_OUT))) && !mcTrips.IsStanding(psVehicle); }
int32 CCityTraffic::GetQuicken(const SCityVehicle* psVehicle) { return IsUrgent(psVehicle) ? TRAFFIC_URGENT_QUICKEN : ((psVehicle->uiKind == VK_Scooter) ? TRAFFIC_SCOOTER_QUICKEN : TRAFFIC_QUICKEN); }
int32 CCityTraffic::GetTurnSpeed(const SCityVehicle* psVehicle) { return IsUrgent(psVehicle) ? TRAFFIC_URGENT_TURN : TRAFFIC_TURN_SPEED; }
//////////////////////////////////////////////////////////////////////////
//
// Off its lane.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::RemoveVehicle(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	if (psVehicle->uiAhead != CITY_NONE)
	{
		GetVehicle(psVehicle->uiAhead)->uiBehind = psVehicle->uiBehind;
	}
	else
	{
		psLane->uiFirst = psVehicle->uiBehind;
	}
	if (psVehicle->uiBehind != CITY_NONE)
	{
		GetVehicle(psVehicle->uiBehind)->uiAhead = psVehicle->uiAhead;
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

	for (ui = mcNetwork.GetLane(uiLane)->uiLast; ui != CITY_NONE; ui = psOther->uiAhead)
	{
		psOther = GetVehicle(ui);
		if (psOther == psVehicle)
		{
			continue;
		}
		iRoom = GetGap(psVehicle->uiKind, psOther->uiKind, (psOther->iAlong < iAlong) ? iAlong - psOther->iAlong : Lesser(psOther->iAlong, mcTrips.GetTail(psOther)) - iAlong);
		if (psOther->iAlong < iAlong)
		{
			iRoom -= Greater(psOther->iSpeed * psOther->iSpeed - psVehicle->iSpeed * psVehicle->iSpeed, 0) / (2 * TRAFFIC_BRAKE);
		}
		if (iRoom < 0)
		{
			return false;
		}
	}
	return !mcOvertaking.IsAny() || mcOvertaking.IsClearOf(psVehicle, uiLane, iAlong);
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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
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
		psSlip = mcNetwork.GetLane(uiLane);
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
		for (ui = 0; ui < mcNetwork.NumLanes(); ui++)
		{
			psLane = mcNetwork.GetLane(ui);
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
	for (ui = 0; ui < mcNetwork.NumLanes(); ui++)
	{
		iTotal += GetWayInWeight(mcNetwork.GetLane(ui));
	}
	if (iTotal == 0)
	{
		return;
	}

	iPicked = mcRandom.Next(0, iTotal - 1);
	for (ui = 0; iPicked >= GetWayInWeight(mcNetwork.GetLane(ui)); ui++)
	{
		iPicked -= GetWayInWeight(mcNetwork.GetLane(ui));
	}
	if (HasRoom((uint16)ui, gasVehicleKinds[psVehicle->uiKind].iLength))
	{
		psLane = mcNetwork.GetLane(ui);
		AddVehicle(psVehicle, (uint16)ui, -gasVehicleKinds[psVehicle->uiKind].iLength / 2);
		psVehicle->iSpeed = (psLane->uiRoad == TR_Motorway) ? mcNetwork.GetLaneSpeed(psLane) * 3 / 4 : TRAFFIC_STREET_SPEED / 2;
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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	psVehicle->uiNext = CITY_NONE;
	if (IsBus(psVehicle))
	{
		psVehicle->uiNext = mcBuses.GetRounds()->GetLaneAfter(psVehicle->uiLine, psVehicle->uiLane);
		return;
	}
	if (psVehicle->uiTrip != CITY_NONE)
	{
		psTrip = mcTrips.GetOf(psVehicle);
		psTrip->uiAt += (psTrip->auiLanes[psTrip->uiAt + 1] == psVehicle->uiLane) ? 1 : 0;
		psVehicle->uiNext = psTrip->auiLanes[psTrip->uiAt + 1];
		return;
	}
	if (psLane->uiTo == CITY_NONE)
	{
		psVehicle->uiNext = ((psLane->uiRoad == TR_Motorway) && mbEverywhere) ? PickSlip(psVehicle->uiLane, psVehicle->iAlong) : CITY_NONE;
		return;
	}

	psJunction = mcNetwork.GetJunction(psLane->uiTo);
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
			aiWeights[iSide] = (mcNetwork.GetLane(uiNext)->uiRoad == TR_SlipUp) ? WAY_ON_SLIP : ((mcNetwork.GetLane(uiNext)->uiKind == CG_Arterial) ? WAY_ON_MAIN : (bMain ? WAY_ON_OFF_MAIN : WAY_ON_STREET));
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

	psLane = mcNetwork.GetLane(uiLane);
	iRoom = psLane->iLength;
	if (psLane->uiLast != CITY_NONE)
	{
		psVehicle = GetVehicle(psLane->uiLast);
		iRoom = mcTrips.GetTail(psVehicle) - gasVehicleKinds[psVehicle->uiKind].iLength / 2;
	}
	iRoom = Lesser(iRoom, mcOvertaking.GetRoomIn(uiLane));
	if (psLane->uiFrom != CITY_NONE)
	{
		psJunction = mcNetwork.GetJunction(psLane->uiFrom);
		for (i = 0; i < psJunction->iVehicles; i++)
		{
			psVehicle = GetVehicle(psJunction->auiVehicles[i]);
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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	psJunction = mcNetwork.GetJunction(psLane->uiTo);
	bUrgent = IsUrgent(psVehicle);
	if ((psVehicle->uiNext == CITY_NONE) || (psJunction->iVehicles == TRAFFIC_CROSSING_VEHICLES) || (IsBus(psVehicle) && IsTurning(psVehicle) && mcWeaving.IsBy(psVehicle, -TRAFFIC_CELL)))
	{
		return false;
	}
	if (!bUrgent && ((mcLights.Get(psJunction, (ECitySide)psLane->uiSide) != TL_Green) || mcLights.IsHeldUp(psJunction, psLane)))
	{
		return false;
	}
	if ((psJunction->aaiPeople[GetSideIn(psVehicle)][0] > 0) || (psJunction->aaiPeople[GetSideOut(psVehicle)][1] > 0))
	{
		return false;
	}
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		//One that's leaving is only in the way of who goes the same way, or of a bus that turns if it's held up there.  The turn onto
		//or off a slip road is so tight that nobody follows one that's making it.
		psOther = GetVehicle(psJunction->auiVehicles[i]);
		if (psOther->uiLeaving == psLane->uiTo)
		{
			if (IsBus(psVehicle) && IsTurning(psVehicle) && ((psOther->iSpeed < TRAFFIC_TURN_SPEED) || !GetsClear(psOther)))
			{
				return false;
			}
			continue;
		}
		if (mcNetwork.IsInTheWay(psVehicle->uiLane, psVehicle->uiNext, psOther->uiLane, psOther->uiNext) ||
			((psOther->uiLane == psVehicle->uiLane) && ((psLane->uiRoad != TR_Street) || (mcNetwork.GetLane(psOther->uiNext)->uiRoad != TR_Street))))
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
// Whether something that leaves a junction can go on until its back's out of it, and doesn't stop before that for one ahead, at a bus stop or by where it's
// going to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::GetsClear(SCityVehicle* psVehicle)
{
	SBusCall*	psCall;
	int32		iRoom;

	psCall = mcBuses.GetNextCall(psVehicle);
	iRoom = GetRoom(psVehicle);
	iRoom = (psCall != NULL) ? Lesser(iRoom, psCall->iAlong - psVehicle->iAlong) : iRoom;
	iRoom = mcTrips.IsOnLastLane(psVehicle) ? Lesser(iRoom, mcTrips.GetStop(psVehicle, mcTrips.GetOf(psVehicle)) - psVehicle->iAlong) : iRoom;
	return iRoom >= gasVehicleKinds[psVehicle->uiKind].iLength / 2 - psVehicle->iAlong;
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

	psJunction = mcNetwork.GetJunction(mcNetwork.GetLane(psVehicle->uiLane)->uiTo);
	for (i = 0; i < CS_Max * TRAFFIC_LANES; i++)
	{
		uiLane = psJunction->aauiIn[i / TRAFFIC_LANES][i % TRAFFIC_LANES];
		if ((uiLane == CITY_NONE) || (uiLane == psVehicle->uiLane) || (mcNetwork.GetLane(uiLane)->uiFirst == CITY_NONE) || mcLights.IsHeldUp(psJunction, mcNetwork.GetLane(uiLane)))
		{
			continue;
		}
		psOther = GetVehicle(mcNetwork.GetLane(uiLane)->uiFirst);
		if ((psOther->uiNext != CITY_NONE) && (psOther->iWaited > ((IsBus(psOther)) ? VEHICLES_GIVE_BUS_WAY : VEHICLES_GIVE_WAY)) && (psOther->iWaited > psVehicle->iWaited) && !psOther->bLetIn &&
			(mcLights.Get(psJunction, (ECitySide)mcNetwork.GetLane(uiLane)->uiSide) == TL_Green) && mcNetwork.IsInTheWay(psVehicle->uiLane, psVehicle->uiNext, uiLane, psOther->uiNext) &&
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
	psJunction = mcNetwork.GetJunction(mcNetwork.GetLane(psVehicle->uiLane)->uiTo);
	for (i = 0; i < CS_Max * TRAFFIC_LANES; i++)
	{
		uiLane = psJunction->aauiIn[i / TRAFFIC_LANES][i % TRAFFIC_LANES];
		if ((uiLane == CITY_NONE) || (uiLane == psVehicle->uiLane) || (mcNetwork.GetLane(uiLane)->uiFirst == CITY_NONE))
		{
			continue;
		}
		psOther = GetVehicle(mcNetwork.GetLane(uiLane)->uiFirst);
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
ECitySide CCityTraffic::GetSideIn(SCityVehicle* psVehicle) { return GetOppositeSide(mcNetwork.GetLane(psVehicle->uiLane)->uiSide); }
ECitySide CCityTraffic::GetSideOut(SCityVehicle* psVehicle) { return (ECitySide)mcNetwork.GetLane(psVehicle->uiNext)->uiSide; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::LetIn(SCityVehicle* psVehicle)
{
	STrafficJunction*	psJunction;

	psJunction = mcNetwork.GetJunction(mcNetwork.GetLane(psVehicle->uiLane)->uiTo);
	psJunction->auiVehicles[psJunction->iVehicles] = GetIndex(psVehicle);
	psJunction->iVehicles++;
	psJunction->aiWaited[GetSideIn(psVehicle)] = 0;
	psJunction->aiWaited[GetSideOut(psVehicle)] = 0;
	psVehicle->bLetIn = true;
	psVehicle->iWay = mcNetwork.GetWayLength(psVehicle->uiLane, psVehicle->uiNext);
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
		TakeOut(mcNetwork.GetLane(psVehicle->uiLane)->uiTo, psVehicle);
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

	psJunction = mcNetwork.GetJunction(uiJunction);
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
bool CCityTraffic::IsTurning(SCityVehicle* psVehicle) { return (psVehicle->uiNext != CITY_NONE) && (mcNetwork.GetLane(psVehicle->uiNext)->uiSide != mcNetwork.GetLane(psVehicle->uiLane)->uiSide); }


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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	iHalf = gasVehicleKinds[psVehicle->uiKind].iLength / 2;
	uiOther = mcUrgent.GetNextAhead(psVehicle);
	if (!psVehicle->bCrossing && (uiOther != CITY_NONE))
	{
		psOther = GetVehicle(uiOther);
		iRoom = GetGap(psVehicle->uiKind, psOther->uiKind, mcTrips.GetTail(psOther) - psVehicle->iAlong);
		if (psOther->uiAhead != CITY_NONE)
		{
			//Something long that has only just gone by a scooter still has its back behind that one's.
			psOther = GetVehicle(psOther->uiAhead);
			iGap = GetGap(psVehicle->uiKind, psOther->uiKind, mcTrips.GetTail(psOther) - psVehicle->iAlong);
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
		for (uiOther = mcNetwork.GetLane(psLane->uiJoins)->uiLast; uiOther != CITY_NONE; uiOther = psOther->uiAhead)
		{
			psOther = GetVehicle(uiOther);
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
	psJunction = mcNetwork.GetJunction(psLane->uiTo);
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		psOther = GetVehicle(psJunction->auiVehicles[i]);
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
	psNext = mcNetwork.GetLane(psVehicle->uiNext);
	if (psNext->uiLast != CITY_NONE)
	{
		psOther = GetVehicle(psNext->uiLast);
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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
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
	int32				iToKerb;
	bool				bTurns;
	SBusCall*			psCall;

	if (psVehicle->iStands > 0)
	{
		if (mcLights.IsAnyUrgent())
		{
			mcUrgent.MoveAside(psVehicle, mcUrgent.FindWayMade(psVehicle));
		}
		mcBuses.StandAtStop(psVehicle);
		return;
	}
	if (IsBus(psVehicle))
	{
		mcBuses.PassCalls(psVehicle);
	}
	psCall = mcBuses.GetNextCall(psVehicle);
	mcOvertaking.ChangeLane(psVehicle);
	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	iWayMade = (mcLights.IsAnyUrgent() && (psVehicle->uiWeaves == PW_None) && !psVehicle->bChangesLane) ? mcUrgent.FindWayMade(psVehicle) : 0;
	iWayMade = ((iWayMade < 0) && mcWeaving.IsBy(psVehicle, iWayMade)) ? psVehicle->iAside : iWayMade;
	iMost = mcNetwork.GetLaneSpeed(psLane) * psVehicle->iPace / 100;
	bTurns = IsTurning(psVehicle);
	if (!psVehicle->bCrossing && !psVehicle->bLetIn && (psVehicle->uiShaken == 0) && (psVehicle->uiAhead == CITY_NONE) && (psLane->uiTo != CITY_NONE) && (psCall == NULL) && (iWayMade <= 0))
	{
		iRoom = GetRoom(psVehicle);
		if ((iRoom < GetBrakingFar(psVehicle->iSpeed) + TRAFFIC_ASK_EARLY) && AskToCross(psVehicle))
		{
			LetIn(psVehicle);
		}
		else if (psVehicle->iSpeed == 0)
		{
			psJunction = mcNetwork.GetJunction(psLane->uiTo);
			if ((psVehicle->uiNext != CITY_NONE) && (mcLights.Get(psJunction, (ECitySide)psLane->uiSide) == TL_Green))
			{
				psVehicle->iWaited++;
			}
			if ((psVehicle->uiNext != CITY_NONE) && !psJunction->bLights)
			{
				mcPeople.AddWaited(psJunction, GetSideIn(psVehicle));
				mcPeople.AddWaited(psJunction, GetSideOut(psVehicle));
			}
		}
	}

	if ((psLane->uiRoad == TR_Motorway) && (psVehicle->uiNext != CITY_NONE))
	{
		iMost = Lesser(iMost, GetSpeedFor(TRAFFIC_STREET_SPEED, mcNetwork.GetLane(psVehicle->uiNext)->iJoinsAt - psVehicle->iAlong));
	}
	if (bTurns)
	{
		iMost = Lesser(iMost, GetSpeedFor(GetTurnSpeed(psVehicle), psVehicle->bCrossing ? 0 : psLane->iLength - psVehicle->iAlong));
	}
	iRoom = Greater(GetRoom(psVehicle), 0);
	iRoom = (psCall != NULL) ? Lesser(iRoom, Greater(psCall->iAlong - psVehicle->iAlong, 0)) : iRoom;
	iRoom = mcTrips.IsOnLastLane(psVehicle) ? Lesser(iRoom, Greater(mcTrips.GetStop(psVehicle, mcTrips.GetOf(psVehicle)) - psVehicle->iAlong, 0)) : iRoom;
	iRoom = ((psVehicle->uiWeaves == PW_Back) && mcTrips.IsOnLastLane(psVehicle)) ? Lesser(iRoom, Greater(mcTrips.GetStop(psVehicle, mcTrips.GetOf(psVehicle)) - (mcWeaving.IsBesideLine(psVehicle) ? WEAVE_BACK_BY : 2 * WEAVE_BACK_BY) - psVehicle->iAlong, 0)) : iRoom;
	iRoom = ((psVehicle->uiWeaves == PW_Back) && !psVehicle->bCrossing) ? Lesser(iRoom, Greater(mcWeaving.GetRoomBeside(psVehicle, psVehicle->iAside), 0)) : iRoom;
	iRoom = mcPeople.IsAnybodyInRoad() ? Lesser(iRoom, mcPeople.GetRoomTo(psVehicle)) : iRoom;
	iRoom = mcWeaving.IsAny() ? Greater(Lesser(iRoom, mcWeaving.GetRoomTo(psVehicle, mcTrips.IsGoingToKerb(psVehicle) ? psVehicle->iAside : iWayMade)), 0) : iRoom;
	iRoom = mcOvertaking.IsAny() ? Lesser(iRoom, mcOvertaking.GetRoomTo(psVehicle)) : iRoom;
	iMost = Lesser(iMost, GetSpeedFor(0, iRoom));
	if (psVehicle->uiShaken > 0)
	{
		iMost = Lesser(iMost, Greater(psVehicle->iSpeed - TRAFFIC_BRAKE, (psVehicle->bLetIn || psVehicle->bCrossing || (psVehicle->uiLeaving != CITY_NONE)) ? TRAFFIC_TURN_SPEED : 0));		//Not in the junction.
		psVehicle->uiShaken -= (psVehicle->iSpeed == 0) ? 1 : 0;
	}
	iMost = (iWayMade > 0) ? Lesser(iMost, mcUrgent.GetSpeedMakingWay(psVehicle, iWayMade)) : iMost;
	iSpeed = Lesser(psVehicle->iSpeed + GetQuicken(psVehicle), iMost);
	iSpeed = Lesser(iSpeed, iRoom);
	psVehicle->bSlows = iSpeed < psVehicle->iSpeed;
	psVehicle->iSpeed = iSpeed;
	psVehicle->iAlong += iSpeed;
	iToKerb = (psCall != NULL) ? mcBuses.GetAsideToCall(psVehicle, psCall) : 0;
	if (psVehicle->uiWeaves == PW_Back)
	{
		mcWeaving.GetBackInLine(psVehicle);
		mcUrgent.GetBy(psVehicle);
	}
	else if ((iToKerb > 0) && (iWayMade == 0))
	{
		mcBuses.ComeToKerb(psVehicle, iToKerb);
	}
	else if ((iWayMade != 0) || psVehicle->bMakesWay)
	{
		mcUrgent.MoveAside(psVehicle, iWayMade);
		mcUrgent.GetBy(psVehicle);
	}
	else if (psVehicle->bChangesLane)
	{
		mcOvertaking.ComeOver(psVehicle);
	}
	else
	{
		iSideways = (psLane->uiRoad == TR_Street) ? iSpeed * 2 / 3 : iSpeed / 3;		//Out from a kerb there's less room than on the motorway.
		psVehicle->iAside = (psVehicle->iAside > 0) ? Greater(psVehicle->iAside - iSideways, 0) : Lesser(psVehicle->iAside + iSideways, 0);
	}
	if ((psCall != NULL) && (psVehicle->iAlong >= psCall->iAlong))
	{
		mcBuses.ArriveAtStop(psVehicle);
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

	psLane = mcNetwork.GetLane(psVehicle->uiLane);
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
	psLane = mcNetwork.GetLane(psVehicle->uiLane);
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

	psLot = mpcCity->GetLayout()->GetLotAt(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
	if ((psLot != NULL) && (psLot->eUse == LU_Slip))
	{
		return (GROUND_LOWEST + 1) * WALK_UNITS + GetSlipClimb(psLot, sPlace.x, sPlace.y, TRAFFIC_CELL) / PATTERN_SIZE;
	}
	return mpcPaths->GetRoom()->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS);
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
		sPlace = mcPeople.GetPlaceAhead(psVehicle, 0, 0, &sHeading);
		psVehicle->uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
		psVehicle->sPlace.Init(sPlace.x, sPlace.y, mpcPaths->GetRoom()->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS));
		psTrip = mcTrips.GetOf(psVehicle);
		uiLane = mcTrips.GetDriveWays()->GetEnd((psTrip->uiState == TS_ComingOut) ? psTrip->uiFrom : psTrip->uiTo)->uiLane;
		if ((uiLane != CITY_NONE) && IsStraight(psVehicle, uiLane))
		{
			psVehicle->uiHeading = (uint8)(mcNetwork.GetLane(uiLane)->uiSide * VEHICLE_HEADINGS_A_SIDE);
		}
		return;
	}
	psLane = mcNetwork.GetLane(psVehicle->uiLane);
	if (psVehicle->bCrossing)
	{
		sPlace = mcNetwork.GetWayPlace(psVehicle->uiLane, psVehicle->uiNext, psVehicle->iAlong, psVehicle->iWay, &sHeading);
	}
	else
	{
		sPlace = mcNetwork.GetLanePlace(psVehicle->uiLane, psVehicle->iAlong);
		sHeading = GetSideStep((ECitySide)psLane->uiSide);
	}
	psVehicle->uiHeading = GetNearestHeading(sHeading.x, sHeading.y);
	x = Greater(0, Lesser(sPlace.x, mpcCity->GetLayout()->GetWidth() * TRAFFIC_CELL - 1));
	y = Greater(0, Lesser(sPlace.y, mpcCity->GetLayout()->GetDepth() * TRAFFIC_CELL - 1));
	psVehicle->sPlace.Init(sPlace.x, sPlace.y, IsOnMotorway(psVehicle) ? (GetLineHeight(LK_Motorway) + 1) * WALK_UNITS : GetRoadHeight(SInt32Vec2(x, y)));
	if (psVehicle->iAside != 0)
	{
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		psVehicle->sPlace.x += sStep.y * psVehicle->iAside;
		psVehicle->sPlace.y -= sStep.x * psVehicle->iAside;
		if (psVehicle->bChangesLane)
		{
			psVehicle->uiHeading = (uint8)((psVehicle->uiHeading + mcOvertaking.GetTurned(psVehicle)) % VEHICLE_HEADINGS);
		}
		else if ((psVehicle->uiTrip != CITY_NONE) && (psLane->uiRoad == TR_Street) && !psVehicle->bMakesWay && !IsStraight(psVehicle, psVehicle->uiLane))
		{
			//Its nose is towards the road when it comes out from a kerb, and towards that when it comes to it.
			psVehicle->uiHeading = (uint8)((psVehicle->uiHeading + (mcTrips.IsOnLastLane(psVehicle) ? VEHICLE_HEADINGS - 1 : 1)) % VEHICLE_HEADINGS);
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

	psLane = mcNetwork.GetLane(uiLane);
	psKind = &gasVehicleKinds[psVehicle->uiKind];
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	iAside = (psVehicle->sPlace.x - psLane->sStart.x) * sStep.y - (psVehicle->sPlace.y - psLane->sStart.y) * sStep.x;
	iRound = (psVehicle->uiHeading + VEHICLE_HEADINGS - psLane->uiSide * VEHICLE_HEADINGS_A_SIDE) % VEHICLE_HEADINGS;
	return ((iRound <= 2) || (iRound >= VEHICLE_HEADINGS - 2)) && (iAside < psKind->iLength / 4 - psKind->iWide * WALK_UNITS / 15);
}


//////////////////////////////////////////////////////////////////////////
//
// The people are where ClearPeople and AddPerson say.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Tick(void)
{
	SCityVehicle*	psVehicle;
	size			ui;
	int32			iMayComeIn;

	mcPeople.ForgetWaits();
	mcLights.NoticeWhoComes();
	mcWeaving.FindAll();
	mcOvertaking.FindAll();
	iMayComeIn = Lesser(NumMayComeIn(), TRAFFIC_COME_IN_MOST);
	for (ui = 0; ui < NumVehicles(); ui++)
	{
		psVehicle = GetVehicle(ui);
		if (psVehicle->uiTrip != CITY_NONE)
		{
			mcTrips.Drive(psVehicle);
		}
		else if (psVehicle->uiLane == CITY_NONE)
		{
			if (IsBus(psVehicle))
			{
				mcBuses.ComeBack(psVehicle);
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


//////////////////////////////////////////////////////////////////////////
//
// One more vehicle, that's nowhere yet, with nothing set.  NULL if there can't be one more.
//
//////////////////////////////////////////////////////////////////////////
SCityVehicle* CCityTraffic::NewVehicle(void)
{
	SCityVehicle*	psVehicle;

	psVehicle = masVehicles.Add();
	if (psVehicle == NULL)
	{
		gcLogger.Error("CCityTraffic: a vehicle can't be added");
		return NULL;
	}
	memset(psVehicle, 0, sizeof(SCityVehicle));
	return psVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles are in a lane.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::NumInLane(uint16 uiLane)
{
	uint16	ui;
	int32	iVehicles;

	iVehicles = 0;
	for (ui = mcNetwork.GetLane(uiLane)->uiFirst; ui != CITY_NONE; ui = GetVehicle(ui)->uiBehind)
	{
		iVehicles++;
	}
	return iVehicles;
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCity* CCityTraffic::GetCity(void) { return mpcCity; }
CFootPaths* CCityTraffic::GetPaths(void) { return mpcPaths; }
CRandom* CCityTraffic::GetRandom(void) { return &mcRandom; }
CTrafficNetwork* CCityTraffic::GetNetwork(void) { return &mcNetwork; }
CTrafficLights* CCityTraffic::GetLights(void) { return &mcLights; }
CTrafficPeople* CCityTraffic::GetPeople(void) { return &mcPeople; }
CTrafficBuses* CCityTraffic::GetBuses(void) { return &mcBuses; }
CTrafficTrips* CCityTraffic::GetTrips(void) { return &mcTrips; }
CTrafficUrgent* CCityTraffic::GetUrgent(void) { return &mcUrgent; }
CTrafficWeaving* CCityTraffic::GetWeaving(void) { return &mcWeaving; }
CTrafficOvertaking* CCityTraffic::GetOvertaking(void) { return &mcOvertaking; }
int32 CCityTraffic::GetTick(void) { return miTick; }


