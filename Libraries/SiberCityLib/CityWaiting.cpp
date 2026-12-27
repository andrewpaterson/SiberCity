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
#include "CityBehaviour.h"
#include "PersonClothes.h"
#include "ShopTables.h"
#include "StandingHabits.h"


#define WAITED_LONG			3			//Thirds of their patience: with 2 of them gone they're nearly out of it.
#define STOOD_UNKNOWN		2000		//Ticks, for whoever has nothing to do and has stood for who knows how long.
#define LEAN_AFTER			80			//Ticks before anybody leans on a wall,
#define LEAN_AFTER_MORE		80			//and how much longer some take.
#define LEAN_AGAINST		12			//How much nearer to it than the middle of a fine cell they are then.
#define LEAN_TIRED			90			//As tired as this and they do.
#define LEAN_SOME			4			//So does one in so many of the rest.
#define SMOKE_AFTER			100			//Ticks of waiting out of doors before somebody lights up,
#define SMOKE_AFTER_MORE	100			//and how much longer some take.
#define SMOKE_LASTS			700			//Until it counts as the smoke they'd have had.
#define SMOKE_DRAW			130			//Ticks from one draw on it to the next,
#define SMOKE_DRAWS			45			//and how long their hand's at their mouth for.
#define STEP_PACE			8			//WALK_UNITS a tick, for a step forward and back again,
#define SHIFT_PACE			2			//and for a shift from one foot to the other,
#define SHIFT_FAR			14			//that goes so far.
#define SHIFT_FRAMES		6			//How much quicker than they get anywhere their feet go.
#define SERVED_TICKS		40			//Since somebody last stood at a counter.


//////////////////////////////////////////////////////////////////////////
//
// That there's a customer in a room, for whoever stands behind the counter.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassCustomers(void)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint16				uiWho;
	uint16				uiRoom;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psDoing = mpSteps->Get(uiWho);
		if (mpSteps->IsFree(uiWho) || (psDoing->sWant.uiOffer == ITEM_NONE))
		{
			continue;
		}
		psStep = mpSteps->GetStep(this, uiWho);
		if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psStep->uiAct != TA_Go))
		{
			uiRoom = msParts.pcWays->GetRoomAt(mpOffers->Get(psDoing->sWant.uiOffer)->sPlace);
			if (uiRoom != CITY_NONE)
			{
				*mauiCustomers.Get(uiRoom) = muiTicks;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they work as while they're at it, NULL if they aren't or it's somewhere that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* CCityBehaviour::GetWorkAtHand(uint16 uiWho) { return IsAtPost(uiWho) ? GetWorkOf(GetPerson(uiWho)->uiPost) : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're behind a counter with nobody there to serve.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithoutCustomers(uint16 uiWho)
{
	const SWorkKind*	psKind;
	uint16				uiRoom;

	psKind = GetWorkAtHand(uiWho);
	if ((psKind == NULL) || (psKind->uiOpens == SV_None) || mpSteps->IsFree(uiWho) || (mpSteps->Get(uiWho)->sWant.uiTask != PTA_Work))
	{
		return false;
	}
	uiRoom = msParts.pcWays->GetRoomAt(GetPlace(uiWho));
	return (uiRoom != CITY_NONE) && (muiTicks >= *mauiCustomers.Get(uiRoom) + SERVED_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who guard something or are out on the beat.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnGuard(uint16 uiWho)
{
	const SWorkKind*	psKind;

	psKind = GetWorkAtHand(uiWho);
	return (psKind != NULL) && ((psKind->uiDress == PDR_Police) || (psKind->uiRoom == RK_Reception));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they do nothing but stand there, in uiPose of a step.  Not whoever talks to somebody, or has something in hand to do.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsIdle(uint16 uiWho, const STaskStep* psStep, uint8 uiPose)
{
	uint8	uiArms;

	if (psStep == NULL)
	{
		return !IsAsleep(uiWho);
	}
	if ((((uiPose & CREATURE_LEGS) != CPO_Standing) && ((uiPose & CREATURE_LEGS) != CPO_Leaning)) || ((GetThem(uiWho) != BEHAVIOUR_NONE) && IsWithin(uiWho, GetThem(uiWho), 1)))
	{
		return false;
	}
	uiArms = (uint8)(uiPose >> PERSON_ARMS_SHIFT);
	return ((psStep->uiAct == TA_Do) || (psStep->uiAct == TA_Wait) || IsQueuing(uiWho)) && ((uiArms == PAR_Down) || (uiArms == PAR_InPockets) || IsWithoutCustomers(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've had nearly enough of waiting: for others who are in the way, or in a queue for something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNearlyFedUp(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint16				uiGone;

	if (mcWalkers.IsWalking(uiWho))
	{
		return (uint32)GetMood(uiWho)->uiWaited * WAITED_LONG >= (uint32)GetPatience(uiWho) * (WAITED_LONG - 1);
	}
	psStep = mpSteps->GetStep(this, uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Wait))
	{
		return false;
	}
	uiGone = GetMinutesAt(uiWho);
	return (uint32)uiGone * WAITED_LONG >= (uint32)psStep->uiMinutes * (WAITED_LONG - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've been at the step that they're at.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetMinutesAt(uint16 uiWho)
{
	return (uint16)(muiNow - mpSteps->Get(uiWho)->uiBegan);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd lean on a wall if there is one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLeaner(uint16 uiWho)
{
	SCreature*	psCreature;

	psCreature = GetCreature(uiWho);
	if ((psCreature->uiAge == CAG_Child) || (psCreature->uiAge == CAG_Baby) || IsAtPost(uiWho))
	{
		return false;
	}
	return (GetAgeOfWear(psCreature->uiAge) == AG_Teen) || (psCreature->auiLevels[CN_Tiredness] <= LEAN_TIRED) || (HashMix32(uiWho * 7u + 3) % LEAN_SOME == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they light up while they wait: those who smoke do when it's time for one, out of doors and not on guard.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSmokingNow(uint16 uiWho, uint32 uiStood)
{
	SPerson*	psPerson;

	psPerson = GetPerson(uiWho);
	return ((psPerson->uiHabits & HABIT_SMOKES) != 0) && !IsOnGuard(uiWho) && (uiStood >= SMOKE_AFTER + HashMix32(uiWho * 13u) % SMOKE_AFTER_MORE) && IsMinutePast(muiNow, (uint16)(psPerson->uiSmoked + SMOKE_EACH)) &&
		(mcWalkers.IsAtStop(uiWho) || (!mcWalkers.IsWalking(uiWho) && (msParts.pcWays->GetRoomAt(GetPlace(uiWho)) == CITY_NONE)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has got through one while they waited needn't go for one later.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassSmokes(void)
{
	uint32	uiStood;
	uint16	uiWho;
	size	ui;

	for (ui = 0; ui < mcWalkers.NumWalking(); ui++)
	{
		uiWho = mcWalkers.GetWalking(ui);
		if (!mcWalkers.IsAtStop(uiWho) || !mcWalkers.IsSeen(uiWho))
		{
			continue;
		}
		uiStood = mcWalkers.Get(uiWho)->uiStood;
		if ((uiStood >= SMOKE_LASTS) && IsSmokingNow(uiWho, uiStood - SMOKE_LASTS))
		{
			GetPerson(uiWho)->uiSmoked = muiNow;
			Meet(uiWho, CN_Fun, CREATURE_FUN);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With a cigarette they've a hand at their mouth now and then, and down with it in between.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShowSmoke(uint16 uiWho, uint8* puiPose, SPersonShown* psDest)
{
	bool	bDraws;

	bDraws = (muiTicks + HashMix32(uiWho)) % SMOKE_DRAW < SMOKE_DRAWS;
	psDest->uiSmoke = (uint8)(bDraws ? SK_AtMouth : SK_InHand);
	*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, bDraws ? PAR_ToHead : PAR_Down);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever small thing somebody does who has stood for uiStood ticks with nothing to do.  Where they are and which way they look
// change only as they're drawn: they've their place in a queue still.  uiLook's where what they wait for comes from, or CS_Max.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShowHabit(uint16 uiWho, uint32 uiStood, uint8 uiLook, uint8* puiPose, SPersonShown* psDest)
{
	SIdler	sIdler;
	SHabitNow	sHabit;
	SInt32Vec2	sStep;
	int32		iFar;
	int32		iMost;
	uint8		uiSide;

	sIdler.uiWho = uiWho;
	sIdler.uiTick = muiTicks;
	sIdler.uiStood = uiStood;
	sIdler.uiScales = GetCreature(uiWho)->uiScales;
	sIdler.bChild = GetCreature(uiWho)->uiAge == CAG_Child;
	sIdler.bStraight = (psDest->eCarried != TH_None) || IsOnGuard(uiWho);
	sIdler.bLate = IsHurried(uiWho);
	sIdler.bBuying = !mcWalkers.IsWalking(uiWho) && IsQueuing(uiWho) && (mpSteps->Get(uiWho)->sWant.uiTask == PTA_Shop);
	sIdler.bFedUp = IsNearlyFedUp(uiWho);
	if (!FindStandingHabit(&sIdler, &sHabit))
	{
		return;
	}
	sStep = GetSideStep((ECitySide)psDest->uiFacing);
	if ((sHabit.uiHabit == SH_Step) && (mcWalkers.IsWalking(uiWho) || !mcStanding.CanStep(uiWho, GetPlace(uiWho), psDest->uiFacing)))
	{
		sHabit.uiHabit = SH_ShiftFeet;
	}
	switch (sHabit.uiHabit)
	{
	case SH_Hands:
		*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, ((*puiPose >> PERSON_ARMS_SHIFT) == PAR_InPockets) ? PAR_Down : PAR_InPockets);
		return;
	case SH_Neck:
		*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, PAR_ToHead);
		return;
	case SH_Look:
		uiSide = (uint8)(((sHabit.uiChance & 1) != 0) ? 1 : CS_Max - 1);
		psDest->uiFacing = ((uiLook != CS_Max) && (uiLook != psDest->uiFacing)) ? uiLook : (uint8)((psDest->uiFacing + uiSide) & (CS_Max - 1));
		return;
	case SH_Reach:
		*puiPose = PERSON_POSE(CPO_Standing, PAR_Reaching);
		return;
	case SH_Crouch:
		*puiPose = PERSON_POSE(CPO_Crouching, PAR_Forward);
		return;
	case SH_Step:
		iMost = WALK_UNITS;
		iFar = Lesser(Lesser(sHabit.iInto, sHabit.iTicks - sHabit.iInto) * STEP_PACE, iMost);
		break;
	default:
		sStep = GetSideStep(GetSideAfter(psDest->uiFacing));
		iMost = SHIFT_FAR;
		iFar = Lesser(Lesser(sHabit.iInto, sHabit.iTicks - sHabit.iInto) * SHIFT_PACE, iMost);
		break;
	}
	psDest->sPlace.x += sStep.x * iFar;
	psDest->sPlace.y += sStep.y * iFar;
	if (iFar != iMost)
	{
		psDest->uiWalked = (uint32)(iFar * SHIFT_FRAMES);
		*puiPose = PERSON_POSE(CPO_Dawdling, *puiPose >> PERSON_ARMS_SHIFT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who has stopped on their way: at a stop, at a lift, or behind others.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShowStopped(uint16 uiWho, uint8* puiPose, SPersonShown* psDest)
{
	uint32	uiStood;

	if (ShowTalk(uiWho, puiPose, psDest))
	{
		return;
	}
	uiStood = mcWalkers.Get(uiWho)->uiStood;
	if ((uiStood < HABIT_AFTER) || (mcWalkers.Get(uiWho)->sPassing.uiState != PS_None) || mcWalkers.IsBeside(uiWho))
	{
		return;
	}
	if ((psDest->eCarried == TH_None) && IsSmokingNow(uiWho, uiStood))
	{
		ShowSmoke(uiWho, puiPose, psDest);
		return;
	}
	if (!mcWalkers.IsStill(uiWho))
	{
		FindTroubleSide(uiWho, &psDest->uiFacing);
	}
	ShowHabit(uiWho, uiStood, mcWalkers.FindLook(uiWho), puiPose, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's where they were going, and on the floor.  bAtSpot if they're at something that they face.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShowStanding(uint16 uiWho, const STaskStep* psStep, bool bAtSpot, uint8* puiPose, SPersonShown* psDest)
{
	SInt32Vec2	sStep;
	uint32		uiStood;
	int32		iFar;
	uint8		uiWall;
	bool		bIdle;
	bool		bWall;
	bool		bLeans;
	bool		bSmokes;

	bIdle = IsIdle(uiWho, psStep, *puiPose);
	uiStood = (psStep != NULL) ? (uint32)Greater((int32)GetMinutesAt(uiWho) * TICKS_IN_MINUTE + (int32)(muiTicks - muiMinuteAt), (int32)mcStanding.GetStood(uiWho)) : STOOD_UNKNOWN;
	bSmokes = (psStep != NULL) && (mpSteps->Get(uiWho)->sWant.uiTask == PTA_Smoke) && (psStep->uiAct == TA_Do);
	bSmokes = bSmokes || (bIdle && (psDest->eCarried == TH_None) && IsSmokingNow(uiWho, uiStood));
	if (bIdle && IsWithoutCustomers(uiWho))
	{
		*puiPose = PERSON_POSE(CPO_Standing, PAR_Down);
	}
	if (!bAtSpot)
	{
		uiWall = 0;
		iFar = 0;
		bWall = mcStanding.FindWall(uiWho, GetPlace(uiWho), &uiWall, &iFar) && (iFar == 0);
		bLeans = ((*puiPose & CREATURE_LEGS) == CPO_Leaning) || (bIdle && (psDest->eCarried == TH_None) && IsLeaner(uiWho) && (uiStood >= LEAN_AFTER + HashMix32(uiWho * 5u) % LEAN_AFTER_MORE));
		bLeans = bLeans && bWall;		//Nobody leans on thin air.
		if ((*puiPose & CREATURE_LEGS) != CPO_Crouching)
		{
			*puiPose = PERSON_POSE(bLeans ? CPO_Leaning : CPO_Standing, *puiPose >> PERSON_ARMS_SHIFT);
		}
		if (bWall)
		{
			sStep = GetSideStep((ECitySide)uiWall);
			psDest->uiFacing = (uint8)GetOppositeSide((ECitySide)uiWall);
			psDest->sPlace.x += bLeans ? sStep.x * LEAN_AGAINST : 0;
			psDest->sPlace.y += bLeans ? sStep.y * LEAN_AGAINST : 0;
		}
		if (bIdle && !bLeans)
		{
			FindTroubleSide(uiWho, &psDest->uiFacing);
		}
	}
	if (bSmokes)
	{
		ShowSmoke(uiWho, puiPose, psDest);
	}
	else if (bIdle)
	{
		ShowHabit(uiWho, uiStood, CS_Max, puiPose, psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as ", waiting for the lift, and running out of patience".
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendWaiting(CChars* pszDest, uint16 uiWho)
{
	const char*	szFor;

	szFor = NULL;
	if (mcWalkers.IsWalking(uiWho) && mcWalkers.IsSeen(uiWho) && !mcWalkers.IsStill(uiWho) && (mcWalkers.Get(uiWho)->uiStood >= HABIT_AFTER))
	{
		if (mcWalkers.IsAtStop(uiWho))
		{
			szFor = mcWalkers.IsAtPlatform(uiWho) ? ", waiting for a train" : ", waiting for a bus";
		}
		else
		{
			szFor = mcWalkers.IsByLift(uiWho) ? ", waiting for the lift" : (mcWalkers.IsHeldUp(uiWho) ? ", waiting behind others" : NULL);
		}
	}
	else if (!mcWalkers.IsWalking(uiWho) && IsQueuing(uiWho))
	{
		szFor = ", waiting their turn";
	}
	if (szFor != NULL)
	{
		pszDest->Append(szFor);
		pszDest->Append(IsNearlyFedUp(uiWho) ? ", and running out of patience" : "");
	}
}

