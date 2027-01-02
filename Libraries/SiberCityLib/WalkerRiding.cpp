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
#include "CityWalkers.h"
#include "WalkerRiding.h"
#include "SavedItems.h"


#define RIDE_OFF_TICKS		8	//One in this many of those who get off does on each tick.
#define RIDE_ON_TICKS		8	//And of those who get on a bus, as they do that by one door.
#define RIDE_CLEAR_TICKS	12	//From when someone's got off until others get on.
#define RIDE_WAIT_MOST		2400	//Ticks that somebody stands at a stop until they walk after all.


//////////////////////////////////////////////////////////////////////////
//
// What a bus's or train's door at a stop is known by where people take turns.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetRideDoor(uint16 uiRide, uint16 uiCall) { return (1u << 24) | ((uint32)uiRide << 8) | (uiCall & 0xffu); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
	masTaken.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Kill(void)
{
	masTaken.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masTaken); }
bool CWalkerRiding::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masTaken, mpcWalkers->NumPeople()); }


//////////////////////////////////////////////////////////////////////////
//
// Somebody and those at their side, who each have a place in what they ride in.
//
//////////////////////////////////////////////////////////////////////////
uint8 CWalkerRiding::CountParty(SCityWalker* psWalker)
{
	uint16	uiWho;
	uint8	uiPeople;
	size	ui;

	uiWho = mpcWalkers->GetWho(psWalker);
	uiPeople = 1;
	for (ui = 0; ui < mpcWalkers->GetCompany()->NumAtSides(); ui++)
	{
		uiPeople += (mpcWalkers->GetCompany()->IsBeside(mpcWalkers->GetCompany()->GetAtSide(ui)) && (mpcWalkers->Get(mpcWalkers->GetCompany()->GetAtSide(ui))->uiBeside == uiWho)) ? 1 : 0;
	}
	return uiPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// The same people have got on what they ride in.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::AddTaken(SCityWalker* psWalker)
{
	SRideTaken	sTaken;
	size		ui;

	sTaken.uiSpare = 0;
	sTaken.uiWith = mpcWalkers->GetWho(psWalker);
	sTaken.uiWho = sTaken.uiWith;
	sTaken.bTrain = mpcWalkers->GetRoutes()->GetRides()->IsTrain(psWalker->GetLeg()->uiLine);
	masTaken.Add(&sTaken);
	for (ui = 0; ui < mpcWalkers->GetCompany()->NumAtSides(); ui++)
	{
		sTaken.uiWho = mpcWalkers->GetCompany()->GetAtSide(ui);
		if (mpcWalkers->GetCompany()->IsBeside(sTaken.uiWho) && (mpcWalkers->Get(sTaken.uiWho)->uiBeside == sTaken.uiWith))
		{
			masTaken.Add(&sTaken);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To somewhere near the stop, or up on the platform, to wait.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Start(SCityWalker* psWalker)
{
	if (!mpcWalkers->IsOnFoot(psWalker))
	{
		psWalker->sPlace = mpcWalkers->GetPaths()->GetRoom()->GetSpot(GetPlaceCell(psWalker->GetLeg()->sFrom), psWalker->sKeep);
	}
	mpcWalkers->Settle(psWalker);
	psWalker->uiStep = 0;
	psWalker->uiLeg = WK_AtStop;
	psWalker->uiRide = CITY_NONE;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	TakeTurn(psWalker, psWalker->GetLeg()->uiCall, psWalker->GetLeg()->sFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// To the turn that uiStep is on the way up to where one waits at a stop, from the foot of that.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::TakeTurn(SCityWalker* psWalker, uint16 uiCall, SPlace sFoot)
{
	CCityRides*	pcRides;
	SInt32Vec2	sFine;
	uint16		uiStop;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	uiStop = pcRides->FindStop(psWalker->GetLeg()->uiLine, uiCall);
	psWalker->sNext = pcRides->GetStops()->GetTurn(uiStop, GetPlaceCell(sFoot), psWalker->uiStep, mpcWalkers->GetWho(psWalker), psWalker->sKeep);
	TakeSeat(psWalker, uiStop);
	if (psWalker->uiSeat != 0)
	{
		sFine = GetPlaceFine(pcRides->GetStops()->GetSeat(uiStop, (uint16)(psWalker->uiSeat - 1))->sPlace);
		psWalker->sNext = GetFineMiddle(sFine, mpcWalkers->GetPaths()->GetRoom()->GetSurface(sFine.x, sFine.y));
	}
	mpcWalkers->Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// The first in a shelter's bench that nobody else who waits there has, if they've nothing to carry.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::TakeSeat(SCityWalker* psWalker, uint16 uiStop)
{
	CCityRides*		pcRides;
	SCityWalker*	psOther;
	uint32			uiTaken;		//A bit for each.
	uint16			uiSeats;
	uint16			uiWho;
	uint8			ui;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	uiSeats = pcRides->GetStops()->Get(uiStop)->uiSeats;
	psWalker->uiSeat = 0;
	if ((uiSeats == 0) || psWalker->bGoods || psWalker->bOnDuty)
	{
		return;
	}
	uiTaken = 0;
	for (uiWho = 0; uiWho < mpcWalkers->NumPeople(); uiWho++)
	{
		psOther = mpcWalkers->Get(uiWho);
		if ((psOther->uiSeat != 0) && IsAtStop(uiWho) && (pcRides->FindStop(psOther->GetLeg()->uiLine, psOther->GetLeg()->uiCall) == uiStop))
		{
			uiTaken |= (uint32)1 << psOther->uiSeat;
		}
	}
	for (ui = 1; (ui <= uiSeats) && (psWalker->uiSeat == 0); ui++)
	{
		psWalker->uiSeat = ((uiTaken & ((uint32)1 << ui)) == 0) ? ui : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they sit while they wait for a bus, once they've got to it.  NULL if they stand.
//
//////////////////////////////////////////////////////////////////////////
SRoomSpot* CWalkerRiding::FindSeatOf(uint16 uiWho)
{
	CCityRides*		pcRides;
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	if ((psWalker->uiSeat == 0) || !IsAtStop(uiWho) || !mpcWalkers->IsSeen(uiWho) || (psWalker->sPlace.x != psWalker->sNext.x) || (psWalker->sPlace.y != psWalker->sNext.y))
	{
		return NULL;
	}
	pcRides = mpcWalkers->GetRoutes()->GetRides();
	return pcRides->GetStops()->GetSeat(pcRides->FindStop(psWalker->GetLeg()->uiLine, psWalker->GetLeg()->uiCall), (uint16)(psWalker->uiSeat - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of waiting, getting on, being carried along or getting off.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Ride(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	switch (psWalker->uiLeg)
	{
	case WK_AtStop:
		WaitFor(psWalker);
		return;
	case WK_GettingOn:
		GetOn(psWalker);
		return;
	case WK_Riding:
		if (psWalker->bDozes)
		{
			if (pcRides->GetVehicles()->GetCallNow(psWalker->uiRide) > psLeg->uiCallTo)
			{
				WakePastStop(psWalker, pcRides->GetVehicles()->GetCallNow(psWalker->uiRide));
			}
			return;
		}
		if (!psWalker->bDrives && !psWalker->bLeaves && (pcRides->GetVehicles()->FindStanding(psLeg->uiLine, psLeg->uiCallTo) == psWalker->uiRide))
		{
			mpcWalkers->GetTurns()->LetOut(GetRideDoor(psWalker->uiRide, psLeg->uiCallTo), mpcWalkers->GetTick(), RIDE_CLEAR_TICKS);
			if ((mpcWalkers->GetTick() + mpcWalkers->GetWho(psWalker)) % RIDE_OFF_TICKS == 0)
			{
				Leave(psWalker);
			}
		}
		return;
	default:
		if (!pcRides->IsTrain(psLeg->uiLine))
		{
			pcRides->GetVehicles()->Hold(psWalker->uiRide);
		}
		GoDown(psWalker);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To what they get on, which waits for them if it's a bus: along the pavement until they're outside its door, and then up into it.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::GetOn(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	pcRides->GetVehicles()->Hold(psWalker->uiRide);
	if (pcRides->GetVehicles()->FindStanding(psLeg->uiLine, psLeg->uiCall) != psWalker->uiRide)
	{
		psWalker->uiLeg = WK_Riding;
		return;
	}
	if (mpcWalkers->Step(psWalker, mpcWalkers->GetPace(psWalker)) < 0)
	{
		return;
	}
	if (!pcRides->IsTrain(psLeg->uiLine) && (psWalker->uiStep == 0))
	{
		psWalker->uiStep++;
		psWalker->sNext = pcRides->GetStops()->GetBusDoor(psWalker->uiRide);
		mpcWalkers->Face(psWalker);
		return;
	}
	psWalker->uiLeg = WK_Riding;
}


//////////////////////////////////////////////////////////////////////////
//
// They've missed the last one or waited too long, and walk all that's left of their way.  Whoever's up on a platform goes down from it first.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::WalkInstead(SCityWalker* psWalker)
{
	CArrayTemplate<SRouteLeg>	asOnFoot;
	SRouteLeg*					psLeg;
	bool						bUp;

	psLeg = psWalker->GetLeg();
	bUp = mpcWalkers->GetRoutes()->GetRides()->IsTrain(psLeg->uiLine);
	asOnFoot.Init();
	mpcWalkers->GetRoutes()->Plan(&asOnFoot, psLeg->sFrom, psWalker->sGoal, true);
	psLeg->uiCallTo = psLeg->uiCall;
	psLeg->sTo = psLeg->sFrom;
	psWalker->asRoute.RemoveRange(psWalker->uiRoute + 1, psWalker->asRoute.NumElements());
	psWalker->asRoute.InsertArrayAfterEnd(&asOnFoot);
	asOnFoot.Kill();
	psWalker->uiLeg = WK_GettingOff;
	if (!bUp)
	{
		mpcWalkers->NextLeg(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're where they wait, or go on up to it, and get on as soon as they can.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::WaitFor(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	uint16		uiStop;
	uint16		uiRide;
	int32		iTurns;
	bool		bTurn;

	if (psWalker->bOnDuty)
	{
		ClimbToStop(psWalker);
		return;
	}
	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	if (psWalker->bLeaves && pcRides->IsOver(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo))
	{
		psWalker->bLeaves = false;
		psWalker->uiLeg = WK_GettingOff;
		return;
	}
	if (!psWalker->bLeaves && (pcRides->IsOver(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo) || (psWalker->uiStood >= RIDE_WAIT_MOST)))
	{
		WalkInstead(psWalker);
		return;
	}
	uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCall);
	iTurns = pcRides->GetStops()->NumTurns(uiStop);
	uiRide = (psWalker->uiStep == iTurns - 1) ? pcRides->GetVehicles()->FindStanding(psLeg->uiLine, psLeg->uiCall) : (uint16)CITY_NONE;
	if (uiRide != CITY_NONE)
	{
		mpcWalkers->GetTurns()->Open(GetRideDoor(uiRide, psLeg->uiCall), mpcWalkers->GetTick(), RIDE_CLEAR_TICKS);
	}
	bTurn = pcRides->IsTrain(psLeg->uiLine) || ((mpcWalkers->GetTick() + mpcWalkers->GetWho(psWalker)) % RIDE_ON_TICKS == 0);
	if ((uiRide != CITY_NONE) && bTurn && !mpcWalkers->GetTurns()->IsLettingOut(GetRideDoor(uiRide, psLeg->uiCall), mpcWalkers->GetTick()) && pcRides->GetVehicles()->GetOn(uiRide, CountParty(psWalker)))
	{
		psWalker->uiParty = CountParty(psWalker);
		psWalker->uiRide = uiRide;
		psWalker->uiLeg = WK_GettingOn;
		AddTaken(psWalker);
		psWalker->sNext = pcRides->IsTrain(psLeg->uiLine) ? pcRides->GetStops()->GetDoors(uiStop, GetPlaceCell(psLeg->sFrom), mpcWalkers->GetWho(psWalker), psWalker->sKeep) : pcRides->GetStops()->GetByBusDoor(uiRide);
		mpcWalkers->Face(psWalker);
	}
	else
	{
		ClimbToStop(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A step on to where they wait.  True once they're there.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::ClimbToStop(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	uint16		uiStop;

	if (mpcWalkers->Step(psWalker, mpcWalkers->GetPace(psWalker)) < 0)
	{
		return false;
	}
	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCall);
	if (psWalker->uiStep == pcRides->GetStops()->NumTurns(uiStop) - 1)
	{
		mpcWalkers->SetSide(psWalker, pcRides->GetStops()->Get(uiStop)->uiFacing);
		return true;
	}
	psWalker->uiStep++;
	TakeTurn(psWalker, psLeg->uiCall, psLeg->sFrom);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They're at the foot of a platform's stairs, with nowhere to go but up it.
//
//////////////////////////////////////////////////////////////////////////
SCityWalker* CWalkerRiding::StartAtPlatform(uint16 uiWho, uint16 uiPlatform, SPlace sFoot)
{
	SCityWalker*	psWalker;
	SRouteLeg		sLeg;
	CCityRides*		pcRides;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	memset(&sLeg, 0, sizeof(SRouteLeg));
	sLeg.uiKind = RL_Ride;
	sLeg.uiCrossing = CITY_NONE;
	sLeg.sFrom = sFoot;
	sLeg.sTo = sFoot;
	sLeg.uiLine = pcRides->GetPlatformLine(uiPlatform);
	sLeg.uiCall = pcRides->FindCall(sLeg.uiLine, uiPlatform);
	sLeg.uiCallTo = sLeg.uiCall;
	psWalker = mpcWalkers->MakeReady(uiWho, sFoot, sFoot);
	psWalker->uiLeg = WK_AtStop;
	psWalker->asRoute.Add(&sLeg);
	return psWalker;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on something that somebody else drives, for as far as they want to go.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::IsRiding(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && (mpcWalkers->Get(uiWho)->uiLeg == WK_Riding) && !mpcWalkers->Get(uiWho)->bDrives && !mpcWalkers->Get(uiWho)->bLeaves; }


//////////////////////////////////////////////////////////////////////////
//
// On the same bus, or on the same train from the same platform.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::IsRidingWith(uint16 uiWho, uint16 uiOther)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = mpcWalkers->Get(uiWho);
	psOther = mpcWalkers->Get(uiOther);
	return IsRiding(uiWho) && IsRiding(uiOther) && (psOther->uiRide == psWalker->uiRide) && (!mpcWalkers->GetRoutes()->GetRides()->IsTrain(psWalker->GetLeg()->uiLine) || (psOther->GetLeg()->uiCall == psWalker->GetLeg()->uiCall));
}


//////////////////////////////////////////////////////////////////////////
//
// They sleep until they're woken, or until they've been taken past where they wanted to get off.  False if they can't: somebody's with them,
// or it doesn't go any further than that.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::Doze(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	if (!IsRiding(uiWho) || (CountParty(psWalker) != 1) || (psWalker->GetLeg()->uiCallTo + 1 >= mpcWalkers->GetRoutes()->GetRides()->NumCalls(psWalker->GetLeg()->uiLine)))
	{
		return false;
	}
	psWalker->bDozes = true;
	return true;
}
void CWalkerRiding::Wake(uint16 uiWho) { mpcWalkers->Get(uiWho)->bDozes = false; }


//////////////////////////////////////////////////////////////////////////
//
// They leave what they ride in at the next stop, or the platform that they wait on at once, and walk the rest of the way.  It may be about to
// leave the stop that it stands at, so that isn't the next one.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::GetOffNext(uint16 uiWho)
{
	CCityRides*		pcRides;
	SCityWalker*	psWalker;
	uint16			uiCall;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psWalker = mpcWalkers->Get(uiWho);
	psWalker->bNoRides = true;
	if (IsRiding(uiWho))
	{
		uiCall = (uint16)(pcRides->GetVehicles()->GetCallNow(psWalker->uiRide) + (pcRides->GetVehicles()->IsStanding(psWalker->uiRide) ? 1 : 0));
		WakePastStop(psWalker, psWalker->bDozes ? uiCall : (uint16)Lesser(uiCall, psWalker->GetLeg()->uiCallTo));
	}
	else if (IsWaitingUp(uiWho))
	{
		WalkInstead(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They've got to where they wait on a platform.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::IsWaitingUp(uint16 uiWho)
{
	CCityRides*		pcRides;
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;

	psWalker = mpcWalkers->Get(uiWho);
	if (!IsAtStop(uiWho) || !IsOnPlatform(psWalker) || psWalker->bLeaves)
	{
		return false;
	}
	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	return psWalker->uiStep == pcRides->GetStops()->NumTurns(pcRides->FindStop(psLeg->uiLine, psLeg->uiCall)) - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// They get off at the next stop, which is uiCall, and find their way from there.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::WakePastStop(SCityWalker* psWalker, uint16 uiCall)
{
	CArrayTemplate<SRouteLeg>	asRest;
	CCityRides*					pcRides;
	SRouteLeg*					psLeg;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	psWalker->bDozes = false;
	psLeg->uiCallTo = uiCall;
	psLeg->sTo = GetStreetPlace(pcRides->GetStops()->Get(pcRides->FindStop(psLeg->uiLine, uiCall))->asFeet[0]);
	asRest.Init();
	mpcWalkers->GetRoutes()->Plan(&asRest, psLeg->sTo, psWalker->sGoal, psWalker->bNoRides);
	psWalker->asRoute.RemoveRange(psWalker->uiRoute + 1, psWalker->asRoute.NumElements());
	psWalker->asRoute.InsertArrayAfterEnd(&asRest);
	asRest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// To mind a platform, from the foot of its stairs, which they're at.  They think of nothing else until they've come down again (ComeDown).
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::GoUp(uint16 uiWho, uint16 uiPlatform, SPlace sFoot)
{
	SCityWalker*	psWalker;

	psWalker = StartAtPlatform(uiWho, uiPlatform, sFoot);
	psWalker->bOnDuty = true;
	TakeTurn(psWalker, psWalker->GetLeg()->uiCall, sFoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone from outside the city, on a train that comes into it.  They get off at a platform, and then they're at the foot of its stairs.
// False if it's full.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::ComeIn(uint16 uiWho, uint16 uiPlatform, uint16 uiTrain)
{
	SCityWalker*	psWalker;

	if (!mpcWalkers->GetRoutes()->GetRides()->GetVehicles()->GetOn(uiTrain, 1))
	{
		return false;
	}
	psWalker = StartAtPlatform(uiWho, uiPlatform, GetStreetPlace(mpcWalkers->GetRoutes()->GetRides()->GetStops()->Get(uiPlatform)->asFeet[0]));
	psWalker->uiLeg = WK_Riding;
	psWalker->uiRide = uiTrain;
	psWalker->uiParty = 1;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the next train that stops there, from the foot of the stairs.  They stay on it until they're stopped, which is once HasLeftCity's so.  If
// there's none any more tonight they come down again.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::LeaveCity(uint16 uiWho, uint16 uiPlatform, SPlace sFoot)
{
	SCityWalker*	psWalker;

	psWalker = StartAtPlatform(uiWho, uiPlatform, sFoot);
	psWalker->bLeaves = true;
	TakeTurn(psWalker, psWalker->GetLeg()->uiCall, sFoot);
}
bool CWalkerRiding::HasLeftCity(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && mpcWalkers->Get(uiWho)->bLeaves && (mpcWalkers->Get(uiWho)->uiLeg == WK_Riding) && mpcWalkers->GetRoutes()->GetRides()->GetVehicles()->IsOutOfCity(mpcWalkers->Get(uiWho)->uiRide); }


//////////////////////////////////////////////////////////////////////////
//
// They're walking until they're at the foot of the stairs.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::ComeDown(uint16 uiWho)
{
	mpcWalkers->Get(uiWho)->bOnDuty = false;
	mpcWalkers->Get(uiWho)->uiLeg = WK_GettingOff;
}
bool CWalkerRiding::IsOnDuty(uint16 uiWho) { return mpcWalkers->Get(uiWho)->bOnDuty; }


//////////////////////////////////////////////////////////////////////////
//
// They get off a few at a time, down on to the pavement by a bus's door or on to a platform.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Leave(SCityWalker* psWalker)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	uint16		uiStop;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	pcRides->GetVehicles()->GetOff(psWalker->uiRide, psWalker->uiParty);
	uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCallTo);
	if (!pcRides->IsTrain(psLeg->uiLine))
	{
		mpcWalkers->Settle(psWalker);
		psWalker->uiLeg = WK_GettingOff;
		psWalker->uiStep = 0;
		psWalker->sPlace = pcRides->GetStops()->GetBusDoor(psWalker->uiRide);
		psWalker->sNext = pcRides->GetStops()->GetByBusDoor(psWalker->uiRide);
		mpcWalkers->Face(psWalker);
		return;
	}
	psWalker->uiLeg = WK_GettingOff;
	psWalker->uiStep = (uint16)pcRides->GetStops()->NumTurns(uiStop);
	psWalker->sPlace = pcRides->GetStops()->GetDoors(uiStop, GetPlaceCell(psLeg->sTo), mpcWalkers->GetWho(psWalker), psWalker->sKeep);
	psWalker->sNext = psWalker->sPlace;
	GoDown(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// By the same turns as they'd come up by, the last first.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::GoDown(SCityWalker* psWalker)
{
	if (mpcWalkers->Step(psWalker, mpcWalkers->GetPace(psWalker)) < 0)
	{
		return;
	}
	if (psWalker->uiStep == 0)
	{
		mpcWalkers->NextLeg(psWalker);
		return;
	}
	psWalker->uiStep--;
	TakeTurn(psWalker, psWalker->GetLeg()->uiCallTo, psWalker->GetLeg()->sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has been on their way for some time already: they've ridden it all, or are on something that's between the
// two stops now, or still wait.  Returns how many of the ticks that took.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerRiding::Skip(SCityWalker* psWalker, int32 iTicks)
{
	CCityRides*	pcRides;
	SRouteLeg*	psLeg;
	int32		iRide;

	pcRides = mpcWalkers->GetRoutes()->GetRides();
	psLeg = psWalker->GetLeg();
	iRide = pcRides->GetRideTicks(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo);
	if (iRide <= iTicks)
	{
		mpcWalkers->NextLeg(psWalker);
		return iRide;
	}
	psWalker->uiRide = pcRides->GetVehicles()->FindBetween(psLeg->uiLine, psLeg->uiCall, psLeg->uiCallTo, CountParty(psWalker));
	if ((psWalker->uiRide != CITY_NONE) && pcRides->GetVehicles()->GetOn(psWalker->uiRide, CountParty(psWalker)))
	{
		psWalker->uiParty = CountParty(psWalker);
		psWalker->uiLeg = WK_Riding;
	}
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// They drive a bus from now on, from the stop that they're at, and neither get off it nor think of anything else until they're stopped.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::TakeWheel(uint16 uiWho, uint16 uiBus, SPlace sAt)
{
	SCityWalker*	psWalker;
	SRouteLeg		sLeg;

	mpcWalkers->Stop(uiWho);
	psWalker = mpcWalkers->Get(uiWho);
	psWalker->uiWalked = 0;
	psWalker->iHidden = 0;
	psWalker->bGoingOn = false;
	psWalker->bRunning = false;
	psWalker->bStill = false;
	psWalker->uiPaceMost = 0;
	psWalker->uiLeg = WK_Riding;
	psWalker->uiRide = uiBus;
	psWalker->uiParty = 0;
	psWalker->bDrives = true;
	memset(&sLeg, 0, sizeof(SRouteLeg));
	sLeg.uiKind = RL_Ride;
	sLeg.uiCrossing = CITY_NONE;
	psWalker->asRoute.Add(&sLeg);
	PassStop(uiWho, sAt);
	mpcWalkers->AddWalking(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they'd be if they got off, which is by the last stop that they've stood at.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::PassStop(uint16 uiWho, SPlace sAt)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	psWalker->sFrom = sAt;
	psWalker->sGoal = sAt;
	psWalker->GetLeg()->sFrom = sAt;
	psWalker->GetLeg()->sTo = sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The bus that they drive, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CWalkerRiding::GetWheel(uint16 uiWho) { return mpcWalkers->Get(uiWho)->bDrives ? mpcWalkers->Get(uiWho)->uiRide : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// What was found on the last tick is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRiding::Forget(void) { masTaken.ReInit(); }
void CWalkerRiding::SetNoRides(uint16 uiWho, bool bNoRides) { mpcWalkers->Get(uiWho)->bNoRides = bNoRides; }
CArrayTemplate<SRideTaken>* CWalkerRiding::GetTaken(void) { return &masTaken; }
bool CWalkerRiding::IsOnRide(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_AtStop) || (psWalker->uiLeg == WK_GettingOn) || (psWalker->uiLeg == WK_Riding) || (psWalker->uiLeg == WK_GettingOff); }
bool CWalkerRiding::IsOnPlatform(SCityWalker* psWalker) { return ((psWalker->uiLeg == WK_AtStop) || (psWalker->uiLeg == WK_GettingOff)) && mpcWalkers->GetRoutes()->GetRides()->IsTrain(psWalker->GetLeg()->uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// What they wait at, if they've stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRiding::IsAtStop(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && (mpcWalkers->Get(uiWho)->uiLeg == WK_AtStop) && !mpcWalkers->Get(uiWho)->bOnDuty; }
bool CWalkerRiding::IsAtPlatform(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && IsOnPlatform(mpcWalkers->Get(uiWho)); }

