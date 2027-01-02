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
// Whom somebody asks along to what they're off to do, who's free to go, and who visits, eats with or plays with whom.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityInvites.h"
#include "ShopTables.h"


#define ASK_FAR				30		//Minutes from whoever asks: friends further off aren't asked along.
#define ASK_MOST			3		//How many go along with somebody.
#define ASK_LASTS			45		//Minutes that they still mean to for, if something else comes first.
#define STEP_COOKS			3		//Of eating at home: they've had what they need out of the larder.
#define MEAL_LEVEL			205		//Hunger: whoever's no fuller than this eats with the others.
#define TELEVISION_LEVEL	235		//The same of boredom, for the television.
#define ALONG_URGENCY		60		//How much somebody who's asked wants what they're asked for,
#define ALONG_STRENGTH		44		//and how much they'd sooner do it than something else.
#define ALONG_HOLDS_OUT		110		//The same for a small child who's out with a parent already: it doesn't go home for the toilet until it has to.
#define ALONG_AGE			5		//Years: whoever's younger isn't taken out for a meal.
#define VISIT_FROM			(10 * 60)
#define VISIT_UNTIL			(21 * 60)
#define VISIT_FREE			90		//Minutes until either is due anywhere.
#define VISIT_AGE			CAG_Teen


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SInvite::Init(void)
{
	uiBy = BEHAVIOUR_NONE;
	uiTask = BEHAVIOUR_NONE;
	uiShop = BEHAVIOUR_NONE;
	uiUntil = 0;
	bBegun = false;
	uiSpare = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What the rest of a household's asked to come and do at home, and not to go out for.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDoneAtHome(uint16 uiTask) { return (uiTask == PTA_EatAtHome) || (uiTask == PTA_Television); }
static bool IsWithoutShop(uint16 uiTask) { return (uiTask == PTA_Stroll) || (uiTask == PTA_PlayChess) || (uiTask == PTA_Picnic); }		//Out of doors.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityInvites::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInvite* CCityInvites::Get(uint16 uiWho) { return &mpcPeople->GetPersonNow(uiWho)->sInvite; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's just begun to cook, or gone to the television or set out for a bar or the like, asks others along.  Those who go
// along with others don't.
//
//////////////////////////////////////////////////////////////////////////
void CCityInvites::AskAlong(uint16 uiWho)
{
	SHousehold*		psHousehold;
	SDoing*			psDoing;
	uint16			uiTask;
	uint16			uiShop;
	uint16			uiGoing;
	uint16			uiOther;
	uint16			uiMost;
	uint8			ui;
	bool			bAtHome;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	if (mpcPeople->GetSteps()->IsFree(uiWho) || (psDoing->uiBegan != mpcPeople->GetNow()) || (psDoing->uiStep != ((psDoing->sWant.uiTask == PTA_EatAtHome) ? STEP_COOKS : 0)) || (psDoing->sWant.sReason.uiLevel != BL_Need))
	{
		return;
	}
	uiTask = psDoing->sWant.uiTask;
	bAtHome = IsDoneAtHome(uiTask);
	if ((uiTask == PTA_Stroll) && mpcPeople->GetWalkers()->Get(uiWho)->bJogs)
	{
		return;
	}
	uiMost = (uint16)((uiTask == PTA_PlayChess) ? 1 : ASK_MOST);
	if ((uiTask == PTA_PlayChess) && (mpcPeople->GetPastimes()->GetOpponent(uiWho) != BEHAVIOUR_NONE))
	{
		return;
	}
	if (!bAtHome && !IsWithoutShop(uiTask) && (((uiTask != PTA_EatOut) && !IsTaskSocial(uiTask)) || (psDoing->sWant.uiOffer == ITEM_NONE) || (mpcPeople->GetWorkArea(uiWho) != BEHAVIOUR_NONE)))
	{
		return;
	}
	uiShop = (bAtHome || IsWithoutShop(uiTask)) ? (uint16)BEHAVIOUR_NONE : mpcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->uiArea;
	uiGoing = 0;
	uiOther = mpcPeople->GetCouples()->GetPartner(uiWho);
	if ((uiOther != BEHAVIOUR_NONE) && !bAtHome)
	{
		uiGoing = (uint16)(Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0);
	}
	psHousehold = mpcPeople->GetHouseholdOf(uiWho);
	for (uiOther = psHousehold->uiFirst; (uiOther != BEHAVIOUR_NONE) && (bAtHome || (uiGoing < uiMost)); uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		uiGoing = (uint16)(uiGoing + (Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0));
	}
	for (ui = 0; (ui < TIES_EACH) && !bAtHome && (uiGoing < uiMost); ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetPerson(uiOther)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold))
		{
			uiGoing = (uint16)(uiGoing + (Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0));
		}
	}
	if ((uiTask == PTA_PlayChess) && (uiGoing == 0))
	{
		AskAnyPlayer(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever plays chess knows who else does near by, and asks one of them who's free if none of their own will come.
//
//////////////////////////////////////////////////////////////////////////
void CCityInvites::AskAnyPlayer(uint16 uiWho)
{
	uint32	uiFirst;
	uint32	ui;
	uint16	uiOther;

	uiFirst = HashMix32(mpcPeople->GetSeed() * 211 + uiWho * 5u + mpcPeople->GetNow());
	for (ui = 0; ui < mpcPeople->NumWhos(); ui++)
	{
		uiOther = (uint16)((uiFirst % mpcPeople->NumWhos() + ui) % mpcPeople->NumWhos());
		if (mpcPeople->GetPastimes()->PlaysChess(uiOther) && Ask(uiWho, uiOther, PTA_PlayChess, BEHAVIOUR_NONE))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They come if they'd like to, and set about it there and then.
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::Ask(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop)
{
	ReturnOnFalse(WouldCome(uiWho, uiOther, uiTask));
	switch (uiTask)
	{
	case PTA_EatAtHome:
		return Add(uiWho, uiOther, PTA_JoinMeal, uiShop);
	case PTA_Picnic:
		return Add(uiWho, uiOther, PTA_JoinPicnic, uiShop);
	default:
		return Add(uiWho, uiOther, uiTask, uiShop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are to ask along for something away from home who'd come: whoever they live with, and friends.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityInvites::CountCompany(uint16 uiWho, uint16 uiTask)
{
	uint16	uiOther;
	int32	iCompany;
	uint8	ui;

	iCompany = 0;
	for (uiOther = mpcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		iCompany += WouldCome(uiWho, uiOther, uiTask) ? 1 : 0;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, TIE_LIKED);
		iCompany += ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetPerson(uiOther)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold) && WouldCome(uiWho, uiOther, uiTask)) ? 1 : 0;
	}
	return iCompany;
}


//////////////////////////////////////////////////////////////////////////
//
// They do if they've nothing much on and could do with it, and the talkative sooner, though nobody who can come says no to a picnic.  Whoever's out in what they wear at home, as a child who's been playing is, goes
// home before they go anywhere else.
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::WouldCome(uint16 uiWho, uint16 uiOther, uint16 uiTask)
{
	SCreature*	psOther;
	bool		bAtHome;

	psOther = mpcPeople->GetCreature(uiOther);
	bAtHome = IsDoneAtHome(uiTask);
	if ((uiOther == uiWho) || (psOther->uiAge == CAG_Baby) || (mpcPeople->GetTies()->GetFeeling(uiOther, uiWho) < 0) || !IsFreeToAsk(uiOther) || !IsTaskForAge(uiTask, psOther->uiAge) || ((uiTask == PTA_PlayChess) && !mpcPeople->GetPastimes()->PlaysChess(uiOther)))
	{
		return false;
	}
	if (bAtHome)
	{
		if (!mpcPeople->IsHome(uiWho) || !mpcPeople->IsHome(uiOther) || ((uiTask == PTA_EatAtHome) && mpcPeople->GetFoodOrders()->IsWaitingIn(uiOther)) || (psOther->auiLevels[(uiTask == PTA_EatAtHome) ? CN_Hunger : CN_Fun] > ((uiTask == PTA_EatAtHome) ? MEAL_LEVEL : TELEVISION_LEVEL)))
		{
			return false;
		}
	}
	else if (mpcPeople->IsDueSoon(uiOther) || (!mpcPeople->IsHome(uiOther) && !IsDressForOut(mpcPeople->GetPerson(uiOther)->uiDress)) || (mpcPeople->GetDistanceTo(uiWho, uiOther) > ASK_FAR) || (mpcPeople->GetYears(uiOther) < ALONG_AGE) ||
		((psOther->uiAge < CAG_Teen) && (((uiTask != PTA_EatOut) && (uiTask != PTA_Stroll) && (uiTask != PTA_Picnic)) || (mpcPeople->GetPerson(uiOther)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold))) || ((uiTask == PTA_EatOut) && (psOther->auiLevels[CN_Hunger] > MEAL_LEVEL)) ||
		((uiTask != PTA_Picnic) && ((int32)(HashMix32(mpcPeople->GetSeed() * 95 + uiOther * 3u + mpcPeople->GetNow() / 60 * 7919u) % 100) >= mpcPeople->GetTalks()->GetTalkative(uiOther) + ((mpcPeople->GetPerson(uiOther)->uiHousehold == mpcPeople->GetPerson(uiWho)->uiHousehold) ? 15 : 0))))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they'd sooner do something else.  Whoever's about to have done with what they're at, or with a smoke, comes after that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::Add(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop)
{
	SInvite*	psInvite;
	SDoing*		psDoing;

	psInvite = Get(uiOther);
	psInvite->uiBy = uiWho;
	psInvite->uiTask = uiTask;
	psInvite->uiShop = uiShop;
	psInvite->uiUntil = (uint16)(mpcPeople->GetNow() + ASK_LASTS);
	psInvite->bBegun = false;
	mpcPeople->Decide(uiOther);
	mpcPeople->Follow(uiOther);
	psDoing = mpcPeople->GetSteps()->Get(uiOther);
	if (mpcPeople->GetSteps()->IsFree(uiOther) || ((psDoing->uiFlags & (DOING_LEAVING | DOING_TIDYING)) != 0) || (psDoing->sWant.uiTask == PTA_Smoke) || ((psDoing->sWant.sReason.uiLevel == BL_Tie) && (psDoing->sWant.sReason.uiWho == uiWho)))
	{
		return true;
	}
	psInvite->Init();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Awake with nothing on that won't wait.
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::IsFreeToAsk(uint16 uiWho)
{
	if (!mpcPeople->IsWell(uiWho) || mpcPeople->IsAsleep(uiWho) || (mpcPeople->GetCreature(uiWho)->uiUnwell != 0) || mpcPeople->IsNight(uiWho) || mpcPeople->GetWork()->IsDue(uiWho, 0) || (Get(uiWho)->uiTask != BEHAVIOUR_NONE) || mpcPeople->GetTalks()->IsTalking(uiWho) || mpcPeople->GetWalkers()->IsAboard(uiWho) || (GetPlaceStorey(mpcPeople->GetPlace(uiWho)) == CITY_PLACE_INSIDE) || mpcPeople->IsShutIn(uiWho))
	{
		return false;
	}
	if (mpcPeople->GetSteps()->IsFree(uiWho))
	{
		return true;
	}
	switch (mpcPeople->GetTaskOf(uiWho))
	{
	case CTA_Linger:
	case CTA_GoHome:
	case PTA_SitAbout:
	case PTA_Television:
	case PTA_Read:
	case PTA_Music:
	case PTA_Terminal:
	case PTA_PlayOnFloor:
	case PTA_RestInBed:
	case PTA_Smoke:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::IsOver(uint16 uiWho)
{
	SInvite*	psInvite;
	uint16		uiTask;
	bool		bAtIt;

	psInvite = Get(uiWho);
	bAtIt = !mpcPeople->GetSteps()->IsFree(uiWho) && (mpcPeople->GetTaskOf(uiWho) == psInvite->uiTask);
	if (bAtIt)
	{
		psInvite->bBegun = true;
		return false;
	}
	if (psInvite->bBegun || IsMinutePast(mpcPeople->GetNow(), psInvite->uiUntil) || mpcPeople->GetSteps()->IsFree(psInvite->uiBy))
	{
		return true;
	}
	uiTask = mpcPeople->GetTaskOf(psInvite->uiBy);
	return (uiTask != psInvite->uiTask) && ((uiTask != PTA_EatAtHome) || (psInvite->uiTask != PTA_JoinMeal)) && ((uiTask != PTA_Picnic) || (psInvite->uiTask != PTA_JoinPicnic)) && (!mpcPeople->GetChildren()->IsTaskWithChild(uiTask) || !mpcPeople->GetChildren()->IsAlongTask(psInvite->uiTask));
}


//////////////////////////////////////////////////////////////////////////
//
// What a seat's to be near to: whoever asked them along or they've come with, if they're there, or else where they are.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityInvites::GetSeatSide(uint16 uiWho)
{
	SPlace	sPlace;
	uint16	uiOther;

	uiOther = (Get(uiWho)->uiTask != BEHAVIOUR_NONE) ? Get(uiWho)->uiBy : (mpcPeople->GetAppointments()->Get(uiWho)->bMet ? mpcPeople->GetAppointments()->Get(uiWho)->uiWith : (uint16)BEHAVIOUR_NONE);
	sPlace = mpcPeople->GetPlace(uiWho);
	return ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetParts()->pcHomes->GetAreaAt(sPlace) == mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiOther)))) ? mpcPeople->GetPlace(uiOther) : sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Something of the same for themselves: a place in the same bar, or their own share of what there is to eat.  Whoever has gone out since in what
// they wear at home doesn't go on from there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityInvites::FindWant(uint16 uiWho, SWant* psWant)
{
	SInvite*	psInvite;
	uint32		uiOffer;
	uint32		uiSpot;
	uint16		uiFound;
	uint8		auiUrgencies[CN_Num];
	uint8		uiNeed;

	psInvite = Get(uiWho);
	if (mpcPeople->GetChildren()->IsAlongTask(psInvite->uiTask))
	{
		psWant->Init(psInvite->uiTask, (uint8)(mpcPeople->IsHome(uiWho) ? ALONG_STRENGTH : ALONG_HOLDS_OUT), ITEM_NONE, BL_Tie, CN_Company, psInvite->uiBy);
		return psInvite->bBegun || !mpcPeople->GetChildren()->IsDoneOut(psInvite->uiBy);
	}
	if (!mpcPeople->IsHome(uiWho) && !IsDressForOut(mpcPeople->GetPerson(uiWho)->uiDress))
	{
		return false;
	}
	uiNeed = (uint8)(((psInvite->uiTask == PTA_JoinMeal) || (psInvite->uiTask == PTA_EatOut)) ? CN_Hunger : ((psInvite->uiTask == PTA_Drink) ? CN_Company : CN_Fun));
	uiOffer = (!mpcPeople->GetSteps()->IsFree(uiWho) && (mpcPeople->GetTaskOf(uiWho) == psInvite->uiTask)) ? mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer : ITEM_NONE;
	if ((uiOffer == ITEM_NONE) && (psInvite->uiShop != BEHAVIOUR_NONE))
	{
		uiOffer = mpcPeople->GetShops()->FindOfferIn(uiWho, psInvite->uiShop, GetServiceOf(psInvite->uiTask), psInvite->uiTask);
		if ((uiOffer == ITEM_NONE) || !mpcPeople->MayTake(uiWho, uiOffer) || (mpcPeople->GetHouseholdOf(uiWho)->iMoney < (int32)mpcPeople->GetPrice(uiOffer)))
		{
			return false;
		}
	}
	else if ((uiOffer == ITEM_NONE) && (psInvite->uiTask == PTA_PlayChess))
	{
		uiOffer = mpcPeople->GetPastimes()->GetAcross(psInvite->uiBy);
		if ((uiOffer == ITEM_NONE) || !mpcPeople->GetOffers()->CanTake(uiOffer, uiWho, mpcPeople->GetNow()) || !mpcPeople->MayTake(uiWho, uiOffer))
		{
			return false;
		}
	}
	else if ((uiOffer == ITEM_NONE) && (psInvite->uiTask == PTA_JoinPicnic))
	{
		uiSpot = mpcPeople->GetPicnics()->FindSeatBy(uiWho, psInvite->uiBy);
		if (uiSpot == HOME_SPOTS_NONE)
		{
			return false;
		}
		uiOffer = mpcPeople->GetSpot(uiSpot)->uiOffer;
	}
	else if ((uiOffer == ITEM_NONE) && (psInvite->uiTask != PTA_Stroll))
	{
		memset(auiUrgencies, 0, sizeof(auiUrgencies));
		auiUrgencies[uiNeed] = ALONG_URGENCY;
		uiFound = (uint16)((psInvite->uiTask == PTA_JoinMeal) ? (uint16)PTA_EatAtHome : psInvite->uiTask);
		if (!mpcPeople->ChooseAround(uiWho, auiUrgencies, psWant) || (psWant->uiTask != uiFound))
		{
			return false;
		}
		uiOffer = psWant->uiOffer;
	}
	psWant->Init(psInvite->uiTask, ALONG_STRENGTH, uiOffer, BL_Tie, uiNeed, psInvite->uiBy);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever'd go and be with a friend at home stays for longer, if it's not too early or late and neither's due anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityInvites::FindVisit(uint16 uiWho, SWant* psWant)
{
	uint16	uiOther;

	if ((psWant->uiTask != CTA_SeekOut) || (mpcPeople->GetCreature(uiWho)->uiAge < VISIT_AGE) || (mpcPeople->GetMinuteOfDay() < VISIT_FROM) || (mpcPeople->GetMinuteOfDay() > VISIT_UNTIL))
	{
		return;
	}
	uiOther = psWant->sReason.uiWho;
	if ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetPerson(uiOther)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold) && mpcPeople->IsHome(uiOther) && !mpcPeople->GetWork()->IsDue(uiWho, VISIT_FREE) && !mpcPeople->GetWork()->IsDue(uiOther, VISIT_FREE))
	{
		psWant->uiTask = PTA_Visit;
	}
}

