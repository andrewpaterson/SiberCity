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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityLayout.h"
#include "FootPaths.h"
#include "StandingHabits.h"


#define HABIT_BEGINS		40		//Ticks into a round that the first one begins at the earliest,
#define HABIT_BEGINS_MORE	60		//and how much later it may.
#define HABIT_LEAST			40		//How long one takes,
#define HABIT_MORE			60		//and how much longer it may.
#define HABIT_FED_UP_AFTER	60		//Whoever's fed up does another as long after that one.
#define HABIT_LATE_STOOD	600		//Ticks that they've stood for before they look about more.
#define STEP_PACE			8		//WALK_UNITS a tick, for a step forward and back again,
#define SHIFT_PACE			2		//and for a shift from one foot to the other,
#define SHIFT_FAR			14		//that goes so far.
#define SHIFT_FRAMES		6		//How much quicker than they get anywhere their feet go.
#define SMOKE_DRAW			130		//Ticks from one draw on a cigarette to the next,
#define SMOKE_DRAWS			45		//and how long their hand's at their mouth for.
#define TALK_TURN			50		//Ticks that one of two who talk has the word for.


//////////////////////////////////////////////////////////////////////////
//
// How likely each is, against the others, for somebody who had stood for uiStood ticks when it began.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHabitWeight(const SIdler* psIdler, uint8 uiHabit, uint32 uiStood)
{
	bool	bLively;
	bool	bCalm;

	bLively = GetScaleSide(psIdler->uiScales, CSC_Lively) == SS_First;
	bCalm = GetScaleSide(psIdler->uiScales, CSC_Calm) == SS_First;
	switch (uiHabit)
	{
	case SH_ShiftFeet:	return bCalm ? 5 : 4;
	case SH_Look:		return 2 + (psIdler->bLate ? 3 : 0) + ((uiStood >= HABIT_LATE_STOOD) ? 2 : 0);
	case SH_Hands:		return psIdler->bStraight ? 0 : 3;
	case SH_Neck:		return (psIdler->bStraight || bCalm) ? 0 : (bLively ? 3 : 2);
	case SH_Reach:		return (psIdler->bStraight || !psIdler->bBuying) ? 0 : 3;
	case SH_Crouch:		return (psIdler->bStraight || !psIdler->bChild) ? 0 : 4;
	case SH_Step:		return (psIdler->bStraight || !psIdler->bChild) ? 0 : 4;
	default:			return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Never SH_Look if they've only just looked.
//
//////////////////////////////////////////////////////////////////////////
static uint8 ChooseHabit(const SIdler* psIdler, uint32 uiChance, uint32 uiStood, bool bMayLook)
{
	int32	iAll;
	int32	iLeft;
	uint8	uiHabit;

	iAll = 0;
	for (uiHabit = SH_None + 1; uiHabit < SH_Max; uiHabit++)
	{
		iAll += ((uiHabit == SH_Look) && !bMayLook) ? 0 : GetHabitWeight(psIdler, uiHabit, uiStood);
	}
	iLeft = (int32)(uiChance % (uint32)iAll);
	for (uiHabit = SH_None + 1; uiHabit < SH_Max; uiHabit++)
	{
		iLeft -= ((uiHabit == SH_Look) && !bMayLook) ? 0 : GetHabitWeight(psIdler, uiHabit, uiStood);
		if (iLeft < 0)
		{
			return uiHabit;
		}
	}
	return SH_ShiftFeet;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they just stand.  It comes from who they are and what the time is and from nothing else, so nothing has to be kept:
// it's the same if nobody watched them for a while, and two beside each other aren't in step.
//
//////////////////////////////////////////////////////////////////////////
bool FindStandingHabit(const SIdler* psIdler, SHabitNow* psDest)
{
	uint32	uiTick;
	uint32	uiChance;
	int32	iAt;
	int32	iBegins;
	int32	iTicks;
	bool	bSecond;

	psDest->uiHabit = SH_None;
	uiTick = psIdler->uiTick + HashMix32(psIdler->uiWho * 2654435761u) % HABIT_ROUND;
	uiChance = HashMix32(uiTick / HABIT_ROUND * 65537u + psIdler->uiWho);
	iAt = (int32)(uiTick % HABIT_ROUND);
	iBegins = HABIT_BEGINS + (int32)(uiChance % HABIT_BEGINS_MORE);
	iTicks = HABIT_LEAST + ((GetScaleSide(psIdler->uiScales, CSC_Calm) == SS_First) ? 0 : (int32)((uiChance >> 8) % HABIT_MORE));
	bSecond = psIdler->bFedUp && (iAt >= iBegins + iTicks);
	if (bSecond)
	{
		iBegins += iTicks + HABIT_FED_UP_AFTER;
		iTicks = HABIT_LEAST;
		uiChance = HashMix32(uiChance);
	}
	psDest->iInto = iAt - iBegins;
	psDest->iTicks = iTicks;
	if ((psDest->iInto < 0) || (psDest->iInto >= iTicks) || ((int64)psIdler->uiStood < (int64)HABIT_AFTER + psDest->iInto))
	{
		return false;
	}
	psDest->uiHabit = ChooseHabit(psIdler, uiChance >> 16, psIdler->uiStood - (uint32)psDest->iInto, !bSecond);
	psDest->uiChance = HashMix32(uiChance + 1);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way they look and where they are change only as they're drawn.  uiLook's where what they wait for comes from, or CS_Max.
//
//////////////////////////////////////////////////////////////////////////
void ShowStandingHabit(const SHabitNow* psHabit, uint8 uiLook, uint8* puiPose, SInt32Vec3* psPlace, uint8* puiFacing, uint32* puiWalked)
{
	SInt32Vec2	sStep;
	int32		iFar;
	int32		iMost;
	uint8		uiSide;

	switch (psHabit->uiHabit)
	{
	case SH_None:
		return;
	case SH_Hands:
		*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, ((*puiPose >> PERSON_ARMS_SHIFT) == PAR_InPockets) ? PAR_Down : PAR_InPockets);
		return;
	case SH_Neck:
		*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, PAR_ToHead);
		return;
	case SH_Look:
		uiSide = (uint8)(((psHabit->uiChance & 1) != 0) ? 1 : CS_Max - 1);
		*puiFacing = ((uiLook != CS_Max) && (uiLook != *puiFacing)) ? uiLook : (uint8)((*puiFacing + uiSide) & (CS_Max - 1));
		return;
	case SH_Reach:
		*puiPose = PERSON_POSE(CPO_Standing, PAR_Reaching);
		return;
	case SH_Crouch:
		*puiPose = PERSON_POSE(CPO_Crouching, PAR_Forward);
		return;
	case SH_Step:
		sStep = GetSideStep((ECitySide)*puiFacing);
		iMost = WALK_UNITS;
		iFar = Lesser(Lesser(psHabit->iInto, psHabit->iTicks - psHabit->iInto) * STEP_PACE, iMost);
		break;
	default:
		sStep = GetSideStep((ECitySide)((*puiFacing + 1) & (CS_Max - 1)));
		iMost = SHIFT_FAR;
		iFar = Lesser(Lesser(psHabit->iInto, psHabit->iTicks - psHabit->iInto) * SHIFT_PACE, iMost);
		break;
	}
	psPlace->x += sStep.x * iFar;
	psPlace->y += sStep.y * iFar;
	if (iFar != iMost)
	{
		*puiWalked = (uint32)(iFar * SHIFT_FRAMES);
		*puiPose = PERSON_POSE(CPO_Dawdling, *puiPose >> PERSON_ARMS_SHIFT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody with a cigarette has it at their mouth.
//
//////////////////////////////////////////////////////////////////////////
bool IsDrawingOnSmoke(uint16 uiWho, uint32 uiTick)
{
	return (uiTick + HashMix32(uiWho)) % SMOKE_DRAW < SMOKE_DRAWS;
}


//////////////////////////////////////////////////////////////////////////
//
// What the arms do of somebody who has been talking for uiSince ticks.  bFirst if they had the word first.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetTalkArms(uint16 uiWho, bool bFirst, uint32 uiSince)
{
	uint32	uiInto;

	uiInto = uiSince % TALK_TURN;
	if (((uiSince / TALK_TURN) & 1) == (bFirst ? 0u : 1u))
	{
		return (uint8)((uiInto < 16) ? PAR_Forward : ((uiInto < 26) ? PAR_Down : ((uiInto < 38) ? PAR_Reaching : PAR_Down)));
	}
	if (HashMix32(uiWho * 13u + uiSince / TALK_TURN) % 3 == 0)
	{
		return (uint8)(((uiInto > 20) && (uiInto < 40)) ? PAR_ToHead : PAR_Down);
	}
	return PAR_Down;
}

