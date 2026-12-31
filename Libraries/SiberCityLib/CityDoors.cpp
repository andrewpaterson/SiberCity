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
// Whose home, firm or shop a place is in, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetUnitAt(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = (GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE) ? GetRoomAt(sPlace) : (uint16)CITY_NONE;
	return (uiRoom != CITY_NONE) ? msParts.pcWays->GetHomeOf(uiRoom) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetUnitOfWork(uint16 uiWho)
{
	uint32	uiSpot;

	uiSpot = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetWork()->GetSpotOf(GetPerson(uiWho)->uiPost) : HOME_SPOTS_NONE;
	return (uiSpot != HOME_SPOTS_NONE) ? GetUnitAt(GetSpot(uiSpot)->sPlace) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How it's theirs, if they live or work there or it's what they go through to get to where they do, or KD_Not.
//
//////////////////////////////////////////////////////////////////////////
EKnownDoor CCityBehaviour::GetOwnDoor(uint16 uiWho, uint16 uiUnit)
{
	uint16	uiHome;
	uint16	uiWork;

	uiHome = GetHomeArea(uiWho)->uiHome;
	uiWork = GetUnitOfWork(uiWho);
	if (uiHome == uiUnit)
	{
		return KD_Lives;
	}
	if (uiWork == uiUnit)
	{
		return KD_Works;
	}
	return ((mcCodes.GetOuter(uiHome) == uiUnit) || (mcCodes.GetOuter(uiWork) == uiUnit)) ? KD_GoesThrough : KD_Not;
}


//////////////////////////////////////////////////////////////////////////
//
// The area with the toilet that whoever serves at a stall uses, or BEHAVIOUR_NONE for anybody else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetToiletAtWork(uint16 uiWho)
{
	uint16	uiWork;

	uiWork = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetWork()->GetOf(uiWho)->uiWorkplace : (uint16)POST_NO_WORKPLACE;
	return (uiWork != POST_NO_WORKPLACE) ? GetArea(uiWork)->uiToilet : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetUnitOfToilet(uint16 uiWho)
{
	uint16	uiToilet;

	uiToilet = GetToiletAtWork(uiWho);
	return (uiToilet != BEHAVIOUR_NONE) ? GetArea(uiToilet)->uiHome : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's where whoever serves at a stall uses the toilet, or is in the same building as that if many sleep there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsArranged(uint16 uiWho, uint16 uiUnit)
{
	SHomeArea*	psToilet;
	SCityHome*	psUnit;
	uint16		uiToilet;

	uiToilet = GetToiletAtWork(uiWho);
	if (uiToilet == BEHAVIOUR_NONE)
	{
		return false;
	}
	psToilet = GetArea(uiToilet);
	psUnit = msParts.pcCity->GetRooms()->GetHome(uiUnit);
	return (psToilet->uiHome == uiUnit) || (IsSleepersKind(psUnit->uiKind) && (psToilet->uiLot == psUnit->uiLot));
}


//////////////////////////////////////////////////////////////////////////
//
// Those it belongs to, a partner of theirs, whoever's about to move in, and anybody who's been told.  Everybody who sleeps in a
// building of pods or bunks knows the one code that it has.  A building's caretaker knows all of its doors, and lets the police
// and medics in.
//
//////////////////////////////////////////////////////////////////////////
EKnownDoor CCityBehaviour::GetKnownDoor(uint16 uiWho, uint16 uiUnit)
{
	SCityHome*	psUnit;
	SHomeArea*	psArea;
	EKnownDoor	eOwn;
	uint16		uiOther;
	uint16		uiTo;

	if (!mcCodes.HasLock(uiUnit))
	{
		return KD_NoLock;
	}
	eOwn = GetOwnDoor(uiWho, uiUnit);
	if (eOwn != KD_Not)
	{
		return eOwn;
	}
	if (GetBurglaries()->HasBrokenIn(uiWho, uiUnit))
	{
		return KD_BrokeIn;
	}
	if (mcCodes.IsTold(uiWho, uiUnit))
	{
		return KD_Told;
	}
	if (IsArranged(uiWho, uiUnit))
	{
		return KD_Toilet;
	}
	psUnit = msParts.pcCity->GetRooms()->GetHome(uiUnit);
	psArea = GetHomeArea(uiWho);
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
	if ((uiOther != BEHAVIOUR_NONE) && (GetHomeArea(uiOther)->uiHome == uiUnit))
	{
		return KD_Partner;
	}
	uiTo = GetCouples()->GetMoveTo(uiWho);
	return ((uiTo != BEHAVIOUR_NONE) && (GetArea(uiTo)->uiHome == uiUnit)) ? KD_MovesIn : KD_Not;
}


bool CCityBehaviour::KnowsCode(uint16 uiWho, uint16 uiUnit) { return GetKnownDoor(uiWho, uiUnit) != KD_Not; }


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE for whoever isn't one of two.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetOtherOfCouple(uint16 uiWho)
{
	SCouple*	psCouple;

	psCouple = GetCouples()->Find(uiWho);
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
bool CCityBehaviour::IsLetInAnywhere(uint16 uiWho)
{
	uint8	uiDress;

	uiDress = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetWork()->GetOf(uiWho)->uiDress : (uint8)PDR_Street;
	return IsDressOfLaw(uiDress) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic);
}


//////////////////////////////////////////////////////////////////////////
//
// The doors that have a lock and that they know by themselves, their own first and each once: not every one of those that a
// caretaker, the police and medics can open, nor the others of a building that many sleep in, as those have the one code.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindKnownDoors(uint16 uiWho, CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiOther;
	uint16	uiTo;
	uint16	uiWork;
	size	ui;

	uiWork = GetUnitOfWork(uiWho);
	uiOther = GetOtherOfCouple(uiWho);
	uiTo = GetCouples()->GetMoveTo(uiWho);
	AddKnownDoor(GetHomeArea(uiWho)->uiHome, pauiDest);
	AddKnownDoor(mcCodes.GetOuter(GetHomeArea(uiWho)->uiHome), pauiDest);
	AddKnownDoor(uiWork, pauiDest);
	AddKnownDoor(mcCodes.GetOuter(uiWork), pauiDest);
	AddKnownDoor((uiOther != BEHAVIOUR_NONE) ? GetHomeArea(uiOther)->uiHome : (uint16)CITY_NONE, pauiDest);
	AddKnownDoor((uiTo != BEHAVIOUR_NONE) ? GetArea(uiTo)->uiHome : (uint16)CITY_NONE, pauiDest);
	for (ui = 0; ui < mcCodes.NumTold(); ui++)
	{
		AddKnownDoor((mcCodes.GetTold(ui)->uiWho == uiWho) ? mcCodes.GetTold(ui)->uiUnit : (uint16)CITY_NONE, pauiDest);
	}
	AddKnownDoor(GetUnitOfToilet(uiWho), pauiDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing for CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddKnownDoor(uint16 uiUnit, CArrayTemplate<uint16>* pauiDest)
{
	if ((uiUnit != CITY_NONE) && mcCodes.HasLock(uiUnit))
	{
		pauiDest->AddIfUnique(&uiUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody in it who isn't asleep, as it was at the minute.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAnyoneUp(uint16 uiUnit)
{
	SCityHome*	psUnit;
	size		ui;

	psUnit = msParts.pcCity->GetRooms()->GetHome(uiUnit);
	for (ui = psUnit->uiFirstRoom; ui < (size)psUnit->uiFirstRoom + psUnit->uiRooms; ui++)
	{
		if ((mcRoomsNow.NumUp(ui) != 0) && (msParts.pcWays->GetHomeOf((uint16)ui) == uiUnit))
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
bool CCityBehaviour::IsLeftOpen(uint16 uiUnit)
{
	return (msParts.pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) && (HashMix32(muiSeed + uiUnit + (uint32)muiDay * 65536) % 100 < LEFT_OPEN);
}


//////////////////////////////////////////////////////////////////////////
//
// A home always is, but for when it's forgotten.  A firm or a shop is once nobody's there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLocked(uint16 uiUnit)
{
	if (!mcCodes.HasLock(uiUnit))
	{
		return false;
	}
	return (msParts.pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) ? !IsLeftOpen(uiUnit) : !IsAnyoneUp(uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who doesn't know its code knocks: at any home, locked or not.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MustKnock(uint16 uiUnit)
{
	return mcCodes.HasLock(uiUnit) && ((msParts.pcCity->GetRooms()->GetHome(uiUnit)->uiKind < HK_Firm) || IsLocked(uiUnit));
}


//////////////////////////////////////////////////////////////////////////
//
// As they set off.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ComeToDoors(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	uint16	uiUnit;

	uiUnit = GetUnitAt(sTo);
	if ((uiUnit != CITY_NONE) && (uiUnit != GetUnitAt(sFrom)) && !KnowsCode(uiWho, uiUnit))
	{
		mcWalkers.SetStranger(uiWho, true);
		mcWalkers.SetKnocks(uiWho, FindKnock(uiWho, sFrom, sTo));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a stranger has to be let in as things are now, or CITY_NONE: where they're going, or what that's got to through.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindKnock(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	uint16	uiUnit;
	uint16	uiOuter;
	uint16	uiHere;

	uiUnit = GetUnitAt(sTo);
	uiHere = GetUnitAt(sFrom);
	uiOuter = mcCodes.GetOuter(uiUnit);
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
void CCityBehaviour::PassDoors(void)
{
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;

	for (ui = mcWalkers.NumWalking(); ui > 0; ui--)
	{
		uiWho = mcWalkers.GetWalking(ui - 1);
		psWalker = mcWalkers.Get(uiWho);
		if (!psWalker->bStranger || !mcWalkers.IsSeen(uiWho))
		{
			continue;
		}
		if (psWalker->uiKnocked == 0)
		{
			if ((muiTicks / DOORS_TICKS + uiWho) % LOOK_AGAIN == 0)
			{
				mcWalkers.SetKnocks(uiWho, FindKnock(uiWho, mcWalkers.GetPlace(uiWho), psWalker->sGoal));
			}
		}
		else if (!MustKnock(psWalker->uiKnocks))
		{
			mcWalkers.SetKnocks(uiWho, CITY_NONE);
		}
		else if ((psWalker->uiKnocked >= ANSWER_TICKS) && IsAnswered(uiWho, psWalker->uiKnocks))
		{
			mcWalkers.SetKnocks(uiWho, CITY_NONE);
			mcWalkers.SetStranger(uiWho, false);
		}
		else if (psWalker->uiKnocked >= KNOCK_TICKS)
		{
			GiveUpDoor(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's in, there or where they're going.  Whoever has to be there for their work is never kept out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAnswered(uint16 uiWho, uint16 uiUnit)
{
	uint16	uiTo;

	uiTo = GetUnitAt(mcWalkers.Get(uiWho)->sGoal);
	return IsAnyoneUp(uiUnit) || ((uiTo != CITY_NONE) && IsAnyoneUp(uiTo)) || (mcSteps.Get(uiWho)->sWant.sReason.uiLevel == BL_Duty);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's in, so they find something else to do or go home, and don't come back for a while.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::GiveUpDoor(uint16 uiWho)
{
	SCityJam*	psJam;
	SCityJam	sBefore;

	psJam = mcWaiting.GetJam(uiWho);
	sBefore = *psJam;
	psJam->bOnStair = false;
	psJam->sTurned = mcWalkers.GetPlace(uiWho);
	psJam->sGoal = mcWalkers.Get(uiWho)->sGoal;
	psJam->sBlocked = psJam->sGoal;
	psJam->bAvoided = true;
	psJam->bDoor = true;
	psJam->uiUntil = (uint16)(muiNow + JAM_MINUTES);
	mcStanding.Leave(uiWho);
	SetPlace(uiWho, psJam->sTurned);
	if (!Reconsider(uiWho) && !TurnHome(uiWho))
	{
		*psJam = sBefore;		//They've to finish something first, so they knock again.
		mcWalkers.SetKnocks(uiWho, mcWalkers.Get(uiWho)->uiKnocks);
		return;
	}
	mcMoods.Set(uiWho, CMO_FedUp, BEHAVIOUR_NONE, 0);
	Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// False if they can't leave what they're at yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::TurnHome(uint16 uiWho)
{
	SWant	sWant;
	SWant	sStrong;

	sStrong.Init(CTA_GoHome, 255, ITEM_NONE, BL_Reaction, 0, BEHAVIOUR_NONE);		//However badly they want to get in.
	sWant.Init(CTA_GoHome, HOME_STRENGTH, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	return mcSteps.BreakIn(uiWho, &sStrong) && Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's visited a close friend at home knows how to get in from then on.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TellCode(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiThem;
	uint16			uiUnit;

	if ((GetTaskOf(uiWho) != CTA_SeekOut) && (GetTaskOf(uiWho) != PTA_Visit))
	{
		return;
	}
	uiThem = GetThem(uiWho);
	uiUnit = (uiThem != BEHAVIOUR_NONE) ? GetHomeArea(uiThem)->uiHome : (uint16)CITY_NONE;
	if ((uiUnit == CITY_NONE) || (GetUnitAt(GetPlace(uiWho)) != uiUnit) || (GetUnitAt(GetPlace(uiThem)) != uiUnit))
	{
		return;
	}
	psTie = mpTies->Find(uiThem, uiWho);
	if ((psTie != NULL) && (psTie->iFeeling >= TOLD_FEELING) && HasHome(psTie->uiWho) && !KnowsCode(uiWho, uiUnit))
	{
		mcCodes.Tell(uiWho, uiUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a new city the closest friends have been told already.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TellFriends(void)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint8			uiTie;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		for (uiTie = 0; (uiTie < TIES_EACH) && HasHome(uiWho); uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TOLD_FEELING) && HasHome(psTie->uiWho) && !KnowsCode(psTie->uiWho, GetHomeArea(uiWho)->uiHome))
			{
				mcCodes.Tell(psTie->uiWho, GetHomeArea(uiWho)->uiHome);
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
void CCityBehaviour::ShutOut(uint16 uiWho, uint16 uiHousehold)
{
	SCreatureTie*	psTie;
	SHomeArea*		psArea;
	uint16			uiOther;

	if ((mpHouseholds->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE) || (GetPerson(uiWho)->uiHousehold == uiHousehold))
	{
		return;
	}
	psArea = GetArea(mpHouseholds->Get(uiHousehold)->uiDwelling);
	if (IsSleepersKind(psArea->uiKind))
	{
		return;
	}
	for (uiOther = mpHouseholds->Get(uiHousehold)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		psTie = mpTies->Find(uiOther, uiWho);
		if ((psTie != NULL) && (psTie->uiKind == PTI_Parted))
		{
			mcCodes.Change(psArea->uiHome);
			return;
		}
	}
}
