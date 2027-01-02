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
#include "SavedItems.h"


#define HURT_ONE_IN			5000	//Days until somebody grown's badly hurt, more or less: about two people a day in a city of 12,000.
#define HURT_YOUNG			2		//So many times as long for whoever isn't grown yet,
#define HURT_UNWELL			8		//and one part in so many of it for whoever's ill.
#define OLD_AGE_ONE_IN		2000	//Days until somebody old dies of that, more or less.
#define HURT_SEEN_FAR		10		//Game cells that somebody's seen to go down from, in the open,
#define HURT_AMBULANCE_FAR	1200	//and that an ambulance comes to them from: across any city.
#define HURT_BED_KEPT		30		//Minutes that what heals them is kept for them, each time.
#define HURT_STRENGTH		255		//Nothing else comes before it.
#define BODY_LEFT			(12 * 60)	//Minutes that somebody's still there for when they've only just died,
#define BODY_WAITS			120		//and until they're fetched though nobody's covered them.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::Init(CPersonWorld* pcWorld)
{
	CPersonHurt::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
	masFalls.Init();
	muiKnocked = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::Kill(void)
{
	masFalls.Kill();
	mpcPeople = NULL;
	CPersonHurt::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::WriteNow(CFileWriter* pcFile) { return WriteItems(pcFile, &masFalls); }
bool CCityHurt::ReadNow(CFileReader* pcFile) { return ReadItems(pcFile, &masFalls, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody is before anybody's watching.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHurt::GetOneIn(uint16 uiWho)
{
	SCreature*	psCreature;
	uint32		uiOneIn;

	psCreature = mpcPeople->GetCreature(uiWho);
	if (mpcPeople->IsRunningUp() || (psCreature->uiAge == CAG_Baby))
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
uint32 CCityHurt::GetOldAgeOneIn(uint16) { return mpcPeople->IsRunningUp() ? 0 : OLD_AGE_ONE_IN; }


//////////////////////////////////////////////////////////////////////////
//
// Not whoever brings a stretcher either, as somebody else may be on that, nor whoever's only visiting: what they'd leave has nowhere to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::CanGoDown(uint16 uiWho) { return CanBeKnockedDown(uiWho) && ((uiWho == muiKnocked) || !mpcPeople->IsOutOfReach(uiWho)); }
bool CCityHurt::CanBeKnockedDown(uint16 uiWho) { return CPersonHurt::CanGoDown(uiWho) && mpcPeople->IsWell(uiWho) && mpcPeople->HasHome(uiWho) && !mpcPeople->GetGivenLifts()->HasStretcher(uiWho); }
bool CCityHurt::MayHelp(uint16 uiWho) { return CPersonHurt::MayHelp(uiWho) && mpcPeople->HasHome(uiWho) && !mpcPeople->IsOutOfReach(uiWho) && !mpcPeople->GetGivenLifts()->HasStretcher(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's just gone down falls the way they faced.  Nobody saw it if they weren't on their feet.
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::AddFall(uint16 uiWho)
{
	SPersonShown	sShown;
	SFall			sFall;

	if (mpcPeople->IsRunningUp() || (mpcPeople->GetCreature(uiWho)->uiLife != CLF_Hurt) || (FindFall(uiWho) != NULL))
	{
		return;
	}
	if (!mpcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) || sShown.bOn)
	{
		return;
	}
	memset(&sFall, 0, sizeof(SFall));
	sFall.uiTick = mpcPeople->GetTicks();
	sFall.uiWho = uiWho;
	sFall.uiFacing = sShown.uiFacing;
	sFall.bThrown = false;
	masFalls.Add(&sFall);
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle throws somebody to sLanding from wherever they are, even the middle of a road.  False if they can't go down.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::KnockDown(uint16 uiWho, SInt32Vec2 sLanding, uint8 uiFacing)
{
	SInt32Vec3	sFrom;
	SFall		sFall;
	SFall*		psFall;
	bool		bDown;

	sFrom = mpcPeople->GetWalkers()->Get(uiWho)->sPlace;
	muiKnocked = uiWho;
	bDown = GoDown(uiWho, HB_Vehicle);
	muiKnocked = BEHAVIOUR_NONE;
	if (!bDown)
	{
		return false;
	}
	mpcPeople->SetPlace(uiWho, GetStreetPlace(sLanding));
	psFall = FindFall(uiWho);
	if (psFall == NULL)
	{
		memset(&sFall, 0, sizeof(SFall));
		masFalls.Add(&sFall);
		psFall = masFalls.Tail();
	}
	psFall->uiTick = mpcPeople->GetTicks();
	psFall->uiWho = uiWho;
	psFall->uiFacing = uiFacing;
	psFall->bThrown = true;
	psFall->iFromX = sFrom.x;
	psFall->iFromY = sFrom.y;
	psFall->iFromZ = sFrom.z;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been taken away, or is up again, didn't fall just now.
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::PassFalls(void)
{
	SHurt*	psHurt;
	size	ui;

	for (ui = masFalls.NumElements(); ui > 0; ui--)
	{
		psHurt = Find(masFalls.Get(ui - 1)->uiWho);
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
SFall* CCityHurt::FindFall(uint16 uiWho)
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
// Whoever's at home with them, or else the nearest who's in the same room, or in the street near them.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityHurt::FindOneNear(uint16 uiWho)
{
	SPlace	sPlace;
	uint16	uiOther;
	uint16	uiFound;
	uint16	uiRoom;
	int32	iFar;
	int32	iNearest;

	uiFound = CPersonHurt::FindOneNear(uiWho);
	sPlace = mpcPeople->GetPlace(uiWho);
	if ((uiFound != BEHAVIOUR_NONE) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return uiFound;
	}
	uiRoom = mpcPeople->GetRoomAt(sPlace);
	iNearest = INT32_MAX;
	for (uiOther = 0; uiOther < mpcPeople->NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || !mpcPeople->IsWithin(uiWho, uiOther, HURT_SEEN_FAR) || (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiOther)) != uiRoom) || (mpcPeople->GetSteps()->Get(uiOther)->sWant.uiStrength == HURT_STRENGTH) || !MayHelp(uiOther))
		{
			continue;
		}
		iFar = mpcPeople->GetParts()->pcWays->GetFar(sPlace, mpcPeople->GetPlace(uiOther));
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
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::IsMedicsPost(uint16 uiPost) { return CPersonHurt::IsMedicsPost(uiPost) || mpcPeople->IsNightMedics(uiPost); }


//////////////////////////////////////////////////////////////////////////
//
// The nearest place in a hospital where somebody who's badly hurt gets well: a healing tank that's free, or else a bed.  It's in one that
// the vehicle can stop by, or in any if uiVehicle's BEHAVIOUR_NONE.  ITEM_NONE if they're all taken.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityHurt::FindHealing(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom)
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
		for (uiArea = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); uiArea < mpcPeople->GetParts()->pcHomes->NumAreas(); uiArea++)
		{
			iFar = (mpcPeople->GetArea(uiArea)->uiKind == HK_Hospital) ? GetCellsApart(sFrom, mpcPeople->GetAreaCell(uiArea)) : INT32_MAX;
			if (iFar >= iNearest)
			{
				continue;
			}
			uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, auiTasks[i]);
			while ((uiSpot != HOME_SPOTS_NONE) && !mpcPeople->GetOffers()->CanTake(mpcPeople->GetSpot(uiSpot)->uiOffer, uiWho, mpcPeople->GetNow()))
			{
				uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, auiTasks[i], uiSpot);
			}
			if ((uiSpot != HOME_SPOTS_NONE) && ((uiVehicle == BEHAVIOUR_NONE) || mpcPeople->GetGivenLifts()->FindLiftStop(uiVehicle, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetSpot(uiSpot)->sPlace), &sStop, true)))
			{
				uiBest = mpcPeople->GetSpot(uiSpot)->uiOffer;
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
bool CCityHurt::IsAnyWaiting(void)
{
	SHurt*	psHurt;
	size	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		psHurt = Get(ui);
		if ((psHurt->uiState <= HS_Kept) && ((psHurt->uiFlags & HURT_CALLED) != 0) && (mpcPeople->GetGivenLifts()->FindLiftOf(psHurt->uiWho) == NULL))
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
bool CCityHurt::IsToBeFetched(SHurt* psHurt)
{
	if ((mpcPeople->GetDrives()->GetWays() == NULL) || (mpcPeople->GetGivenLifts()->FindLiftOf(psHurt->uiWho) != NULL))
	{
		return false;
	}
	if (psHurt->uiState != HS_Dead)
	{
		return true;
	}
	return (((psHurt->uiFlags & HURT_COVERED) != 0) || ((uint16)(psHurt->uiUntil - mpcPeople->GetNow()) <= BODY_LEFT - BODY_WAITS)) && !IsAnyWaiting();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest ambulance that's free is sent, and knows of it at once.  Whoever's hurt has a place in a hospital kept for them, and whoever's
// died is taken to where the ambulance belongs.
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::Fetch(SHurt* psHurt)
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
	memset(&sLift, 0, sizeof(SLift));
	bDead = psHurt->uiState == HS_Dead;
	sLift.sMeet = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(psHurt->uiWho));
	sLift.uiDriver = mpcPeople->GetGivenLifts()->FindLiftBy(sLift.sMeet, PTA_DriveAmbulance, HURT_AMBULANCE_FAR);
	if (sLift.uiDriver == BEHAVIOUR_NONE)
	{
		return;
	}
	sLift.uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(sLift.uiDriver)->uiPost);
	uiOffer = bDead ? ITEM_NONE : FindHealing(psHurt->uiWho, sLift.uiVehicle, sLift.sMeet);
	if (!bDead && (uiOffer == ITEM_NONE))
	{
		return;
	}
	sTo = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(bDead ? mpcPeople->GetWork()->Get(mpcPeople->GetPerson(sLift.uiDriver)->uiPost)->sPlace : mpcPeople->GetOffers()->Get(uiOffer)->sPlace);
	if (!mpcPeople->GetGivenLifts()->FindLiftStop(sLift.uiVehicle, sTo, &sStop, true) || !mpcPeople->GetGivenLifts()->FindLiftStop(sLift.uiVehicle, sLift.sMeet, &sStop, true))
	{
		return;
	}
	if (!bDead)
	{
		mpcPeople->GetOffers()->Take(uiOffer, psHurt->uiWho, mpcPeople->GetNow(), HURT_BED_KEPT);
	}
	sLift.sWant.Init((uint16)(bDead ? PTA_BeDead : PTA_BeHealed), HURT_STRENGTH, uiOffer, BL_Reaction, (uint8)(bDead ? PDU_Dead : PDU_Hurt), BEHAVIOUR_NONE);
	sLift.uiSince = mpcPeople->GetMinuteOfAll();
	sLift.uiWho = psHurt->uiWho;
	sLift.uiCaller = BEHAVIOUR_NONE;
	sLift.bFetched = true;
	sLift.bWard = true;
	sLift.bDriven = false;
	sLift.bMet = false;
	sLift.bGoing = false;
	mpcPeople->GetSteps()->Get(sLift.uiDriver)->sWant.uiStrength = HURT_STRENGTH;
	mpcPeople->GetGivenLifts()->Add(&sLift);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's been sent for somebody who's badly hurt or has died.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::IsForHurt(uint16 uiVehicle)
{
	SLift*	psLift;

	psLift = mpcPeople->GetGivenLifts()->FindLiftIn(uiVehicle);
	return (psLift != NULL) && !mpcPeople->IsWell(psLift->uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Onto the stretcher, off the floor.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::PickUp(uint16 uiWho, uint16 uiDriver)
{
	SWant	sWant;

	mpcPeople->GetSteps()->Drop(uiWho);
	sWant.Init(PTA_BeCarried, HURT_STRENGTH, ITEM_NONE, BL_Reaction, (uint8)(mpcPeople->IsDead(uiWho) ? PDU_Dead : PDU_Hurt), uiDriver);
	return mpcPeople->Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the stretcher at the end of it: into what heals them, or away for good.  With no place left they're put down there, where help's near.
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::PutDown(uint16 uiWho, const SWant* psWant)
{
	SWant	sWant;

	if (mpcPeople->IsDead(uiWho))
	{
		TakeAway(uiWho);
		return;
	}
	sWant = *psWant;
	mpcPeople->GetSteps()->Drop(uiWho);
	if (!mpcPeople->GetOffers()->CanTake(sWant.uiOffer, uiWho, mpcPeople->GetNow()))
	{
		sWant.uiOffer = FindHealing(uiWho, BEHAVIOUR_NONE, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho)));
	}
	if (sWant.uiOffer != ITEM_NONE)
	{
		mpcPeople->SetPlace(uiWho, mpcPeople->GetOffers()->Get(sWant.uiOffer)->sPlace);
		mpcPeople->Begin(uiWho, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've died and somebody has put a sheet over them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityHurt::IsCovered(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = mpcPeople->IsDead(uiWho) ? Find(uiWho) : NULL;
	return (psHurt != NULL) && ((psHurt->uiFlags & HURT_COVERED) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityHurt::CallHelp(uint16 uiWho)
{
	CPersonHurt::CallHelp(uiWho);
	mpcPeople->GetGivenLifts()->HasCalled(uiWho);
}
