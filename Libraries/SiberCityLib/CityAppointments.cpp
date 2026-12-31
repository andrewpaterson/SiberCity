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
// Friends who both work, and so are seldom free at the same time, settle in the morning when and where they'll meet that day.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "ShopTables.h"
#include "WorkTables.h"


#define MEET_SETTLED_FROM	(5 * 60)	//When it's settled for the day,
#define MEET_SETTLED_FOR	120			//each person's in a minute of their own of so many.
#define MEET_ONE_IN			2			//Of the days that somebody has work, how often they ask a friend.
#define MEET_FIRST			12			//The hours that they'd meet at.
#define MEET_LAST			20
#define MEET_FAR			100			//Minutes that either would go for it.
#define MEET_ROUND			20			//Game cells that the way there may be longer by, over twice as long as straight there.
#define MEET_LASTS			75			//Minutes that they keep free for it,
#define MEET_SPARE			25			//and to be on time, for it or for work.
#define MEET_SLEEP			425			//Minutes from getting home until they'd have to set out for work the next day.
#define MEET_NIGHT_ENDS		(4 * 60)	//Whoever's at work before this has worked all night,
#define MEET_NIGHT_SLEPT	15			//and isn't up again before this hour.
#define MEET_LOOKS			15			//Minutes from one time that's looked at to the next.
#define MEET_SOONER			15			//Minutes that they'd be there early.
#define MEET_READY			30			//Minutes before they set out that they get up for it, and begin nothing that can wait.
#define MEET_RESTED			150			//Of tiredness: whoever's slept as well as this can be got up for it.
#define MEET_LATE			45			//Minutes that they'd wait for each other.
#define MEET_COUNTS			15			//Minutes together before it's done them any good.
#define MEET_TALKS			25			//Minutes that they stand and talk, if they aren't going in anywhere.
#define MEET_OVER			150			//Minutes after which it's over, whatever they're doing.
#define MEET_STRENGTH		130			//They've promised: it comes before what's only to pass the time, and after work.
#define MEET_NEAR			10			//Game cells from the middle between their homes that they'd meet out of doors.
#define MEET_TRIES			24
#define MEET_SHOPS			8			//How many shops are looked at for one that both can walk to.


//What they'd meet for, one as often as another.  BEHAVIOUR_NONE is to talk out of doors.
static const uint16 gauiMeetFor[] = { PTA_Drink, PTA_Drink, PTA_EatOut, PTA_EatOut, PTA_PlayMachine, PTA_Dance, PTA_Sing, BEHAVIOUR_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SAppointment::Init(void)
{
	uiWith = BEHAVIOUR_NONE;
	uiTask = BEHAVIOUR_NONE;
	uiShop = BEHAVIOUR_NONE;
	sCell.Init(0, 0);
	uiAt = 0;
	uiMet = 0;
	bMet = false;
	bIn = false;
	bCounted = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SAppointment* CCityBehaviour::GetAppointment(uint16 uiWho) { return &GetPersonNow(uiWho)->sAppointment; }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's met whom they were to and is still with them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasMet(uint16 uiWho, uint16 uiOther)
{
	SAppointment*	psAppointment;

	psAppointment = GetAppointment(uiWho);
	return psAppointment->bMet && (psAppointment->uiWith == uiOther) && ((GetTaskOf(uiWho) == PTA_MeetUp) || ((psAppointment->uiTask != BEHAVIOUR_NONE) && (GetTaskOf(uiWho) == psAppointment->uiTask)));
}


//////////////////////////////////////////////////////////////////////////
//
// They're where they were to meet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWaitingToMeet(uint16 uiWho) { return (GetTaskOf(uiWho) == PTA_MeetUp) && (mcSteps.Get(uiWho)->uiStep == 1); }


//////////////////////////////////////////////////////////////////////////
//
// Every so many of them each minute, so that it isn't all worked out at once.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MakeAppointments(void)
{
	uint32	uiWho;

	if ((muiMinute < MEET_SETTLED_FROM) || (muiMinute >= MEET_SETTLED_FROM + MEET_SETTLED_FOR))
	{
		return;
	}
	for (uiWho = muiMinute - MEET_SETTLED_FROM; uiWho < NumWhos(); uiWho += MEET_SETTLED_FOR)
	{
		if (HashMix32(muiSeed * 131 + uiWho * 3u + muiDay * 7919u) % MEET_ONE_IN == 0)
		{
			MakeAppointment((uint16)uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayMeet(uint16 uiWho)
{
	return (GetCreature(uiWho)->uiAge == CAG_Grown) && GetWork()->IsJob(uiWho) && (GetCreature(uiWho)->uiUnwell == 0) && !GetCases()->IsLockedUp(uiWho) && (GetAppointment(uiWho)->uiWith == BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// With their partner if the two live apart, or else with whoever lives nearest of the friends that they could be a couple with, or else
// with any friend.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MakeAppointment(uint16 uiWho)
{
	uint8	uiFirst;
	uint8	ui;

	if (!MayMeet(uiWho) || SettleToMeet(uiWho, GetCouples()->GetPartner(uiWho)) || SettleToMeet(uiWho, FindNearestToPair(uiWho)))
	{
		return;
	}
	uiFirst = (uint8)Random(0, TIES_EACH - 1);
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		if (SettleToMeet(uiWho, GetLiked(uiWho, (uint8)((uiFirst + ui) % TIES_EACH), TIE_LIKED)))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of those that they like and could be a couple with, who might meet them today.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindNearestToPair(uint16 uiWho)
{
	SInt32Vec2	sHome;
	uint16		uiOther;
	uint16		uiBest;
	uint8		ui;
	int32		iFar;
	int32		iBest;

	sHome = GetHomeCell(uiWho);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther == BEHAVIOUR_NONE) || !MayMeet(uiOther) || !GetCouples()->MayBe(uiWho, uiOther))
		{
			continue;
		}
		iFar = GetCellsApart(sHome, GetHomeCell(uiOther));
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiOther;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// For whatever comes to mind, or if there's nowhere near for it or it's shut when they're free, to talk out of doors.  False if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::SettleToMeet(uint16 uiWho, uint16 uiOther)
{
	SAppointment	sAppointment;
	bool			bFound;

	if ((uiOther == BEHAVIOUR_NONE) || (GetPerson(uiOther)->uiHousehold == GetPerson(uiWho)->uiHousehold) || !MayMeet(uiOther))
	{
		return false;
	}
	sAppointment.Init();
	sAppointment.uiTask = gauiMeetFor[Random(0, (int32)(sizeof(gauiMeetFor) / sizeof(gauiMeetFor[0])) - 1)];
	bFound = FindMeetingPlace(uiWho, uiOther, &sAppointment) && FindMeetingTime(uiWho, uiOther, &sAppointment);
	if (!bFound && (sAppointment.uiTask != BEHAVIOUR_NONE))
	{
		sAppointment.Init();
		bFound = FindMeetingPlace(uiWho, uiOther, &sAppointment) && FindMeetingTime(uiWho, uiOther, &sAppointment);
	}
	if (bFound)
	{
		sAppointment.uiWith = uiOther;
		*GetAppointment(uiWho) = sAppointment;
		sAppointment.uiWith = uiWho;
		*GetAppointment(uiOther) = sAppointment;
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// About half way between where they live: by the door of a bar or the like, or if they're only to talk, in a yard, a park or a street, but not
// on a crossing.  False if it's too far for either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindMeetingPlace(uint16 uiWho, uint16 uiOther, SAppointment* psDest)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sCell;
	int32		i;
	bool		bFound;

	sOne = GetHomeCell(uiWho);
	sOther = GetHomeCell(uiOther);
	bFound = false;
	if (psDest->uiTask != BEHAVIOUR_NONE)
	{
		psDest->uiShop = FindShopBetween(uiWho, uiOther, GetServiceOf(psDest->uiTask));
		bFound = psDest->uiShop != BEHAVIOUR_NONE;
		psDest->sCell = bFound ? msParts.pcHomes->GetShopDoor(psDest->uiShop) : psDest->sCell;
	}
	else
	{
		sMiddle.Init((sOne.x + sOther.x) / 2, (sOne.y + sOther.y) / 2);
		for (i = 0; (i < MEET_TRIES) && (!bFound || !msParts.pcPaths->IsYard(psDest->sCell.x, psDest->sCell.y)); i++)
		{
			sCell = GetAnyNear(sMiddle, MEET_NEAR);
			if (mcStanding.CanStand(GetStreetPlace(sCell)) && (!bFound || msParts.pcPaths->IsYard(sCell.x, sCell.y)))
			{
				psDest->sCell = sCell;
				bFound = true;
			}
		}
	}
	return bFound && IsNearToMeet(uiWho, psDest->sCell) && IsNearToMeet(uiOther, psDest->sCell);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's near enough to somebody's home, and there's nothing in between that's a long way round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNearToMeet(uint16 uiWho, SInt32Vec2 sCell)
{
	SInt32Vec2	sHome;

	sHome = GetHomeCell(uiWho);
	return (GetDistance(uiWho, GetCreature(uiWho)->sHome, MakeCellPlace(sCell)) <= MEET_FAR) && msParts.pcPaths->IsWithin(sHome, sCell, GetCellsApart(sHome, sCell) * 2 + MEET_ROUND);
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's the least way for whichever of two has further to go, give or take a little, of the few that are nearest and that both
// can walk to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindShopBetween(uint16 uiWho, uint16 uiOther, uint8 uiService)
{
	SInt32Vec2	sDoor;
	uint16		uiShop;
	int32		iLast;
	int32		i;

	iLast = -1;
	for (i = 0; i < MEET_SHOPS; i++)
	{
		uiShop = FindNextShopBetween(GetHomeCell(uiWho), GetHomeCell(uiOther), uiService, &iLast);
		if (uiShop == BEHAVIOUR_NONE)
		{
			break;
		}
		sDoor = msParts.pcHomes->GetShopDoor(uiShop);
		if (IsNearToMeet(uiWho, sDoor) && IsNearToMeet(uiOther, sDoor))
		{
			return uiShop;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest that's further than the last was, and how far it is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindNextShopBetween(SInt32Vec2 sOne, SInt32Vec2 sOther, uint8 uiService, int32* piLast)
{
	SHomeArea*	psShop;
	SInt32Vec2	sDoor;
	uint16		uiBest;
	size		uiShop;
	int32		iFar;
	int32		iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (uiShop = msParts.pcHomes->NumDwellings(); uiShop < msParts.pcHomes->NumAreas(); uiShop++)
	{
		psShop = GetArea(uiShop);
		if ((psShop->uiArea != HA_Shop) || ((psShop->uiServices & ((uint32)1 << uiService)) == 0))
		{
			continue;
		}
		sDoor = msParts.pcHomes->GetShopDoor((uint16)uiShop);
		iFar = Greater(GetCellsApart(sDoor, sOne), GetCellsApart(sDoor, sOther)) + (int32)(HashMix32((uint32)uiShop + muiDay * 7919u) & 7);
		if ((iFar > *piLast) && (iFar < iBest))
		{
			iBest = iFar;
			uiBest = (uint16)uiShop;
		}
	}
	*piLast = iBest;
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Any hour of the day that suits both, and that the shop's to be open at.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindMeetingTime(uint16 uiWho, uint16 uiOther, SAppointment* psDest)
{
	SMeetWays	sWho;
	SMeetWays	sOther;
	SPlace		sPlace;
	uint16		uiMinute;
	int32		iFirst;
	int32		i;

	sPlace = MakeCellPlace(psDest->sCell);
	FindMeetWays(uiWho, sPlace, &sWho);
	FindMeetWays(uiOther, sPlace, &sOther);
	iFirst = Random(0, MEET_LAST - MEET_FIRST);
	for (i = 0; i <= MEET_LAST - MEET_FIRST; i++)
	{
		uiMinute = (uint16)((MEET_FIRST + (iFirst + i) % (MEET_LAST - MEET_FIRST + 1)) * 60);
		if (IsFreeToMeet(uiWho, &sWho, uiMinute) && IsFreeToMeet(uiOther, &sOther, uiMinute) && ((psDest->uiShop == BEHAVIOUR_NONE) || IsToBeOpen(psDest->uiShop, GetServiceOf(psDest->uiTask), uiMinute)))
		{
			psDest->uiAt = (uint16)(muiNow + uiMinute - muiMinute);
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
void CCityBehaviour::FindMeetWays(uint16 uiWho, SPlace sPlace, SMeetWays* psDest)
{
	SPlace	sHome;
	SPlace	sPost;

	sHome = GetCreature(uiWho)->sHome;
	sPost = GetWork()->GetOf(uiWho)->sPlace;
	psDest->uiFromHome = GetDistance(uiWho, sHome, sPlace);
	psDest->uiFromPost = GetDistance(uiWho, sPost, sPlace);
	psDest->uiToPost = GetDistance(uiWho, sHome, sPost);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody could be there at a minute of today and stay, without being late for work or short of sleep for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFreeToMeet(uint16 uiWho, const SMeetWays* psWays, uint16 uiMinute)
{
	uint16	uiWay;
	uint16	uiEnd;
	uint16	uiNeeds;
	uint16	ui;

	for (ui = 0; ui < uiMinute; ui += MEET_LOOKS)
	{
		if (!GetWork()->IsDueAt(uiWho, muiDay, ui))
		{
			continue;
		}
		if ((ui < MEET_NIGHT_ENDS) && (uiMinute < MEET_NIGHT_SLEPT * 60))
		{
			return false;
		}
		uiWay = (uint16)Greater(psWays->uiFromHome, psWays->uiFromPost);
		if (ui + uiWay + MEET_SPARE > uiMinute)
		{
			return false;
		}
	}
	uiEnd = uiMinute + MEET_LASTS;
	for (ui = uiMinute; ui < uiMinute + MINUTES_IN_DAY; ui += MEET_LOOKS)
	{
		if (GetWork()->IsDueAt(uiWho, (uint16)(muiDay + ui / MINUTES_IN_DAY), (uint16)(ui % MINUTES_IN_DAY)))
		{
			uiNeeds = (uint16)((ui < MINUTES_IN_DAY) ? psWays->uiFromPost + MEET_SPARE : psWays->uiFromHome + psWays->uiToPost + MEET_SLEEP);
			return ui >= uiEnd + uiNeeds;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who keeps it open is due there then.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsToBeOpen(uint16 uiShop, uint8 uiService, uint16 uiMinute)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiPost;

	if (IsUnattended(uiService))
	{
		return true;
	}
	for (uiPost = 0; uiPost < GetWork()->Num(); uiPost++)
	{
		psPost = GetWork()->Get(uiPost);
		if ((psPost->uiWorkplace != uiShop) || (psPost->uiWho == BEHAVIOUR_NONE))
		{
			continue;
		}
		psKind = GetWorkOf(uiPost);
		if ((psKind != NULL) && (psKind->uiOpens == uiService) && GetWork()->IsDueAt(psPost->uiWho, muiDay, uiMinute) && GetWork()->IsDueAt(psPost->uiWho, muiDay, uiMinute + MEET_LOOKS))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// To be there in good time to meet somebody, less than 0 if they're late and INT32_MAX if they aren't to meet anybody.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetMinutesToSetOut(uint16 uiWho)
{
	SAppointment*	psAppointment;
	int32			iLeft;

	psAppointment = GetAppointment(uiWho);
	iLeft = (int16)(psAppointment->uiAt - muiNow);
	if ((psAppointment->uiWith == BEHAVIOUR_NONE) || psAppointment->bMet || (iLeft > MEET_FAR * 3))
	{
		return INT32_MAX;
	}
	return iLeft - MEET_SOONER - GetDistance(uiWho, GetPlace(uiWho), MakeCellPlace(psAppointment->sCell)) * 5 / 4;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they'd begin can wait, and would keep them from meeting somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsKeptFromMeeting(uint16 uiWho, uint32 uiOffer)
{
	uint8	uiNeed;

	uiNeed = mpOffers->Get(uiOffer)->uiNeed;
	return ((uiNeed == CN_Fun) || (uiNeed == CN_Company) || (uiNeed == CN_Dirt)) && (mcSteps.Get(uiWho)->sWant.uiOffer != uiOffer) && (GetMinutesToSetOut(uiWho) < MEET_READY);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are, or could be, at what the two of them were to do together, or ITEM_NONE if there's no room for them or it's shut.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindAppointmentOffer(uint16 uiWho)
{
	SAppointment*	psAppointment;
	uint32			uiOffer;

	psAppointment = GetAppointment(uiWho);
	if (GetTaskOf(uiWho) == psAppointment->uiTask)
	{
		return mcSteps.Get(uiWho)->sWant.uiOffer;
	}
	uiOffer = mcShops.FindOfferIn(uiWho, psAppointment->uiShop, GetServiceOf(psAppointment->uiTask), psAppointment->uiTask);
	return ((uiOffer != ITEM_NONE) && MayTake(uiWho, uiOffer) && (GetHouseholdOf(uiWho)->iMoney >= (int32)GetPrice(uiOffer))) ? uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// It's over once they've been in and come out.  If they can't go in they stay outside and talk, and so does the other if they
// aren't in yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SettleAppointment(uint16 uiWho)
{
	SAppointment*	psAppointment;
	SAppointment*	psOther;

	psAppointment = GetAppointment(uiWho);
	if ((psAppointment->uiWith == BEHAVIOUR_NONE) || !psAppointment->bMet || (psAppointment->uiTask == BEHAVIOUR_NONE) || IsAsleep(uiWho) || (GetCreature(uiWho)->uiUnwell != 0))
	{
		return;
	}
	if (psAppointment->bIn && (GetTaskOf(uiWho) != psAppointment->uiTask))
	{
		psAppointment->Init();
	}
	else if (FindAppointmentOffer(uiWho) == ITEM_NONE)
	{
		psAppointment->uiTask = BEHAVIOUR_NONE;
		psOther = GetAppointment(psAppointment->uiWith);
		if ((psOther->uiWith == uiWho) && !psOther->bIn)
		{
			psOther->uiTask = BEHAVIOUR_NONE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They set out in time to be there, and once both are they go in, if they were to and there's room for them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindAppointment(uint16 uiWho, SWant* psWant)
{
	SAppointment*	psAppointment;
	SWant			sWant;
	uint32			uiOffer;
	int32			iLeft;

	psAppointment = GetAppointment(uiWho);
	if ((psAppointment->uiWith == BEHAVIOUR_NONE) || (psWant->sReason.uiLevel == BL_Reaction) || IsAsleep(uiWho) || (GetCreature(uiWho)->uiUnwell != 0))
	{
		return;
	}
	sWant.Init(PTA_MeetUp, MEET_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, psAppointment->uiWith);
	if (!psAppointment->bMet && (GetTaskOf(uiWho) != PTA_MeetUp))
	{
		iLeft = GetMinutesToSetOut(uiWho);
		if ((iLeft > 0) || (iLeft + MEET_LATE < 0))
		{
			return;
		}
	}
	else if (psAppointment->bMet && (psAppointment->uiTask != BEHAVIOUR_NONE))
	{
		uiOffer = FindAppointmentOffer(uiWho);
		if (uiOffer != ITEM_NONE)
		{
			sWant.Init(psAppointment->uiTask, MEET_STRENGTH, uiOffer, BL_Tie, CN_Company, psAppointment->uiWith);
		}
	}
	KeepStronger(psWant, &sWant);
	DressFirst(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever they're to meet, if they're there already.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindMeeting(uint16 uiWho, SStepAt* psAt)
{
	SAppointment*	psAppointment;
	SPlace			sPlace;

	psAppointment = GetAppointment(uiWho);
	if (psAppointment->uiWith == BEHAVIOUR_NONE)
	{
		return false;
	}
	psAt->sPlace = IsWaitingToMeet(psAppointment->uiWith) ? GetPlace(psAppointment->uiWith) : MakeCellPlace(psAppointment->sCell);
	if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Being together for a while does them good, and whoever isn't met in good time isn't waited for any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassAppointment(uint16 uiWho)
{
	SAppointment*	psAppointment;
	SAppointment*	psOther;
	uint16			uiOther;
	uint16			uiMinutes;

	psAppointment = GetAppointment(uiWho);
	uiOther = psAppointment->uiWith;
	if (uiOther == BEHAVIOUR_NONE)
	{
		return;
	}
	psOther = GetAppointment(uiOther);
	if (!psAppointment->bMet)
	{
		if ((psOther->uiWith != uiWho) || IsMinutePast(muiNow, (uint16)(psAppointment->uiAt + MEET_LATE)))
		{
			psAppointment->Init();
		}
		else if (IsWaitingToMeet(uiWho) && IsWaitingToMeet(uiOther))
		{
			psAppointment->bMet = true;
			psAppointment->uiMet = muiNow;
			psOther->bMet = true;
			psOther->uiMet = muiNow;
		}
		return;
	}
	psAppointment->bIn = psAppointment->bIn || (GetTaskOf(uiWho) == psAppointment->uiTask);
	uiMinutes = (uint16)(muiNow - psAppointment->uiMet);
	if (!psAppointment->bCounted && (uiMinutes >= MEET_COUNTS) && HasMet(uiWho, uiOther) && HasMet(uiOther, uiWho))
	{
		psAppointment->bCounted = true;
		psOther->bCounted = true;
		SpendTime(uiWho, uiOther);
	}
	if ((uiMinutes >= MEET_OVER) || ((psAppointment->uiTask == BEHAVIOUR_NONE) && (uiMinutes >= MEET_TALKS)))
	{
		psAppointment->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody waits any longer once they've met, unless they're to talk there, or once it's come to nothing.  They get up in time for it.
// Whoever drives people waits for them, and a courier only until somebody has sent for something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SAppointment*	psAppointment;

	if ((GetTaskOf(uiWho) == PTA_GoToBed) && (GetCreature(uiWho)->auiLevels[CN_Tiredness] >= MEET_RESTED) && (GetMinutesToSetOut(uiWho) < MEET_READY))
	{
		return true;
	}
	if (IsAwaitingAmbulanceTask(GetTaskOf(uiWho)) || (GetTaskOf(uiWho) == PTA_BeCarried))
	{
		return mcGivenLifts.FindLiftOf(uiWho) == NULL;
	}
	if (IsFareTask(GetTaskOf(uiWho)) && (mcGivenLifts.IsCalledFor(uiWho) || (psStep->uiState == 1)))
	{
		return (psStep->uiState == 0) || mcGivenLifts.IsFareHere(uiWho);
	}
	if (IsAlongTask(GetTaskOf(uiWho)))
	{
		return IsDoneOut(GetThem(uiWho));
	}
	if ((GetTaskOf(uiWho) == PTA_Deliver) && mcRounds.IsCourier(uiWho) && (mcFoodOrders.CountWaitingFor(GetWork()->GetOf(uiWho)->uiWorkplace) > 0))
	{
		return true;
	}
	if (GetTaskOf(uiWho) != PTA_MeetUp)
	{
		return CPersonWorld::IsEnough(uiWho, psStep, uiOffer);
	}
	psAppointment = GetAppointment(uiWho);
	return (psAppointment->uiWith == BEHAVIOUR_NONE) || (psAppointment->bMet && (psAppointment->uiTask != BEHAVIOUR_NONE));
}
