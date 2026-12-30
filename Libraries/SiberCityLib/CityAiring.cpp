/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "CityPlaces.h"


#define AIR_EACH			10		//Minutes from one look at a room to the next.
#define AIR_TOO_HOT			28.0f	//Degrees from which somebody does something about it, and
#define AIR_COOL			25.5f	//under which nobody needs that any more.
#define AIR_TOO_SMOKY		0.15f	//The same for smoke.
#define AIR_CLEAR			0.05f
#define AIR_BLOWN			2.0f	//How much cooler it feels in a room with a fan on.
#define AIR_LEAST			30		//Minutes that a window stays open or a fan on for, or what's been shut stays so.
#define AIR_FAILED			60		//Minutes until somebody who couldn't get to it tries again.
#define AIR_FORGETS			35		//Of every hundred who go out or to bed, on any day.
#define AIR_BUSY_FAR		12		//Game cells farther that it's as if whoever's doing something were.


static const STaskStep gasCityAir[] =
{
	{ TA_Go,	CPA_Airing,	PERSON_POSE(CPO_Walking, PAR_Down),			PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ CAC_Air,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};

static const STaskKind	gsCityAir = { "seeing to a window or a fan", TASK_STEPS(gasCityAir) };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CCityBehaviour::GetTask(uint16 uiTask) { return (uiTask == CTK_Air) ? &gsCityAir : CPersonWorld::GetTask(uiTask); }
size CCityBehaviour::NumAirErrands(void) const { return masAirErrands.NumElements(); }
SAirErrand* CCityBehaviour::GetAirErrand(size uiErrand) { return masAirErrands.Get(uiErrand); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody's been sent for, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SAirErrand* CCityBehaviour::FindAirErrand(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masAirErrands.NumElements(); ui++)
	{
		if (masAirErrands.Get(ui)->uiWho == uiWho)
		{
			return masAirErrands.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SAirErrand* CCityBehaviour::FindAirErrandIn(uint16 uiRoom)
{
	size	ui;

	for (ui = 0; ui < masAirErrands.NumElements(); ui++)
	{
		if (masAirErrands.Get(ui)->uiRoom == uiRoom)
		{
			return masAirErrands.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A room is what it feels like: a fan that only moves its air makes it no cooler, but whoever's in it.
//
//////////////////////////////////////////////////////////////////////////
EAirNeed CCityBehaviour::GetAirNeed(uint16 uiRoom)
{
	CCityFans*	pcFans;
	float32		fDegrees;
	float32		fSmoke;
	uint32		ui;
	bool		bBlown;

	pcFans = mcFans.GetFans();
	bBlown = false;
	for (ui = 0; ui < pcFans->NumIn(uiRoom); ui++)
	{
		bBlown |= (pcFans->Get(pcFans->GetIn(uiRoom, ui))->uiKind <= FN_Standing) && mcFans.IsOn(pcFans->GetIn(uiRoom, ui));
	}
	fDegrees = mcAir.GetRoomDegrees(uiRoom) - (bBlown ? AIR_BLOWN : 0.0f);
	fSmoke = mcAir.GetRoomSmoke(uiRoom);
	if (fSmoke > AIR_TOO_SMOKY)
	{
		return AN_Smoky;
	}
	if (fDegrees > AIR_TOO_HOT)
	{
		return AN_Hot;
	}
	return ((fSmoke < AIR_CLEAR) && (fDegrees < AIR_COOL)) ? AN_Good : AN_None;
}


//////////////////////////////////////////////////////////////////////////
//
// What's to be opened or switched on in a room, or with bOn false what's to be shut or switched off.  A fan in a wall or a duct is best.  Against heat one that
// stands there is next, as it's nearer than a window, but it does nothing about smoke.  False if there's nothing, or if it's only just been seen to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindToAir(uint16 uiRoom, bool bOn, bool bSmoky, uint32 uiLeast, SAirErrand* psErrand)
{
	static const uint8	auiKinds[] = {FN_Wall, FN_Duct, FN_Standing};
	CCityFans*		pcFans;
	CCityWindows*	pcWindows;
	uint32			uiFan;
	uint32			uiWindow;
	uint32			ui;
	int32			i;

	psErrand->uiWho = BEHAVIOUR_NONE;
	psErrand->uiRoom = uiRoom;
	psErrand->uiSince = muiNow;
	psErrand->bOn = bOn;
	psErrand->bFailed = false;
	pcFans = mcFans.GetFans();
	for (i = 0; i < ((bOn && bSmoky) ? 2 : 3); i++)
	{
		for (ui = 0; ui < pcFans->NumIn(uiRoom); ui++)
		{
			uiFan = pcFans->GetIn(uiRoom, ui);
			if ((pcFans->Get(uiFan)->uiKind == auiKinds[i]) && (pcFans->Get(uiFan)->uiSwitch == FS_Hand) && (mcFans.IsOn(uiFan) != bOn) && (muiTicks - mcFans.GetMoved(uiFan) >= uiLeast))
			{
				psErrand->uiWhich = uiFan;
				psErrand->bFan = true;
				return true;
			}
		}
	}
	pcWindows = mcWindows.GetWindows();
	uiWindow = pcWindows->GetFirst(uiRoom);
	for (ui = 0; ui < pcWindows->NumIn(uiRoom); ui++, uiWindow++)
	{
		if ((pcWindows->Get(uiWindow)->uiOpens != WN_Shut) && (mcWindows.IsOpen(uiWindow) != bOn) && (muiTicks - mcWindows.GetMoved(uiWindow) >= uiLeast))
		{
			psErrand->uiWhich = uiWindow;
			psErrand->bFan = false;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's up with nothing that they can't leave for a minute.  Nobody leaves a meal, or what they're cooking.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MaySeeToAir(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = GetTaskOf(uiWho);
	return (GetCreature(uiWho)->uiAge >= CAG_Teen) && (GetCreature(uiWho)->uiUnwell == 0) && !IsAsleep(uiWho) && !IsPrivate(uiWho) && !IsGoing(uiWho) &&
		(uiTask != PTA_EatAtHome) && (uiTask != PTA_JoinMeal) && (FindAirErrand(uiWho) == NULL) && (IsHome(uiWho) || (IsWorking(uiWho) && IsAtPost(uiWho)));
}


//////////////////////////////////////////////////////////////////////////
//
// In each room that's too hot or too smoky, or that needs something no longer, the nearest who may is sent, and whoever has nothing else to do before
// the others.  Only a tenth of the rooms are looked at in a minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SendToAir(void)
{
	CArrayTemplate<SAirErrand>	asErrands;
	CArrayTemplate<int32>		aiFars;
	SAirErrand					sErrand;
	SInt32Vec2					sCell;
	EAirNeed					eNeed;
	uint16						uiWho;
	size						uiRoom;
	size						ui;
	int32						iFar;

	asErrands.Init();
	aiFars.Init();
	for (uiRoom = muiNow % AIR_EACH; uiRoom < mauiUp.NumElements(); uiRoom += AIR_EACH)
	{
		if ((*mauiUp.Get(uiRoom) == 0) || (FindAirErrandIn((uint16)uiRoom) != NULL))
		{
			continue;
		}
		eNeed = GetAirNeed((uint16)uiRoom);
		if ((eNeed != AN_None) && FindToAir((uint16)uiRoom, eNeed != AN_Good, eNeed == AN_Smoky, AIR_LEAST * TICKS_IN_MINUTE, &sErrand))
		{
			asErrands.Add(&sErrand);
			*aiFars.Add() = INT32_MAX;
		}
	}
	for (uiWho = 0; !asErrands.IsEmpty() && (uiWho < mauiRoomOf.NumElements()); uiWho++)
	{
		uiRoom = *mauiRoomOf.Get(uiWho);
		if ((uiRoom == CITY_NONE) || (uiRoom % AIR_EACH != muiNow % AIR_EACH))
		{
			continue;
		}
		for (ui = 0; (ui < asErrands.NumElements()) && (asErrands.Get(ui)->uiRoom != uiRoom); ui++)
		{
		}
		if ((ui == asErrands.NumElements()) || !MaySeeToAir(uiWho))
		{
			continue;
		}
		sCell = GetAirCell(asErrands.Get(ui));
		iFar = GetCellsApart(sCell, GetPlaceCell(GetPlace(uiWho))) + (mpSteps->IsFree(uiWho) ? 0 : AIR_BUSY_FAR);
		if (iFar < *aiFars.Get(ui))
		{
			*aiFars.Get(ui) = iFar;
			asErrands.Get(ui)->uiWho = uiWho;
		}
	}
	for (ui = 0; ui < asErrands.NumElements(); ui++)
	{
		uiWho = asErrands.Get(ui)->uiWho;
		if (uiWho != BEHAVIOUR_NONE)
		{
			masAirErrands.Add(asErrands.Get(ui));
			Decide(uiWho);
		}
	}
	aiFars.Kill();
	asErrands.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who never got to it, or have been called away, are forgotten about.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassAirErrands(void)
{
	SAirErrand*	psErrand;
	uint16		uiTask;
	size		ui;

	for (ui = masAirErrands.NumElements(); ui > 0; ui--)
	{
		psErrand = masAirErrands.Get(ui - 1);
		uiTask = GetTaskOf(psErrand->uiWho);
		if (psErrand->bFailed ? (muiNow - psErrand->uiSince >= AIR_FAILED) : ((uiTask != CTK_Air) && !IsDressTask(uiTask) && (muiNow != psErrand->uiSince)))
		{
			masAirErrands.RemoveAt(ui - 1);
		}
	}
	SendToAir();
}


//////////////////////////////////////////////////////////////////////////
//
// What's open or on at somebody's home that nobody needs once they've gone out or to bed, as nobody else is up there.  False if there's nothing, or if
// they don't think of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindLeftOn(uint16 uiWho, SAirErrand* psErrand)
{
	SCityHome*	psUnit;
	uint16		uiOther;
	uint16		uiUnit;
	uint16		uiRoom;

	if ((GetCreature(uiWho)->uiAge < CAG_Teen) || (HashMix32(((uint32)muiDay << 16) + uiWho * 31) % 100 < AIR_FORGETS) || !IsHome(uiWho) || (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiUnit = GetArea(GetCreature(uiWho)->uiHome)->uiHome;
	if (uiUnit == CITY_NONE)
	{
		return false;
	}
	uiOther = (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) ? mpHouseholds->Get(GetPerson(uiWho)->uiHousehold)->uiFirst : (uint16)BEHAVIOUR_NONE;
	for (; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && IsHome(uiOther) && !IsAsleep(uiOther))
		{
			return false;
		}
	}
	psUnit = msParts.pcCity->mcRooms.GetHome(uiUnit);
	for (uiRoom = psUnit->uiFirstRoom; uiRoom < psUnit->uiFirstRoom + psUnit->uiRooms; uiRoom++)
	{
		if ((msParts.pcCity->mcRooms.GetRoom(uiRoom)->uiHome == uiUnit) && (FindAirErrandIn(uiRoom) == NULL) && FindToAir(uiRoom, false, false, 0, psErrand))
		{
			psErrand->uiWho = uiWho;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// It comes before what they'd go out or to bed for, unless somebody can't wait.  Many ask at once, so it only says that there's something: what it is is settled as they set
// about it (FindByAir).
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindAiring(uint16 uiWho, SWant* psWant)
{
	SAirErrand*	psErrand;
	SAirErrand	sLeft;
	bool		bGoes;

	if ((psWant->sReason.uiLevel == BL_Reaction) || (mauiUp.NumElements() == 0))
	{
		return;
	}
	psErrand = FindAirErrand(uiWho);
	if (psErrand != NULL)
	{
		bGoes = !psErrand->bFailed;
	}
	else
	{
		bGoes = ((psWant->uiTask == PTA_GoToBed) || ((psWant->uiTask != BEHAVIOUR_NONE) && (psWant->uiTask != PTA_GiveAid) && (psWant->uiTask != PTA_BeHeld) && IsOutdoors(uiWho, psWant))) && FindLeftOn(uiWho, &sLeft);
	}
	if (bGoes)
	{
		psWant->Init(CTK_Air, 255, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetAirCell(SAirErrand* psErrand)
{
	SCityWindow*	psWindow;
	SCityFan*		psFan;

	if (psErrand->bFan)
	{
		psFan = mcFans.GetFans()->Get(psErrand->uiWhich);
		return SInt32Vec2(psFan->uiX, psFan->uiY);
	}
	psWindow = mcWindows.GetWindows()->Get(psErrand->uiWhich);
	return SInt32Vec2(psWindow->uiX, psWindow->uiY);
}


//////////////////////////////////////////////////////////////////////////
//
// Which side of its game cell it's on, or CS_Max for what stands on the floor.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetAirSide(SAirErrand* psErrand)
{
	if (!psErrand->bFan)
	{
		return mcWindows.GetWindows()->Get(psErrand->uiWhich)->uiSide;
	}
	return (mcFans.GetFans()->Get(psErrand->uiWhich)->uiKind == FN_Wall) ? mcFans.GetFans()->Get(psErrand->uiWhich)->uiSide : (int32)CS_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside it.  False if there's nowhere to stand, and then they don't try again for a while.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindByAir(uint16 uiWho, SStepAt* psAt)
{
	SAirErrand*	psErrand;
	SAirErrand	sLeft;
	SPlace		sPlace;

	psErrand = FindAirErrand(uiWho);
	if (psErrand == NULL)
	{
		ReturnOnFalse(FindLeftOn(uiWho, &sLeft));
		psErrand = masAirErrands.Add(&sLeft);
	}
	sPlace = MakeCellPlace(GetAirCell(psErrand), msParts.pcCity->mcRooms.GetRoom(psErrand->uiRoom)->uiStorey);
	if (!psErrand->bFailed && mcStanding.FindFree(uiWho, sPlace, &sPlace) && (GetRoomAt(sPlace) == psErrand->uiRoom) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
		return true;
	}
	psErrand->bFailed = true;
	psErrand->uiSince = muiNow;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::SeeToAir(uint16 uiWho)
{
	SAirErrand*	psErrand;

	psErrand = FindAirErrand(uiWho);
	if (psErrand == NULL)
	{
		return false;
	}
	if (psErrand->bFan)
	{
		SwitchFan(psErrand->uiWhich, psErrand->bOn);
	}
	else
	{
		OpenWindow(psErrand->uiWhich, psErrand->bOn);
	}
	masAirErrands.RemoveAt((size)(psErrand - masAirErrands.GetData()));
	return true;
}

