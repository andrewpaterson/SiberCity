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
//////////////////////////////////////////////////////////////////////////
//
// Who runs because they're late, for the sake of it or with what somebody has sent for, and for how long they can.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "CityGaits.h"
#include "CitySimulation.h"


#define BREATH_TIRED		95			//Of NEED_MET: whoever has less of their sleep or their food than this has less breath.
#define BREATH_JOGGER		250			//Of 100: what whoever's used to it has, as joggers and couriers are.
#define JOG_FROM			(6 * 60)	//In the morning,
#define JOG_UNTIL			(8 * 60 + 30)
#define JOG_FROM_LATE		(17 * 60)	//and after work.
#define JOG_UNTIL_LATE		(20 * 60)
#define JOG_MINDED			40			//Minutes from when they first would until they wouldn't any more, which is less than a jog takes.
#define JOG_FREE			100			//The same until they're due anywhere.
#define JOG_NEAR			12			//Game cells that where they go round by is at least from home and from where they turned,
#define JOG_FAR				20			//at most each way from home,
#define JOG_WAY				45			//and at most on foot.
#define JOG_TRIES			24
#define KEEP_STRAYS_OF		8			//One in as many of those who'd keep to the left doesn't.
#define CUTS_FROM_RUNNING	4			//How many game cells nearer it has to be until somebody crosses a road where there's no crossing: whoever runs,
#define CUTS_FROM_HURRIED	3			//the late and the bold,
#define CUTS_FROM_OTHERS	5			//and the rest.
#define JAYWALK_BOLD		90			//How many trips in a hundred that they do it on, and cross on red: the bold,
#define JAYWALK_HURRIED		80			//the late,
#define JAYWALK_OTHERS		55			//and the rest.
#define ROAD_FROM_BOLD		3			//How many there have to be in front of somebody until they'd sooner walk in the road: the bold,
#define ROAD_FROM_EVEN		5			//most,
#define ROAD_FROM_TIMID		8			//and the timid.


static const uint8	gauiBreathSeconds[CAG_Num] = {0, 15, 30, 20, 5};		//That they can run for, by ECreatureAge.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGaits::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// What the lively have more of, and the ill and the hurt none, if they've slept and eaten.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGaits::GetBreathRested(uint16 uiWho)
{
	SCreature*	psCreature;
	int32		iMost;

	psCreature = mpcPeople->GetCreature(uiWho);
	if ((psCreature->uiUnwell != 0) || (psCreature->uiLife != CLF_Well))
	{
		return 0;
	}
	iMost = gauiBreathSeconds[psCreature->uiAge] * SIMULATION_TICKS_IN_SECOND * BREATH_RUN;
	iMost = (GetScaleSide(psCreature->uiScales, CSC_Lively) == SS_First) ? iMost * 5 / 4 : iMost;
	return (uint16)((IsJogger(uiWho) || mpcPeople->GetRounds()->IsCourier(uiWho)) ? iMost * BREATH_JOGGER / 100 : iMost);
}


//////////////////////////////////////////////////////////////////////////
//
// That, of which the tired and the hungry have less.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGaits::GetBreathMost(uint16 uiWho)
{
	SCreature*	psCreature;
	int32		iMost;

	psCreature = mpcPeople->GetCreature(uiWho);
	iMost = GetBreathRested(uiWho);
	iMost = (psCreature->auiLevels[CN_Tiredness] < BREATH_TIRED) ? iMost * 2 / 3 : iMost;
	iMost = (psCreature->auiLevels[CN_Hunger] < BREATH_TIRED) ? iMost * 2 / 3 : iMost;
	return (uint16)iMost;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the lively and the driven.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::IsJogger(uint16 uiWho) { return (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Old) && mpcPeople->GetHobbies()->Has(uiWho, PHB_Jogging); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd go out for a jog now: before the day or after it, at a time of their own that's another each day, and well enough for it.  The
// timid don't in the dark.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::IsMindedToJog(uint16 uiWho)
{
	uint32	uiHash;
	bool	bLate;
	int32	iFrom;
	int32	iTimes;		//How many minutes it could begin in.

	bLate = mpcPeople->GetMinuteOfDay() >= JOG_FROM_LATE;
	iFrom = bLate ? JOG_FROM_LATE : JOG_FROM;
	iTimes = (bLate ? JOG_UNTIL_LATE : JOG_UNTIL) - iFrom - JOG_MINDED;
	if ((mpcPeople->GetMinuteOfDay() < iFrom) || (mpcPeople->GetMinuteOfDay() >= iFrom + iTimes + JOG_MINDED) || !IsJogger(uiWho) || (mpcPeople->IsDark() && (GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second)))
	{
		return false;
	}
	uiHash = HashMix32(HashMix32(mpcPeople->GetSeed() * 457 + uiWho) + mpcPeople->GetDay() * 2 + (bLate ? 1 : 0));
	iFrom += (int32)(uiHash % (uint32)iTimes);
	return (mpcPeople->GetMinuteOfDay() >= iFrom) && (mpcPeople->GetMinuteOfDay() < iFrom + JOG_MINDED) && mpcPeople->IsHome(uiWho) && (mpcPeople->GetCreature(uiWho)->uiUnwell == 0) && !mpcPeople->GetWork()->IsDue(uiWho, JOG_FREE);
}


//////////////////////////////////////////////////////////////////////////
//
// They come home another way than they went.  False if there's none that isn't too far.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::FindJogHome(uint16 uiWho, SPlace* psVia)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sTurn;
	SInt32Vec2	sCell;
	int32		i;

	sHome = mpcPeople->GetHomeCell(uiWho);
	sTurn = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	for (i = 0; i < JOG_TRIES; i++)
	{
		sCell = mpcPeople->GetOutdoors()->GetAnyNear(sHome, JOG_FAR);
		if ((GetCellsApart(sCell, sHome) >= JOG_NEAR) && (GetCellsApart(sCell, sTurn) >= JOG_NEAR) && mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, sCell, JOG_WAY))
		{
			*psVia = GetStreetPlace(sCell);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's on their way to their post hasn't been there since it began, and wouldn't be in time for it at a walk.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::IsLateForPost(uint16 uiWho, uint16 uiLeft)
{
	SPerson*	psPerson;

	psPerson = mpcPeople->GetPerson(uiWho);
	if ((psPerson->uiPost == BEHAVIOUR_NONE) || !mpcPeople->GetWalkers()->Get(uiWho)->sGoal.Is(mpcPeople->GetWork()->Get(psPerson->uiPost)->sPlace) || !mpcPeople->GetWork()->IsDue(uiWho, uiLeft))
	{
		return false;
	}
	return !mpcPeople->GetWork()->IsDue(uiWho, 0) || !mpcPeople->GetWork()->IsJob(uiWho) || ((int32)(uint16)(mpcPeople->GetNow() - psPerson->uiAtPost) > (int32)mpcPeople->GetWork()->GetShiftMinute(uiWho) + EARLY_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// EWalkHaste.  Nobody runs with a child, or in a street with somebody who's there already to be met.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGaits::FindHaste(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SAppointment*	psAppointment;
	uint16			uiLeft;		//Minutes that the rest of their street takes at a walk.
	bool			bLate;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	if (!mpcPeople->IsGoing(uiWho))
	{
		return HA_None;
	}
	if (mpcPeople->GetTaskOf(uiWho) == PTA_Stroll)
	{
		return (uint8)(psWalker->bJogs ? HA_Jog : HA_None);
	}
	if (mpcPeople->GetRounds()->IsCourier(uiWho) && mpcPeople->GetRounds()->IsOn(uiWho))
	{
		return HA_Courier;
	}
	uiLeft = (uint16)(((psWalker->uiLeg == WK_Street) && (psWalker->asWay.NumElements() > psWalker->uiStep)) ? (psWalker->asWay.NumElements() - psWalker->uiStep) * WALK_CELL_TICKS / TICKS_IN_MINUTE : 0);
	if (mpcPeople->GetTaskOf(uiWho) == PTA_MeetUp)
	{
		psAppointment = mpcPeople->GetAppointments()->Get(uiWho);
		bLate = (psAppointment->uiWith != BEHAVIOUR_NONE) && !psAppointment->bMet && ((int16)(mpcPeople->GetNow() + uiLeft - psAppointment->uiAt) > 0);
	}
	else
	{
		bLate = IsLateForPost(uiWho, uiLeft);
	}
	return (uint8)((bLate && !mpcPeople->GetChildren()->HasAlong(uiWho)) ? HA_Late : HA_None);
}


//////////////////////////////////////////////////////////////////////////
//
// Each minute, of everybody who's on their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityGaits::PassHaste(void)
{
	size	ui;
	uint16	uiWho;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui);
		mpcPeople->GetWalkers()->SetHaste(uiWho, FindHaste(uiWho));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Late, or running for some other reason.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::IsHurried(uint16 uiWho) { return mpcPeople->GetWalkers()->Get(uiWho)->bRunning || (mpcPeople->GetWork()->IsDue(uiWho, 0) && !mpcPeople->GetWork()->IsAtPost(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// How far to the left of the middle they walk.  Most keep to it.  Children, the idle and those in a hurry don't, and a few others.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGaits::FindKeep(uint16 uiWho)
{
	uint32	uiHash;

	uiHash = HashMix32(mpcPeople->GetSeed() * 151 + uiWho);
	if (IsHurried(uiWho))
	{
		return 0;
	}
	if ((mpcPeople->GetCreature(uiWho)->uiAge <= CAG_Child) || (GetScaleSide(mpcPeople->GetPerson(uiWho)->uiScales, PSC_Driven) == SS_Second) || (uiHash % KEEP_STRAYS_OF == 0))
	{
		return (int32)(HashMix32(uiHash + mpcPeople->GetNow() / 8) % (PASS_LANE_KEPT * 2)) - PASS_LANE_KEPT;
	}
	return PASS_LANE_KEPT - (int32)(uiHash / KEEP_STRAYS_OF % PASS_LANE_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the road's no place for them: not for children, the old, whoever has a child with them, nor for whoever's taken in and the
// officer who does it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGaits::IsKeptOffRoad(uint16 uiWho)
{
	uint16	uiTask;
	uint8	uiAge;

	uiAge = mpcPeople->GetCreature(uiWho)->uiAge;
	uiTask = mpcPeople->GetTaskOf(uiWho);
	return (uiAge <= CAG_Child) || (uiAge == CAG_Old) || (uiTask == PTA_BeHeld) || (IsArrestTask(uiTask) && !mpcPeople->GetWalkers()->Get(uiWho)->bRunning) || mpcPeople->GetChildren()->HasAlong(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells nearer it has to be until somebody goes straight over a road where there's no crossing, or 0 if they don't on
// this trip.  Those in a chase or running from something always would, and the late and the bold more often than the rest.  Whoever
// would crosses on red too.  It's not asked of those who are kept off the road.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGaits::FindCutsFrom(uint16 uiWho)
{
	int32	iChance;

	if (mpcPeople->GetWalkers()->Get(uiWho)->bRunning)
	{
		return CUTS_FROM_RUNNING;
	}
	iChance = (int32)(HashMix32(HashMix32(mpcPeople->GetSeed() * 977 + uiWho) + (uint32)mpcPeople->GetNow()) % 100);
	if (GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First)
	{
		return (uint8)((iChance < JAYWALK_BOLD) ? CUTS_FROM_HURRIED : 0);
	}
	if (IsHurried(uiWho))
	{
		return (uint8)((iChance < JAYWALK_HURRIED) ? CUTS_FROM_HURRIED : 0);
	}
	return (uint8)((iChance < JAYWALK_OTHERS) ? CUTS_FROM_OTHERS : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many there have to be in front of somebody on a pavement until they'd sooner walk in the road, for those who aren't kept
// off it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGaits::FindRoadFrom(uint16 uiWho)
{
	EScaleSide	eBold;
	int32		iFrom;

	eBold = GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold);
	iFrom = (eBold == SS_First) ? ROAD_FROM_BOLD : ((eBold == SS_Second) ? ROAD_FROM_TIMID : ROAD_FROM_EVEN);
	return (uint8)(iFrom - (IsHurried(uiWho) ? 1 : 0));
}

