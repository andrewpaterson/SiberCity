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
// Who talks to whom: two who meet in the street, those who stand or sit beside each other, and whoever's come to be with somebody.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "ShopTables.h"
#include "PersonClothes.h"
#include "StandingHabits.h"


#define TALKERS_EACH			256		//How many a thread sees to at a time.
#define TALK_MEET			160		//WALK_UNITS between two on their way who stop for each other,
#define TALK_MEET_LEAST		60		//if they aren't as good as past already.
#define TALK_APART			240		//They've had to make way for others, and are too far from each other to go on.
#define TALK_BESIDE			320		//And between two who only stand or sit there.
#define TALK_WITH			640		//And between those of whom one's come to be with the other.
#define TALK_STREET_LEAST	100		//Ticks that they talk for in the street,
#define TALK_STREET_MORE	200		//and how much longer some do.
#define TALK_MOST			600		//Ticks that two who stand there do.
#define TALK_COUNTS			90		//Ticks before it's done them any good.
#define TALK_AGAIN_STREET	3600	//Ticks before somebody stops for a talk again,
#define TALK_AGAIN			900		//or has another where they stand.
#define TALK_LIVELY			85		//Of 100 times that they could, how often the lively stop,
#define TALK_EVEN			55		//those who are nothing in particular,
#define TALK_QUIET			20		//and the solitary.
#define COMPANY_STRENGTH	45		//How much whoever's sought out would sooner stay where they are.
#define SOUGHT_SPARE		45		//Minutes until they're due somewhere, or nobody goes to be with them.
#define SEAT_BY_THEM		9		//Fine cells from somebody that a seat's still by them.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STalk::Init(void)
{
	uiWith = BEHAVIOUR_NONE;
	uiFrom = 0;
	uiUntil = 0;
	uiNext = 0;
	bStreet = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are talking go on or stop, and others begin.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassTalks(void)
{
	uint16	uiWho;

	ShareAmong(msParts.pcThreads, ShareMayTalk, this, NumWhos(), TALKERS_EACH);
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (*mauiMay.Get(uiWho) == 0)
		{
			continue;
		}
		if (IsTalking(uiWho))
		{
			PassTalk(uiWho);
		}
		else if ((muiTicks + uiWho * TALK_TICKS) % TALK_LOOKS == 0)
		{
			TalkBeside(uiWho);
		}
		if (mcWalkers.IsWalking(uiWho) && !IsTalking(uiWho))
		{
			MeetInStreet(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShareMayTalk(void* pvPeople, size uiFrom, size uiEnd)
{
	CCityBehaviour*	pcPeople;
	size			ui;

	pcPeople = (CCityBehaviour*)pvPeople;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		*pcPeople->mauiMay.Get(ui) = pcPeople->MayTalk((uint16)ui) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether PassTalks would find anything for them to do, as things are.  It only reads.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayTalk(uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	if (IsTalking(uiWho) || (((muiTicks + uiWho * TALK_TICKS) % TALK_LOOKS == 0) && (IsWithThem(uiWho) || (FindBeside(uiWho) != BEHAVIOUR_NONE))))
	{
		return true;
	}
	if (!mcWalkers.IsWalking(uiWho) || !CanStopToTalk(uiWho))
	{
		return false;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && MayMeet(uiWho, uiOther))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
STalk* CCityBehaviour::GetTalk(uint16 uiWho) { return &masNow.Get(uiWho)->sTalk; }
bool CCityBehaviour::IsTalking(uint16 uiWho) { return GetTalk(uiWho)->uiWith != BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// How likely they are to stop for a talk with somebody they like, of 100.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetTalkative(uint16 uiWho)
{
	EScaleSide	eLively;

	eLively = GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Lively);
	return (eLively == SS_First) ? TALK_LIVELY : ((eLively == SS_Second) ? TALK_QUIET : TALK_EVEN);
}


//////////////////////////////////////////////////////////////////////////
//
// On their way with time to spare, and nothing else has stopped them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanStopToTalk(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mcWalkers.Get(uiWho);
	return (GetCreature(uiWho)->uiLife == CLF_Well) && mcWalkers.IsWalking(uiWho) && mcWalkers.IsOnFoot(psWalker) && (psWalker->uiLeg != WK_Over) && mcWalkers.IsShown(mcWalkers.GetPlace(uiWho)) && !psWalker->bRunning && (psWalker->uiHaste == HA_None) && !psWalker->bStill && !mcWalkers.IsInRoad(uiWho) && !IsTalking(uiWho) &&
		(muiTicks >= GetTalk(uiWho)->uiNext) && IsGoing(uiWho) && (GetOnlooker(uiWho)->uiDoes == OL_Nothing) && HasTimeToStand(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Two people's for the hour, whichever of them asks, and nobody else's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetPairHash(uint16 uiWho, uint16 uiOther, uint32 uiSalt)
{
	return HashMix32(HashMix32(uiSalt + muiNow / 60 * 7919u) + ((uint32)Lesser(uiWho, uiOther) << 16) + Greater(uiWho, uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two who could both stop would, there where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayMeet(uint16 uiWho, uint16 uiOther)
{
	uint32	uiPair;
	int32	iFar;

	if (!CanStopToTalk(uiOther))
	{
		return false;
	}
	iFar = GetPassFar(mcWalkers.Get(uiWho)->sPlace, mcWalkers.Get(uiOther)->sPlace);
	uiPair = GetPairHash(uiWho, uiOther, muiSeed * 91);
	return !((iFar > TALK_MEET) || (iFar < TALK_MEET_LEAST) || (mcWalkers.Get(uiWho)->iStorey != mcWalkers.Get(uiOther)->iStorey) || (GetRoomAt(mcWalkers.GetPlace(uiWho)) != GetRoomAt(mcWalkers.GetPlace(uiOther))) ||
		((int32)(uiPair % 100) >= Lesser(GetTalkative(uiWho), GetTalkative(uiOther))) || !IsClearToStand(uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Two who like each other and come face to face on their way may stop for a talk.  Whether they do is settled for the hour.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MeetInStreet(uint16 uiWho)
{
	uint16	uiOther;
	uint32	uiPair;
	uint8	ui;

	if (!CanStopToTalk(uiWho))
	{
		return;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther == BEHAVIOUR_NONE) || !MayMeet(uiWho, uiOther))
		{
			continue;
		}
		uiPair = GetPairHash(uiWho, uiOther, muiSeed * 91);
		if (StandStill(uiWho, mcWalkers.Get(uiOther)->sPlace))
		{
			StandStill(uiOther, mcWalkers.Get(uiWho)->sPlace);
			BeginTalk(uiWho, uiOther, TALK_STREET_LEAST + uiPair / 100 % TALK_STREET_MORE, true);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're there for a while with nothing that keeps them from talking: sitting about, at a table, before the television, waiting their
// turn or with somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAtEase(uint16 uiWho)
{
	const STaskStep*	psStep;

	if ((GetCreature(uiWho)->uiLife != CLF_Well) || mcWalkers.IsWalking(uiWho) || (GetCreature(uiWho)->uiAge == CAG_Baby) || IsAsleep(uiWho) || !mcWalkers.IsShown(GetPlace(uiWho)) || (GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE))
	{
		return false;
	}
	if (mpSteps->IsFree(uiWho))
	{
		return true;
	}
	psStep = mpSteps->GetStep(this, uiWho);
	if ((psStep == NULL) || ((psStep->uiAct != TA_Do) && (psStep->uiAct != TA_Wait) && !IsQueuing(uiWho)))
	{
		return false;
	}
	switch (GetTaskOf(uiWho))
	{
	case CTA_Linger:
	case CTA_SeekOut:
	case PTA_KeepCompany:
	case PTA_Visit:
	case PTA_JoinMeal:
	case PTA_SitAbout:
	case PTA_Television:
	case PTA_EatAtHome:
	case PTA_EatOut:
	case PTA_EatFromMachine:
	case PTA_EatAtStall:
	case PTA_Smoke:
	case PTA_Drink:
	case PTA_PlayCards:
	case PTA_HangAbout:
	case PTA_Shop:
	case PTA_FindWork:
	case PTA_Laundry:
	case PTA_SitOutside:
	case PTA_Stroll:
	case PTA_MeetUp:
	case PTA_KeepStreets:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether either of them has come to be with the other.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsEitherWith(uint16 uiWho, uint16 uiOther) { return IsWith(uiWho, uiOther) || IsWith(uiOther, uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Near enough to each other where they are, in one room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsBesideToTalk(uint16 uiWho, uint16 uiOther)
{
	SPlace	sPlace;
	SPlace	sTheirs;

	sPlace = GetPlace(uiWho);
	sTheirs = GetPlace(uiOther);
	return (GetPlaceStorey(sPlace) == GetPlaceStorey(sTheirs)) && (GetPassFar(GetFeet(uiWho), GetFeet(uiOther)) <= (IsEitherWith(uiWho, uiOther) ? TALK_WITH : TALK_BESIDE)) && (GetRoomAt(sPlace) == GetRoomAt(sTheirs)) &&
		(msParts.pcWays->GetDoorOf(sPlace) == msParts.pcWays->GetDoorOf(sTheirs));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's come to be with somebody talks to them, and they stay in for them from when the other sets out.  Others talk to whom
// they like, if they're next to each other.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TalkBeside(uint16 uiWho)
{
	uint16	uiOther;

	if (IsWithThem(uiWho))
	{
		uiOther = GetThem(uiWho);
		if (IsVisitTask(GetTaskOf(uiWho)) && (GetTaskOf(uiWho) != PTA_KeepCompany) && !IsWith(uiOther, uiWho))
		{
			StayFor(uiOther, uiWho);
		}
		if (!IsTalking(uiOther) && IsAtEase(uiWho) && IsAtEase(uiOther) && IsBesideToTalk(uiWho, uiOther))
		{
			BeginTalk(uiWho, uiOther, TALK_MOST, false);
		}
		return;
	}
	uiOther = FindBeside(uiWho);
	if (uiOther != BEHAVIOUR_NONE)
	{
		BeginTalk(uiWho, uiOther, TALK_STREET_LEAST + HashMix32(uiWho + muiTicks) % (TALK_MOST - TALK_STREET_LEAST), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're where they are for somebody else's company.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithThem(uint16 uiWho)
{
	return (IsVisitTask(GetTaskOf(uiWho)) || HasMet(uiWho, GetAppointment(uiWho)->uiWith)) && (GetThem(uiWho) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody they know by them, whom they'd talk to as each does what they do, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindBeside(uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	if ((muiTicks < GetTalk(uiWho)->uiNext) || !IsAtEase(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = GetLiked(uiWho, ui, 0);
		if ((uiOther == BEHAVIOUR_NONE) || IsTalking(uiOther) || (muiTicks < GetTalk(uiOther)->uiNext) || !IsAtEase(uiOther) || !IsBesideToTalk(uiWho, uiOther))
		{
			continue;
		}
		if ((int32)(GetPairHash(uiWho, uiOther, muiSeed * 93) % 100) < Lesser(GetTalkative(uiWho), GetTalkative(uiOther)))
		{
			return uiOther;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::BeginTalk(uint16 uiWho, uint16 uiOther, uint32 uiTicks, bool bStreet)
{
	STalk*	psTalk;
	int32	i;

	for (i = 0; i < 2; i++)
	{
		psTalk = GetTalk((i == 0) ? uiWho : uiOther);
		psTalk->uiWith = (i == 0) ? uiOther : uiWho;
		psTalk->uiFrom = muiTicks;
		psTalk->uiUntil = muiTicks + uiTicks;
		psTalk->bStreet = bStreet;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has nothing much to do stays where they are for somebody who's coming to be with them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::StayFor(uint16 uiWho, uint16 uiGuest)
{
	SWant	sWant;

	if (!mpSteps->IsFree(uiWho) && !IsTaskIdle(GetTaskOf(uiWho)))
	{
		return;
	}
	sWant.Init(PTA_KeepCompany, COMPANY_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiGuest);
	if (mpSteps->BreakIn(this, uiWho, &sWant))
	{
		mpSteps->Begin(this, uiWho, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest free seat to whom their task's about, if they're sitting, or else where they are already.  A child who's come along to eat doesn't wait
// until its parent sits down, and at a stall it's a place at the counter.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSeatByThem(uint16 uiWho, SStepAt* psAt)
{
	const STaskStep*	psStep;
	SRoomSpot*			psSpot;
	SPlace				sTheirs;
	uint32				uiSpot;
	uint32				uiOffer;
	uint16				uiThem;
	uint16				uiArea;
	int32				iNearest;
	int32				iFar;

	psAt->sPlace = GetPlace(uiWho);
	uiThem = GetThem(uiWho);
	psStep = (uiThem != BEHAVIOUR_NONE) ? mpSteps->GetStep(this, uiThem) : NULL;
	if ((psStep == NULL) || (((psStep->uiPose & CREATURE_LEGS) != CPO_Sitting) && (GetTaskOf(uiWho) != PTA_SitAlong)))
	{
		return;
	}
	sTheirs = GetPlace(uiThem);
	uiArea = msParts.pcHomes->GetAreaAt(sTheirs);
	uiOffer = (GetTaskOf(uiThem) == PTA_EatAtStall) ? mpSteps->Get(uiThem)->sWant.uiOffer : ITEM_NONE;
	uiOffer = (uiOffer != ITEM_NONE) ? FindOfferIn(uiWho, mpOffers->Get(uiOffer)->uiArea, SV_Stall, BEHAVIOUR_NONE) : ITEM_NONE;		//Its stools are in front of it.
	if ((uiOffer != ITEM_NONE) && ((mpOffers->Get(uiOffer)->uiHeldBy == BEHAVIOUR_NONE) || IsMinutePast(muiNow, mpOffers->Get(uiOffer)->uiHeldUntil)))		//They don't queue for one.
	{
		psAt->sPlace = mpOffers->Get(uiOffer)->sPlace;
		psAt->uiOffer = uiOffer;
		return;
	}
	iNearest = SEAT_BY_THEM;
	uiSpot = (uiArea != BEHAVIOUR_NONE) ? msParts.pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE;
	for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		psSpot = GetSpot(uiSpot);
		iFar = msParts.pcWays->GetFar(sTheirs, psSpot->sPlace);
		if ((iFar < iNearest) && !psSpot->sPlace.Is(sTheirs) && (GetRoomAt(sTheirs) == GetRoomAt(psSpot->sPlace)) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow))
		{
			iNearest = iFar;
			psAt->sPlace = psSpot->sPlace;
			psAt->uiOffer = psSpot->uiOffer;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Until they've said it all, or one of them has something else to do, is late or is in somebody's way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassTalk(uint16 uiWho)
{
	STalk*	psTalk;
	uint16	uiOther;
	bool	bGoesOn;

	psTalk = GetTalk(uiWho);
	uiOther = psTalk->uiWith;
	if (uiWho > uiOther)
	{
		return;		//The other sees to it.
	}
	if (psTalk->bStreet)
	{
		bGoesOn = mcWalkers.IsStill(uiWho) && mcWalkers.IsStill(uiOther) && (GetPassFar(mcWalkers.Get(uiWho)->sPlace, mcWalkers.Get(uiOther)->sPlace) <= TALK_APART) && HasTimeToStand(uiWho) && HasTimeToStand(uiOther) && !IsInTheWay(uiWho) && !IsInTheWay(uiOther);
	}
	else
	{
		bGoesOn = IsAtEase(uiWho) && IsAtEase(uiOther) && IsBesideToTalk(uiWho, uiOther);
	}
	if (!bGoesOn || (muiTicks >= psTalk->uiUntil))
	{
		EndTalk(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They each go their way.  It does both of them good, unless it was only a word or one of them had come to be with the other: that
// counts when they've done.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EndTalk(uint16 uiWho)
{
	STalk*	psTalk;
	uint16	uiOther;
	uint16	uiEach;
	bool	bStreet;
	int32	i;

	psTalk = GetTalk(uiWho);
	uiOther = psTalk->uiWith;
	bStreet = psTalk->bStreet;
	if ((muiTicks - psTalk->uiFrom >= TALK_COUNTS) && !IsEitherWith(uiWho, uiOther))
	{
		SpendTime(uiWho, uiOther);
	}
	for (i = 0; i < 2; i++)
	{
		uiEach = (i == 0) ? uiWho : uiOther;
		GetTalk(uiEach)->uiWith = BEHAVIOUR_NONE;
		GetTalk(uiEach)->uiNext = muiTicks + (bStreet ? TALK_AGAIN_STREET : TALK_AGAIN);
		if (bStreet && mcWalkers.IsStill(uiEach))
		{
			mcWalkers.SetStill(uiEach, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've come to be with that one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWith(uint16 uiWho, uint16 uiOther)
{
	return (IsVisitTask(GetTaskOf(uiWho)) && (GetThem(uiWho) == uiOther)) || HasMet(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsVisitTask(uint16 uiTask) { return (uiTask == CTA_SeekOut) || (uiTask == PTA_KeepCompany) || (uiTask == PTA_Visit) || (uiTask == PTA_BringMeal); }


//////////////////////////////////////////////////////////////////////////
//
// Not somebody who's at work, on their way, in the bathroom or in bed: they wait until there's somebody with time for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanSeekOut(uint16 uiWho, uint16 uiOther)
{
	bool	bStays;

	if (mcVisitors.IsOut(uiOther) || !CPersonWorld::CanSeekOut(uiWho, uiOther) || IsPastJam(uiWho, GetPlace(uiOther)) || mcWalkers.IsWalking(uiOther) || IsDue(uiOther, 0) || IsDue(uiOther, SOUGHT_SPARE))
	{
		return false;
	}
	bStays = IsHome(uiOther) || (!mpSteps->IsFree(uiOther) && IsTaskSocial(GetTaskOf(uiOther)));
	return bStays && (IsAtEase(uiOther) || (!mcWalkers.IsShown(GetPlace(uiOther)) && (mpSteps->IsFree(uiOther) || (mpSteps->Get(uiOther)->sWant.sReason.uiLevel == BL_Task))));
}

