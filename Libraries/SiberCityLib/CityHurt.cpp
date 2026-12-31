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
#include "CityBehaviour.h"
#include "CityTraffic.h"
#include "ShopTables.h"


#define HURT_ONE_IN			5000	//Days until somebody grown's badly hurt, more or less: about two people a day in a city of 12,000.
#define HURT_YOUNG			2		//So many times as long for whoever isn't grown yet,
#define HURT_UNWELL			8		//and one part in so many of it for whoever's ill.
#define OLD_AGE_ONE_IN		2000	//Days until somebody old dies of that, more or less.
#define HURT_ROAD_ONE_IN	3		//Of those who are hurt walking along a street, how many are run into.
#define HURT_SEEN_FAR		10		//Game cells that somebody's seen to go down from, in the open,
#define HURT_AMBULANCE_FAR	1200	//and that an ambulance comes to them from: across any city.
#define HURT_BED_KEPT		30		//Minutes that what heals them is kept for them, each time.
#define HURT_STRENGTH		255		//Nothing else comes before it.
#define BODY_LEFT			(12 * 60)	//Minutes that somebody's still there for when they've only just died,
#define BODY_WAITS			120		//and until they're fetched though nobody's covered them.


//////////////////////////////////////////////////////////////////////////
//
// Nobody is before anybody's watching.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetHurtOneIn(uint16 uiWho)
{
	SCreature*	psCreature;
	uint32		uiOneIn;

	psCreature = GetCreature(uiWho);
	if (mbRunningUp || (psCreature->uiAge == CAG_Baby))
	{
		return 0;
	}
	uiOneIn = HURT_ONE_IN * ((psCreature->uiAge < CAG_Grown) ? HURT_YOUNG : 1);
	return uiOneIn / ((psCreature->uiUnwell != 0) ? HURT_UNWELL : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The same.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetOldAgeOneIn(uint16) { return mbRunningUp ? 0 : OLD_AGE_ONE_IN; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody walking beside a road may be run into.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetHurtCause(uint16 uiWho)
{
	if (IsInStreet(uiWho) && (msParts.pcTraffic != NULL) && (HashMix32(muiSeed * 263 + (uint32)muiDay * 0x10000 + uiWho) % HURT_ROAD_ONE_IN == 0))
	{
		return HB_Vehicle;
	}
	return CPersonWorld::GetHurtCause(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're in the middle of something that they can't be stopped at there and then: over a road, in a vehicle, on a platform or a
// stair, by a lift, or in a pod that they can't get out of.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOutOfReach(uint16 uiWho)
{
	if (mcWalkers.IsWalking(uiWho))
	{
		return mcWalkers.IsCrossing(uiWho) || mcWalkers.IsAboard(uiWho) || mcWalkers.IsInVehicle(uiWho) || mcWalkers.IsOnStair(uiWho) || mcWalkers.IsByLift(uiWho) || mcDrives.IsAtWheel(uiWho);
	}
	return (GetPlaceStorey(GetPlace(uiWho)) != CITY_PLACE_INSIDE) && IsShutIn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Not whoever brings a stretcher either, as somebody else may be on that, nor whoever's only visiting: what they'd leave has nowhere to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::CanGoDown(uint16 uiWho) { return CPersonWorld::CanGoDown(uiWho) && HasHome(uiWho) && !IsOutOfReach(uiWho) && !mcGivenLifts.HasStretcher(uiWho); }
bool CCityBehaviour::MayHelp(uint16 uiWho) { return CPersonWorld::MayHelp(uiWho) && HasHome(uiWho) && !IsOutOfReach(uiWho) && !mcGivenLifts.HasStretcher(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's just gone down falls the way they faced.  Nobody saw it if they weren't on their feet.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddFall(uint16 uiWho)
{
	SPersonShown	sShown;
	SFall			sFall;

	if (mbRunningUp || (GetCreature(uiWho)->uiLife != CLF_Hurt) || (FindFall(uiWho) != NULL))
	{
		return;
	}
	if (!mcShown.FindShown(uiWho, &sShown) || sShown.bOn)
	{
		return;
	}
	sFall.uiTick = muiTicks;
	sFall.uiWho = uiWho;
	sFall.uiFacing = sShown.uiFacing;
	masFalls.Add(&sFall);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been taken away, or is up again, didn't fall just now.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassFalls(void)
{
	SHurt*	psHurt;
	size	ui;

	for (ui = masFalls.NumElements(); ui > 0; ui--)
	{
		psHurt = FindHurt(masFalls.Get(ui - 1)->uiWho);
		if ((psHurt == NULL) || ((psHurt->uiState != HS_Down) && (psHurt->uiState != HS_Kept) && (psHurt->uiState != HS_Dead)))
		{
			masFalls.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if nobody saw them go down.
//
//////////////////////////////////////////////////////////////////////////
SFall* CCityBehaviour::FindFall(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masFalls.NumElements(); ui++)
	{
		if (masFalls.Get(ui)->uiWho == uiWho)
		{
			return masFalls.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// They're where they'd got to on their way, and nobody drives them or talks to them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Stopped(uint16 uiWho)
{
	SLift*	psLift;

	AddFall(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		if (!mcWalkers.IsAboard(uiWho) && !mcWalkers.IsInVehicle(uiWho))
		{
			SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
		}
		mcWalkers.Stop(uiWho);
	}
	mcStanding.Leave(uiWho);
	if (IsTalking(uiWho))
	{
		EndTalk(uiWho);
	}
	psLift = mcGivenLifts.FindLiftOf(uiWho);
	if (psLift != NULL)
	{
		mcGivenLifts.Remove(psLift);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at home with them, or else the nearest who's in the same room, or in the street near them.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindOneNear(uint16 uiWho)
{
	SPlace	sPlace;
	uint16	uiOther;
	uint16	uiFound;
	uint16	uiRoom;
	int32	iFar;
	int32	iNearest;

	uiFound = CPersonWorld::FindOneNear(uiWho);
	sPlace = GetPlace(uiWho);
	if ((uiFound != BEHAVIOUR_NONE) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return uiFound;
	}
	uiRoom = GetRoomAt(sPlace);
	iNearest = INT32_MAX;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || !IsWithin(uiWho, uiOther, HURT_SEEN_FAR) || (GetRoomAt(GetPlace(uiOther)) != uiRoom) || (mpSteps->Get(uiOther)->sWant.uiStrength == HURT_STRENGTH) || !MayHelp(uiOther))
		{
			continue;
		}
		iFar = msParts.pcWays->GetFar(sPlace, GetPlace(uiOther));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiOther;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever has it is in a clinic near the slums at night.  They go out to those who are badly hurt too, as a medic in the streets does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNightMedics(uint16 uiPost)
{
	const SWorkKind*	psKind;

	if ((GetPost(uiPost)->sHours.uiFrom != NIGHT_FROM) || (GetPost(uiPost)->uiTask != PTA_Work))
	{
		return false;
	}
	psKind = GetWorkOf(uiPost);
	return (psKind != NULL) && (psKind->uiOpens == SV_Clinic);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsMedicsPost(uint16 uiPost) { return CPersonWorld::IsMedicsPost(uiPost) || IsNightMedics(uiPost); }


//////////////////////////////////////////////////////////////////////////
//
// The nearest place in a hospital where somebody who's badly hurt gets well: a healing tank that's free, or else a bed.  It's in one that
// the vehicle can stop by, or in any if uiVehicle's BEHAVIOUR_NONE.  ITEM_NONE if they're all taken.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindHealing(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom)
{
	static const uint16	auiTasks[2] = { PTA_BeHealed, PTA_LieInWard };
	uint32				uiSpot;
	SInt32Vec2			sStop;
	uint32				uiBest;
	uint16				uiArea;
	int32				iFar;
	int32				iNearest;
	int32				i;

	uiBest = ITEM_NONE;
	iNearest = INT32_MAX;
	for (i = 0; (i < 2) && (uiBest == ITEM_NONE); i++)
	{
		for (uiArea = (uint16)msParts.pcHomes->NumDwellings(); uiArea < msParts.pcHomes->NumAreas(); uiArea++)
		{
			iFar = (GetArea(uiArea)->uiKind == HK_Hospital) ? GetCellsApart(sFrom, GetAreaCell(uiArea)) : INT32_MAX;
			if (iFar >= iNearest)
			{
				continue;
			}
			uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, auiTasks[i]);
			while ((uiSpot != HOME_SPOTS_NONE) && !mpOffers->CanTake(GetSpot(uiSpot)->uiOffer, uiWho, muiNow))
			{
				uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, auiTasks[i], uiSpot);
			}
			if ((uiSpot != HOME_SPOTS_NONE) && ((uiVehicle == BEHAVIOUR_NONE) || mcGivenLifts.FindLiftStop(uiVehicle, msParts.pcWays->GetStreetCell(GetSpot(uiSpot)->sPlace), &sStop, true)))
			{
				uiBest = GetSpot(uiSpot)->uiOffer;
				iNearest = iFar;
			}
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody who's alive still waits for somebody to drive to them.  They come first.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAnyHurtWaiting(void)
{
	SHurt*	psHurt;
	size	ui;

	for (ui = 0; ui < NumHurts(); ui++)
	{
		psHurt = GetHurt(ui);
		if ((psHurt->uiState <= HS_Kept) && ((psHurt->uiFlags & HURT_CALLED) != 0) && (mcGivenLifts.FindLiftOf(psHurt->uiWho) == NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's down is to be fetched now.  Whoever's died is once they've been covered, or nobody's come to do that for long.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsToBeFetched(SHurt* psHurt)
{
	if ((mcDrives.GetWays() == NULL) || (mcGivenLifts.FindLiftOf(psHurt->uiWho) != NULL))
	{
		return false;
	}
	if (psHurt->uiState != HS_Dead)
	{
		return true;
	}
	return (((psHurt->uiFlags & HURT_COVERED) != 0) || ((uint16)(psHurt->uiUntil - muiNow) <= BODY_LEFT - BODY_WAITS)) && !IsAnyHurtWaiting();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest ambulance that's free is sent, and knows of it at once.  Whoever's hurt has a place in a hospital kept for them, and whoever's
// died is taken to where the ambulance belongs.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FetchHurt(SHurt* psHurt)
{
	SLift		sLift;
	SInt32Vec2	sTo;
	SInt32Vec2	sStop;
	uint32		uiOffer;
	bool		bDead;

	if (!IsToBeFetched(psHurt))
	{
		return;
	}
	bDead = psHurt->uiState == HS_Dead;
	sLift.sMeet = msParts.pcWays->GetStreetCell(GetPlace(psHurt->uiWho));
	sLift.uiDriver = mcGivenLifts.FindLiftBy(sLift.sMeet, PTA_DriveAmbulance, HURT_AMBULANCE_FAR);
	if (sLift.uiDriver == BEHAVIOUR_NONE)
	{
		return;
	}
	sLift.uiVehicle = mcVehicles.GetOfPost(GetPerson(sLift.uiDriver)->uiPost);
	uiOffer = bDead ? ITEM_NONE : FindHealing(psHurt->uiWho, sLift.uiVehicle, sLift.sMeet);
	if (!bDead && (uiOffer == ITEM_NONE))
	{
		return;
	}
	sTo = msParts.pcWays->GetStreetCell(bDead ? GetPost(GetPerson(sLift.uiDriver)->uiPost)->sPlace : mpOffers->Get(uiOffer)->sPlace);
	if (!mcGivenLifts.FindLiftStop(sLift.uiVehicle, sTo, &sStop, true) || !mcGivenLifts.FindLiftStop(sLift.uiVehicle, sLift.sMeet, &sStop, true))
	{
		return;
	}
	if (!bDead)
	{
		mpOffers->Take(uiOffer, psHurt->uiWho, muiNow, HURT_BED_KEPT);
	}
	sLift.sWant.Init((uint16)(bDead ? PTA_BeDead : PTA_BeHealed), HURT_STRENGTH, uiOffer, BL_Reaction, (uint8)(bDead ? PDU_Dead : PDU_Hurt), BEHAVIOUR_NONE);
	sLift.uiSince = GetMinuteOfAll();
	sLift.uiWho = psHurt->uiWho;
	sLift.uiCaller = BEHAVIOUR_NONE;
	sLift.bFetched = true;
	sLift.bWard = true;
	sLift.bDriven = false;
	sLift.bMet = false;
	sLift.bGoing = false;
	mpSteps->Get(sLift.uiDriver)->sWant.uiStrength = HURT_STRENGTH;
	mcGivenLifts.Add(&sLift);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's been sent for somebody who's badly hurt or has died.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsForHurt(uint16 uiVehicle)
{
	SLift*	psLift;

	psLift = mcGivenLifts.FindLiftIn(uiVehicle);
	return (psLift != NULL) && (GetCreature(psLift->uiWho)->uiLife != CLF_Well);
}


//////////////////////////////////////////////////////////////////////////
//
// Onto the stretcher, off the floor.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::PickUpHurt(uint16 uiWho, uint16 uiDriver)
{
	SWant	sWant;

	mpSteps->Drop(this, uiWho);
	sWant.Init(PTA_BeCarried, HURT_STRENGTH, ITEM_NONE, BL_Reaction, (uint8)(IsDead(uiWho) ? PDU_Dead : PDU_Hurt), uiDriver);
	return Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the stretcher at the end of it: into what heals them, or away for good.  With no place left they're put down there, where help's near.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutDownHurt(uint16 uiWho, const SWant* psWant)
{
	SWant	sWant;

	if (IsDead(uiWho))
	{
		TakeAway(uiWho);
		return;
	}
	sWant = *psWant;
	mpSteps->Drop(this, uiWho);
	if (!mpOffers->CanTake(sWant.uiOffer, uiWho, muiNow))
	{
		sWant.uiOffer = FindHealing(uiWho, BEHAVIOUR_NONE, msParts.pcWays->GetStreetCell(GetPlace(uiWho)));
	}
	if (sWant.uiOffer != ITEM_NONE)
	{
		SetPlace(uiWho, mpOffers->Get(sWant.uiOffer)->sPlace);
		Begin(uiWho, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they lie where they fell, so that nobody else stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnGround(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = GetTaskOf(uiWho);
	return (uiTask == PTA_LieHurt) || (uiTask == PTA_BeDead);
}


//////////////////////////////////////////////////////////////////////////
//
// A place of their own as near to whoever they see to as they can have, or that one's.  They keep the one they've got if it's far enough away.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindBeside(uint16 uiWho, SPlace sThem, int32 iBeside)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SPlace		sMine;

	sFrom = GetPlaceFine(sThem);
	if (mcStanding.GetMine(uiWho, &sMine))
	{
		sTo = GetPlaceFine(sMine);
		if (Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) >= iBeside)
		{
			return sMine;
		}
	}
	return (mcStanding.FindFree(uiWho, sThem, &sMine, iBeside) && mcStanding.Take(uiWho, sMine)) ? sMine : GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've died and somebody has put a sheet over them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCovered(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = IsDead(uiWho) ? FindHurt(uiWho) : NULL;
	return (psHurt != NULL) && ((psHurt->uiFlags & HURT_COVERED) != 0);
}
