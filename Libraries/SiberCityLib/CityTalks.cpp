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
#include "CityTalks.h"
#include "ShopTables.h"
#include "PersonClothes.h"


#define TALKERS_EACH		256		//How many a thread sees to at a time.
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
	uiSpare = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiMay.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::Kill(void)
{
	mauiMay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There's room for all of them.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::Make(void)
{
	mauiMay.ReInit();
	mauiMay.AddNum(mpcPeople->NumWhos());
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are talking go on or stop, and others begin.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::Pass(void)
{
	uint16	uiWho;

	ShareAmong(mpcPeople->GetParts()->pcThreads, ShareMayTalk, this, mpcPeople->NumWhos(), TALKERS_EACH);
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (*mauiMay.Get(uiWho) == 0)
		{
			continue;
		}
		if (IsTalking(uiWho))
		{
			PassOf(uiWho);
		}
		else if ((mpcPeople->GetTicks() + uiWho * TALK_TICKS) % TALK_LOOKS == 0)
		{
			TalkBeside(uiWho);
		}
		if (mpcPeople->GetWalkers()->IsWalking(uiWho) && !IsTalking(uiWho))
		{
			MeetInStreet(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::ShareMayTalk(void* pvTalks, size uiFrom, size uiEnd)
{
	CCityTalks*	pcTalks;
	size		ui;

	pcTalks = (CCityTalks*)pvTalks;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		*pcTalks->mauiMay.Get(ui) = pcTalks->MayTalk((uint16)ui) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether PassTalks would find anything for them to do, as things are.  It only reads.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTalks::MayTalk(uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	if (IsTalking(uiWho) || (((mpcPeople->GetTicks() + uiWho * TALK_TICKS) % TALK_LOOKS == 0) && (IsWithThem(uiWho) || (FindNeighbour(uiWho) != BEHAVIOUR_NONE))))
	{
		return true;
	}
	if (!mpcPeople->GetWalkers()->IsAnyShown() || !mpcPeople->GetWalkers()->IsWalking(uiWho) || !CanStopToTalk(uiWho))
	{
		return false;		//They only stop in the street where it's seen.
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && MayStopFor(uiWho, uiOther))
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
STalk* CCityTalks::Get(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sTalk; }
bool CCityTalks::IsTalking(uint16 uiWho) { return Get(uiWho)->uiWith != BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// How likely they are to stop for a talk with somebody they like, of 100.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTalks::GetTalkative(uint16 uiWho)
{
	EScaleSide	eLively;

	eLively = GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Lively);
	return (eLively == SS_First) ? TALK_LIVELY : ((eLively == SS_Second) ? TALK_QUIET : TALK_EVEN);
}


//////////////////////////////////////////////////////////////////////////
//
// On their way with time to spare, and nothing else has stopped them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTalks::CanStopToTalk(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	return mpcPeople->IsWell(uiWho) && mpcPeople->GetWalkers()->IsWalking(uiWho) && mpcPeople->GetWalkers()->IsOnFoot(psWalker) && (psWalker->uiLeg != WK_Over) && mpcPeople->GetWalkers()->IsShown(mpcPeople->GetWalkers()->GetPlace(uiWho)) && !psWalker->bRunning && (psWalker->uiHaste == HA_None) && !psWalker->bStill && !mpcPeople->GetWalkers()->GetRoadside()->IsInRoad(uiWho) && !IsTalking(uiWho) &&
		(mpcPeople->GetTicks() >= Get(uiWho)->uiNext) && mpcPeople->IsGoing(uiWho) && (mpcPeople->GetOnlookers()->Get(uiWho)->uiDoes == OL_Nothing) && mpcPeople->GetOnlookers()->HasTimeToStand(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Two people's for the hour, whichever of them asks, and nobody else's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityTalks::GetPairHash(uint16 uiWho, uint16 uiOther, uint32 uiSalt)
{
	return HashMix32(HashMix32(uiSalt + mpcPeople->GetNow() / 60 * 7919u) + ((uint32)Lesser(uiWho, uiOther) << 16) + Greater(uiWho, uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two who could both stop would, there where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTalks::MayStopFor(uint16 uiWho, uint16 uiOther)
{
	uint32	uiPair;
	int32	iFar;

	if (!CanStopToTalk(uiOther))
	{
		return false;
	}
	iFar = GetPassFar(mpcPeople->GetWalkers()->Get(uiWho)->sPlace, mpcPeople->GetWalkers()->Get(uiOther)->sPlace);
	uiPair = GetPairHash(uiWho, uiOther, mpcPeople->GetSeed() * 91);
	return !((iFar > TALK_MEET) || (iFar < TALK_MEET_LEAST) || (mpcPeople->GetWalkers()->Get(uiWho)->iStorey != mpcPeople->GetWalkers()->Get(uiOther)->iStorey) || (mpcPeople->GetRoomAt(mpcPeople->GetWalkers()->GetPlace(uiWho)) != mpcPeople->GetRoomAt(mpcPeople->GetWalkers()->GetPlace(uiOther))) ||
		((int32)(uiPair % 100) >= Lesser(GetTalkative(uiWho), GetTalkative(uiOther))) || !mpcPeople->GetOnlookers()->IsClearToStand(uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Two who like each other and come face to face on their way may stop for a talk.  Whether they do is settled for the hour.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::MeetInStreet(uint16 uiWho)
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
		uiOther = mpcPeople->GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther == BEHAVIOUR_NONE) || !MayStopFor(uiWho, uiOther))
		{
			continue;
		}
		uiPair = GetPairHash(uiWho, uiOther, mpcPeople->GetSeed() * 91);
		if (mpcPeople->GetOnlookers()->StandStill(uiWho, mpcPeople->GetWalkers()->Get(uiOther)->sPlace))
		{
			mpcPeople->GetOnlookers()->StandStill(uiOther, mpcPeople->GetWalkers()->Get(uiWho)->sPlace);
			Begin(uiWho, uiOther, TALK_STREET_LEAST + uiPair / 100 % TALK_STREET_MORE, true);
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
bool CCityTalks::IsAtEase(uint16 uiWho)
{
	const STaskStep*	psStep;

	if (!mpcPeople->IsWell(uiWho) || mpcPeople->GetWalkers()->IsWalking(uiWho) || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby) || mpcPeople->IsAsleep(uiWho) || !mpcPeople->GetWalkers()->IsShown(mpcPeople->GetPlace(uiWho)) || (GetPlaceStorey(mpcPeople->GetPlace(uiWho)) == CITY_PLACE_INSIDE))
	{
		return false;
	}
	if (mpcPeople->GetSteps()->IsFree(uiWho))
	{
		return true;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || ((psStep->uiAct != TA_Do) && (psStep->uiAct != TA_Wait) && !mpcPeople->GetSpots()->IsQueuing(uiWho)))
	{
		return false;
	}
	switch (mpcPeople->GetTaskOf(uiWho))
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
	case PTA_PlayPool:
	case PTA_PlayRoulette:
	case PTA_HangAbout:
	case PTA_Shop:
	case PTA_FindWork:
	case PTA_Laundry:
	case PTA_SitOutside:
	case PTA_PlayChess:
	case PTA_Picnic:
	case PTA_JoinPicnic:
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
bool CCityTalks::IsEitherWith(uint16 uiWho, uint16 uiOther) { return mpcPeople->IsWith(uiWho, uiOther) || mpcPeople->IsWith(uiOther, uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Near enough to each other where they are, in one room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTalks::IsBesideToTalk(uint16 uiWho, uint16 uiOther)
{
	SPlace	sPlace;
	SPlace	sTheirs;

	sPlace = mpcPeople->GetPlace(uiWho);
	sTheirs = mpcPeople->GetPlace(uiOther);
	return (GetPlaceStorey(sPlace) == GetPlaceStorey(sTheirs)) && (GetPassFar(mpcPeople->GetFeet(uiWho), mpcPeople->GetFeet(uiOther)) <= (IsEitherWith(uiWho, uiOther) ? TALK_WITH : TALK_BESIDE)) && (mpcPeople->GetRoomAt(sPlace) == mpcPeople->GetRoomAt(sTheirs)) &&
		(mpcPeople->GetParts()->pcWays->GetDoors()->GetDoorOf(sPlace) == mpcPeople->GetParts()->pcWays->GetDoors()->GetDoorOf(sTheirs));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's come to be with somebody talks to them, and they stay in for them from when the other sets out.  Others talk to whom
// they like, if they're next to each other.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::TalkBeside(uint16 uiWho)
{
	uint16	uiOther;

	if (IsWithThem(uiWho))
	{
		uiOther = mpcPeople->GetThem(uiWho);
		if (mpcPeople->IsVisitTask(mpcPeople->GetTaskOf(uiWho)) && (mpcPeople->GetTaskOf(uiWho) != PTA_KeepCompany) && !mpcPeople->IsWith(uiOther, uiWho))
		{
			StayFor(uiOther, uiWho);
		}
		if (!IsTalking(uiOther) && IsAtEase(uiWho) && IsAtEase(uiOther) && IsBesideToTalk(uiWho, uiOther))
		{
			Begin(uiWho, uiOther, TALK_MOST, false);
		}
		return;
	}
	uiOther = FindNeighbour(uiWho);
	if (uiOther != BEHAVIOUR_NONE)
	{
		Begin(uiWho, uiOther, TALK_STREET_LEAST + HashMix32(uiWho + mpcPeople->GetTicks()) % (TALK_MOST - TALK_STREET_LEAST), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're where they are for somebody else's company.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTalks::IsWithThem(uint16 uiWho)
{
	return (mpcPeople->IsVisitTask(mpcPeople->GetTaskOf(uiWho)) || mpcPeople->GetAppointments()->HasMet(uiWho, mpcPeople->GetAppointments()->Get(uiWho)->uiWith)) && (mpcPeople->GetThem(uiWho) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody they know by them, whom they'd talk to as each does what they do, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTalks::FindNeighbour(uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	if ((mpcPeople->GetTicks() < Get(uiWho)->uiNext) || !IsAtEase(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, 0);
		if ((uiOther == BEHAVIOUR_NONE) || IsTalking(uiOther) || (mpcPeople->GetTicks() < Get(uiOther)->uiNext) || !IsAtEase(uiOther) || !IsBesideToTalk(uiWho, uiOther))
		{
			continue;
		}
		if ((int32)(GetPairHash(uiWho, uiOther, mpcPeople->GetSeed() * 93) % 100) < Lesser(GetTalkative(uiWho), GetTalkative(uiOther)))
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
void CCityTalks::Begin(uint16 uiWho, uint16 uiOther, uint32 uiTicks, bool bStreet)
{
	STalk*	psTalk;
	int32	i;

	for (i = 0; i < 2; i++)
	{
		psTalk = Get((i == 0) ? uiWho : uiOther);
		psTalk->uiWith = (i == 0) ? uiOther : uiWho;
		psTalk->uiFrom = mpcPeople->GetTicks();
		psTalk->uiUntil = mpcPeople->GetTicks() + uiTicks;
		psTalk->bStreet = bStreet;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has nothing much to do stays where they are for somebody who's coming to be with them, unless that's on a stair or the like.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::StayFor(uint16 uiWho, uint16 uiGuest)
{
	SWant	sWant;

	if ((!mpcPeople->GetSteps()->IsFree(uiWho) && !IsTaskIdle(mpcPeople->GetTaskOf(uiWho))) || mpcPeople->IsOutOfReach(uiWho))
	{
		return;
	}
	sWant.Init(PTA_KeepCompany, COMPANY_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiGuest);
	mpcPeople->BeginNow(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest free seat to whom their task's about, if they're sitting, or else where they are already.  A child who's come along to eat doesn't wait
// until its parent sits down, and at a stall it's a place at the counter.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::FindSeatByThem(uint16 uiWho, SStepAt* psAt)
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

	psAt->sPlace = mpcPeople->GetPlace(uiWho);
	uiThem = mpcPeople->GetThem(uiWho);
	psStep = (uiThem != BEHAVIOUR_NONE) ? mpcPeople->GetSteps()->GetStep(uiThem) : NULL;
	if ((psStep == NULL) || (((psStep->uiPose & CREATURE_LEGS) != CPO_Sitting) && (mpcPeople->GetTaskOf(uiWho) != PTA_SitAlong)))
	{
		return;
	}
	sTheirs = mpcPeople->GetPlace(uiThem);
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(sTheirs);
	uiOffer = (mpcPeople->GetTaskOf(uiThem) == PTA_EatAtStall) ? mpcPeople->GetSteps()->Get(uiThem)->sWant.uiOffer : ITEM_NONE;
	uiOffer = (uiOffer != ITEM_NONE) ? mpcPeople->GetShops()->FindOfferIn(uiWho, mpcPeople->GetOffers()->Get(uiOffer)->uiArea, SV_Stall, BEHAVIOUR_NONE) : ITEM_NONE;		//Its stools are in front of it.
	if ((uiOffer != ITEM_NONE) && ((mpcPeople->GetOffers()->Get(uiOffer)->uiHeldBy == BEHAVIOUR_NONE) || IsMinutePast(mpcPeople->GetNow(), mpcPeople->GetOffers()->Get(uiOffer)->uiHeldUntil)))		//They don't queue for one.
	{
		psAt->sPlace = mpcPeople->GetOffers()->Get(uiOffer)->sPlace;
		psAt->uiOffer = uiOffer;
		return;
	}
	iNearest = SEAT_BY_THEM;
	uiSpot = (uiArea != BEHAVIOUR_NONE) ? mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE;
	for (; uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = mpcPeople->GetParts()->pcWays->GetFar(sTheirs, psSpot->sPlace);
		if ((iFar < iNearest) && !psSpot->sPlace.Is(sTheirs) && (mpcPeople->GetRoomAt(sTheirs) == mpcPeople->GetRoomAt(psSpot->sPlace)) && mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()))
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
void CCityTalks::PassOf(uint16 uiWho)
{
	STalk*	psTalk;
	uint16	uiOther;
	bool	bGoesOn;

	psTalk = Get(uiWho);
	uiOther = psTalk->uiWith;
	if (uiWho > uiOther)
	{
		return;		//The other sees to it.
	}
	if (psTalk->bStreet)
	{
		bGoesOn = mpcPeople->GetWalkers()->IsStill(uiWho) && mpcPeople->GetWalkers()->IsStill(uiOther) && (GetPassFar(mpcPeople->GetWalkers()->Get(uiWho)->sPlace, mpcPeople->GetWalkers()->Get(uiOther)->sPlace) <= TALK_APART) && mpcPeople->GetOnlookers()->HasTimeToStand(uiWho) && mpcPeople->GetOnlookers()->HasTimeToStand(uiOther) && !mpcPeople->GetWaiting()->IsInTheWay(uiWho) && !mpcPeople->GetWaiting()->IsInTheWay(uiOther);
	}
	else
	{
		bGoesOn = IsAtEase(uiWho) && IsAtEase(uiOther) && IsBesideToTalk(uiWho, uiOther);
	}
	if (!bGoesOn || (mpcPeople->GetTicks() >= psTalk->uiUntil))
	{
		End(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They each go their way.  It does both of them good, unless it was only a word or one of them had come to be with the other: that
// counts when they've done.
//
//////////////////////////////////////////////////////////////////////////
void CCityTalks::End(uint16 uiWho)
{
	STalk*	psTalk;
	uint16	uiOther;
	uint16	uiEach;
	bool	bStreet;
	int32	i;

	psTalk = Get(uiWho);
	uiOther = psTalk->uiWith;
	bStreet = psTalk->bStreet;
	if ((mpcPeople->GetTicks() - psTalk->uiFrom >= TALK_COUNTS) && !IsEitherWith(uiWho, uiOther))
	{
		mpcPeople->SpendTime(uiWho, uiOther);
	}
	for (i = 0; i < 2; i++)
	{
		uiEach = (i == 0) ? uiWho : uiOther;
		Get(uiEach)->uiWith = BEHAVIOUR_NONE;
		Get(uiEach)->uiNext = mpcPeople->GetTicks() + (bStreet ? TALK_AGAIN_STREET : TALK_AGAIN);
		if (bStreet && mpcPeople->GetWalkers()->IsStill(uiEach))
		{
			mpcPeople->GetWalkers()->SetStill(uiEach, false);
		}
	}
}

