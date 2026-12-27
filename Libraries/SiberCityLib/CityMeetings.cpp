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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"


#define KEEP_STRAYS_OF			8		//One in as many of those who'd keep to the left doesn't.
#define ANGER_EVEN				50		//Of 100: how likely somebody who's nothing in particular is to get angry,
#define ANGER_TEMPER			45		//and what being hot-tempered or calm,
#define ANGER_BOLD				30		//bold or timid,
#define ANGER_HURRIED			15		//late,
#define ANGER_TIRED				15		//tired,
#define ANGER_DISLIKED			25		//and what they think of each other have to do with it.
#define ANGER_TIRED_AT			90		//As little left as this.
#define STARE_TICKS				24		//That two stand there before one lets the other by,
#define ARGUE_LEAST				60		//and that they argue for if they're both angry.
#define ARGUE_MOST				160
#define ARGUE_TURN				10		//Ticks that one has their arms up for before the other does.
#define FIGHT_BLOCKED_ONE_IN	120		//Of the arguments of someone who's hot-tempered.
#define FIGHT_HELD				100		//Ticks that whoever's gone for stays there.
#define BLOCKED_RESENTED		-6
#define ROAD_FROM_BOLD			3		//How many there have to be in front of somebody until they'd sooner walk in the road: the bold,
#define ROAD_FROM_EVEN			5		//most,
#define ROAD_FROM_TIMID			8		//and the timid.
#define CUTS_FROM_RUNNING		4		//How many game cells nearer it has to be until somebody crosses a road where there's no crossing: whoever runs,
#define CUTS_FROM_HURRIED		6		//the late,
#define CUTS_FROM_BOLD			8		//and the bold.
#define PUSHED_RESENTED			-2
#define PUSHED_ONE_IN			4		//Of the hot-tempered who are pushed don't put up with it,
#define PUSHED_TICKS			60		//if they get to say so within this.
#define MOOD_LASTS				80		//Ticks after it's over that clicking on them still tells of it.
#define FEAR_LASTS				600
#define WAITING_TICKS			20		//Between looks at who's behind others: a second.
#define IN_THE_WAY				50		//Ticks that somebody's held up for.
#define PATIENCE_LEAST			3		//Seconds that the hot-tempered wait,
#define PATIENCE_LIVELY			5		//that the lively and those in a hurry do,
#define PATIENCE_MOST_HAVE		9
#define PATIENCE_CALM			40
#define PATIENCE_DUTY			3		//How many times as long they do for a duty.
#define PATIENCE_AHEAD			2		//How many times as long somebody waits who has others behind them.
#define JAM_MINUTES				12		//That the way has to have been clear for,
#define JAM_NEAR				(3 * TRAFFIC_CELL)
#define JAM_CLEAR_UNDER			3		//which it is with fewer than this held up so near it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityMood::Init(void)
{
	uiMood = CMO_None;
	uiAnger = 0;
	uiAbout = BEHAVIOUR_NONE;
	uiUntil = 0;
	uiFearUntil = 0;
	uiWaited = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCityJam::Init(void)
{
	sTurned.Init(0, 0);
	sBlocked.Init(0, 0);
	sGoal.Init(0, 0);
	bOnStair = false;
	uiUntil = 0;
	bAvoided = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Late, or running for some other reason.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHurried(uint16 uiWho) { return mcWalkers.Get(uiWho)->bRunning || (IsDue(uiWho, 0) && !IsAtPost(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// How far to the left of the middle they walk.  Most keep to it.  Children, the idle and those in a hurry don't, and a few others.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::FindKeep(uint16 uiWho)
{
	uint32	uiHash;

	uiHash = HashMix32(muiSeed * 151 + uiWho);
	if (IsHurried(uiWho))
	{
		return 0;
	}
	if ((GetCreature(uiWho)->uiAge <= CAG_Child) || (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Driven) == SS_Second) || (uiHash % KEEP_STRAYS_OF == 0))
	{
		return (int32)(HashMix32(uiHash + muiNow / 8) % (PASS_LANE_KEPT * 2)) - PASS_LANE_KEPT;
	}
	return PASS_LANE_KEPT - (int32)(uiHash / KEEP_STRAYS_OF % PASS_LANE_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the road's no place for them: not for children, the old, whoever has a child with them, nor for whoever's taken in and the
// officer who does it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsKeptOffRoad(uint16 uiWho)
{
	uint16	uiTask;
	uint8	uiAge;

	uiAge = GetCreature(uiWho)->uiAge;
	uiTask = GetTaskOf(uiWho);
	return (uiAge <= CAG_Child) || (uiAge == CAG_Old) || (uiTask == PTA_BeHeld) || (IsArrestTask(uiTask) && !mcWalkers.Get(uiWho)->bRunning) || HasChildAlong(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells nearer it has to be until somebody goes straight over a road where there's no crossing, or 0 if they never
// would: those in a chase or running from something, the late and the bold.  It's not asked of those who are kept off it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::FindCutsFrom(uint16 uiWho)
{
	if (mcWalkers.Get(uiWho)->bRunning)
	{
		return CUTS_FROM_RUNNING;
	}
	if (IsHurried(uiWho))
	{
		return CUTS_FROM_HURRIED;
	}
	return (uint8)((GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) ? CUTS_FROM_BOLD : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many there have to be in front of somebody on a pavement until they'd sooner walk in the road, for those who aren't kept
// off it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::FindRoadFrom(uint16 uiWho)
{
	EScaleSide	eBold;
	int32		iFrom;

	eBold = GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold);
	iFrom = (eBold == SS_First) ? ROAD_FROM_BOLD : ((eBold == SS_Second) ? ROAD_FROM_TIMID : ROAD_FROM_EVEN);
	return (uint8)(iFrom - (IsHurried(uiWho) ? 1 : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of what people make of those in their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassMoods(void)
{
	SBlocked	sBlocked;
	size		ui;

	PassHeld();
	if (muiTicks % TOGETHER_TICKS == 0)
	{
		PassTogether();
	}
	if (muiTicks % ONLOOK_TICKS == 0)
	{
		PassOnlookers();
	}
	if (muiTicks % TALK_TICKS == 0)
	{
		PassTalks();
	}
	PassQuarrels();
	PassPushes();
	for (ui = 0; ui < mcWalkers.NumBlocked(); ui++)
	{
		sBlocked = *mcWalkers.GetBlocked(ui);
		MeetBlocked(sBlocked.uiWho, sBlocked.uiOther);
	}
	if (muiTicks % WAITING_TICKS == 0)
	{
		PassWaiting();
		PassCustomers();
		PassSmokes();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An officer walks right beside whoever they're taking in, and not whom they've locked up before.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassHeld(void)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiState == CS_Caught) && (psCase->uiOfficer != BEHAVIOUR_NONE) && IsArrestTask(GetTaskOf(psCase->uiOfficer)) && (mpSteps->Get(psCase->uiOfficer)->sWant.sReason.uiWho == psCase->uiWho) &&
			(GetTaskOf(psCase->uiWho) == PTA_BeHeld) && mcWalkers.IsWalking(psCase->uiOfficer) && !mcWalkers.IsBeside(psCase->uiOfficer) &&
			!mcWalkers.WalkBeside(psCase->uiOfficer, psCase->uiWho))
		{
			mcWalkers.WaitForOther(psCase->uiOfficer, psCase->uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How angry someone gets with whoever's in their way, of 100.  A child always gives way to somebody who's grown.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::FindAnger(uint16 uiWho, uint16 uiOther)
{
	SCreature*	psCreature;
	EScaleSide	eCalm;
	EScaleSide	eBold;
	int32		iAnger;
	int32		iFeeling;

	psCreature = GetCreature(uiWho);
	if ((psCreature->uiAge <= CAG_Child) && (GetCreature(uiOther)->uiAge > CAG_Child))
	{
		return 0;
	}
	eCalm = GetScaleSide(psCreature->uiScales, CSC_Calm);
	eBold = GetScaleSide(psCreature->uiScales, CSC_Bold);
	iFeeling = mpTies->GetFeeling(uiWho, uiOther);
	iAnger = ANGER_EVEN;
	iAnger += (eCalm == SS_Second) ? ANGER_TEMPER : ((eCalm == SS_First) ? -ANGER_TEMPER : 0);
	iAnger += (eBold == SS_First) ? ANGER_BOLD : ((eBold == SS_Second) ? -ANGER_BOLD : 0);
	iAnger += IsHurried(uiWho) ? ANGER_HURRIED : 0;
	iAnger += (psCreature->auiLevels[CN_Tiredness] < ANGER_TIRED_AT) ? ANGER_TIRED : 0;
	iAnger -= iFeeling * ANGER_DISLIKED / TIE_MOST;
	return (uint8)Lesser(Greater(iAnger, 0), 100);
}


//////////////////////////////////////////////////////////////////////////
//
// For so many ticks, and so that it can be told of for a while after.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetMood(uint16 uiWho, uint8 uiMood, uint16 uiAbout, uint32 uiTicks)
{
	SCityMood*	psMood;

	psMood = GetMood(uiWho);
	psMood->uiMood = uiMood;
	psMood->uiAbout = uiAbout;
	psMood->uiUntil = muiTicks + uiTicks + MOOD_LASTS;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who can't get by: each of them gets angry or is intimidated.  Whoever's intimidated gives way, or of two who are the one
// who has less far to go back.  Two who are both angry argue until one of them backs down, or goes for the other.  Whoever's
// after somebody, or away from them, isn't stopped for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MeetBlocked(uint16 uiWho, uint16 uiOther)
{
	SCityQuarrel	sQuarrel;
	uint16			auiWhos[2];
	uint16			uiRunner;
	uint16			uiGives;
	int32			iTicks;
	int32			iMine;
	int32			iTheirs;
	int32			i;
	bool			abAngry[2];
	bool			bHot;

	if (mcWalkers.Get(uiWho)->bRunning != mcWalkers.Get(uiOther)->bRunning)
	{
		uiRunner = mcWalkers.Get(uiWho)->bRunning ? uiWho : uiOther;
		uiGives = (uiRunner == uiWho) ? uiOther : uiWho;
		SetMood(uiGives, CMO_Cowed, uiRunner, 0);
		mcWalkers.GiveWay(uiGives, uiRunner);
		return;
	}
	auiWhos[0] = uiWho;
	auiWhos[1] = uiOther;
	for (i = 0; i < 2; i++)
	{
		GetMood(auiWhos[i])->uiAnger = FindAnger(auiWhos[i], auiWhos[1 - i]);
		abAngry[i] = Random(1, 100) <= GetMood(auiWhos[i])->uiAnger;
	}
	sQuarrel.bFight = false;
	iTicks = STARE_TICKS;
	if (abAngry[0] && abAngry[1])
	{
		iTicks = Random(ARGUE_LEAST, ARGUE_MOST);
		iMine = GetMood(uiWho)->uiAnger + Random(0, 60);			//One at a time, as which of a line's calls is made first isn't settled.
		iTheirs = GetMood(uiOther)->uiAnger + Random(0, 60);
		i = (iMine < iTheirs) ? 0 : 1;
		bHot = GetScaleSide(GetCreature(auiWhos[1 - i])->uiScales, CSC_Calm) == SS_Second;
		sQuarrel.bFight = bHot && (Random(1, FIGHT_BLOCKED_ONE_IN) == 1);
	}
	else if (!abAngry[0] && !abAngry[1])
	{
		i = (mcWalkers.GetFarBack(uiWho, uiOther) <= mcWalkers.GetFarBack(uiOther, uiWho)) ? 0 : 1;
	}
	else
	{
		i = abAngry[0] ? 1 : 0;
	}
	sQuarrel.uiWho = auiWhos[i];
	sQuarrel.uiOther = auiWhos[1 - i];
	sQuarrel.uiTicks = (uint16)iTicks;
	masQuarrels.Add(&sQuarrel);
	mcWalkers.SetBlockedFor(uiWho, uiOther, iTicks + STARE_TICKS);
	for (i = 0; i < 2; i++)
	{
		SetMood(auiWhos[i], (uint8)(abAngry[i] ? (uint8)CMO_Angry : (uint8)CMO_Cowed), auiWhos[1 - i], (uint32)iTicks);
		GetMood(auiWhos[i])->uiFearUntil = abAngry[i] ? GetMood(auiWhos[i])->uiFearUntil : muiTicks + FEAR_LASTS;
		Resent(auiWhos[i], auiWhos[1 - i], BLOCKED_RESENTED, CTR_Quarrel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that are over: one gives way, or gets hit.  Either may have thought of something else in the meantime.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassQuarrels(void)
{
	SCityQuarrel	sQuarrel;
	size			ui;

	for (ui = masQuarrels.NumElements(); ui > 0; ui--)
	{
		if (--masQuarrels.Get(ui - 1)->uiTicks > 0)
		{
			continue;
		}
		sQuarrel = *masQuarrels.Get(ui - 1);
		masQuarrels.RemoveAt(ui - 1, false);
		if ((mcWalkers.Get(sQuarrel.uiWho)->sPassing.uiState != PS_Blocked) || (mcWalkers.Get(sQuarrel.uiWho)->sPassing.uiFor != sQuarrel.uiOther))
		{
			continue;
		}
		if (sQuarrel.bFight && mcWalkers.IsWalking(sQuarrel.uiOther) && StartFight(sQuarrel.uiOther, sQuarrel.uiWho))
		{
			Follow(sQuarrel.uiOther);
			mcWalkers.SetBlockedFor(sQuarrel.uiWho, sQuarrel.uiOther, FIGHT_HELD);
			continue;
		}
		mcWalkers.GiveWay(sQuarrel.uiWho, sQuarrel.uiOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's pushed aside by somebody who gets up out of the road likes them a little less.  The hot-tempered may have it out with
// them, once they're both on the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassPushes(void)
{
	SCityQuarrel	sPushed;
	SBlocked		sShove;
	size			ui;

	for (ui = 0; ui < mcWalkers.NumShoves(); ui++)
	{
		sShove = *mcWalkers.GetShove(ui);
		Resent(sShove.uiOther, sShove.uiWho, PUSHED_RESENTED, CTR_Quarrel);
		SetMood(sShove.uiOther, CMO_Pushed, sShove.uiWho, 0);
		if ((GetScaleSide(GetCreature(sShove.uiOther)->uiScales, CSC_Calm) == SS_Second) && (Random(1, PUSHED_ONE_IN) == 1))
		{
			sPushed.uiWho = sShove.uiOther;
			sPushed.uiOther = sShove.uiWho;
			sPushed.uiTicks = PUSHED_TICKS;
			sPushed.bFight = false;
			masPushed.Add(&sPushed);
		}
	}
	for (ui = masPushed.NumElements(); ui > 0; ui--)
	{
		sPushed = *masPushed.Get(ui - 1);
		if (mcWalkers.Confront(sPushed.uiWho, sPushed.uiOther) || (--masPushed.Get(ui - 1)->uiTicks == 0))
		{
			masPushed.RemoveAt(ui - 1, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once a second: those who've been behind others for longer than they've patience for do something about it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassWaiting(void)
{
	SCityMood*	psMood;
	uint16		uiWho;
	uint16		uiPatience;
	size		ui;

	for (ui = mcWalkers.NumWalking(); ui > 0; ui--)
	{
		uiWho = mcWalkers.GetWalking(ui - 1);
		if (!mcWalkers.IsSeen(uiWho))
		{
			continue;
		}
		psMood = GetMood(uiWho);
		if (!mcWalkers.IsHeldUp(uiWho))
		{
			psMood->uiWaited = (uint16)((psMood->uiWaited > 0) ? psMood->uiWaited - 1 : 0);
			continue;
		}
		psMood->uiWaited = (uint16)(psMood->uiWaited + (mcWalkers.IsBehindBlocked(uiWho) ? 2 : 1));		//Two who argue are twice the nuisance.
		uiPatience = GetPatience(uiWho);
		if ((psMood->uiWaited >= uiPatience) && ((psMood->uiWaited >= uiPatience * PATIENCE_AHEAD) || IsLastInLine(uiWho)))
		{
			GiveUpWaiting(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In seconds.  Nobody gives up on what they were told to do or are running from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetPatience(uint16 uiWho)
{
	uint16	uiPatience;
	uint8	uiLevel;

	uiLevel = mpSteps->Get(uiWho)->sWant.sReason.uiLevel;
	if (mpSteps->IsFree(uiWho) || (uiLevel == BL_Reaction))
	{
		return UINT16_MAX / PATIENCE_AHEAD;
	}
	if (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second)
	{
		uiPatience = PATIENCE_LEAST;
	}
	else if (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_First)
	{
		uiPatience = PATIENCE_CALM;
	}
	else
	{
		uiPatience = ((GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Lively) == SS_First) || IsHurried(uiWho)) ? (uint16)PATIENCE_LIVELY : (uint16)PATIENCE_MOST_HAVE;
	}
	return (uint16)((uiLevel == BL_Duty) ? uiPatience * PATIENCE_DUTY : uiPatience);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody's waiting for them, so that there's room to turn round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLastInLine(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiOther = mcWalkers.GetWalking(ui);
		if ((mcWalkers.Get(uiOther)->sPassing.uiHeldBy == uiWho) && (uiOther != uiWho) && mcWalkers.IsHeldUp(uiOther))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's been held up by them for longer than it takes to get by whoever only stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsInTheWay(uint16 uiWho)
{
	SPassing*	psPassing;
	size		ui;

	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		psPassing = &mcWalkers.Get(mcWalkers.GetWalking(ui))->sPassing;
		if ((psPassing->uiHeldBy == uiWho) && (psPassing->uiHeld >= IN_THE_WAY))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They go round if there's another way.  If there isn't they do something that isn't past there, unless it's a duty, and don't
// go back until it's been clear for a while.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::GiveUpWaiting(uint16 uiWho)
{
	SCityJam*	psJam;
	SCityJam	sBefore;
	uint16		uiBy;

	GetMood(uiWho)->uiWaited = 0;
	uiBy = mcWalkers.Get(uiWho)->sPassing.uiHeldBy;
	if (!mcWalkers.IsWalking(uiBy))
	{
		return;
	}
	psJam = GetJam(uiWho);
	sBefore = *psJam;
	psJam->bOnStair = mcWalkers.IsOnStair(uiBy) || mcWalkers.IsOnStair(uiWho);
	psJam->sTurned = mcWalkers.GetPlace(uiWho);
	psJam->sBlocked = mcWalkers.GetPlace(uiBy);
	psJam->sGoal = mcWalkers.Get(uiWho)->sGoal;
	if (mcWalkers.GoRound(uiWho, uiBy))
	{
		psJam->bAvoided = false;
		SetMood(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
		return;
	}
	if (mpSteps->Get(uiWho)->sWant.sReason.uiLevel == BL_Duty)
	{
		return;
	}
	psJam->bAvoided = true;
	mcStanding.Leave(uiWho);		//Where they were going isn't theirs any more.
	psJam->uiUntil = (uint16)(muiNow + JAM_MINUTES);
	SetPlace(uiWho, psJam->sTurned);
	if (!Reconsider(uiWho))
	{
		*psJam = sBefore;		//There's nothing else that they'd rather do.
		return;
	}
	SetMood(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
	Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute, for someone who's given up on a way: whether there are still people held up there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassJam(uint16 uiWho)
{
	SCityJam*	psJam;
	SInt32Vec2	sFine;
	uint16		uiOther;
	size		ui;
	int32		iHeld;

	psJam = GetJam(uiWho);
	if (!psJam->bAvoided)
	{
		return;
	}
	sFine = GetPlaceFine(psJam->sBlocked);
	iHeld = 0;
	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiOther = mcWalkers.GetWalking(ui);
		if (mcWalkers.IsHeldUp(uiOther) && (abs(mcWalkers.Get(uiOther)->iStorey - GetPlaceStorey(psJam->sBlocked)) <= 1) &&
			(abs(mcWalkers.Get(uiOther)->sPlace.x - sFine.x * WALK_UNITS) < JAM_NEAR) && (abs(mcWalkers.Get(uiOther)->sPlace.y - sFine.y * WALK_UNITS) < JAM_NEAR))
		{
			iHeld++;
		}
	}
	if (iHeld >= JAM_CLEAR_UNDER)
	{
		psJam->uiUntil = (uint16)(muiNow + JAM_MINUTES);
	}
	psJam->bAvoided = !IsMinutePast(muiNow, psJam->uiUntil);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd have to go by where they gave up waiting to get there, as near as can be told without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPastJam(uint16 uiWho, SPlace sPlace)
{
	SCityJam*		psJam;
	CIndoorWays*	pcWays;
	SInt32Vec2		sTurned;
	SInt32Vec2		sJam;
	SInt32Vec2		sTo;
	int32			iUp;

	psJam = GetJam(uiWho);
	if (!psJam->bAvoided)
	{
		return false;
	}
	pcWays = msParts.pcWays;
	if (sPlace.Is(psJam->sGoal))
	{
		return true;
	}
	if (pcWays->GetLotOf(psJam->sTurned) != CITY_NONE)
	{
		if (!pcWays->IsSameLot(psJam->sTurned, sPlace))
		{
			return !pcWays->IsSameLot(psJam->sTurned, psJam->sGoal);
		}
		iUp = GetPlaceStorey(psJam->sGoal) - GetPlaceStorey(psJam->sTurned);
		if (psJam->bOnStair || (iUp != 0))
		{
			return (GetPlaceStorey(sPlace) - GetPlaceStorey(psJam->sTurned)) * iUp > 0;
		}
	}
	sTurned = GetPlaceFine(psJam->sTurned);
	sJam = GetPlaceFine(psJam->sBlocked);
	sTo = GetPlaceFine(sPlace);
	return (sJam.x - sTurned.x) * (sTo.x - sJam.x) + (sJam.y - sTurned.y) * (sTo.y - sJam.y) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// They don't turn round for what's past where they've just been waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPutOff(uint16 uiWho, const SWant* psWant)
{
	if (psWant->uiOffer != ITEM_NONE)
	{
		return IsPastJam(uiWho, mpOffers->Get(psWant->uiOffer)->sPlace);
	}
	if (psWant->sReason.uiWho != BEHAVIOUR_NONE)
	{
		return IsPastJam(uiWho, GetPlace(psWant->sReason.uiWho));
	}
	return !IsTaskIdle(psWant->uiTask) && IsPastJam(uiWho, GetCreature(uiWho)->sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// Two who argue have their arms up in turn.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetArguingPose(uint16 uiWho)
{
	SCityMood*	psMood;

	psMood = GetMood(uiWho);
	if ((mcWalkers.Get(uiWho)->sPassing.uiState != PS_Blocked) || (psMood->uiMood != CMO_Angry) || (psMood->uiUntil <= muiTicks) || (psMood->uiAbout == BEHAVIOUR_NONE))
	{
		return PERSON_POSE(CPO_Standing, PAR_Down);
	}
	if (((muiTicks / ARGUE_TURN + ((uiWho < psMood->uiAbout) ? 1 : 0)) & 1) == 0)
	{
		return PERSON_POSE(CPO_Standing, PAR_Down);
	}
	return ((muiTicks / ARGUE_TURN & 2) == 0) ? (uint8)PERSON_POSE(CPO_Standing, PAR_Reaching) : (uint8)PERSON_POSE(CPO_Standing, PAR_ToHead);
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "angry with Mira Okafor, who's in the way".  False if nobody's bothered them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::AppendMood(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SCityMood*	psMood;

	psMood = GetMood(uiWho);
	if ((psMood->uiMood == CMO_None) || (psMood->uiUntil <= muiTicks))
	{
		return false;
	}
	if (psMood->uiMood == CMO_FedUp)
	{
		pszDest->Append(GetJam(uiWho)->bOnStair ? "fed up waiting on the stairs" : "fed up waiting behind others");
		pszDest->Append(GetJam(uiWho)->bAvoided ? "" : ", and going round");
		if (!mpSteps->IsFree(uiWho))
		{
			pszDest->Append(": now ")->Append(GetTask(GetTaskOf(uiWho))->szName);
			pszDest->Append((IsGoing(uiWho) && (GetTaskOf(uiWho) != CTA_GoHome)) ? " (on the way there)" : "");
		}
		return true;
	}
	pszDest->Append((psMood->uiMood == CMO_Pushed) ? "annoyed with " : ((psMood->uiMood == CMO_Angry) ? "angry with " : "intimidated by "));
	AppendName(pszDest, psMood->uiAbout, pasLinks);
	pszDest->Append((psMood->uiMood == CMO_Pushed) ? ", who pushed past them" : ", who's in the way");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What they're in the road for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendRoadside(CChars* pszDest, uint16 uiWho)
{
	const char*	szKind;
	uint8		uiBy;

	if (!mcWalkers.IsInRoad(uiWho))
	{
		return;
	}
	if (mcWalkers.GetRoadside(uiWho) == RO_None)
	{
		pszDest->Append(mcWalkers.Get(uiWho)->bRunning ? ", running across the road" : (IsHurried(uiWho) ? ", dashing across, as they're late" : ", dashing across the road"));
		return;
	}
	uiBy = mcWalkers.Get(uiWho)->sPassing.uiRoadBy;
	if (mcWalkers.GetRoadside(uiWho) == RO_Out)
	{
		pszDest->Append(", walking in the road, as the pavement's full");
	}
	else if (uiBy < VK_Max)
	{
		szKind = gasVehicleKinds[uiBy].szName;
		pszDest->Append((szKind[0] == 'a') ? ", getting out of an " : ", getting out of a ")->Append(szKind)->Append("'s way");
	}
	else
	{
		pszDest->Append(", getting back up on the pavement");
	}
}

