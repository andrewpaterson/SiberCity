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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/StdRandom.h"
#include "BuildingCrossings.h"
#include "CityDrives.h"
#include "CityWalkers.h"
#include "MoverOrder.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define WALKERS_EACH			64		//How many a thread sees to at a time.
#define WALKER_WAYS_EACH_TICK	32		//Whoever is left over sets off on the next.
#define SHUNS_MARKED			255		//Only where there's trouble now.
#define OTHER_WAY_MOST			16		//Game cells that a way round trouble is longer by.
#define KEEP_FIRST				2		//The fine cells of a game cell that people keep to, clear of walls and kerbs.
#define KEEP_LAST				5
#define NO_WAY_TICKS			600		//What a way that can't be found takes.
#define GOING_ON_FAR			2		//Fine cells.
#define FACE_KEPT				5		//They face as they did for as long as that way's at least 4 of so many parts of the other.
#define HEADING_KEPT			87		//And they're drawn as they were for as long as that's within 21 degrees of the way they go: the square of its cosine, in hundredths.
#define TURN_TICKS				2		//That 30 degrees take somebody who walks.  Whoever runs does it in one.
#define HEADINGS_SIDEWAYS		2		//How far round of that somebody turns to get by another on a stair.
#define WALKER_STEPS_MOST		1000000	//More than any way has, for what's read.
#define STOOD_TICKS				2		//Until they don't look as if they walk.
#define STOOD_MOST				10000
#define CUT_WAIT				160		//Ticks that someone waits for a gap, before they go round by a crossing.


static_assert((WALK_CELL_TICKS * PACE_SLOWEST <= TRAFFIC_CELL) && (WALK_CELL_TICKS * PACE_FASTEST >= TRAFFIC_CELL), "How long a game cell takes is reckoned for somebody who's neither the slowest nor the fastest.");


//////////////////////////////////////////////////////////////////////////
//
// Going nowhere yet.  Where they keep to on a pavement and how fast they walk are theirs for good.
//
//////////////////////////////////////////////////////////////////////////
void SCityWalker::Init(CRandom* pcRandom)
{
	asRoute.Init();
	asWay.Init();
	asIndoors.Init();
	asClimb.Init();
	asRoom.Init();
	sFrom.Init(0, 0);
	sGoal.Init(0, 0);
	sPlace.Init(0, 0, 0);
	sNext.Init(0, 0, 0);
	sLineFrom.Init(0, 0, 0);
	sLineTo.Init(0, 0, 0);
	sKeep.x = pcRandom->Next(KEEP_FIRST, KEEP_LAST);
	sKeep.y = pcRandom->Next(KEEP_FIRST, KEEP_LAST);
	uiWalked = 0;
	iHidden = 0;
	bUnseen = false;
	uiRoute = 0;
	uiRide = CITY_NONE;
	uiParty = 0;
	sLift.uiState = LR_None;
	sLift.uiPlace = LIFT_PLACE_NONE;
	sLift.uiCar = LIFT_CAR_NONE;
	sLift.uiTicks = 0;
	uiStep = 0;
	uiKerbStep = 0;
	uiKerb = WB_Unknown;
	iStorey = 0;
	uiLeg = WK_None;
	uiKnocks = CITY_NONE;
	uiKnocked = 0;
	bStranger = false;
	uiBeside = PASS_NONE;
	uiBesideAt = 0;
	uiPaceMost = 0;
	uiShuns = 0;
	bGoods = false;
	bNoRides = false;
	bStill = false;
	uiSeat = 0;
	uiBack = BU_None;
	bStowed = false;
	uiPace = (uint8)pcRandom->Next(PACE_SLOWEST, PACE_FASTEST);
	uiFacing = CS_South;
	uiHeading = CS_South * VEHICLE_HEADINGS_A_SIDE;
	uiTurned = HEADING_NONE;
	bRunning = false;
	uiHaste = HA_None;
	bJogs = false;
	uiBreath = UINT16_MAX;		//All that there is, whatever that comes to.
	uiBreathMost = 0;
	bPuffed = false;
	iBreathAt = 0;
	bVia = false;
	sVia.Init(0, 0);
	bClimbs = false;
	sClimbsTo.Init(0, 0);
	uiRoadFrom = 0;
	uiCutsFrom = 0;
	bGoingOn = false;
	iStopped = -1;
	uiStood = 0;
	uiWaited = 0;
	bDrives = false;
	bOnDuty = false;
	bLeaves = false;
	bDozes = false;
	uiTicket = TKT_Paid;
	uiRoom = 0;
	sPassing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityWalker::Kill(void)
{
	asRoom.Kill();
	asClimb.Kill();
	asIndoors.Kill();
	asWay.Kill();
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool SCityWalker::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItem<SWalkerNow>(pcFile, this));
	ReturnOnFalse(WriteItems(pcFile, &asRoute));
	ReturnOnFalse(WriteItems(pcFile, &asWay));
	ReturnOnFalse(WriteItems(pcFile, &asIndoors));
	ReturnOnFalse(WriteItems(pcFile, &asClimb));
	return WriteItems(pcFile, &asRoom);
}
bool SCityWalker::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItem<SWalkerNow>(pcFile, this));
	ReturnOnFalse(ReadItems(pcFile, &asRoute, WALKER_STEPS_MOST));
	ReturnOnFalse(ReadItems(pcFile, &asWay, WALKER_STEPS_MOST));
	ReturnOnFalse(ReadItems(pcFile, &asIndoors, WALKER_STEPS_MOST));
	ReturnOnFalse(ReadItems(pcFile, &asClimb, WALKER_STEPS_MOST));
	return ReadItems(pcFile, &asRoom, WALKER_STEPS_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// The part of the trip that they're on, and where they are on their way but for how far aside of it they've gone.
//
//////////////////////////////////////////////////////////////////////////
SRouteLeg* SCityWalker::GetLeg(void) { return asRoute.Get(uiRoute); }
SInt32Vec3 SCityWalker::GetLine(void) { return SInt32Vec3(sPlace.x - sPassing.sAside.x, sPlace.y - sPassing.sAside.y, sPlace.z); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Init(void)
{
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRoutes = NULL;
	mpcTraffic = NULL;
	mpcDrives = NULL;
	masWalkers.Init();
	mauiWalking.Init();
	mauiWaiting.Init();
	msShown.Init(0, 0);
	miShownFar = -1;
	miTick = 0;
	mcWayRooms.Init();
	mcPassing.Init();
	mcTurns.Init();
	mpcThreads = NULL;
	masTold.Init();
	mauiGone.Init();
	masOthersInRoad.Init();
	masOther.Init();
	mcCompany.Init(this);
	mcMeetings.Init(this);
	mcLifts.Init(this);
	mcRiding.Init(this);
	mcDriving.Init(this);
	mcRoadside.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Kill(void)
{
	size	ui;

	mcRoadside.Kill();
	mcRiding.Kill();
	mcLifts.Kill();
	mcMeetings.Kill();
	mcCompany.Kill();
	for (ui = 0; ui < masWalkers.NumElements(); ui++)
	{
		masWalkers.Get(ui)->Kill();
	}
	masOther.Kill();
	masOthersInRoad.Kill();
	mauiGone.Kill();
	masTold.Kill();
	mcTurns.Kill();
	mcPassing.Kill();
	mauiWaiting.Kill();
	mauiWalking.Kill();
	masWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody, and all that they're in the middle of.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Write(CFileWriter* pcFile)
{
	size	ui;

	ReturnOnFalse(pcFile->WriteInt32(miTick));
	ReturnOnFalse(WriteItem(pcFile, &msShown));
	ReturnOnFalse(pcFile->WriteInt32(miShownFar));
	ReturnOnFalse(pcFile->WriteInt32((uint32)masWalkers.NumElements()));
	for (ui = 0; ui < masWalkers.NumElements(); ui++)
	{
		ReturnOnFalse(masWalkers.Get(ui)->Write(pcFile));
	}
	ReturnOnFalse(WriteItems(pcFile, &mauiWalking));
	ReturnOnFalse(WriteItems(pcFile, &mauiWaiting));
	ReturnOnFalse(WriteItems(pcFile, &masOthersInRoad));
	ReturnOnFalse(mcPassing.Write(pcFile));
	ReturnOnFalse(mcTurns.Write(pcFile));
	ReturnOnFalse(mcCompany.Write(pcFile));
	ReturnOnFalse(mcMeetings.Write(pcFile));
	ReturnOnFalse(mcLifts.Write(pcFile));
	ReturnOnFalse(mcRiding.Write(pcFile));
	return mcRoadside.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// What's watched is what was: who walks where nobody looks isn't moved as somebody who's seen is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Read(CFileReader* pcFile)
{
	uint32	uiPeople;
	size	ui;

	ReturnOnFalse(pcFile->ReadInt32(&miTick));
	ReturnOnFalse(ReadItem(pcFile, &msShown));
	ReturnOnFalse(pcFile->ReadInt32(&miShownFar));
	ReturnOnFalse(pcFile->ReadInt32(&uiPeople));
	if (uiPeople != masWalkers.NumElements())
	{
		return gcLogger.Error2(__METHOD__, " There aren't as many people saved as there are in the city.", NULL);
	}
	for (ui = 0; ui < masWalkers.NumElements(); ui++)
	{
		ReturnOnFalse(masWalkers.Get(ui)->Read(pcFile));
	}
	ReturnOnFalse(ReadItems(pcFile, &mauiWalking, masWalkers.NumElements()));
	ReturnOnFalse(ReadItems(pcFile, &mauiWaiting, masWalkers.NumElements()));
	ReturnOnFalse(ReadItems(pcFile, &masOthersInRoad, UINT16_MAX));
	ReturnOnFalse(mcPassing.Read(pcFile, this));
	ReturnOnFalse(mcTurns.Read(pcFile));
	ReturnOnFalse(mcCompany.Read(pcFile));
	ReturnOnFalse(mcMeetings.Read(pcFile));
	ReturnOnFalse(mcLifts.Read(pcFile));
	ReturnOnFalse(mcRiding.Read(pcFile));
	return mcRoadside.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's going anywhere.  The four outlive it, and pcTraffic may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed, CCityThreads* pcThreads)
{
	CRandom	cRandom;
	size	ui;

	Kill();
	Init();
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRoutes = pcRoutes;
	mpcTraffic = pcTraffic;
	mpcThreads = pcThreads;
	cRandom.Init(uiSeed);
	for (ui = 0; ui < uiPeople; ui++)
	{
		masWalkers.Add()->Init(&cRandom);
	}
	mauiGone.AddNum(uiPeople);
	mauiGone.Zero();
	cRandom.Kill();
	mcWayRooms.Make(pcPaths, pcWays, pcRoutes, pcTraffic);
	mcPassing.Make(uiPeople);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityWalkers::NumPeople(void) const { return masWalkers.NumElements(); }
SCityWalker* CCityWalkers::Get(uint16 uiWho) { return masWalkers.Get(uiWho); }
bool CCityWalkers::IsWalking(uint16 uiWho) { return Get(uiWho)->uiLeg != WK_None; }
size CCityWalkers::NumWalking(void) const { return mauiWalking.NumElements(); }
uint16 CCityWalkers::GetWalking(size ui) { return *mauiWalking.Get(ui); }
void CCityWalkers::AddWalking(uint16 uiWho) { mauiWalking.Add(&uiWho); }
//////////////////////////////////////////////////////////////////////////
//
// What's watched: every game cell that's no further than iFar from a middle, each way.  Nothing is if it's less than
// 0.  True if it's another place, and those who are on their way through its buildings can be seen from then on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::SetShown(SInt32Vec2 sMiddle, int32 iFar)
{
	bool	bMoved;

	bMoved = (sMiddle.x != msShown.x) || (sMiddle.y != msShown.y) || (iFar != miShownFar);
	msShown = sMiddle;
	miShownFar = iFar;
	if (bMoved)
	{
		FindHidden();
	}
	return bMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsShown(SPlace sPlace) { return IsCellShown(GetPlaceCell(sPlace)); }
bool CCityWalkers::IsAnyShown(void) { return miShownFar >= 0; }
bool CCityWalkers::IsCellShown(SInt32Vec2 sCell) { return GetLongerWay(sCell, msShown) <= miShownFar; }


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's on their way is somewhere they'd be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsSeen(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	return IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Climbing) || (mcCompany.IsBeside(uiWho) && !psWalker->bUnseen) || ((psWalker->uiLeg == WK_Waiting) && psWalker->bGoingOn) || (mcRiding.IsOnRide(psWalker) && (psWalker->uiLeg != WK_Riding)) || (mcDriving.IsAtVehicle(psWalker) && (psWalker->uiLeg != WK_Driving));
}


//////////////////////////////////////////////////////////////////////////
//
// On a road, or stepping onto one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsCrossing(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (mcCompany.IsBeside(uiWho))
	{
		return IsCrossing(psWalker->uiBeside);
	}
	return (psWalker->uiLeg == WK_Street) && (mcWayRooms.IsInTraffic(GetWalkCell(psWalker->GetLine())) || mcWayRooms.IsInTraffic(GetWalkCell(psWalker->sNext)));
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's no stopping until they've got to the end of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBetween(uint16 uiWho) { return IsCrossing(uiWho) || IsAboard(uiWho) || mcMeetings.IsOnStair(uiWho) || mcLifts.IsInCar(uiWho) || IsClimbing(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Getting on or off, or on their way from one stop to the next, as there's no way off until it stands at one.  Whoever has gone up to a
// platform doesn't think better of it either, nor anybody who's got as far as what they drive, or drives a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAboard(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (mcCompany.IsBeside(uiWho))
	{
		return IsAboard(psWalker->uiBeside);
	}
	return psWalker->bDrives || psWalker->bLeaves || (psWalker->uiLeg == WK_GettingOn) || (psWalker->uiLeg == WK_GettingOff) || mcDriving.IsAtVehicle(psWalker) || mcRiding.IsOnPlatform(psWalker) || ((psWalker->uiLeg == WK_Riding) && !mpcRoutes->GetRides()->GetVehicles()->IsStanding(psWalker->uiRide));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever hasn't been on their way this tick is there, and sets off from just there if it's before the next.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StandAt(uint16 uiWho, SInt32Vec3 sFeet, int32 iStorey)
{
	if (IsWalking(uiWho) || (Get(uiWho)->iStopped == miTick))
	{
		return;
	}
	Put(Get(uiWho), sFeet);
	Get(uiWho)->iStorey = (int16)iStorey;
	Get(uiWho)->iStopped = miTick;
}


//////////////////////////////////////////////////////////////////////////
//
// They stand in the street at sFrom, with no leg of a route yet, for whoever gives them one that isn't looked for.
//
//////////////////////////////////////////////////////////////////////////
SCityWalker* CCityWalkers::MakeReady(uint16 uiWho, SPlace sFrom, SPlace sGoal)
{
	SCityWalker*	psWalker;

	Stop(uiWho);
	psWalker = Get(uiWho);
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sGoal;
	psWalker->sPlace = GetPaths()->GetRoom()->GetSpot(GetPlaceCell(sFrom), psWalker->sKeep);
	psWalker->uiWalked = 0;
	psWalker->iHidden = 0;
	psWalker->iStorey = 0;
	psWalker->bGoingOn = false;
	psWalker->bRunning = false;
	psWalker->bStill = false;
	psWalker->uiPaceMost = 0;
	psWalker->uiRide = CITY_NONE;
	psWalker->uiStep = 0;
	AddWalking(uiWho);
	return psWalker;
}


//////////////////////////////////////////////////////////////////////////
//
// They set off when it's their turn to have a way found, in place of anywhere else they were going.  Whoever was walking until
// now does it from just where they are, and not from the middle of the fine cell or the game cell that's in.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Start(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sFine;

	Stop(uiWho);
	psWalker = Get(uiWho);
	sFine = GetPlaceFine(sFrom);
	psWalker->bGoingOn = (psWalker->iStopped == miTick) && (psWalker->iStorey == GetPlaceStorey(sFrom)) &&
		(((abs(psWalker->GetLine().x / WALK_UNITS - sFine.x) <= GOING_ON_FAR) && (abs(psWalker->GetLine().y / WALK_UNITS - sFine.y) <= GOING_ON_FAR)) || IsLineInRoad(psWalker) || IsLineOnStair(psWalker));
	psWalker->sFrom = sFrom;
	psWalker->sGoal = sTo;
	psWalker->uiLeg = WK_Waiting;
	psWalker->bVia = false;
	psWalker->bClimbs = false;
	psWalker->iHidden = 0;
	psWalker->uiWalked = psWalker->bGoingOn ? psWalker->uiWalked : 0;
	psWalker->uiStood = psWalker->bGoingOn ? psWalker->uiStood : (uint16)0;
	psWalker->uiWaited = 0;
	psWalker->uiKnocks = CITY_NONE;
	psWalker->uiKnocked = 0;
	psWalker->bStranger = false;
	psWalker->sPassing.EndMeeting();
	mcRoadside.End(psWalker);		//Their new way takes them up from it.
	psWalker->uiPaceMost = 0;
	psWalker->bStill = false;
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	AddWalking(uiWho);
	mauiWaiting.Add(&uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// How far they go in a tick, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetPace(SCityWalker* psWalker)
{
	if ((psWalker->uiPaceMost != 0) && !mcRoadside.DoesRun(psWalker))
	{
		return Lesser(psWalker->uiPaceMost, psWalker->uiPace);
	}
	return GetPaceAlone(psWalker);
}
int32 CCityWalkers::GetPaceAlone(SCityWalker* psWalker)
{
	if (!mcRoadside.DoesRun(psWalker))
	{
		return psWalker->uiPace;
	}
	return (mcRoadside.IsUrgent(psWalker) || (psWalker->uiHaste != HA_Jog)) ? psWalker->uiPace * RUN_FASTER : psWalker->uiPace * JOG_PERCENT / 100;
}
void CCityWalkers::SetRunning(uint16 uiWho, bool bRunning) { Get(uiWho)->bRunning = bRunning; }
void CCityWalkers::SetShuns(uint16 uiWho, uint8 uiShuns) { Get(uiWho)->uiShuns = uiShuns; }
void CCityWalkers::SetGoods(uint16 uiWho, bool bGoods) { Get(uiWho)->bGoods = bGoods; }
bool CCityWalkers::IsStill(uint16 uiWho) { return IsWalking(uiWho) && Get(uiWho)->bStill; }
void CCityWalkers::FaceWhat(uint16 uiWho, SInt32Vec3 sPlace) { FaceTo(Get(uiWho), sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// They stand where they are until they're told otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetStill(uint16 uiWho, bool bStill)
{
	if (Get(uiWho)->bStill && !bStill)
	{
		Face(Get(uiWho));
	}
	if (!Get(uiWho)->bStill && bStill)
	{
		Get(uiWho)->uiStood = (uint16)Greater((int32)Get(uiWho)->uiStood, 1);		//They've stopped, and look at it from now on.
	}
	Get(uiWho)->bStill = bStill;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever sets off again waits behind those who've been waiting, and not where they were.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LeaveQueue(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < mauiWaiting.NumElements(); ui++)
	{
		if (*mauiWaiting.Get(ui) == uiWho)
		{
			mauiWaiting.RemoveAt(ui);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Stop(uint16 uiWho)
{
	SCityWalker*	psWalker;
	size			ui;

	if (!IsWalking(uiWho))
	{
		return;
	}
	psWalker = Get(uiWho);
	if (psWalker->uiLeg == WK_Waiting)
	{
		LeaveQueue(uiWho);
	}
	if ((psWalker->uiLeg == WK_GettingOn) || (psWalker->uiLeg == WK_Riding))
	{
		mpcRoutes->GetRides()->GetVehicles()->GetOff(psWalker->uiRide, psWalker->uiParty);
	}
	mcDriving.Leave(psWalker);
	if (IsOnFoot(psWalker) || (mcCompany.IsBeside(uiWho) && !psWalker->bUnseen))
	{
		psWalker->iStopped = miTick;
	}
	if (mcCompany.IsBeside(uiWho))
	{
		Get(psWalker->uiBeside)->uiPaceMost = 0;
		psWalker->uiBeside = PASS_NONE;
		psWalker->bUnseen = false;
	}
	psWalker->uiLeg = WK_None;
	psWalker->bDrives = false;
	psWalker->bOnDuty = false;
	psWalker->bLeaves = false;
	psWalker->bDozes = false;
	psWalker->uiTicket = TKT_Paid;
	psWalker->asRoute.ReInit();
	psWalker->uiRoute = 0;
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		if (*mauiWalking.Get(ui) == uiWho)
		{
			mauiWalking.RemoveAt(ui, false);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsThere(SCityWalker* psWalker) { return psWalker->uiRoute >= psWalker->asRoute.NumElements(); }
bool CCityWalkers::IsOnFoot(SCityWalker* psWalker) { return ((psWalker->uiLeg == WK_Indoors) || (psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Over)) && (psWalker->iHidden == 0); }
bool CCityWalkers::IsGoingOn(SCityWalker* psWalker) { return (psWalker->uiRoute > 0) ? (IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Climbing)) : psWalker->bGoingOn; }
uint16 CCityWalkers::GetWho(SCityWalker* psWalker) { return (uint16)(psWalker - masWalkers.Get(0)); }


//////////////////////////////////////////////////////////////////////////
//
// Finds the way.  Whoever runs has no time for a car, unless driving is what they do or it's there for them to get away in.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Begin(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (psWalker->bVia || psWalker->bClimbs)
	{
		if (psWalker->bClimbs)
		{
			PlanClimb(psWalker);
		}
		else
		{
			PlanRound(psWalker);
		}
		StartLeg(psWalker, 0);
		return;
	}
	mpcRoutes->Plan(&psWalker->asRoute, psWalker->sFrom, psWalker->sGoal, psWalker->bNoRides, psWalker->bRunning ? WALK_CELL_TICKS / RUN_FASTER : WALK_CELL_TICKS, !psWalker->bGoods);
	if ((mpcDrives != NULL) && (!psWalker->bRunning || mpcDrives->IsAtWheel(uiWho) || mpcDrives->HasGetaway(uiWho)))
	{
		mcDriving.DriveInstead(psWalker);
	}
	StartLeg(psWalker, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The next part of the trip, or its end.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartLeg(SCityWalker* psWalker, uint16 uiRoute)
{
	SRouteLeg*	psLeg;

	psWalker->uiRoute = uiRoute;
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->sPassing.uiState = PS_None;
	psWalker->sLift.uiState = LR_None;
	psWalker->sLift.uiTicks = 0;
	mcRoadside.End(psWalker);
	if (IsThere(psWalker))
	{
		psWalker->iHidden = 0;
		return;
	}
	psLeg = psWalker->GetLeg();
	switch (psLeg->uiKind)
	{
	case RL_Indoors:
		StartIndoors(psWalker, psLeg->sFrom, psLeg->sTo);
		return;
	case RL_Over:
		StartOver(psWalker);
		return;
	case RL_Climb:
		StartClimb(psWalker);
		return;
	case RL_Escape:
		StartEscape(psWalker);
		return;
	case RL_Ride:
		mcRiding.Start(psWalker);
		return;
	case RL_Drive:
		mcDriving.Start(psWalker);
		return;
	default:
		StartStreet(psWalker);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're at the end of the leg that they're on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::NextLeg(SCityWalker* psWalker) { StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1)); }


//////////////////////////////////////////////////////////////////////////
//
// They're out of sight for the whole of the leg, which has to take a tick at least: it's when the last one's over that they go on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Hide(SCityWalker* psWalker, int32 iTicks)
{
	psWalker->uiLeg = WK_Hidden;
	psWalker->iHidden = Greater(iTicks, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Through a building.  Someone who has been walking goes on to where it begins from where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo)
{
	SIndoorStep	sStep;
	SInt32Vec2	sFine;
	bool		bOnFoot;

	bOnFoot = IsGoingOn(psWalker);
	if ((!IsShown(sFrom) && !IsShown(sTo)) || !mpcWays->FindWay(&psWalker->asIndoors, sFrom, sTo, psWalker->bGoods))
	{
		Hide(psWalker, GetHiddenTicks(psWalker, sFrom, sTo));
		return;
	}
	if (bOnFoot)
	{
		sStep = MakeFootStep(sFrom);
		psWalker->asIndoors.InsertAt(&sStep, 0);
	}
	else
	{
		sFine = GetPlaceFine(sFrom);
		Put(psWalker, GetFineMiddle(sFine, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(sFrom))));
	}
	psWalker->uiLeg = WK_Indoors;
	psWalker->iStorey = (int16)GetPlaceStorey(sFrom);
	psWalker->iHidden = 0;
	if (psWalker->asIndoors.IsEmpty())
	{
		NextLeg(psWalker);
		return;
	}
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// How long it takes through a building where nobody's looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo) { return mpcWays->GetFar(sFrom, sTo) * WALK_UNITS / GetPaceAlone(psWalker) + 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's out of sight in a building that has come to be watched is seen as far through it as they'd have got.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindHidden(void)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	uint16			uiWho;
	size			ui;
	int32			iTicks;

	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		psWalker = Get(uiWho);
		if ((psWalker->uiLeg != WK_Hidden) || IsThere(psWalker) || (psWalker->GetLeg()->uiKind != RL_Indoors))	//Whoever's there has no leg any more.
		{
			continue;
		}
		psLeg = psWalker->GetLeg();
		if (!IsShown(psLeg->sFrom) && !IsShown(psLeg->sTo))
		{
			continue;
		}
		iTicks = GetHiddenTicks(psWalker, psLeg->sFrom, psLeg->sTo) - psWalker->iHidden;
		StartIndoors(psWalker, psLeg->sFrom, psLeg->sTo);
		if (psWalker->uiLeg == WK_Hidden)
		{
			Hide(psWalker, psWalker->iHidden - iTicks);		//There's no way to be seen on.
		}
		else
		{
			Advance(uiWho, iTicks);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a walkway or through a bridge, in sight if one of its ends is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartOver(SCityWalker* psWalker)
{
	SRouteLeg*		psLeg;
	SRouteCrossing*	psCrossing;
	SInt32Vec2		sFine;

	psLeg = psWalker->GetLeg();
	psCrossing = mpcRoutes->GetCrossing(psLeg->uiCrossing);
	if (!IsShown(psLeg->sFrom) && !IsShown(psLeg->sTo))
	{
		Hide(psWalker, GetCrossingWidth(&psCrossing->sCrossing) * TRAFFIC_CELL / GetPace(psWalker) + 1);
		return;
	}
	if (!IsOnFoot(psWalker))
	{
		sFine = GetPlaceFine(psLeg->sFrom);
		Put(psWalker, GetFineMiddle(sFine, mpcWays->GetFloorHeight(sFine, GetPlaceStorey(psLeg->sFrom))));
	}
	psWalker->uiLeg = WK_Over;
	psWalker->iStorey = psCrossing->sCrossing.uiStorey;
	psWalker->iHidden = 0;
	psWalker->sNext = mcWayRooms.GetStepSpot(psWalker, psWalker->uiStep);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone for whom there's no way gets there all the same, unseen.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartStreet(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	bool		bOnFoot;

	psLeg = psWalker->GetLeg();
	if (!mpcPaths->FindWay(&psWalker->asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo), psWalker->uiShuns))
	{
		psWalker->asWay.ReInit();
		Hide(psWalker, NO_WAY_TICKS);
		return;
	}
	bOnFoot = IsGoingOn(psWalker) || ((psWalker->uiRoute > 0) && ((psWalker->uiLeg == WK_GettingOff) || (psWalker->uiLeg == WK_FromVehicle)));
	LayWay(psWalker, (psWalker->uiRoute == 0) && bOnFoot);
	if (!bOnFoot)
	{
		Put(psWalker, psWalker->sNext);
	}
	psWalker->uiLeg = WK_Street;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Its game cells are found: which of them they walk to in straight lines, and the first.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LayWay(SCityWalker* psWalker, bool bSkipFirst)
{
	psWalker->uiKerb = WB_Unknown;
	if (bSkipFirst && (psWalker->asWay.NumElements() > 1) && !mcWayRooms.IsInTraffic(*psWalker->asWay.Get(1)) && !IsLineInRoad(psWalker))
	{
		psWalker->asWay.RemoveAt(0);	//Not back to where the game cell they're in is walked through.
	}
	mcRoadside.CutAcross(psWalker);
	mcWayRooms.Straighten(psWalker);
	psWalker->sNext = mcWayRooms.GetStreetSpot(psWalker, 0);
	psWalker->sPassing.bRoadRuns = IsLineInRoad(psWalker);		//They get off the road first, if that's where they thought better of it.
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells along the streets to the end of this part of the trip.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetWayLeft(SCityWalker* psWalker)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sTo;
	size		ui;
	int32		iFar;

	sAt = GetWalkCell(psWalker->sPlace);
	iFar = 0;
	for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
	{
		sTo = *psWalker->asWay.Get(ui);
		iFar += GetCellsApart(sTo, sAt);
		sAt = sTo;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Turns off along the streets so as not to go by trouble that's marked.  False if there's no such way, or it's a lot longer, and they
// go on as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoAnotherWay(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	SInt32Vec2		sCell;
	size			ui;

	psWalker = Get(uiWho);
	sCell = GetWalkCell(psWalker->sPlace);
	if (!IsOnFoot(psWalker) || (psWalker->uiLeg != WK_Street) || !mpcPaths->IsWalkable(sCell.x, sCell.y) || ((mpcTraffic != NULL) && mpcTraffic->GetNetwork()->IsOnCrossing(sCell)))
	{
		return false;
	}
	psLeg = psWalker->GetLeg();
	if (!mpcPaths->FindWay(&masOther, sCell, GetPlaceCell(psLeg->sTo), (psWalker->uiShuns != 0) ? psWalker->uiShuns : (uint8)SHUNS_MARKED) || ((int32)masOther.NumElements() > GetWayLeft(psWalker) + OTHER_WAY_MOST))
	{
		return false;
	}
	for (ui = 1; ui < masOther.NumElements(); ui++)
	{
		if (mpcPaths->IsMarked(*masOther.Get(ui)))
		{
			return false;
		}
	}
	TakeWay(psWalker, sCell, &masOther);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On along pasWay from where they are, in sCell.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeWay(SCityWalker* psWalker, SInt32Vec2 sCell, CArrayTemplate<SInt32Vec2>* pasWay)
{
	psWalker->GetLeg()->sFrom = GetStreetPlace(sCell);
	psWalker->asWay.ReInit();
	psWalker->asWay.InsertArrayAfterEnd(pasWay);
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->uiRoom = 0;
	psWalker->sPassing.uiState = PS_None;
	LayWay(psWalker, true);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, by every game cell that's in it, as a straight line past one may lead into whoever they go round.  They leave whatever line they were beside
// where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeDetour(SCityWalker* psWalker, CArrayTemplate<SInt32Vec2>* pasWay)
{
	psWalker->GetLeg()->sFrom = GetStreetPlace(GetWalkCell(psWalker->sPlace));
	psWalker->asWay.ReInit();
	psWalker->asWay.InsertArrayAfterEnd(pasWay);
	psWalker->uiStep = 0;
	psWalker->uiKerb = WB_Unknown;
	psWalker->asRoom.ReInit();
	psWalker->uiRoom = 0;
	psWalker->sPassing.uiHeldBy = PASS_NONE;		//How long they've been held up is kept until they're on their way, in case they don't get far.
	psWalker->sPassing.sAside.Init(0, 0);
	psWalker->sPassing.bRoadRuns = false;
	psWalker->sNext = mcWayRooms.GetStreetSpot(psWalker, 0);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Along pasRound from where they are, instead of the way that they were on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeRound(SCityWalker* psWalker, SPlace sFrom, CArrayTemplate<SIndoorStep>* pasRound)
{
	SIndoorStep	sStep;

	sStep = MakeFootStep(sFrom);
	psWalker->asIndoors.ReInit();
	psWalker->asIndoors.Add(&sStep);
	psWalker->asIndoors.InsertArrayAfterEnd(pasRound);
	psWalker->GetLeg()->sFrom = sFrom;
	psWalker->iStorey = sStep.iStorey;
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->sPassing.EndMeeting();
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	psWalker->sLift.uiState = LR_None;
	psWalker->sLift.uiTicks = 0;
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't get on by the stairs goes out by a fire escape, if there's one for them.  Nobody takes goods down one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::LeaveByEscape(SCityWalker* psWalker, SPlace sFrom)
{
	if (psWalker->bGoods || !mpcRoutes->LeaveByEscape(&psWalker->asRoute, psWalker->uiRoute, sFrom))
	{
		return false;
	}
	psWalker->sPassing.EndMeeting();
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	StartLeg(psWalker, psWalker->uiRoute);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's left of the street or the building they're in takes them within so many WALK_UNITS of a place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsWayNear(uint16 uiWho, SInt32Vec3 sPlace, int32 iFar)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sAt;
	SInt32Vec3		sTo;
	SInt32Vec2		sCell;
	size			ui;
	int32			iSteps;
	int32			i;

	psWalker = Get(uiWho);
	if (!IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Over))
	{
		return false;
	}
	sAt = psWalker->sPlace;
	for (ui = psWalker->uiStep; ui < mcWayRooms.NumSteps(psWalker); ui++)
	{
		if (psWalker->uiLeg == WK_Street)
		{
			sCell = *psWalker->asWay.Get(ui);
			sTo.Init(sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2, sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2, 0);
		}
		else if (psWalker->asIndoors.Get(ui)->iStorey == psWalker->iStorey)
		{
			sTo = GetFineMiddle(psWalker->asIndoors.Get(ui)->sPlace, psWalker->sPlace.z);
		}
		else
		{
			return false;
		}
		iSteps = GetWalkFar(sTo, sAt) / (TRAFFIC_CELL / 2) + 1;
		for (i = 1; i <= iSteps; i++)
		{
			if (GetWalkFar(SInt32Vec3(sAt.x + (sTo.x - sAt.x) * i / iSteps, sAt.y + (sTo.y - sAt.y) * i / iSteps, sAt.z), sPlace) <= iFar)
			{
				return true;
			}
		}
		sAt = sTo;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The way they're walking, and not the way they step aside.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Face(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;

	sLine = psWalker->GetLine();
	FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + psWalker->sNext.x - sLine.x, psWalker->sPlace.y + psWalker->sNext.y - sLine.y, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a way that isn't nowhere is within 21 degrees of a heading.  15 is as far as it may be from the nearest one.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNearHeading(uint8 uiHeading, int32 iX, int32 iY)
{
	SInt32Vec2	sForward;
	int64		iAlong;
	int64		iLong;

	sForward = GetMoverForward(uiHeading);
	iAlong = (int64)iX * sForward.x + (int64)iY * sForward.y;
	iLong = ((int64)iX * iX + (int64)iY * iY) * MOVER_FORWARD_ONE * MOVER_FORWARD_ONE;
	return (iAlong > 0) && (iAlong * iAlong * 100 >= iLong * HEADING_KEPT);
}


//////////////////////////////////////////////////////////////////////////
//
// Towards somewhere.  They turn as seldom as they can: a way that's nearly as much along as across doesn't turn them.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FaceTo(SCityWalker* psWalker, SInt32Vec3 sPlace)
{
	int32	iX;
	int32	iY;
	bool	bAlongX;

	iX = sPlace.x - psWalker->sPlace.x;
	iY = sPlace.y - psWalker->sPlace.y;
	if ((iX == 0) && (iY == 0))
	{
		return;
	}
	if (IsAlongX(psWalker->uiFacing))
	{
		bAlongX = abs(iX) * FACE_KEPT >= abs(iY) * (FACE_KEPT - 1);
	}
	else
	{
		bAlongX = abs(iX) * (FACE_KEPT - 1) > abs(iY) * FACE_KEPT;
	}
	psWalker->uiFacing = (uint8)GetSideOn(bAlongX, (bAlongX ? iX : iY) < 0);
	if (!IsNearHeading(psWalker->uiHeading, iX, iY))
	{
		psWalker->uiHeading = GetNearestHeading(iX, iY);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of the four sides, and square to it: at the door of a car, up a ladder, or at a stop.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetSide(SCityWalker* psWalker, uint8 uiSide)
{
	psWalker->uiFacing = uiSide;
	psWalker->uiHeading = (uint8)(uiSide * VEHICLE_HEADINGS_A_SIDE);
}
void CCityWalkers::FaceSquare(SCityWalker* psWalker, SInt32Vec3 sPlace)
{
	FaceTo(psWalker, sPlace);
	SetSide(psWalker, psWalker->uiFacing);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of turning to the way that they're to be drawn facing, by whichever way round is the shorter.  Whoever can't be seen, or
// was put where they are, is round already.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TurnOn(SCityWalker* psWalker)
{
	int32	iRound;
	int32	iTo;

	if ((psWalker->uiTurned == HEADING_NONE) || (psWalker->iHidden > 0) || psWalker->bUnseen)
	{
		psWalker->uiTurned = psWalker->uiHeading;
		return;
	}
	iTo = psWalker->uiHeading;
	if (psWalker->sPassing.uiShoulder > 0)
	{
		iTo = (iTo + HEADINGS_SIDEWAYS) % VEHICLE_HEADINGS;		//As everybody keeps to their left, they pass face to face.
	}
	iRound = (iTo + VEHICLE_HEADINGS - psWalker->uiTurned) % VEHICLE_HEADINGS;
	if ((iRound == 0) || ((miTick % TURN_TICKS != 0) && !mcRoadside.DoesRun(psWalker)))
	{
		return;
	}
	psWalker->uiTurned = (uint8)((psWalker->uiTurned + ((iRound <= VEHICLE_HEADINGS / 2) ? 1 : VEHICLE_HEADINGS - 1)) % VEHICLE_HEADINGS);
}


//////////////////////////////////////////////////////////////////////////
//
// The way that somebody who's walking is drawn facing now, of VEHICLE_HEADINGS.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWalkers::GetHeadingShown(uint16 uiWho) { return (Get(uiWho)->uiTurned != HEADING_NONE) ? Get(uiWho)->uiTurned : Get(uiWho)->uiHeading; }


//////////////////////////////////////////////////////////////////////////
//
// To the step that uiStep is.  In the lift they're out of sight.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeIndoorStep(SCityWalker* psWalker)
{
	SIndoorStep*	psStep;

	psStep = psWalker->asIndoors.Get(psWalker->uiStep);
	psWalker->sNext = mcWayRooms.GetStepSpot(psWalker, psWalker->uiStep);
	if (psStep->bLift)
	{
		if (psWalker->sLift.uiState == LR_Coming)
		{
			psWalker->iHidden = 1;		//Until its car's there.
			psWalker->sLift.uiState = LR_GettingIn;
			psWalker->sLift.uiTicks = 0;
		}
		else
		{
			psWalker->iHidden = INDOOR_LIFT_TICKS + INDOOR_LIFT_STOREY * abs(psStep->iStorey - psWalker->iStorey);
		}
		Put(psWalker, psWalker->sNext);
	}
	psWalker->iStorey = psStep->iStorey;
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// What comes after the place they've got to.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeStep(SCityWalker* psWalker)
{
	psWalker->uiStep++;
	psWalker->uiRoom = mcWayRooms.GetLastOf(psWalker, psWalker->uiStep);
	if (psWalker->uiStep >= mcWayRooms.NumSteps(psWalker))
	{
		NextLeg(psWalker);
	}
	else if (psWalker->uiLeg == WK_Indoors)
	{
		TakeIndoorStep(psWalker);
	}
	else
	{
		psWalker->sNext = mcWayRooms.GetStepSpot(psWalker, psWalker->uiStep);
		if ((psWalker->uiLeg == WK_Street) && (psWalker->sPassing.uiRoadside == RO_None))
		{
			psWalker->sPassing.bRoadRuns = mcRoadside.RunsOver(psWalker);
		}
		Face(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the way by as much as iPace.  A step to one side is made with the step on, so a distance is the longer of the two
// ways.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Walk(SCityWalker* psWalker, int32 iPace)
{
	while ((iPace > 0) && !IsThere(psWalker) && IsOnFoot(psWalker))
	{
		iPace = Step(psWalker, iPace);
		if ((iPace < 0) || mcRoadside.WaitAtKerb(psWalker))
		{
			return;
		}
		TakeStep(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So much of a length as iFar is of iWhole.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPart(int32 iLength, int32 iFar, int32 iWhole) { return (int32)((int64)iLength * iFar / iWhole); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're still on the straight line that they set out along to sNext.  Each step's worked out from where it began, as
// little bits lost at every step would have them bow away from it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsOnLine(SCityWalker* psWalker, SInt32Vec3 sLine)
{
	SInt32Vec3	sWhole;
	int32		iFar;
	int32		iWhole;

	sWhole.Init(psWalker->sNext.x - psWalker->sLineFrom.x, psWalker->sNext.y - psWalker->sLineFrom.y, psWalker->sNext.z - psWalker->sLineFrom.z);
	iWhole = Greater(abs(sWhole.x), abs(sWhole.y));
	iFar = GetWalkFar(psWalker->sNext, sLine);
	return (psWalker->sLineTo.x == psWalker->sNext.x) && (psWalker->sLineTo.y == psWalker->sNext.y) && (psWalker->sLineTo.z == psWalker->sNext.z) && (iWhole >= iFar) && (iFar > 0) &&
		(abs(psWalker->sNext.x - GetPart(sWhole.x, iFar, iWhole) - sLine.x) <= 1) && (abs(psWalker->sNext.y - GetPart(sWhole.y, iFar, iWhole) - sLine.y) <= 1) && (abs(psWalker->sNext.z - GetPart(sWhole.z, iFar, iWhole) - sLine.z) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How high the feet are of somebody in the street.  On the way to or from a bank's steps they're on whichever of them is there, and not on the straight
// line between the two places.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetFeetHigh(SCityWalker* psWalker)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iRise;

	sFrom = GetWalkCell(psWalker->sLineFrom);
	sTo = GetWalkCell(psWalker->sNext);
	if ((psWalker->uiLeg != WK_Street) || (psWalker->sNext.z == psWalker->sPlace.z) || ((mpcPaths->GetStepsUp(sFrom.x, sFrom.y, &iRise) == CS_Max) && (mpcPaths->GetStepsUp(sTo.x, sTo.y, &iRise) == CS_Max)))
	{
		return psWalker->sPlace.z;
	}
	return mpcPaths->GetRoom()->GetSurface(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// Towards sNext.  Returns how much of iPace is left when they're there, or -1 if they aren't yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::Step(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec3	sLine;
	SInt32Vec3	sLeft;
	SInt32Vec2	sAside;
	int32		iFar;
	int32		iWhole;

	sLine = psWalker->GetLine();
	sAside = psWalker->sPassing.sAside;
	sLeft.Init(psWalker->sNext.x - sLine.x, psWalker->sNext.y - sLine.y, psWalker->sNext.z - sLine.z);
	iFar = Greater(abs(sLeft.x), abs(sLeft.y));
	if (iFar <= iPace)
	{
		psWalker->sPlace.Init(psWalker->sNext.x + sAside.x, psWalker->sNext.y + sAside.y, psWalker->sNext.z);
		psWalker->uiWalked += (uint32)iFar;
		return iPace - iFar;
	}
	if (!IsOnLine(psWalker, sLine))
	{
		psWalker->sLineFrom = sLine;
		psWalker->sLineTo = psWalker->sNext;
	}
	sLeft.Init(psWalker->sNext.x - psWalker->sLineFrom.x, psWalker->sNext.y - psWalker->sLineFrom.y, psWalker->sNext.z - psWalker->sLineFrom.z);
	iWhole = Greater(abs(sLeft.x), abs(sLeft.y));
	iFar -= iPace;
	psWalker->sPlace.Init(psWalker->sNext.x - GetPart(sLeft.x, iFar, iWhole) + sAside.x, psWalker->sNext.y - GetPart(sLeft.y, iFar, iWhole) + sAside.y, psWalker->sNext.z - GetPart(sLeft.z, iFar, iWhole));
	psWalker->uiWalked += (uint32)iPace;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has just been started has been on their way for so long already.  True if they're there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Advance(uint16 uiWho, int32 iTicks) { return AdvanceBy(Get(uiWho), iTicks, false); }


//////////////////////////////////////////////////////////////////////////
//
// So many ticks of their way.  Among others, those who are seen look before they walk: whoever nobody has found those near them
// for yet stays where they are, and nobody steps out of a lift into somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers)
{
	uint16	uiWho;
	int32	iSkip;

	uiWho = GetWho(psWalker);
	if (mcCompany.IsBeside(uiWho))
	{
		return false;
	}
	if (psWalker->uiLeg == WK_Waiting)
	{
		Begin(uiWho);
	}
	while ((iTicks > 0) && !IsThere(psWalker))
	{
		if (mcRiding.IsOnRide(psWalker) && (iTicks > 1))
		{
			iTicks -= mcRiding.Skip(psWalker, iTicks);
		}
		else if (mcRiding.IsOnRide(psWalker))
		{
			mcRiding.Ride(psWalker);
			iTicks--;
		}
		else if (mcDriving.IsAtVehicle(psWalker) && (iTicks > 1))
		{
			iTicks -= mcDriving.Skip(psWalker, iTicks);
		}
		else if (mcDriving.IsAtVehicle(psWalker))
		{
			mcDriving.Drive(psWalker);
			iTicks--;
		}
		else if (psWalker->uiLeg == WK_Climbing)
		{
			Climb(psWalker);
			iTicks--;
		}
		else if (bAmongOthers && mcLifts.IsInCar(uiWho))
		{
			mcLifts.Ride(psWalker);
			iTicks--;
		}
		else if (psWalker->iHidden > 0)
		{
			iSkip = Lesser(psWalker->iHidden, iTicks);
			psWalker->iHidden -= iSkip;
			iTicks -= iSkip;
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Indoors) && bAmongOthers && !mcLifts.StepOut(psWalker))
			{
				psWalker->iHidden = 1;
			}
			if ((psWalker->iHidden == 0) && (psWalker->uiLeg == WK_Hidden))
			{
				NextLeg(psWalker);
			}
		}
		else
		{
			if (!bAmongOthers || !IsWatched(psWalker) || mcPassing.IsWalker(uiWho))
			{
				mcMeetings.WalkAmong(psWalker);
			}
			iTicks--;
		}
	}
	return IsThere(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second of walking.  Those who've got to where they were going are put in pauiArrived, and walk no
// more.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Tick(CArrayTemplate<uint16>* pauiArrived)
{
	SCityWalker*	psWalker;
	uint32			uiWalked;
	uint16			uiWho;
	size			ui;
	int32			iWays;
	bool			bThere;

	pauiArrived->ReInit();
	miTick++;
	iWays = 0;
	for (ui = 0; (ui < mauiWaiting.NumElements()) && (iWays < WALKER_WAYS_EACH_TICK); ui++)
	{
		uiWho = *mauiWaiting.Get(ui);
		if (Get(uiWho)->uiLeg == WK_Waiting)
		{
			Begin(uiWho);
			iWays++;
		}
	}
	mauiWaiting.RemoveRange(0, ui);

	mcMeetings.Forget();
	mcRoadside.Forget();
	mcRiding.Forget();
	if (miTick % PASS_LOOK_TICKS == 0)
	{
		mcMeetings.LookAhead();
	}
	if (!IsAnyShown())
	{
		ShareAmong(mpcThreads, ShareAlone, this, mauiWalking.NumElements(), WALKERS_EACH);
	}
	for (ui = mauiWalking.NumElements(); ui > 0; ui--)
	{
		uiWho = *mauiWalking.Get(ui - 1);
		if (*mauiGone.Get(uiWho) != 0)
		{
			*mauiGone.Get(uiWho) = 0;
			continue;
		}
		psWalker = Get(uiWho);
		uiWalked = psWalker->uiWalked;
		bThere = (psWalker->uiLeg != WK_Waiting) && AdvanceBy(psWalker, 1, true);
		EndTick(psWalker, uiWalked);
		if ((psWalker->uiStood == CUT_WAIT) && (psWalker->uiLeg == WK_Street) && mcRoadside.IsAtCut(psWalker))
		{
			mcRoadside.GoByCrossing(psWalker);
		}
		if (bThere)
		{
			Settle(psWalker);
			psWalker->uiLeg = WK_None;
			mauiWalking.RemoveAt(ui - 1, false);
			pauiArrived->Add(&uiWho);
		}
	}
	mcCompany.Pass();

	mcLifts.Tick();
	TellTraffic();
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've stood, their breath and which way they're drawn facing, after a tick.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::EndTick(SCityWalker* psWalker, uint32 uiWalked)
{
	psWalker->uiStood = (uint16)((psWalker->uiWalked != uiWalked) ? 0 : Lesser(psWalker->uiStood + 1, STOOD_MOST));
	PassBreath(psWalker);
	TurnOn(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Where nobody's looking most people only go on along the step they're at, whatever anybody else does, or only stay out of sight.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::ShareAlone(void* pvWalkers, size uiFrom, size uiEnd)
{
	CCityWalkers*	pcWalkers;
	uint16			uiWho;
	size			ui;

	pcWalkers = (CCityWalkers*)pvWalkers;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		uiWho = *pcWalkers->mauiWalking.Get(ui);
		*pcWalkers->mauiGone.Get(uiWho) = pcWalkers->GoAlone(pcWalkers->Get(uiWho)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of somebody's, as AdvanceBy and WalkAmong would have it, if nobody else and nothing that's shared has a part in it.  It returns false
// and changes nothing if it isn't as simple as that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoAlone(SCityWalker* psWalker)
{
	int32	iPace;

	if (((psWalker->uiLeg != WK_Street) && (psWalker->uiLeg != WK_Indoors)) || IsThere(psWalker))
	{
		return false;
	}
	if (psWalker->iHidden > 0)
	{
		if ((psWalker->uiLeg != WK_Indoors) || (psWalker->iHidden == 1) || mcLifts.IsInCar(GetWho(psWalker)))
		{
			return false;
		}
		psWalker->iHidden--;
		EndTick(psWalker, psWalker->uiWalked);
		return true;
	}

	iPace = GetPace(psWalker);
	if ((iPace <= 0) || psWalker->bStill || (psWalker->sPassing.sAside.x != 0) || (psWalker->sPassing.sAside.y != 0) || (GetLongerWay(GetFlat(psWalker->sNext), GetFlat(psWalker->sPlace)) <= iPace) || mcRoadside.IsUrgent(psWalker) || mcPassing.IsWalker(GetWho(psWalker)) || mcRoadside.IsBeforeVehicle(psWalker))
	{
		return false;
	}
	psWalker->sPassing.uiState = PS_None;
	psWalker->sPassing.uiEase = PASS_EASE_WHOLE;
	psWalker->sPassing.uiHeld = 0;
	psWalker->sLift.uiState = LR_None;
	psWalker->sLift.uiTicks = 0;
	Step(psWalker, iPace);
	EndTick(psWalker, psWalker->uiWalked - (uint32)iPace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone who's on their way is as behaviour has it, somewhere they could set off from again.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityWalkers::GetPlace(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SPlace			sPlace;
	size			ui;

	psWalker = Get(uiWho);
	if (mcCompany.IsBeside(uiWho) && IsWalking(psWalker->uiBeside))
	{
		sPlace = GetLinePlace(psWalker);
		if (!psWalker->bUnseen && (GetPassFar(psWalker->GetLine(), Get(psWalker->uiBeside)->GetLine()) > BESIDE_CATCH) && (mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL) || mpcWays->GetFloors()->CanStand(sPlace)))
		{
			return sPlace;		//They haven't caught up yet.
		}
		return GetPlace(psWalker->uiBeside);
	}
	if ((psWalker->uiLeg == WK_Street) && IsLineInRoad(psWalker))
	{
		for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
		{
			if (!mcWayRooms.IsInTraffic(*psWalker->asWay.Get(ui)))
			{
				return GetStreetPlace(*psWalker->asWay.Get(ui));		//As good as over the road.
			}
		}
	}
	if ((psWalker->uiLeg == WK_Street) || (psWalker->uiLeg == WK_Indoors))
	{
		sPlace = GetLinePlace(psWalker);
		if ((psWalker->uiLeg == WK_Street) || CanSetOffFrom(sPlace) || FindOffStair(psWalker, &sPlace))
		{
			return sPlace;
		}
	}
	if ((psWalker->uiLeg == WK_AtStop) && !mcRiding.IsOnPlatform(psWalker) && mpcPaths->IsWalkable(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL))
	{
		return GetStreetPlace(GetWalkCell(psWalker->sPlace));
	}
	if (psWalker->bDrives)
	{
		return psWalker->sGoal;
	}
	if (psWalker->uiLeg == WK_Riding)
	{
		return GetStreetPlace(mpcRoutes->GetRides()->GetVehicles()->GetLastStop(psWalker->GetLeg()->uiLine, psWalker->uiRide, psWalker->GetLeg()->uiCall));
	}
	if ((psWalker->uiLeg == WK_FromVehicle) || ((psWalker->uiLeg == WK_Driving) && mpcDrives->IsUnderWay(psWalker->GetLeg()->uiLine)))
	{
		return psWalker->GetLeg()->sTo;		//There's no getting out before that.
	}
	if ((psWalker->uiLeg == WK_GettingOff) && !mcRiding.IsOnPlatform(psWalker))
	{
		return psWalker->GetLeg()->sTo;		//By the door of a bus.
	}
	if ((psWalker->uiLeg == WK_Waiting) || (psWalker->uiRoute == 0))
	{
		return psWalker->sFrom;
	}
	return IsThere(psWalker) ? psWalker->sGoal : psWalker->asRoute.Get(psWalker->uiRoute - 1)->sTo;	//Where this part began.
}


//////////////////////////////////////////////////////////////////////////
//
// Where they last were on this storey before they came to a stair, or to a roof that they go over, as they may have to be let in where that
// takes them.  Whoever's on a flight already is as good as where it ends.  False if none of their way on this storey is somewhere they could
// set off from.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindOffStair(SCityWalker* psWalker, SPlace* psDest)
{
	return FindOffStairFrom(psWalker, Lesser(psWalker->uiStep, (int32)psWalker->asIndoors.NumElements()) - 1, -1, psDest) || FindOffStairFrom(psWalker, psWalker->uiStep, 1, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of their steps indoors that they could set off from, on this storey, from step iFrom on, or back if iWay is -1.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindOffStairFrom(SCityWalker* psWalker, int32 iFrom, int32 iWay, SPlace* psDest)
{
	SIndoorStep*	psStep;
	SPlace			sPlace;
	int32			i;

	for (i = iFrom; (i >= 0) && (i < (int32)psWalker->asIndoors.NumElements()); i += iWay)
	{
		psStep = psWalker->asIndoors.Get(i);
		if (psStep->iStorey != psWalker->iStorey)
		{
			return false;
		}
		sPlace = MakeCityPlace(psStep->sPlace, psStep->iStorey);
		if (CanSetOffFrom(sPlace))
		{
			*psDest = sPlace;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Who's on the crossings, and who has just been let onto one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TellTraffic(void)
{
	SWalkerTold*	psTold;
	size			ui;

	if (mpcTraffic == NULL)
	{
		return;
	}
	masTold.GrowToAtLeastNumElements(mauiWalking.NumElements());
	ShareAmong(mpcThreads, ShareTold, this, mauiWalking.NumElements(), WALKERS_EACH);
	mpcTraffic->GetPeople()->Clear();
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		psTold = masTold.Get(ui);
		if (psTold->bStreet)
		{
			mpcTraffic->GetPeople()->Add(psTold->sCell, psTold->sGoing);
		}
		if (psTold->bInRoad)
		{
			mpcTraffic->GetPeople()->AddInRoad(GetFlat(Get(*mauiWalking.Get(ui))->sPlace));
		}
	}
	for (ui = 0; ui < masOthersInRoad.NumElements(); ui++)
	{
		mpcTraffic->GetPeople()->AddInRoad(*masOthersInRoad.Get(ui));
	}
	masOthersInRoad.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// By any of the city's threads, each for other walkers.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::ShareTold(void* pvWalkers, size uiFrom, size uiEnd)
{
	CCityWalkers*	pcWalkers;
	size			ui;

	pcWalkers = (CCityWalkers*)pvWalkers;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		pcWalkers->FindTold(pcWalkers->Get(*pcWalkers->mauiWalking.Get(ui)), pcWalkers->masTold.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It changes nothing but what's kept of their own kerb.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindTold(SCityWalker* psWalker, SWalkerTold* psTold)
{
	psTold->bStreet = psWalker->uiLeg == WK_Street;
	if (!psTold->bStreet)
	{
		psTold->bInRoad = (psWalker->uiLeg == WK_ToVehicle) || (psWalker->uiLeg == WK_FromVehicle);
		return;
	}
	//The next they're in, which is after the one they're stepping into if they're already there.
	psTold->sCell = GetWalkCell(psWalker->GetLine());
	psTold->sGoing = GetWalkCell(psWalker->sNext);
	if ((psTold->sCell.x == psTold->sGoing.x) && (psTold->sCell.y == psTold->sGoing.y) && (mpcTraffic->GetNetwork()->IsOnCrossing(psTold->sCell)) && ((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements()))
	{
		psTold->sGoing = *psWalker->asWay.Get(psWalker->uiStep + 1);
	}
	if (mcRoadside.IsNearKerb(psWalker))
	{
		psTold->sGoing = *psWalker->asWay.Get(psWalker->uiStep + 1);		//Nothing more sets out across the way they're coming.
	}
	psTold->bInRoad = !psWalker->sPassing.bMisjudges && ((mcRoadside.IsUrgent(psWalker) && mpcTraffic->GetNetwork()->IsOnCrossing(psTold->sCell)) || mcRoadside.IsOffKerb(psWalker) || mpcTraffic->GetTrips()->IsDriven(psTold->sCell));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether that's where nobody can stay: on a stair, or going over a roof that the stairs don't lead out to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsLineOnStair(SCityWalker* psWalker) { return !IsLineInRoad(psWalker) && !CanSetOffFrom(GetLinePlace(psWalker)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a way can be found from there: it's on a street, or it's known by which door it's got to from one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::CanSetOffFrom(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return (mpcWays->GetDoors()->GetDoorOf(sPlace) != CITY_NONE) || ((GetPlaceStorey(sPlace) == 0) && mpcPaths->IsWalkable(sCell.x, sCell.y));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether that's where vehicles drive, which it may be with their feet on the pavement.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsLineInRoad(SCityWalker* psWalker)
{
	SInt32Vec2	sCell;

	sCell = GetWalkCell(psWalker->GetLine());
	return mpcPaths->GetRoom()->IsRoad(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// They're on the line there, not beside it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Put(SCityWalker* psWalker, SInt32Vec3 sPlace)
{
	psWalker->sPlace = sPlace;
	psWalker->uiTurned = HEADING_NONE;
	Settle(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever line they follow from now on begins just where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Settle(SCityWalker* psWalker)
{
	psWalker->sPassing.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsWatched(SCityWalker* psWalker) { return IsOnFoot(psWalker) && IsCellShown(GetWalkCell(psWalker->sPlace)); }


//////////////////////////////////////////////////////////////////////////
//
// Where the line that they follow has them.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityWalkers::GetLinePlace(SCityWalker* psWalker) { return MakeCityPlace(GetWalkFine(psWalker->GetLine()), psWalker->iStorey); }
void CCityWalkers::SetKeep(uint16 uiWho, int32 iKeep) { Get(uiWho)->sPassing.iKeep = (int16)iKeep; }
void CCityWalkers::AddInRoad(SInt32Vec2 sPlace) { masOthersInRoad.Add(&sPlace); }
CCityPassing* CCityWalkers::GetPassing(void) { return &mcPassing; }
//////////////////////////////////////////////////////////////////////////
//
// They're on their way and aren't getting anywhere.  Whoever waits for somebody but runs out of something's way is.  Whoever's beside somebody goes as that one does, whatever they were
// waiting for or looking at before.  Whoever's looking at something may have to step aside for somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsStood(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (mcCompany.IsBeside(uiWho))
	{
		return psWalker->uiStood >= STOOD_TICKS;
	}
	return (psWalker->uiStood >= STOOD_TICKS) || ((psWalker->uiPaceMost == PACE_WAITS) && !mcRoadside.IsRunning(uiWho)) || (psWalker->bStill && (psWalker->uiStood > 0)) || ((psWalker->sPlace.x == psWalker->sNext.x) && (psWalker->sPlace.y == psWalker->sNext.y));
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CFootPaths* CCityWalkers::GetPaths(void) { return mpcPaths; }
CIndoorWays* CCityWalkers::GetWays(void) { return mpcWays; }
CCityRoutes* CCityWalkers::GetRoutes(void) { return mpcRoutes; }
CCityTraffic* CCityWalkers::GetTraffic(void) { return mpcTraffic; }
CCityDrives* CCityWalkers::GetDrives(void) { return mpcDrives; }
CWayRooms* CCityWalkers::GetWayRooms(void) { return &mcWayRooms; }
CDoorTurns* CCityWalkers::GetTurns(void) { return &mcTurns; }
CWalkerCompany* CCityWalkers::GetCompany(void) { return &mcCompany; }
CWalkerMeetings* CCityWalkers::GetMeetings(void) { return &mcMeetings; }
CWalkerLifts* CCityWalkers::GetLifts(void) { return &mcLifts; }
CWalkerRiding* CCityWalkers::GetRiding(void) { return &mcRiding; }
CWalkerDriving* CCityWalkers::GetDriving(void) { return &mcDriving; }
CWalkerRoadside* CCityWalkers::GetRoadside(void) { return &mcRoadside; }
int32 CCityWalkers::GetTick(void) { return miTick; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetDrives(CCityDrives* pcDrives) { mpcDrives = pcDrives; }
