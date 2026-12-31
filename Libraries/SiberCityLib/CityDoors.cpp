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
#include "CityBehaviour.h"
#include "CityDoors.h"
#include "City.h"
#include "HomeTables.h"
#include "PersonClothes.h"


#define ANSWER_TICKS	40		//Until whoever's in opens the door,
#define KNOCK_TICKS		200		//and until whoever's knocked goes away if nobody does.
#define TOLD_FEELING	60		//How well they've to like somebody to tell them the code of their door.
#define LEFT_OPEN		4		//Days of 100 that a home's door is left unlocked.
#define HOME_STRENGTH	6		//Of going home from a door that nobody opened: anything else they think of comes first.
#define LOOK_AGAIN		5		//How many DOORS_TICKS there are between looks at whether they'll have to knock.


CDoorCodes* CCityBehaviour::GetCodes(void) { return &mcCodes; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose home, firm or shop a place is in, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::GetUnitAt(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = (GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE) ? mpcPeople->GetRoomAt(sPlace) : (uint16)CITY_NONE;
	return (uiRoom != CITY_NONE) ? mpcPeople->GetParts()->pcWays->GetHomeOf(uiRoom) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::GetUnitOfWork(uint16 uiWho)
{
	uint32	uiSpot;

	uiSpot = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->GetSpotOf(mpcPeople->GetPerson(uiWho)->uiPost) : HOME_SPOTS_NONE;
	return (uiSpot != HOME_SPOTS_NONE) ? GetUnitAt(mpcPeople->GetSpot(uiSpot)->sPlace) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How it's theirs, if they live or work there or it's what they go through to get to where they do, or KD_Not.
//
//////////////////////////////////////////////////////////////////////////
EKnownDoor CCityDoors::GetOwnDoor(uint16 uiWho, uint16 uiUnit)
{
	uint16	uiHome;
	uint16	uiWork;

	uiHome = mpcPeople->GetHomeArea(uiWho)->uiHome;
	uiWork = GetUnitOfWork(uiWho);
	if (uiHome == uiUnit)
	{
		return KD_Lives;
	}
	if (uiWork == uiUnit)
	{
		return KD_Works;
	}
	return ((mpcPeople->GetCodes()->GetOuter(uiHome) == uiUnit) || (mpcPeople->GetCodes()->GetOuter(uiWork) == uiUnit)) ? KD_GoesThrough : KD_Not;
}


//////////////////////////////////////////////////////////////////////////
//
// The area with the toilet that whoever serves at a stall uses, or BEHAVIOUR_NONE for anybody else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::GetToiletAtWork(uint16 uiWho)
{
	uint16	uiWork;

	uiWork = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace : (uint16)POST_NO_WORKPLACE;
	return (uiWork != POST_NO_WORKPLACE) ? mpcPeople->GetArea(uiWork)->uiToilet : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::GetUnitOfToilet(uint16 uiWho)
{
	uint16	uiToilet;

	uiToilet = GetToiletAtWork(uiWho);
	return (uiToilet != BEHAVIOUR_NONE) ? mpcPeople->GetArea(uiToilet)->uiHome : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's where whoever serves at a stall uses the toilet, or is in the same building as that if many sleep there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsArranged(uint16 uiWho, uint16 uiUnit)
{
	SHomeArea*	psToilet;
	SCityHome*	psUnit;
	uint16		uiToilet;

	uiToilet = GetToiletAtWork(uiWho);
	if (uiToilet == BEHAVIOUR_NONE)
	{
		return false;
	}
	psToilet = mpcPeople->GetArea(uiToilet);
	psUnit = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit);
	return (psToilet->uiHome == uiUnit) || (IsSleepersKind(psUnit->uiKind) && (psToilet->uiLot == psUnit->uiLot));
}


//////////////////////////////////////////////////////////////////////////
//
// Those it belongs to, a partner of theirs, whoever's about to move in, and anybody who's been told.  Everybody who sleeps in a
// building of pods or bunks knows the one code that it has.  A building's caretaker knows all of its doors, and lets the police
// and medics in.
//
//////////////////////////////////////////////////////////////////////////
EKnownDoor CCityDoors::GetKnownDoor(uint16 uiWho, uint16 uiUnit)
{
	SCityHome*	psUnit;
	SHomeArea*	psArea;
	EKnownDoor	eOwn;
	uint16		uiOther;
	uint16		uiTo;

	if (!mpcPeople->GetCodes()->HasLock(uiUnit))
	{
		return KD_NoLock;
	}
	eOwn = GetOwnDoor(uiWho, uiUnit);
	if (eOwn != KD_Not)
	{
		return eOwn;
	}
	if (mpcPeople->GetBurglaries()->HasBrokenIn(uiWho, uiUnit))
	{
		return KD_BrokeIn;
	}
	if (mpcPeople->GetCodes()->IsTold(uiWho, uiUnit))
	{
		return KD_Told;
	}
	if (IsArranged(uiWho, uiUnit))
	{
		return KD_Toilet;
	}
	psUnit = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit);
	psArea = mpcPeople->GetHomeArea(uiWho);
	if (IsSleepersKind(psUnit->uiKind) && IsSleepersKind(psArea->uiKind) && (psUnit->uiLot == psArea->uiLot))
	{
		return KD_Sleeps;
	}
	if ((psArea->uiKind == HK_Caretaker) && (psArea->uiLot == psUnit->uiLot))
	{
		return KD_Caretaker;
	}
	if (IsLetInAnywhere(uiWho))
	{
		return KD_LetIn;
	}
	uiOther = GetOtherOfCouple(uiWho);
	if ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetHomeArea(uiOther)->uiHome == uiUnit))
	{
		return KD_Partner;
	}
	uiTo = mpcPeople->GetCouples()->GetMoveTo(uiWho);
	return ((uiTo != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiTo)->uiHome == uiUnit)) ? KD_MovesIn : KD_Not;
}
bool CCityDoors::KnowsCode(uint16 uiWho, uint16 uiUnit) { return GetKnownDoor(uiWho, uiUnit) != KD_Not; }


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE for whoever isn't one of two.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::GetOtherOfCouple(uint16 uiWho)
{
	SCouple*	psCouple;

	psCouple = mpcPeople->GetCouples()->Find(uiWho);
	if (psCouple == NULL)
	{
		return BEHAVIOUR_NONE;
	}
	return (psCouple->uiWho == uiWho) ? psCouple->uiOther : psCouple->uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// The police and medics, by what they wear at work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsLetInAnywhere(uint16 uiWho)
{
	uint8	uiDress;

	uiDress = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->GetOf(uiWho)->uiDress : (uint8)PDR_Street;
	return IsDressOfLaw(uiDress) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic);
}


//////////////////////////////////////////////////////////////////////////
//
// The doors that have a lock and that they know by themselves, their own first and each once: not every one of those that a
// caretaker, the police and medics can open, nor the others of a building that many sleep in, as those have the one code.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::FindKnownDoors(uint16 uiWho, CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiOther;
	uint16	uiTo;
	uint16	uiWork;
	size	ui;

	uiWork = GetUnitOfWork(uiWho);
	uiOther = GetOtherOfCouple(uiWho);
	uiTo = mpcPeople->GetCouples()->GetMoveTo(uiWho);
	AddKnownDoor(mpcPeople->GetHomeArea(uiWho)->uiHome, pauiDest);
	AddKnownDoor(mpcPeople->GetCodes()->GetOuter(mpcPeople->GetHomeArea(uiWho)->uiHome), pauiDest);
	AddKnownDoor(uiWork, pauiDest);
	AddKnownDoor(mpcPeople->GetCodes()->GetOuter(uiWork), pauiDest);
	AddKnownDoor((uiOther != BEHAVIOUR_NONE) ? mpcPeople->GetHomeArea(uiOther)->uiHome : (uint16)CITY_NONE, pauiDest);
	AddKnownDoor((uiTo != BEHAVIOUR_NONE) ? mpcPeople->GetArea(uiTo)->uiHome : (uint16)CITY_NONE, pauiDest);
	for (ui = 0; ui < mpcPeople->GetCodes()->NumTold(); ui++)
	{
		AddKnownDoor((mpcPeople->GetCodes()->GetTold(ui)->uiWho == uiWho) ? mpcPeople->GetCodes()->GetTold(ui)->uiUnit : (uint16)CITY_NONE, pauiDest);
	}
	AddKnownDoor(GetUnitOfToilet(uiWho), pauiDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing for CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::AddKnownDoor(uint16 uiUnit, CArrayTemplate<uint16>* pauiDest)
{
	if ((uiUnit != CITY_NONE) && mpcPeople->GetCodes()->HasLock(uiUnit))
	{
		pauiDest->AddIfUnique(&uiUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody in it who isn't asleep, as it was at the minute.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsAnyoneUp(uint16 uiUnit)
{
	SCityHome*	psUnit;
	size		ui;

	psUnit = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit);
	for (ui = psUnit->uiFirstRoom; ui < (size)psUnit->uiFirstRoom + psUnit->uiRooms; ui++)
	{
		if ((mpcPeople->GetRoomsNow()->NumUp(ui) != 0) && (mpcPeople->GetParts()->pcWays->GetHomeOf((uint16)ui) == uiUnit))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever went out of a home last forgot to lock it today.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsLeftOpen(uint16 uiUnit)
{
	return (mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) && (HashMix32(mpcPeople->GetSeed() + uiUnit + (uint32)mpcPeople->GetDay() * 65536) % 100 < LEFT_OPEN);
}


//////////////////////////////////////////////////////////////////////////
//
// A home always is, but for when it's forgotten.  A firm or a shop is once nobody's there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsLocked(uint16 uiUnit)
{
	if (!mpcPeople->GetCodes()->HasLock(uiUnit))
	{
		return false;
	}
	return (mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) ? !IsLeftOpen(uiUnit) : !IsAnyoneUp(uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who doesn't know its code knocks: at any home, locked or not.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::MustKnock(uint16 uiUnit)
{
	return mpcPeople->GetCodes()->HasLock(uiUnit) && ((mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) || IsLocked(uiUnit));
}


//////////////////////////////////////////////////////////////////////////
//
// As they set off.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::ComeTo(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	uint16	uiUnit;

	uiUnit = GetUnitAt(sTo);
	if ((uiUnit != CITY_NONE) && (uiUnit != GetUnitAt(sFrom)) && !KnowsCode(uiWho, uiUnit))
	{
		mpcPeople->GetWalkers()->SetStranger(uiWho, true);
		mpcPeople->GetWalkers()->SetKnocks(uiWho, FindKnock(uiWho, sFrom, sTo));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a stranger has to be let in as things are now, or CITY_NONE: where they're going, or what that's got to through.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityDoors::FindKnock(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	uint16	uiUnit;
	uint16	uiOuter;
	uint16	uiHere;

	uiUnit = GetUnitAt(sTo);
	uiHere = GetUnitAt(sFrom);
	uiOuter = mpcPeople->GetCodes()->GetOuter(uiUnit);
	if (uiUnit == uiHere)
	{
		return CITY_NONE;
	}
	if ((uiOuter != CITY_NONE) && (uiOuter != uiHere) && MustKnock(uiOuter) && !KnowsCode(uiWho, uiOuter))
	{
		return uiOuter;
	}
	return MustKnock(uiUnit) ? uiUnit : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Strangers at doors are let in, or go away after a while.  A shop may have opened or shut since they set off.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::Pass(void)
{
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;

	for (ui = mpcPeople->GetWalkers()->NumWalking(); ui > 0; ui--)
	{
		uiWho = mpcPeople->GetWalkers()->GetWalking(ui - 1);
		psWalker = mpcPeople->GetWalkers()->Get(uiWho);
		if (!psWalker->bStranger || !mpcPeople->GetWalkers()->IsSeen(uiWho))
		{
			continue;
		}
		if (psWalker->uiKnocked == 0)
		{
			if ((mpcPeople->GetTicks() / DOORS_TICKS + uiWho) % LOOK_AGAIN == 0)
			{
				mpcPeople->GetWalkers()->SetKnocks(uiWho, FindKnock(uiWho, mpcPeople->GetWalkers()->GetPlace(uiWho), psWalker->sGoal));
			}
		}
		else if (!MustKnock(psWalker->uiKnocks))
		{
			mpcPeople->GetWalkers()->SetKnocks(uiWho, CITY_NONE);
		}
		else if ((psWalker->uiKnocked >= ANSWER_TICKS) && IsAnswered(uiWho, psWalker->uiKnocks))
		{
			mpcPeople->GetWalkers()->SetKnocks(uiWho, CITY_NONE);
			mpcPeople->GetWalkers()->SetStranger(uiWho, false);
		}
		else if (psWalker->uiKnocked >= KNOCK_TICKS)
		{
			GiveUp(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's in, there or where they're going.  Whoever has to be there for their work is never kept out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::IsAnswered(uint16 uiWho, uint16 uiUnit)
{
	uint16	uiTo;

	uiTo = GetUnitAt(mpcPeople->GetWalkers()->Get(uiWho)->sGoal);
	return IsAnyoneUp(uiUnit) || ((uiTo != CITY_NONE) && IsAnyoneUp(uiTo)) || (mpcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel == BL_Duty);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's in, so they find something else to do or go home, and don't come back for a while.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::GiveUp(uint16 uiWho)
{
	SCityJam*	psJam;
	SCityJam	sBefore;

	psJam = mpcPeople->GetWaiting()->GetJam(uiWho);
	sBefore = *psJam;
	psJam->bOnStair = false;
	psJam->sTurned = mpcPeople->GetWalkers()->GetPlace(uiWho);
	psJam->sGoal = mpcPeople->GetWalkers()->Get(uiWho)->sGoal;
	psJam->sBlocked = psJam->sGoal;
	psJam->bAvoided = true;
	psJam->bDoor = true;
	psJam->uiUntil = (uint16)(mpcPeople->GetNow() + JAM_MINUTES);
	mpcPeople->GetStanding()->Leave(uiWho);
	mpcPeople->SetPlace(uiWho, psJam->sTurned);
	if (!mpcPeople->Reconsider(uiWho) && !TurnHome(uiWho))
	{
		*psJam = sBefore;		//They've to finish something first, so they knock again.
		mpcPeople->GetWalkers()->SetKnocks(uiWho, mpcPeople->GetWalkers()->Get(uiWho)->uiKnocks);
		return;
	}
	mpcPeople->GetMoods()->Set(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
	mpcPeople->Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// False if they can't leave what they're at yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityDoors::TurnHome(uint16 uiWho)
{
	SWant	sWant;
	SWant	sStrong;

	sStrong.Init(CTA_GoHome, 255, ITEM_NONE, BL_Reaction, 0, BEHAVIOUR_NONE);		//However badly they want to get in.
	sWant.Init(CTA_GoHome, HOME_STRENGTH, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	return mpcPeople->GetSteps()->BreakIn(uiWho, &sStrong) && mpcPeople->Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's visited a close friend at home knows how to get in from then on.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::TellCode(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiThem;
	uint16			uiUnit;

	if ((mpcPeople->GetTaskOf(uiWho) != CTA_SeekOut) && (mpcPeople->GetTaskOf(uiWho) != PTA_Visit))
	{
		return;
	}
	uiThem = mpcPeople->GetThem(uiWho);
	uiUnit = (uiThem != BEHAVIOUR_NONE) ? mpcPeople->GetHomeArea(uiThem)->uiHome : (uint16)CITY_NONE;
	if ((uiUnit == CITY_NONE) || (GetUnitAt(mpcPeople->GetPlace(uiWho)) != uiUnit) || (GetUnitAt(mpcPeople->GetPlace(uiThem)) != uiUnit))
	{
		return;
	}
	psTie = mpcPeople->GetTies()->Find(uiThem, uiWho);
	if ((psTie != NULL) && (psTie->iFeeling >= TOLD_FEELING) && mpcPeople->HasHome(psTie->uiWho) && !KnowsCode(uiWho, uiUnit))
	{
		mpcPeople->GetCodes()->Tell(uiWho, uiUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a new city the closest friends have been told already.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::TellFriends(void)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint8			uiTie;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		for (uiTie = 0; (uiTie < TIES_EACH) && mpcPeople->HasHome(uiWho); uiTie++)
		{
			psTie = mpcPeople->GetTies()->Get(uiWho, uiTie);
			if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TOLD_FEELING) && mpcPeople->HasHome(psTie->uiWho) && !KnowsCode(psTie->uiWho, mpcPeople->GetHomeArea(uiWho)->uiHome))
			{
				mpcPeople->GetCodes()->Tell(psTie->uiWho, mpcPeople->GetHomeArea(uiWho)->uiHome);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's parted from somebody who lives there can't get in any more: they change the code of their door.  Of anybody else who moves out
// they don't mind, and in a building of pods there's one code for them all.
//
//////////////////////////////////////////////////////////////////////////
void CCityDoors::ShutOut(uint16 uiWho, uint16 uiHousehold)
{
	SCreatureTie*	psTie;
	SHomeArea*		psArea;
	uint16			uiOther;

	if ((mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE) || (mpcPeople->GetPerson(uiWho)->uiHousehold == uiHousehold))
	{
		return;
	}
	psArea = mpcPeople->GetArea(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling);
	if (IsSleepersKind(psArea->uiKind))
	{
		return;
	}
	for (uiOther = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		psTie = mpcPeople->GetTies()->Find(uiOther, uiWho);
		if ((psTie != NULL) && (psTie->uiKind == PTI_Parted))
		{
			mpcPeople->GetCodes()->Change(psArea->uiHome);
			return;
		}
	}
}

