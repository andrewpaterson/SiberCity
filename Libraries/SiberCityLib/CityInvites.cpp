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
#define CHILD_STRENGTH		30		//Of playing with a child of theirs or putting it to bed.
#define BED_YOUNGER			9		//Years.
#define BED_LATE			12		//Minutes after which a child's asleep already.
#define CHILD_PLAY_ONE_IN	3		//Of the times that they've nothing to do.
#define PLAY_STRENGTH		12		//Of a child playing rather than sitting about.
#define CHILD_SITS_ONE_IN	3		//Of the times that a child would play.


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
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInvite* CCityBehaviour::GetInvite(uint16 uiWho) { return &masNow.Get(uiWho)->sInvite; }


//////////////////////////////////////////////////////////////////////////
//
// Whom one of somebody's ties is to, if they like them and are liked back at least so much.  BEHAVIOUR_NONE if not.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast)
{
	SCreatureTie*	psTie;

	psTie = mpTies->Get(uiWho, uiTie);
	return ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TIE_LIKED) && (GetCreature(psTie->uiWho)->uiLife == CLF_Well) && (mpTies->GetFeeling(psTie->uiWho, uiWho) >= iBackLeast)) ? psTie->uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What the rest of a household's asked to come and do at home, and not to go out for.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDoneAtHome(uint16 uiTask) { return (uiTask == PTA_EatAtHome) || (uiTask == PTA_Television); }


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's just begun to cook, or gone to the television or set out for a bar or the like, asks others along.  Those who go
// along with others don't.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AskAlong(uint16 uiWho)
{
	SHousehold*		psHousehold;
	SDoing*			psDoing;
	uint16			uiTask;
	uint16			uiShop;
	uint16			uiGoing;
	uint16			uiOther;
	uint8			ui;
	bool			bAtHome;

	psDoing = mpSteps->Get(uiWho);
	if (mpSteps->IsFree(uiWho) || (psDoing->uiBegan != muiNow) || (psDoing->uiStep != ((psDoing->sWant.uiTask == PTA_EatAtHome) ? STEP_COOKS : 0)) || (psDoing->sWant.sReason.uiLevel != BL_Need))
	{
		return;
	}
	uiTask = psDoing->sWant.uiTask;
	bAtHome = IsDoneAtHome(uiTask);
	if ((uiTask == PTA_Stroll) && mcWalkers.Get(uiWho)->bJogs)
	{
		return;
	}
	if (!bAtHome && (uiTask != PTA_Stroll) && (((uiTask != PTA_EatOut) && !IsTaskSocial(uiTask)) || (psDoing->sWant.uiOffer == ITEM_NONE) || (GetWorkArea(uiWho) != BEHAVIOUR_NONE)))
	{
		return;
	}
	uiShop = (bAtHome || (uiTask == PTA_Stroll)) ? (uint16)BEHAVIOUR_NONE : mpOffers->Get(psDoing->sWant.uiOffer)->uiArea;
	uiGoing = 0;
	uiOther = GetCouples()->GetPartner(uiWho);
	if ((uiOther != BEHAVIOUR_NONE) && !bAtHome)
	{
		uiGoing = (uint16)(Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0);
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiOther = psHousehold->uiFirst; (uiOther != BEHAVIOUR_NONE) && (bAtHome || (uiGoing < ASK_MOST)); uiOther = mpHouseholds->GetNext(uiOther))
	{
		uiGoing = (uint16)(uiGoing + (Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0));
	}
	for (ui = 0; (ui < TIES_EACH) && !bAtHome && (uiGoing < ASK_MOST); ui++)
	{
		uiOther = GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && (GetPerson(uiOther)->uiHousehold != GetPerson(uiWho)->uiHousehold))
		{
			uiGoing = (uint16)(uiGoing + (Ask(uiWho, uiOther, uiTask, uiShop) ? 1 : 0));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They come if they've nothing much on and could do with it, and set about it there and then.  Whoever's out in what they wear at home, as a
// child who's been playing is, goes home before they go anywhere else.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Ask(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop)
{
	SCreature*	psOther;
	bool		bAtHome;

	psOther = GetCreature(uiOther);
	bAtHome = IsDoneAtHome(uiTask);
	if ((uiOther == uiWho) || (psOther->uiAge == CAG_Baby) || (mpTies->GetFeeling(uiOther, uiWho) < 0) || !IsFreeToAsk(uiOther) || !IsTaskForAge(uiTask, psOther->uiAge))
	{
		return false;
	}
	if (bAtHome)
	{
		if (!IsHome(uiWho) || !IsHome(uiOther) || ((uiTask == PTA_EatAtHome) && mcFoodOrders.IsWaitingIn(uiOther)) || (psOther->auiLevels[(uiTask == PTA_EatAtHome) ? CN_Hunger : CN_Fun] > ((uiTask == PTA_EatAtHome) ? MEAL_LEVEL : TELEVISION_LEVEL)))
		{
			return false;
		}
	}
	else if (IsDueSoon(uiOther) || (!IsHome(uiOther) && !IsDressForOut(GetPerson(uiOther)->uiDress)) || (GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiOther)) > ASK_FAR) || (psOther->uiBorn < ALONG_AGE * 365) ||
		((psOther->uiAge < CAG_Teen) && (((uiTask != PTA_EatOut) && (uiTask != PTA_Stroll)) || (GetPerson(uiOther)->uiHousehold != GetPerson(uiWho)->uiHousehold))) || ((uiTask == PTA_EatOut) && (psOther->auiLevels[CN_Hunger] > MEAL_LEVEL)) ||
		((int32)(HashMix32(muiSeed * 95 + uiOther * 3u + muiNow / 60 * 7919u) % 100) >= GetTalkative(uiOther) + ((GetPerson(uiOther)->uiHousehold == GetPerson(uiWho)->uiHousehold) ? 15 : 0)))
	{
		return false;
	}
	return Invite(uiWho, uiOther, (uint16)((uiTask == PTA_EatAtHome) ? (uint16)PTA_JoinMeal : uiTask), uiShop);
}


//////////////////////////////////////////////////////////////////////////
//
// False if they'd sooner do something else.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Invite(uint16 uiWho, uint16 uiOther, uint16 uiTask, uint16 uiShop)
{
	SInvite*	psInvite;

	psInvite = GetInvite(uiOther);
	psInvite->uiBy = uiWho;
	psInvite->uiTask = uiTask;
	psInvite->uiShop = uiShop;
	psInvite->uiUntil = (uint16)(muiNow + ASK_LASTS);
	psInvite->bBegun = false;
	Decide(uiOther);
	Follow(uiOther);
	if (!mpSteps->IsFree(uiOther) && (mpSteps->Get(uiOther)->sWant.sReason.uiLevel == BL_Tie) && (mpSteps->Get(uiOther)->sWant.sReason.uiWho == uiWho))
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
bool CCityBehaviour::IsFreeToAsk(uint16 uiWho)
{
	if ((GetCreature(uiWho)->uiLife != CLF_Well) || IsAsleep(uiWho) || (GetCreature(uiWho)->uiUnwell != 0) || IsNight(uiWho) || GetWork()->IsDue(uiWho, 0) || (GetInvite(uiWho)->uiTask != BEHAVIOUR_NONE) || IsTalking(uiWho) || mcWalkers.IsAboard(uiWho) || (GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE) || IsShutIn(uiWho))
	{
		return false;
	}
	if (mpSteps->IsFree(uiWho))
	{
		return true;
	}
	switch (GetTaskOf(uiWho))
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
// What they've been asked along for comes among what they'd do, until they've done it or whoever asked isn't at it any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindWant(uint16 uiWho, SWant* psWant)
{
	SInvite*	psInvite;
	SWant		sWant;

	if (mcVisitors.Find(uiWho) != NULL)
	{
		FindVisitorWant(uiWho, mcVisitors.Find(uiWho), psWant);
		return;
	}
	CPersonWorld::FindWant(uiWho, psWant);
	psInvite = GetInvite(uiWho);
	if ((psInvite->uiTask != BEHAVIOUR_NONE) && (psWant->sReason.uiLevel != BL_Reaction) && FindInvited(uiWho, &sWant))
	{
		KeepStronger(psWant, &sWant);
		DressFirst(uiWho, psWant);
	}
	FindAppointment(uiWho, psWant);
	FindSupper(uiWho, psWant);
	FindBreakfast(uiWho, psWant);
	FindToiletFirst(uiWho, psWant);
	FindOutdoors(uiWho, psWant);
	FindBusking(uiWho, psWant);
	GetGangs()->FindWant(uiWho, psWant);
	FindSnack(uiWho, psWant);
	mcFoodOrders.FindSentMeal(uiWho, psWant);
	FindFamily(uiWho, psWant);
	FindVisit(uiWho, psWant);
	FindOuting(uiWho, psWant);
	mcBroken.FindMending(uiWho, psWant);
	mcRoomAir.FindWant(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SettleBefore(uint16 uiWho)
{
	if ((GetInvite(uiWho)->uiTask != BEHAVIOUR_NONE) && IsInviteOver(uiWho))
	{
		GetInvite(uiWho)->Init();
	}
	SettleAppointment(uiWho);
	mcFoodOrders.SendForFood(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsInviteOver(uint16 uiWho)
{
	SInvite*	psInvite;
	uint16		uiTask;
	bool		bAtIt;

	psInvite = GetInvite(uiWho);
	bAtIt = !mpSteps->IsFree(uiWho) && (GetTaskOf(uiWho) == psInvite->uiTask);
	if (bAtIt)
	{
		psInvite->bBegun = true;
		return false;
	}
	if (psInvite->bBegun || IsMinutePast(muiNow, psInvite->uiUntil) || mpSteps->IsFree(psInvite->uiBy))
	{
		return true;
	}
	uiTask = GetTaskOf(psInvite->uiBy);
	return (uiTask != psInvite->uiTask) && ((uiTask != PTA_EatAtHome) || (psInvite->uiTask != PTA_JoinMeal)) && (!IsTaskWithChild(uiTask) || !IsAlongTask(psInvite->uiTask));
}


//////////////////////////////////////////////////////////////////////////
//
// What a seat's to be near to: whoever asked them along or they've come with, if they're there, or else where they are.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetSeatSide(uint16 uiWho)
{
	SPlace	sPlace;
	uint16	uiOther;

	uiOther = (GetInvite(uiWho)->uiTask != BEHAVIOUR_NONE) ? GetInvite(uiWho)->uiBy : (GetAppointment(uiWho)->bMet ? GetAppointment(uiWho)->uiWith : (uint16)BEHAVIOUR_NONE);
	sPlace = GetPlace(uiWho);
	return ((uiOther != BEHAVIOUR_NONE) && (msParts.pcHomes->GetAreaAt(sPlace) == msParts.pcHomes->GetAreaAt(GetPlace(uiOther)))) ? GetPlace(uiOther) : sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Something of the same for themselves: a place in the same bar, or their own share of what there is to eat.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindInvited(uint16 uiWho, SWant* psWant)
{
	SInvite*	psInvite;
	uint32		uiOffer;
	uint16		uiFound;
	uint8		auiUrgencies[CN_Num];
	uint8		uiNeed;

	psInvite = GetInvite(uiWho);
	if (IsAlongTask(psInvite->uiTask))
	{
		psWant->Init(psInvite->uiTask, (uint8)(IsHome(uiWho) ? ALONG_STRENGTH : ALONG_HOLDS_OUT), ITEM_NONE, BL_Tie, CN_Company, psInvite->uiBy);
		return psInvite->bBegun || !IsDoneOut(psInvite->uiBy);
	}
	uiNeed = (uint8)(((psInvite->uiTask == PTA_JoinMeal) || (psInvite->uiTask == PTA_EatOut)) ? CN_Hunger : ((psInvite->uiTask == PTA_Drink) ? CN_Company : CN_Fun));
	uiOffer = (!mpSteps->IsFree(uiWho) && (GetTaskOf(uiWho) == psInvite->uiTask)) ? mpSteps->Get(uiWho)->sWant.uiOffer : ITEM_NONE;
	if ((uiOffer == ITEM_NONE) && (psInvite->uiShop != BEHAVIOUR_NONE))
	{
		uiOffer = FindOfferIn(uiWho, psInvite->uiShop, GetServiceOf(psInvite->uiTask), psInvite->uiTask);
		if ((uiOffer == ITEM_NONE) || !MayTake(uiWho, uiOffer) || (GetHouseholdOf(uiWho)->iMoney < (int32)GetPrice(uiOffer)))
		{
			return false;
		}
	}
	else if ((uiOffer == ITEM_NONE) && (psInvite->uiTask != PTA_Stroll))
	{
		memset(auiUrgencies, 0, sizeof(auiUrgencies));
		auiUrgencies[uiNeed] = ALONG_URGENCY;
		uiFound = (uint16)((psInvite->uiTask == PTA_JoinMeal) ? (uint16)PTA_EatAtHome : psInvite->uiTask);
		if (!ChooseAround(uiWho, auiUrgencies, psWant) || (psWant->uiTask != uiFound))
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
void CCityBehaviour::FindVisit(uint16 uiWho, SWant* psWant)
{
	uint16	uiOther;

	if ((psWant->uiTask != CTA_SeekOut) || (GetCreature(uiWho)->uiAge < VISIT_AGE) || (muiMinute < VISIT_FROM) || (muiMinute > VISIT_UNTIL))
	{
		return;
	}
	uiOther = psWant->sReason.uiWho;
	if ((uiOther != BEHAVIOUR_NONE) && (GetPerson(uiOther)->uiHousehold != GetPerson(uiWho)->uiHousehold) && IsHome(uiOther) && !GetWork()->IsDue(uiWho, VISIT_FREE) && !GetWork()->IsDue(uiOther, VISIT_FREE))
	{
		psWant->uiTask = PTA_Visit;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A parent with nothing to do plays with a child of theirs who's playing, or puts one to bed who's just gone.  A child plays, with a
// brother or sister who does already if there's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindFamily(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiChild;
	uint16		uiTask;
	bool		bChild;

	if ((GetCreature(uiWho)->uiAge == CAG_Teen) || !IsHome(uiWho) || !IsTaskAtRest(psWant->uiTask))
	{
		return;
	}
	bChild = GetCreature(uiWho)->uiAge == CAG_Child;
	if (bChild && (Random(1, CHILD_SITS_ONE_IN) == 1))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiChild = psHousehold->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if ((uiChild == uiWho) || (GetCreature(uiChild)->uiAge != CAG_Child) || !IsHome(uiChild) || mpSteps->IsFree(uiChild) || mcWalkers.IsWalking(uiChild) || (!bChild && IsSeenTo(uiWho, uiChild)) || IsPastJam(uiWho, GetPlace(uiChild)))
		{
			continue;
		}
		psDoing = mpSteps->Get(uiChild);
		uiTask = BEHAVIOUR_NONE;
		if ((psDoing->sWant.uiTask == PTA_PlayOnFloor) && (bChild || (Random(1, CHILD_PLAY_ONE_IN) == 1)))
		{
			uiTask = PTA_PlayWith;
		}
		else if (!bChild && (psDoing->sWant.uiTask == PTA_GoToBed) && IsAsleep(uiChild) && (GetCreature(uiChild)->uiBorn < BED_YOUNGER * 365) && ((uint16)(muiNow - psDoing->uiBegan) <= BED_LATE))
		{
			uiTask = PTA_SeeToBed;
		}
		if (uiTask != BEHAVIOUR_NONE)
		{
			psWant->Init(uiTask, bChild ? PLAY_STRENGTH : CHILD_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiChild);
			return;
		}
	}
	if (bChild)
	{
		FindPlay(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the floor at home, if there's somewhere that nobody has.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindPlay(uint16 uiWho, SWant* psWant)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiHome;

	uiHome = GetCreature(uiWho)->uiHome;
	for (uiSpot = msParts.pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor, uiSpot))
	{
		psSpot = GetSpot(uiSpot);
		if (mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow) && MayTake(uiWho, psSpot->uiOffer))
		{
			psWant->Init(PTA_PlayOnFloor, PLAY_STRENGTH, psSpot->uiOffer, BL_Task, 0, BEHAVIOUR_NONE);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another of the household plays with a child or puts it to bed already.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSeenTo(uint16 uiWho, uint16 uiChild)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiOther;

	psHousehold = GetHouseholdOf(uiChild);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		psDoing = mpSteps->Get(uiOther);
		if ((uiOther != uiWho) && ((psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && (psDoing->sWant.sReason.uiWho == uiChild))
		{
			return true;
		}
	}
	return false;
}

