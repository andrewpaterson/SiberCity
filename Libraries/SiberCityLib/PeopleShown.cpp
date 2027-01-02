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
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "PersonClothes.h"
#include "WorkMovements.h"
#include "WorkTables.h"
#include "StandingHabits.h"
#include "CityBehaviour.h"
#include "PeopleShown.h"
#include "Playthings.h"
#include "Valuables.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define BLOOD_BESIDE		(WALK_UNITS)		//From the middle of whoever lies there, or none of it would be seen.
#define BAG_BESIDE			(3 * WALK_UNITS)	//From a medic's feet.
#define STRETCHER_BEFORE	(6 * WALK_UNITS)	//Its middle, from whoever pushes it.
#define STRETCHER_HIGH		(6 * WALK_UNITS)	//What's lain on, over the floor.
#define TROLLEY_BEFORE		(5 * WALK_UNITS)	//The same of a shop's trolley, and how far it is to one side of them while they take something from a shelf.
#define CHILD_SITS_LOWER	(WALK_UNITS * 3 / 2)	//How much lower a child's shoulders are than a grown-up's when they sit: they sit as much higher in the water.
#define HELD_APART			32		//WALK_UNITS further from whoever holds a child's hand than they walk, as they're drawn.
#define STOOD_UNKNOWN		2000	//Ticks, for whoever has nothing to do and has stood for who knows how long.
#define LEAN_AFTER			80		//Ticks before anybody leans on a wall,
#define LEAN_AFTER_MORE		80		//and how much longer some take.
#define LEAN_AGAINST		12		//How much nearer to it than the middle of a fine cell they are then.
#define LEAN_TIRED			90		//As tired as this and they do.
#define LEAN_SOME			4		//So does one in so many of the rest.
#define SMOKE_AFTER			100		//Ticks of waiting out of doors before somebody lights up,
#define SMOKE_AFTER_MORE	100		//and how much longer some take.
#define HELD_YOUNGER		9		//Years: a child who's younger holds the hand of whoever they walk beside,
#define HELD_FAR			112		//unless they're further off than this.
#define ARGUE_TURN			10		//Ticks that one has their arms up for before the other does.
#define FALL_TICKS			4		//How long each picture of somebody going down is there for.
#define THROWN_TICKS		12		//How long somebody a vehicle has knocked down is in the air,
#define THROWN_HIGH			(6 * WALK_UNITS)	//and how high they go.
#define FLASH_TICKS			2		//How long a gun flashes for,
#define FLASH_AGAIN			4		//and how long after that began an automatic does again,
#define FLASHES_TICKS		10		//for so long.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::Init(void)
{
	mpcPeople = NULL;
	mpcWalkers = NULL;
	mcSeatSteps.Init();
	mcCarried.Init();
	masLying.Init();
	masFallen.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::Kill(void)
{
	masFallen.Kill();
	masLying.Kill();
	mcCarried.Kill();
	mcSeatSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where each sits, and who's on the way to a seat.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(mcSeatSteps.Write(pcFile));
	return mcCarried.Write(pcFile);
}
bool CPeopleShown::Read(CFileReader* pcFile)
{
	ReturnOnFalse(mcSeatSteps.Read(pcFile));
	return mcCarried.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::Make(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mpcWalkers = pcPeople->GetWalkers();
	mcSeatSteps.Make(pcPeople->NumWhos());
	mcCarried.Make(pcPeople->NumWhos());
	masLying.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The one there's a picture of that's nearest to a step's (PERSON_POSE).
//
//////////////////////////////////////////////////////////////////////////
EPersonPose GetPoseOf(uint8 uiPose)
{
	static const uint8	aauiPoses[CPO_Lying + 1][PAR_Embracing + 1] =
	{
		//Down.			Forward.				To the head.		Reaching.				In pockets.				Bowed.				Embracing.
		{PO_Standing,	PO_StandingForward,		PO_StandingToHead,	PO_StandingReaching,	PO_StandingInPockets,	PO_StandingBowed,	PO_StandingEmbracing},
		{PO_Leaning,	PO_Leaning,				PO_LeaningToHead,	PO_Leaning,				PO_LeaningInPockets,	PO_Leaning,			PO_Leaning},
		{PO_Walking,	PO_WalkingForward,		PO_WalkingToHead,	PO_WalkingForward,		PO_WalkingInPockets,	PO_WalkingBowed,	PO_Walking},
		{PO_Dawdling,	PO_Dawdling,			PO_DawdlingToHead,	PO_Dawdling,			PO_DawdlingInPockets,	PO_WalkingBowed,	PO_Dawdling},
		{PO_Running,	PO_RunningForward,		PO_Running,			PO_RunningForward,		PO_Running,				PO_Running,			PO_Running},
		{PO_Sitting,	PO_SittingForward,		PO_SittingToHead,	PO_SittingReaching,		PO_Sitting,				PO_SittingForward,	PO_Sitting},
		{PO_CrouchingForward,	PO_CrouchingForward,	PO_CrouchingCovering,	PO_CrouchingReaching,	PO_CrouchingForward,	PO_CrouchingForward,	PO_CrouchingForward},
		{PO_Lying,		PO_Lying,				PO_Lying,			PO_Lying,				PO_Lying,				PO_Lying,			PO_Lying},
	};
	uint8	uiLegs;
	uint8	uiArms;

	uiLegs = (uint8)(uiPose & CREATURE_LEGS);
	uiArms = (uint8)(uiPose >> PERSON_ARMS_SHIFT);
	return (EPersonPose)aauiPoses[(uiLegs > CPO_Lying) ? (uint8)CPO_Standing : uiLegs][(uiArms > PAR_Embracing) ? (uint8)PAR_Down : uiArms];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPersonPose GetArmedPose(EPersonThing eWeapon, EPersonPose ePose)
{
	bool	bStands;
	bool	bWalks;

	bStands = (ePose <= PO_StandingInPockets) || ((PO_Leaning <= ePose) && (ePose <= PO_LeaningInPockets));
	bWalks = (PO_Walking <= ePose) && (ePose <= PO_DawdlingInPockets);
	switch (eWeapon)
	{
	case TH_Pistol:
	case TH_Taser:			return bStands ? PO_StandingAiming : ePose;
	case TH_Shotgun:
	case TH_Automatic:
	case TH_RubberGun:		return bStands ? PO_StandingAimingLong : ePose;
	case TH_AutomaticLow:	return bStands ? PO_StandingGunLow : (bWalks ? PO_WalkingGunLow : ePose);
	case TH_Knife:
	case TH_Pipe:			return bStands ? PO_StandingRaising : ePose;
	default:				return ePose;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What an item looks like, TH_None for one that isn't drawn.  What's too big for a pocket is in a box, except for a gun, that nobody's to see.
//
//////////////////////////////////////////////////////////////////////////
EPersonThing GetThingOf(uint8 uiKind, uint8 uiState)
{
	switch (uiKind)
	{
	case PIT_Food:		return IsVended(uiState) ? (GetVendedKind((uint8)(uiState - FOOD_VENDED))->bDrunk ? TH_Bottle : ((uiState == FOOD_VENDED + VE_Noodles) ? TH_Meal : TH_Food)) : ((uiState == FOOD_COOKED) ? TH_Meal : TH_Food);
	case PIT_Bag:		return TH_Bag;
	case PIT_Valuable:	return ((GetValuable(uiState)->uiSize >= TZ_Armful) && (GetValuable(uiState)->uiWeapon == WE_None)) ? TH_Crate : TH_Bag;
	case PIT_Rubbish:	return TH_Rubbish;
	case PIT_Crate:		return TH_Crate;
	case PIT_MedicBag:	return TH_MedicBag;
	case PIT_CashBag:	return TH_CashBag;
	case PIT_Sack:		return TH_Sack;
	case PIT_Washing:	return TH_Washing;
	case PIT_Drink:		return TH_Drink;
	default:			return TH_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The side that one place is on from another.
//
//////////////////////////////////////////////////////////////////////////
static void FaceSide(SInt32Vec3 sFrom, SInt32Vec3 sTo, uint8* puiFacing)
{
	if ((sFrom.x == sTo.x) && (sFrom.y == sTo.y))
	{
		return;
	}
	if (abs(sTo.x - sFrom.x) > abs(sTo.y - sFrom.y))
	{
		*puiFacing = (uint8)((sTo.x > sFrom.x) ? CS_East : CS_West);
		return;
	}
	*puiFacing = (uint8)((sTo.y > sFrom.y) ? CS_South : CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that lies about near what's watched.  Two things in one place are a little apart.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FindLying(void)
{
	CItemStore*	pcItems;
	SItemShown	sItem;
	SInt32Vec2	sFine;
	SPlace		sPlace;
	uint32		uiItem;
	uint32		uiApart;

	pcItems = mpcPeople->GetItems();
	masLying.ReInit();
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		if (!pcItems->IsItem(uiItem) || (pcItems->GetWhere(uiItem) != IW_Lying) || ((pcItems->GetKind(uiItem) == PIT_Washing) && (pcItems->GetOwner(uiItem) != ITEM_NO_OWNER)))		//That's in a machine.
		{
			continue;
		}
		sPlace = pcItems->GetPlace(uiItem);
		sItem.eThing = GetThingOf(pcItems->GetKind(uiItem), pcItems->GetState(uiItem));
		if ((sItem.eThing == TH_None) || !mpcWalkers->IsShown(sPlace) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
		{
			continue;
		}
		sFine = GetPlaceFine(sPlace);
		uiApart = HashMix32(uiItem);
		sItem.iStorey = GetPlaceStorey(sPlace);
		sItem.sPlace.Init(sFine.x * WALK_UNITS + (int32)(uiApart % WALK_UNITS), sFine.y * WALK_UNITS + (int32)(uiApart / WALK_UNITS % WALK_UNITS), mpcPeople->GetParts()->pcWays->GetFloorHeight(sFine, sItem.iStorey));
		masLying.Add(&sItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPeopleShown::NumLying(void) { return masLying.NumElements(); }
SItemShown* CPeopleShown::GetLying(size ui) { return masLying.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// By the middle of a place's fine cell.  False if it isn't one that's seen.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindOnGround(SPlace sPlace, uint16 uiProp, SPropShown* psDest)
{
	SInt32Vec2	sFine;

	if (!mpcWalkers->IsShown(sPlace) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return false;
	}
	sFine = GetPlaceFine(sPlace);
	psDest->iStorey = GetPlaceStorey(sPlace);
	psDest->sPlace = GetFineMiddle(sFine, mpcPeople->GetParts()->pcWays->GetFloorHeight(sFine, psDest->iStorey));
	psDest->uiFacing = (uint8)(HashMix32((uint32)(sFine.y * 8191 + sFine.x)) & (CS_Max - 1));
	psDest->uiProp = uiProp;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Under whoever fell, was caught in a machine, run into, beaten, stabbed or shot.  Nobody bleeds from an illness.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::AddBlood(SPlace sPlace, uint8 uiBy)
{
	static const uint16	auiBlood[3] = { PR_BloodPatch, PR_LongBloodPatch, PR_BloodSpots };
	SPropShown			sProp;

	if ((uiBy != HB_Illness) && (uiBy != HB_Age) && (uiBy != HB_Leaves) && FindOnGround(sPlace, PR_BloodPatch, &sProp))
	{
		sProp.uiProp = auiBlood[HashMix32((uint32)(sProp.sPlace.x * 31 + sProp.sPlace.y)) % 3];
		sProp.sPlace.x += BLOOD_BESIDE;
		sProp.sPlace.y += BLOOD_BESIDE;
		masFallen.Add(&sProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's under them and over them: blood, what a medic's sealed them with, and the sheet, wherever they are by now.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::AddFallen(SHurt* psHurt)
{
	SPropShown	sProp;
	SRoomSpot*	psSpot;
	SFall*		psFall;
	uint32		uiSpot;
	uint16		uiCarrier;

	if (((psHurt->uiState != HS_Down) && (psHurt->uiState != HS_Kept) && (psHurt->uiState != HS_Dead)) || (GetThrown(psHurt->uiWho) > 0))
	{
		return;
	}
	uiCarrier = mpcPeople->GetGivenLifts()->GetCarrierOf(psHurt->uiWho);
	if (uiCarrier == BEHAVIOUR_NONE)
	{
		AddBlood(mpcPeople->GetPlace(psHurt->uiWho), psHurt->uiBy);
	}
	if ((psHurt->uiState == HS_Kept) && FindOnGround(mpcPeople->GetPlace(psHurt->uiWho), PR_SealingFoam, &sProp))
	{
		sProp.sPlace.x += WALK_UNITS;
		masFallen.Add(&sProp);
	}
	if (!mpcPeople->GetHurt()->IsCovered(psHurt->uiWho))
	{
		return;
	}
	if (uiCarrier != BEHAVIOUR_NONE)
	{
		if (!FindStretcher(uiCarrier, &sProp))
		{
			return;
		}
		sProp.sPlace.z += STRETCHER_HIGH;
	}
	else
	{
		if (!FindOnGround(mpcPeople->GetPlace(psHurt->uiWho), PR_CoveredBody, &sProp))
		{
			return;
		}
		psFall = mpcPeople->GetHurt()->FindFall(psHurt->uiWho);
		sProp.uiFacing = (psFall != NULL) ? (uint8)GetOppositeSide((ECitySide)psFall->uiFacing) : sProp.uiFacing;
		uiSpot = mpcPeople->GetSpots()->FindOf(psHurt->uiWho);
		psSpot = (uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiSpot) : NULL;
		if ((psSpot != NULL) && (psSpot->uiUse == SU_Lie))
		{
			sProp.sPlace = psSpot->sBody;
			sProp.uiFacing = psSpot->uiBodyFacing;
		}
	}
	sProp.uiProp = (uint16)((mpcPeople->GetCreature(psHurt->uiWho)->uiAge == CAG_Child) ? PR_CoveredChild : PR_CoveredBody);
	masFallen.Add(&sProp);
}


//////////////////////////////////////////////////////////////////////////
//
// Where anybody's down, and where somebody died until the next day's over, or with flowers for some days.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FindFallen(void)
{
	SPropShown	sFlowers;
	SDead*		psDead;
	size		ui;

	masFallen.ReInit();
	for (ui = 0; ui < mpcPeople->GetHurt()->Num(); ui++)
	{
		AddFallen(mpcPeople->GetHurt()->Get(ui));
	}
	for (ui = mpcPeople->GetEstate()->NumDead(); ui > 0; ui--)
	{
		psDead = mpcPeople->GetEstate()->GetDead(ui - 1);
		if (mpcPeople->GetDaysSince(psDead->uiDay) > 1)
		{
			break;		//Those before went before that.
		}
		if (!mpcPeople->IsDead(psDead->uiWho) || (mpcPeople->GetGivenLifts()->GetCarrierOf(psDead->uiWho) != BEHAVIOUR_NONE))
		{
			AddBlood(psDead->sPlace, psDead->uiBy);
		}
	}
	for (ui = 0; ui < mpcPeople->GetEstate()->NumDead(); ui++)
	{
		psDead = mpcPeople->GetEstate()->GetDead(ui);
		if (mpcPeople->GetGrief()->HasFlowers(psDead) && FindOnGround(mpcPeople->GetGrief()->GetSpotOf(psDead), PR_Flowers, &sFlowers))
		{
			masFallen.Add(&sFlowers);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPeopleShown::NumFallen(void) { return masFallen.NumElements(); }
SPropShown* CPeopleShown::GetFallen(size ui) { return masFallen.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// What's on the ground beside them once they're there: a medic's bag, or a candle at a farewell.  False for anybody else.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindBag(uint16 uiWho, const SPersonShown* psShown, SPropShown* psDest)
{
	uint16	uiTask;

	uiTask = mpcPeople->GetTaskOf(uiWho);
	if ((mpcPeople->GetPerson(uiWho)->uiDress == PDR_Enforcer) || ((uiTask != PTA_StandReady) && (uiTask != PTA_GiveAid) && (uiTask != PTA_Farewell)) || mpcWalkers->IsSeen(uiWho) || mpcPeople->IsGoing(uiWho) ||
		!FindOnGround(mpcPeople->GetPlace(uiWho), (uint16)((uiTask == PTA_Farewell) ? PR_GroundCandles : PR_MedicBag), psDest))
	{
		return false;
	}
	psDest->sPlace = psShown->sPlace;
	psDest->sPlace.x += BAG_BESIDE;
	psDest->uiFacing = psShown->uiFacing;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in one isn't drawn, as they're part of its picture (AreaMovers).
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsInTank(uint16 uiWho, SRoomSpot** ppsSpot)
{
	uint32	uiSpot;

	if ((mpcPeople->GetTaskOf(uiWho) != PTA_BeHealed) || mpcPeople->IsGoing(uiWho))
	{
		return false;
	}
	uiSpot = mpcPeople->GetSpots()->FindOf(uiWho);
	if ((uiSpot == HOME_SPOTS_NONE) || (mpcPeople->GetSpot(uiSpot)->uiProp != PR_HealingTank))
	{
		return false;
	}
	*ppsSpot = mpcPeople->GetSpot(uiSpot);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Who has which place in what they're riding in, as it is now.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FindCarried(void) { mcCarried.Find(mpcPeople); }
CCarried* CPeopleShown::GetCarried(void) { return &mcCarried; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they do nothing but stand there, in uiPose of a step.  Not whoever talks to somebody, or has something in hand to do.
// Whoever hangs about still does while they've yet to see whether there's a better place for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsIdle(uint16 uiWho, const STaskStep* psStep, uint8 uiPose)
{
	uint16	uiTask;
	uint8	uiArms;
	bool	bStill;

	if (psStep == NULL)
	{
		return !mpcPeople->IsAsleep(uiWho);
	}
	if ((((uiPose & CREATURE_LEGS) != CPO_Standing) && ((uiPose & CREATURE_LEGS) != CPO_Leaning)) || ((mpcPeople->GetThem(uiWho) != BEHAVIOUR_NONE) && mpcPeople->IsWithin(uiWho, mpcPeople->GetThem(uiWho), 1)))
	{
		return false;
	}
	uiArms = (uint8)(uiPose >> PERSON_ARMS_SHIFT);
	uiTask = mpcPeople->GetTaskOf(uiWho);
	bStill = ((psStep->uiAct == TA_Go) || (psStep->uiAct == TA_Find)) && ((uiTask == PTA_SitAbout) || (uiTask == CTA_Linger));
	return ((psStep->uiAct == TA_Do) || (psStep->uiAct == TA_Wait) || bStill || mpcPeople->GetSpots()->IsQueuing(uiWho)) && ((uiArms == PAR_Down) || (uiArms == PAR_InPockets) || mpcPeople->IsWithoutCustomers(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd lean on a wall if there is one.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsLeaner(uint16 uiWho)
{
	SCreature*	psCreature;

	psCreature = mpcPeople->GetCreature(uiWho);
	if ((psCreature->uiAge == CAG_Child) || (psCreature->uiAge == CAG_Baby) || mpcPeople->GetWork()->IsAtPost(uiWho))
	{
		return false;
	}
	return (GetAgeOfWear(psCreature->uiAge) == AG_Teen) || (psCreature->auiLevels[CN_Tiredness] <= LEAN_TIRED) || (HashMix32(uiWho * 7u + 3) % LEAN_SOME == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they light up while they wait: those who smoke do when it's time for one, out of doors and not on guard.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsSmokingNow(uint16 uiWho, uint32 uiStood)
{
	SPerson*	psPerson;

	psPerson = mpcPeople->GetPerson(uiWho);
	return ((psPerson->uiHabits & HABIT_SMOKES) != 0) && !mpcPeople->IsOnGuard(uiWho) && (uiStood >= SMOKE_AFTER + HashMix32(uiWho * 13u) % SMOKE_AFTER_MORE) && IsMinutePast(mpcPeople->GetNow(), (uint16)(psPerson->uiSmoked + SMOKE_EACH)) &&
		(mpcWalkers->GetRiding()->IsAtStop(uiWho) || (!mpcWalkers->IsWalking(uiWho) && (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiWho)) == CITY_NONE)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a young child has their hand held by the one they walk beside, and where that one is from them.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsHandHeld(uint16 uiWho, SInt32Vec3* psFrom)
{
	SCityWalker*	psChild;
	SCityWalker*	psWith;
	uint16			uiWith;

	if (!mpcWalkers->GetCompany()->IsBeside(uiWho) || (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Child) || (mpcPeople->GetYears(uiWho) >= HELD_YOUNGER))
	{
		return false;
	}
	psChild = mpcWalkers->Get(uiWho);
	uiWith = psChild->uiBeside;
	psWith = mpcWalkers->Get(uiWith);
	if ((mpcPeople->GetCreature(uiWith)->uiAge == CAG_Child) || !mpcWalkers->IsSeen(uiWith) || (mpcPeople->GetItems()->GetFirstCarried(uiWith) != ITEM_NONE) || (mpcPeople->GetTended(uiWith) != BEHAVIOUR_NONE) || (GetPassFar(psChild->sPlace, psWith->sPlace) > HELD_FAR))
	{
		return false;
	}
	psFrom->Init(psWith->sPlace.x - psChild->sPlace.x, psWith->sPlace.y - psChild->sPlace.y, psWith->sPlace.z - psChild->sPlace.z);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who argue have their arms up in turn.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPeopleShown::GetArguingPose(uint16 uiWho)
{
	SCityMood*	psMood;

	psMood = mpcPeople->GetMoods()->Get(uiWho);
	if ((mpcWalkers->Get(uiWho)->sPassing.uiState != PS_Blocked) || (psMood->uiMood != CMO_Angry) || (psMood->uiUntil <= mpcPeople->GetTicks()) || (psMood->uiAbout == BEHAVIOUR_NONE))
	{
		return PERSON_POSE(CPO_Standing, PAR_Down);
	}
	if (((mpcPeople->GetTicks() / ARGUE_TURN + ((uiWho < psMood->uiAbout) ? 1 : 0)) & 1) == 0)
	{
		return PERSON_POSE(CPO_Standing, PAR_Down);
	}
	return ((mpcPeople->GetTicks() / ARGUE_TURN & 2) == 0) ? (uint8)PERSON_POSE(CPO_Standing, PAR_Reaching) : (uint8)PERSON_POSE(CPO_Standing, PAR_ToHead);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are only standing or waiting there look too.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FindTroubleSide(uint16 uiWho, uint8* puiFacing)
{
	SCityTrouble*	psTrouble;
	SInt32Vec3		sFeet;

	if (mpcPeople->GetTroubles()->Num() == 0)
	{
		return;
	}
	sFeet = mpcPeople->GetFeet(uiWho);
	psTrouble = mpcPeople->GetTroubles()->FindInSight(uiWho, mpcWalkers->IsWalking(uiWho) ? mpcWalkers->GetPlace(uiWho) : mpcPeople->GetPlace(uiWho), sFeet);
	if (psTrouble == NULL)
	{
		return;
	}
	FaceSide(sFeet, psTrouble->sMiddle, puiFacing);
}


//////////////////////////////////////////////////////////////////////////
//
// Towards whom their task's about, if they're by them, or what they're mending or opening.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FaceThem(uint16 uiWho, uint8* puiFacing)
{
	SBrokenThing*	psBroken;
	SHomeThing*		psThing;
	SAirErrand*		psErrand;
	SInt32Vec2		sFine;
	SInt32Vec2		sTheirs;
	uint16			uiThem;
	int32			iSide;

	uiThem = mpcPeople->GetSteps()->IsFree(uiWho) ? (uint16)BEHAVIOUR_NONE : mpcPeople->GetThem(uiWho);
	psBroken = (mpcPeople->GetTaskOf(uiWho) == PTA_Mend) ? mpcPeople->GetBrokenThings()->FindToMend(uiWho) : NULL;
	psThing = (psBroken != NULL) ? mpcPeople->GetBrokenThings()->FindBrokenThing(psBroken) : NULL;
	if (psThing != NULL)
	{
		sFine = GetPlaceFine(mpcPeople->GetPlace(uiWho));
		sTheirs = GetPlaceFine(MakeCellPlace(psThing->sCell));
		FaceSide(SInt32Vec3(sFine.x, sFine.y, 0), SInt32Vec3(sTheirs.x, sTheirs.y, 0), puiFacing);
		return;
	}
	psErrand = (mpcPeople->GetTaskOf(uiWho) == CTK_Air) ? mpcPeople->GetRoomAir()->FindErrand(uiWho) : NULL;
	if (psErrand != NULL)
	{
		sFine = GetPlaceFine(mpcPeople->GetPlace(uiWho));
		sTheirs = GetPlaceFine(MakeCellPlace(mpcPeople->GetRoomAir()->GetAirCell(psErrand)));
		iSide = mpcPeople->GetRoomAir()->GetAirSide(psErrand);
		sTheirs.x += (iSide == CS_East) ? PATTERN_SIZE : ((iSide == CS_West) ? -PATTERN_SIZE : 0);
		sTheirs.y += (iSide == CS_South) ? PATTERN_SIZE : ((iSide == CS_North) ? -PATTERN_SIZE : 0);
		FaceSide(SInt32Vec3(sFine.x, sFine.y, 0), SInt32Vec3(sTheirs.x, sTheirs.y, 0), puiFacing);
		return;
	}
	if ((uiThem == BEHAVIOUR_NONE) || !mpcPeople->IsWithin(uiWho, uiThem, 1))
	{
		return;
	}
	sFine = GetPlaceFine(mpcPeople->GetPlace(uiWho));
	sTheirs = GetPlaceFine(mpcPeople->GetPlace(uiThem));
	FaceSide(SInt32Vec3(sFine.x, sFine.y, 0), SInt32Vec3(sTheirs.x, sTheirs.y, 0), puiFacing);
}


//////////////////////////////////////////////////////////////////////////
//
// One of them has the word and then the other, with their hands as much as anything.  Those on their feet turn to each other.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowTalk(uint16 uiWho, uint8* puiPose, SPersonShown* psDest)
{
	STalk*	psTalk;
	uint8	uiLegs;

	psTalk = mpcPeople->GetTalks()->Get(uiWho);
	if (psTalk->uiWith == BEHAVIOUR_NONE)
	{
		return false;
	}
	if (!psDest->bOn)
	{
		FaceSide(mpcPeople->GetFeet(uiWho), mpcPeople->GetFeet(psTalk->uiWith), &psDest->uiFacing);
	}
	uiLegs = (uint8)((psDest->bOn && ((*puiPose & CREATURE_LEGS) == CPO_Sitting)) ? CPO_Sitting : CPO_Standing);
	if (psDest->eCarried != TH_None)
	{
		return true;
	}
	*puiPose = PERSON_POSE(uiLegs, GetTalkArms(uiWho, uiWho < psTalk->uiWith, mpcPeople->GetTicks() - psTalk->uiFrom));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With a cigarette they've a hand at their mouth now and then, and down with it in between.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowSmoke(uint16 uiWho, uint8* puiPose, SPersonShown* psDest)
{
	bool	bDraws;

	bDraws = IsDrawingOnSmoke(uiWho, mpcPeople->GetTicks());
	psDest->uiSmoke = (uint8)(bDraws ? SK_AtMouth : SK_InHand);
	*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, bDraws ? PAR_ToHead : PAR_Down);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever small thing somebody does who has stood for uiStood ticks with nothing to do.  Where they are and which way they look
// change only as they're drawn: they've their place in a queue still.  uiLook's where what they wait for comes from, or CS_Max.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowHabit(uint16 uiWho, uint32 uiStood, uint8 uiLook, uint8* puiPose, SPersonShown* psDest)
{
	SIdler		sIdler;
	SHabitNow	sHabit;

	sIdler.uiWho = uiWho;
	sIdler.uiTick = mpcPeople->GetTicks();
	sIdler.uiStood = uiStood;
	sIdler.uiScales = mpcPeople->GetCreature(uiWho)->uiScales;
	sIdler.bChild = mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child;
	sIdler.bStraight = (psDest->eCarried != TH_None) || mpcPeople->IsOnGuard(uiWho);
	sIdler.bLate = mpcPeople->GetGaits()->IsHurried(uiWho);
	sIdler.bBuying = !mpcWalkers->IsWalking(uiWho) && mpcPeople->GetSpots()->IsQueuing(uiWho) && (mpcPeople->GetTaskOf(uiWho) == PTA_Shop);
	sIdler.bFedUp = mpcPeople->GetWaiting()->IsNearlyFedUp(uiWho);
	if (!FindStandingHabit(&sIdler, &sHabit))
	{
		return;
	}
	if ((sHabit.uiHabit == SH_Step) && (mpcWalkers->IsWalking(uiWho) || !mpcPeople->GetStanding()->CanStep(uiWho, mpcPeople->GetPlace(uiWho), psDest->uiFacing)))
	{
		sHabit.uiHabit = SH_ShiftFeet;
	}
	ShowStandingHabit(&sHabit, uiLook, puiPose, &psDest->sPlace, &psDest->uiFacing, &psDest->uiWalked);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the four ways that they've been going, for what people are only painted at from those.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowSquare(uint16 uiWho, SPersonShown* psDest)
{
	psDest->uiFacing = mpcWalkers->Get(uiWho)->uiFacing;
	psDest->iTwist = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who has stopped on their way: at a stop, at a lift, or behind others.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowStopped(uint16 uiWho, uint8* puiPose, SPersonShown* psDest)
{
	uint32	uiStood;

	if (ShowTalk(uiWho, puiPose, psDest))
	{
		psDest->iTwist = 0;
		return;
	}
	uiStood = mpcWalkers->Get(uiWho)->uiStood;
	if ((uiStood < HABIT_AFTER) || (mpcWalkers->Get(uiWho)->sPassing.uiState != PS_None) || mpcWalkers->GetCompany()->IsBeside(uiWho))
	{
		return;
	}
	ShowSquare(uiWho, psDest);
	if ((psDest->eCarried == TH_None) && IsSmokingNow(uiWho, uiStood))
	{
		ShowSmoke(uiWho, puiPose, psDest);
		return;
	}
	if (!mpcWalkers->IsStill(uiWho))
	{
		FindTroubleSide(uiWho, &psDest->uiFacing);
	}
	ShowHabit(uiWho, uiStood, mpcWalkers->GetMeetings()->FindLook(uiWho), puiPose, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's where they were going, and on the floor.  bAtSpot if they're at something that they face.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowStanding(uint16 uiWho, const STaskStep* psStep, bool bAtSpot, uint8* puiPose, SPersonShown* psDest)
{
	SInt32Vec2	sStep;
	uint32		uiStood;
	int32		iFar;
	uint8		uiWall;
	bool		bIdle;
	bool		bWall;
	bool		bLeans;
	bool		bSmokes;

	bIdle = IsIdle(uiWho, psStep, *puiPose);
	uiStood = (psStep != NULL) ? (uint32)Greater((int32)mpcPeople->GetMinutesAt(uiWho) * TICKS_IN_MINUTE + (int32)mpcPeople->GetTicksInMinute(), (int32)mpcPeople->GetStanding()->GetStood(uiWho)) : STOOD_UNKNOWN;
	bSmokes = (psStep != NULL) && (mpcPeople->GetTaskOf(uiWho) == PTA_Smoke) && (psStep->uiAct == TA_Do);
	bSmokes = bSmokes || (bIdle && (psDest->eCarried == TH_None) && IsSmokingNow(uiWho, uiStood));
	if (bIdle && mpcPeople->IsWithoutCustomers(uiWho))
	{
		*puiPose = PERSON_POSE(CPO_Standing, PAR_Down);
	}
	if (!bAtSpot)
	{
		uiWall = 0;
		iFar = 0;
		bWall = mpcPeople->GetStanding()->FindWall(uiWho, mpcPeople->GetPlace(uiWho), &uiWall, &iFar) && (iFar == 0);
		bLeans = ((*puiPose & CREATURE_LEGS) == CPO_Leaning) || (bIdle && (psDest->eCarried == TH_None) && IsLeaner(uiWho) && (uiStood >= LEAN_AFTER + HashMix32(uiWho * 5u) % LEAN_AFTER_MORE));
		bLeans = bLeans && bWall;		//Nobody leans on thin air.
		if ((*puiPose & CREATURE_LEGS) != CPO_Crouching)
		{
			*puiPose = PERSON_POSE(bLeans ? CPO_Leaning : CPO_Standing, *puiPose >> PERSON_ARMS_SHIFT);
		}
		if (bWall)
		{
			sStep = GetSideStep((ECitySide)uiWall);
			psDest->uiFacing = (uint8)GetOppositeSide((ECitySide)uiWall);
			psDest->sPlace.x += bLeans ? sStep.x * LEAN_AGAINST : 0;
			psDest->sPlace.y += bLeans ? sStep.y * LEAN_AGAINST : 0;
		}
		if (bIdle && !bLeans)
		{
			FindTroubleSide(uiWho, &psDest->uiFacing);
		}
	}
	if (bSmokes)
	{
		ShowSmoke(uiWho, puiPose, psDest);
	}
	else if (bIdle)
	{
		ShowHabit(uiWho, uiStood, CS_Max, puiPose, psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on their way, in the pose of what they're at but for what they carry and how fast they go.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowWalking(uint16 uiWho, uint8 uiPose, SPersonShown* psDest)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sApart;
	int32			iFar;

	psWalker = mpcWalkers->Get(uiWho);
	if ((psDest->eCarried != TH_None) || IsPushing(uiWho) || (mpcWalkers->GetCompany()->IsBeside(uiWho) && IsArrestTask(mpcPeople->GetTaskOf(uiWho))))
	{
		uiPose = PERSON_POSE(uiPose & CREATURE_LEGS, PAR_Forward);
	}
	uiPose = mpcWalkers->GetRoadside()->IsRunning(uiWho) ? (uint8)((uiPose & ~CREATURE_LEGS) | CPO_Running) : uiPose;
	psDest->sPlace = psWalker->sPlace;
	psDest->sPlace.z = mpcWalkers->GetFeetHigh(psWalker) - psWalker->sPassing.iDown;
	psDest->uiFacing = GetHeadingSide(mpcWalkers->GetHeadingShown(uiWho));
	psDest->iTwist = GetCarrierTwist(mpcWalkers->GetHeadingShown(uiWho));
	if (IsPushing(uiWho) || (psWalker->sPassing.uiState == PS_Blocked))
	{
		ShowSquare(uiWho, psDest);		//There are only four pictures of a stretcher, and of somebody's arms as they argue.
	}
	psDest->iStorey = mpcWalkers->GetMeetings()->GetStoreyShown(uiWho);
	psDest->bRaised = mpcWalkers->GetRiding()->IsOnRide(psWalker) || mpcWalkers->IsClimbing(uiWho);
	psDest->uiWalked = psWalker->uiWalked;
	psDest->bHeld = (psDest->eCarried == TH_None) && IsHandHeld(uiWho, &psDest->sHeldFrom);
	if (psDest->bHeld)
	{
		//At arm's length, or whoever's nearer would cover the hands.
		iFar = Greater(abs(psDest->sHeldFrom.x) + abs(psDest->sHeldFrom.y), 1);
		sApart.Init(psDest->sHeldFrom.x * HELD_APART / iFar, psDest->sHeldFrom.y * HELD_APART / iFar);
		psDest->sPlace.x -= sApart.x;
		psDest->sPlace.y -= sApart.y;
		psDest->sHeldFrom.x += sApart.x;
		psDest->sHeldFrom.y += sApart.y;
	}
	if (mpcWalkers->IsStood(uiWho))
	{
		uiPose = (psDest->eCarried == TH_None) ? GetArguingPose(uiWho) : (uint8)PERSON_POSE(CPO_Standing, PAR_Forward);
		ShowStopped(uiWho, &uiPose, psDest);
	}
	else if (((uiPose & CREATURE_LEGS) != CPO_Walking) && ((uiPose & CREATURE_LEGS) != CPO_Dawdling) && ((uiPose & CREATURE_LEGS) != CPO_Running))
	{
		//They've begun what they'll do there, and are still on their way over to it.
		uiPose = (uint8)((uiPose & ~CREATURE_LEGS) | CPO_Walking);
	}
	psDest->ePose = GetPoseOf(uiPose);
}


//////////////////////////////////////////////////////////////////////////
//
// A mouthful now and then of whatever they eat, which they've in front of them already, or a weight up and down.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowMeal(uint16 uiWho, SPersonShown* psDest)
{
	switch (mpcPeople->GetTaskOf(uiWho))
	{
	case PTA_EatAtHome:
	case PTA_EatOut:
	case PTA_EatAtStall:
	case PTA_EatSent:
	case PTA_EatLunch:
	case PTA_JoinMeal:
	case PTA_Picnic:
	case PTA_JoinPicnic:
	case PTA_PrisonEat:
		psDest->ePose = GetWorkMoment(WV_Eating, uiWho, mpcPeople->GetTicks()).ePose;
		break;

	case PTA_LiftWeights:
		psDest->ePose = GetWorkMoment(WV_Lifting, uiWho, mpcPeople->GetTicks()).ePose;
		break;

	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's done with their hands by a child who's down on the floor or the ground with something, indoors or out, and at some of what's played at a bar.
//
//////////////////////////////////////////////////////////////////////////
EWorkMovement CPeopleShown::GetMovementAtPlay(uint16 uiWho, const STaskStep* psStep)
{
	if ((psStep == NULL) || (psStep->uiAct != TA_Do))
	{
		return WV_None;
	}
	switch (mpcPeople->GetTaskOf(uiWho))
	{
	case PTA_PlayOnFloor:
	case PTA_PlayOutside:	return WV_Playing;
	case PTA_PlayPool:		return WV_Pool;
	case PTA_PlayBandit:	return WV_PullingLever;
	default:				return WV_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they do with their hands at their work, unless they're talking, have nobody to serve or have something of their own in
// their hands.  False if there's nothing to be seen of it.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowWork(uint16 uiWho, const STaskStep* psStep, SPersonShown* psDest)
{
	SWorkMoment		sMoment;
	EWorkMovement	eMovement;
	bool			bSits;

	eMovement = mpcPeople->GetMovementAtWork(uiWho);
	bSits = psDest->bOn && (psStep != NULL) && ((psStep->uiPose & CREATURE_LEGS) == CPO_Sitting);		//Some stand in what they work at.
	if ((eMovement == WV_None) || (IsWorkSitting(eMovement) != bSits) || (psDest->eCarried != TH_None))
	{
		return false;
	}
	sMoment = GetWorkMoment(eMovement, uiWho, mpcPeople->GetTicks());
	psDest->ePose = sMoment.ePose;
	psDest->eCarried = sMoment.eThing;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What they're on in a playground, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SRoomSpot* CPeopleShown::FindPlayedOn(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint32				uiSpot;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Do) || (mpcPeople->GetTaskOf(uiWho) != PTA_PlayOn) || mpcWalkers->IsSeen(uiWho))
	{
		return NULL;
	}
	uiSpot = mpcPeople->GetSpots()->FindOf(uiWho);
	return ((uiSpot != HOME_SPOTS_NONE) && (FindPlaything(mpcPeople->GetSpot(uiSpot)->uiProp) != NULL)) ? mpcPeople->GetSpot(uiSpot) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// They swing, climb and slide, or throw a ball.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowPlay(uint16 uiWho, SPersonShown* psDest)
{
	SRoomSpot*	psSpot;
	SPlayMoment	sMoment;

	psSpot = FindPlayedOn(uiWho);
	if (psSpot == NULL)
	{
		return;
	}
	sMoment = GetPlayMoment(psSpot->uiProp, psSpot->uiPlace, mpcPeople->GetTicks());
	psDest->sPlace = GetPlayPlace(psSpot->sBody, psSpot->uiBodyFacing, sMoment.sFrom);
	psDest->uiFacing = (uint8)((psSpot->uiBodyFacing + sMoment.uiTurn) & (CS_Max - 1));
	psDest->ePose = sMoment.ePose;
	psDest->uiWalked = sMoment.uiWalked;
	psDest->uiSmoke = SK_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Where everybody who's on a swing is just now.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::FindSwinging(CArrayTemplate<SInt32Vec3>* pasDest)
{
	SRoomSpot*	psSpot;
	SInt32Vec3	sPlace;
	uint16		uiWho;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psSpot = FindPlayedOn(uiWho);
		if ((psSpot != NULL) && (psSpot->uiProp == PR_Swings))
		{
			sPlace = GetPlayPlace(psSpot->sBody, psSpot->uiBodyFacing, GetPlayMoment(psSpot->uiProp, psSpot->uiPlace, mpcPeople->GetTicks()).sFrom);
			pasDest->Add(&sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ball that they play with, wherever it is just now.  False if they've none.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindBall(uint16 uiWho, SItemShown* psDest)
{
	SRoomSpot*	psSpot;
	SPlayMoment	sMoment;

	psSpot = FindPlayedOn(uiWho);
	if (psSpot == NULL)
	{
		return false;
	}
	sMoment = GetPlayMoment(psSpot->uiProp, psSpot->uiPlace, mpcPeople->GetTicks());
	psDest->sPlace = GetPlayPlace(psSpot->sBody, psSpot->uiBodyFacing, sMoment.sBall);
	psDest->eThing = TH_Ball;
	psDest->iStorey = 0;
	return sMoment.bBall;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on a seat or a bed, or in what they use.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowOnSpot(uint16 uiWho, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest)
{
	psDest->bOn = true;
	psDest->uiOn = (psSpot->uiUse != SU_In) ? psSpot->uiProp : (uint16)PR_Max;
	psDest->sPlace = psSpot->sBody;
	psDest->iWater = GetWaterOver(psSpot->uiProp);
	if ((psDest->iWater > 0) && (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child))
	{
		psDest->sPlace.z += CHILD_SITS_LOWER;
		psDest->iWater -= CHILD_SITS_LOWER;
	}
	psDest->uiFacing = psSpot->uiBodyFacing;
	psDest->ePose = psDest->bBaby ? PO_Lying : GetPoseOf(uiPose);
	psDest->bInside = (psSpot->uiProp == PR_SleepingPods) || (psSpot->uiProp == PR_AlleyToilet);
	if (psDest->bBaby || ((uiPose & CREATURE_LEGS) != CPO_Sitting))
	{
		return;
	}
	if (ShowTalk(uiWho, &uiPose, psDest))
	{
		psDest->ePose = GetPoseOf(uiPose);
	}
	else if (uiPose == PERSON_POSE(CPO_Sitting, PAR_ToHead))
	{
		ShowMeal(uiWho, psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it was a vehicle that knocked them down, how many ticks more they're on the way from there to where they lie, and where they are
// meanwhile.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsThrown(SFall* psFall) { return (psFall != NULL) && psFall->bThrown; }
int32 CPeopleShown::GetThrown(uint16 uiWho)
{
	SFall*	psFall;

	psFall = mpcPeople->GetHurt()->FindFall(uiWho);
	return IsThrown(psFall) ? (THROWN_TICKS - (int32)Lesser(mpcPeople->GetTicks() - psFall->uiTick, (uint32)THROWN_TICKS)) : 0;
}
void CPeopleShown::ShowThrown(SFall* psFall, SPersonShown* psDest)
{
	int32	iLeft;

	iLeft = GetThrown(psFall->uiWho);
	if (iLeft == 0)
	{
		return;
	}
	psDest->sPlace.x += (psFall->iFromX - psDest->sPlace.x) * iLeft / THROWN_TICKS;
	psDest->sPlace.y += (psFall->iFromY - psDest->sPlace.y) * iLeft / THROWN_TICKS;
	psDest->sPlace.z += (psFall->iFromZ - psDest->sPlace.z) * iLeft / THROWN_TICKS + 4 * THROWN_HIGH * (THROWN_TICKS - iLeft) * iLeft / (THROWN_TICKS * THROWN_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's hurt or dead goes down onto their front and stays as they fell, until a medic sees to them: then they've been turned
// over, with their head where it was.  False if they're only asleep.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowFallen(uint16 uiWho, SPersonShown* psDest)
{
	SHurt*	psHurt;
	SFall*	psFall;
	uint32	uiSince;

	psHurt = psDest->bBaby ? NULL : mpcPeople->GetHurt()->Find(uiWho);
	if ((psHurt == NULL) || ((psHurt->uiState != HS_Down) && (psHurt->uiState != HS_Kept) && (psHurt->uiState != HS_Dead)))
	{
		return false;
	}
	psFall = mpcPeople->GetHurt()->FindFall(uiWho);
	psDest->uiFacing = (psFall != NULL) ? psFall->uiFacing : psDest->uiFacing;
	if (psFall != NULL)
	{
		ShowThrown(psFall, psDest);
	}
	if (psHurt->uiState == HS_Kept)
	{
		psDest->uiFacing = (uint8)GetOppositeSide((ECitySide)psDest->uiFacing);
		psDest->ePose = PO_Lying;
		return true;
	}
	uiSince = (psFall != NULL) ? (mpcPeople->GetTicks() - psFall->uiTick) / FALL_TICKS : PO_Fallen - PO_FallingHit;
	psDest->ePose = (EPersonPose)Lesser((int32)PO_Fallen, (int32)(PO_FallingHit + uiSince));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on the floor: at psSpot, or in the queue for it, or by nothing if that's NULL.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowOnFloor(uint16 uiWho, const STaskStep* psStep, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest)
{
	SInt32Vec2		sFine;
	SWorkMoment		sMoment;
	EWorkMovement	eMovement;
	uint32			uiSpot;
	bool			bAtSpot;
	bool			bTalks;

	if (!psDest->bBaby && ((uiPose & CREATURE_LEGS) == CPO_Sitting))
	{
		uiPose = PERSON_POSE(CPO_Standing, uiPose >> PERSON_ARMS_SHIFT);	//There was nowhere to sit.
	}
	sFine = GetPlaceFine(mpcPeople->GetPlace(uiWho));
	psDest->sPlace = GetFineMiddle(sFine, mpcPeople->GetParts()->pcWays->GetFloorHeight(sFine, psDest->iStorey));
	uiSpot = mpcPeople->GetSpots()->IsQueuing(uiWho) ? mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer) : HOME_SPOTS_NONE;
	psSpot = (uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiSpot) : psSpot;
	bAtSpot = (psSpot != NULL) && (psSpot->uiUse != SU_Floor);
	psDest->uiFacing = bAtSpot ? psSpot->uiFacing : (uint8)(HashMix32(uiWho * 31u + (uint32)(sFine.y * 8191 + sFine.x)) & (CS_Max - 1));
	if ((uiPose & CREATURE_LEGS) == CPO_Lying)
	{
		psDest->eCarried = TH_None;
		if (!ShowFallen(uiWho, psDest))
		{
			psDest->ePose = GetPoseOf(uiPose);
		}
		return;
	}
	if (!psDest->bBaby)
	{
		ShowStanding(uiWho, psStep, bAtSpot, &uiPose, psDest);
	}
	bTalks = ShowTalk(uiWho, &uiPose, psDest);
	if (!bTalks)
	{
		FaceThem(uiWho, &psDest->uiFacing);
	}
	psDest->ePose = GetPoseOf(uiPose);
	eMovement = GetMovementAtPlay(uiWho, psStep);
	if (!bTalks && (eMovement != WV_None) && (psDest->eCarried == TH_None))
	{
		sMoment = GetWorkMoment(eMovement, uiWho, mpcPeople->GetTicks());
		psDest->ePose = sMoment.ePose;
		psDest->eCarried = sMoment.eThing;
	}
	ShowWork(uiWho, psStep, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// False if they aren't in a fight that's watched.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowFighter(uint16 uiWho, SPersonShown* psDest)
{
	CCityFights*	pcFights;
	SCityFighter*	psFighter;
	SInt32Vec2		sFine;
	uint8			uiPose;

	pcFights = mpcPeople->GetFightsSeen();
	psFighter = mpcPeople->GetFights()->IsFighting(uiWho) ? pcFights->FindFighter(uiWho) : NULL;
	if (psFighter == NULL)
	{
		return false;
	}
	sFine.Init(psFighter->sFeet.x / WALK_UNITS, psFighter->sFeet.y / WALK_UNITS);
	uiPose = (psDest->eCarried == TH_None) ? psFighter->uiPose : (uint8)PERSON_POSE(psFighter->uiPose & CREATURE_LEGS, PAR_Forward);
	psDest->iStorey = pcFights->FindOf(uiWho)->iStorey;
	psDest->sPlace.Init(psFighter->sFeet.x, psFighter->sFeet.y, mpcPeople->GetParts()->pcWays->GetFloorHeight(sFine, psDest->iStorey));
	psDest->uiFacing = psFighter->uiFacing;
	psDest->uiWalked = psFighter->uiWalked;
	psDest->ePose = GetPoseOf(uiPose);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've a stretcher before them, and it isn't in what it came in, or a shop's trolley.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsPushing(uint16 uiWho) { return (mpcPeople->GetGivenLifts()->HasStretcher(uiWho) && !mpcWalkers->GetDriving()->IsStowed(uiWho)) || (mpcPeople->GetShops()->GetTrolley(uiWho) != PR_Max); }


//////////////////////////////////////////////////////////////////////////
//
// Where it is before whoever pushes it.  False if there's none, or it isn't to be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindStretcher(uint16 uiPusher, SPropShown* psDest)
{
	SPersonShown	sPusher;
	SInt32Vec2		sStep;

	if (!mpcPeople->GetGivenLifts()->HasStretcher(uiPusher) || mpcWalkers->GetDriving()->IsStowed(uiPusher) || !FindShown(uiPusher, &sPusher) || sPusher.bRaised)
	{
		return false;
	}
	sStep = GetSideStep((ECitySide)sPusher.uiFacing);
	psDest->sPlace = sPusher.sPlace;
	psDest->sPlace.x += sStep.x * STRETCHER_BEFORE;
	psDest->sPlace.y += sStep.y * STRETCHER_BEFORE;
	psDest->iStorey = sPusher.iStorey;
	psDest->uiFacing = sPusher.uiFacing;
	psDest->uiProp = PR_Stretcher;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The shop's trolley that somebody has with them: before them as they walk, and by their side while they stand at a shelf or pay.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindTrolley(uint16 uiWho, SPersonShown* psPerson, SPropShown* psDest)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sFine;
	uint16		uiTrolley;
	uint8		uiSide;

	uiTrolley = mpcPeople->GetShops()->GetTrolley(uiWho);
	if ((uiTrolley == PR_Max) || psPerson->bRaised)
	{
		return false;
	}
	uiSide = psPerson->uiFacing;
	if (!mpcWalkers->IsSeen(uiWho))
	{
		uiSide = (uint8)((uiSide + 1) % CS_Max);
		sStep = GetSideStep((ECitySide)uiSide);
		sFine.Init((psPerson->sPlace.x + sStep.x * TROLLEY_BEFORE) / WALK_UNITS, (psPerson->sPlace.y + sStep.y * TROLLEY_BEFORE) / WALK_UNITS);
		uiSide = mpcPeople->GetStanding()->CanStand(MakeCityPlace(sFine, psPerson->iStorey)) ? uiSide : (uint8)GetOppositeSide((ECitySide)uiSide);
	}
	sStep = GetSideStep((ECitySide)uiSide);
	psDest->sPlace = psPerson->sPlace;
	psDest->sPlace.x += sStep.x * TROLLEY_BEFORE;
	psDest->sPlace.y += sStep.y * TROLLEY_BEFORE;
	psDest->iStorey = psPerson->iStorey;
	psDest->uiFacing = uiSide;
	psDest->uiProp = uiTrolley;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody lying on it, their head foremost.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowOnStretcher(uint16 uiPusher, SPersonShown* psDest)
{
	SPropShown	sStretcher;

	if (!FindStretcher(uiPusher, &sStretcher))
	{
		return false;
	}
	psDest->sPlace = sStretcher.sPlace;
	psDest->sPlace.z += STRETCHER_HIGH;
	psDest->iStorey = sStretcher.iStorey;
	psDest->uiFacing = (uint8)GetOppositeSide((ECitySide)sStretcher.uiFacing);
	psDest->ePose = PO_Lying;
	psDest->eCarried = TH_None;
	psDest->bOn = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How someone's to be drawn.  False if they can't be seen: they're somewhere that isn't gone into, or in a lift, or too far
// from what's watched to be worked out, or a baby in someone's arms.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindShown(uint16 uiWho, SPersonShown* psDest)
{
	if (!FindUnarmed(uiWho, psDest))
	{
		return false;
	}
	ShowArmed(uiWho, psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Just after they fired, and an automatic does again and again.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsFlashing(uint16 uiWho)
{
	SShotFired*	psShot;
	uint32		uiSince;

	psShot = mpcPeople->GetShots()->FindBy(uiWho);
	if (psShot == NULL)
	{
		return false;
	}
	uiSince = mpcPeople->GetTicks() - psShot->uiTick;
	if ((psShot->uiWeapon == WE_Automatic) || (psShot->uiWeapon == WE_Enforcer))
	{
		return (uiSince < FLASHES_TICKS) && (uiSince % FLASH_AGAIN < FLASH_TICKS);
	}
	return uiSince < FLASH_TICKS;
}


//////////////////////////////////////////////////////////////////////////
//
// What they've in their hands to use on somebody, and whoever gives up to the police has both of theirs up.  An enforcer's points at the
// ground until they're there.
//
//////////////////////////////////////////////////////////////////////////
void CPeopleShown::ShowArmed(uint16 uiWho, SPersonShown* psDest)
{
	static const uint8	auiThings[WE_End] = {TH_None, TH_Pipe, TH_Knife, TH_Pistol, TH_Shotgun, TH_Automatic, TH_Pistol, TH_AutomaticLow};
	EPersonThing		eWeapon;
	EPersonPose			ePose;
	uint16				uiTask;

	if (psDest->bBaby || psDest->bOn)
	{
		return;
	}
	uiTask = mpcPeople->GetTaskOf(uiWho);
	if ((uiTask == PTA_GiveUp) && (GetArmedPose(TH_Pistol, psDest->ePose) == PO_StandingAiming))
	{
		psDest->ePose = PO_StandingHandsUp;
		psDest->eCarried = TH_None;
		return;
	}
	eWeapon = (EPersonThing)auiThings[mpcPeople->GetWeapons()->GetInHand(uiWho)];
	if ((eWeapon == TH_AutomaticLow) && (uiTask == PTA_Enforce) && (mpcPeople->GetSteps()->Get(uiWho)->uiStep > 0))
	{
		eWeapon = TH_Automatic;
	}
	ePose = GetArmedPose(eWeapon, psDest->ePose);
	if (ePose != psDest->ePose)
	{
		psDest->ePose = ePose;
		psDest->eCarried = eWeapon;
		psDest->bFires = IsFlashing(uiWho);
		psDest->uiSmoke = SK_None;
		psDest->bHeld = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of it.  What they look like is set even if they aren't seen, as they're still drawn by themselves.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::FindUnarmed(uint16 uiWho, SPersonShown* psDest)
{
	const STaskStep*	psStep;
	SCityWalker*		psWalker;
	SRoomSpot*			psSpot;
	SPlace				sPlace;
	uint32				uiSpot;
	uint32				uiItem;
	uint8				uiPose;
	uint8				uiToy;
	uint8				uiLegs;
	bool				bOn;

	psDest->psWear = mpcPeople->GetLook(uiWho);
	psDest->bBaby = mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby;
	psDest->uiWalked = 0;
	psDest->iTwist = 0;
	psDest->bRaised = false;
	psDest->bInside = false;
	psDest->bOn = false;
	psDest->uiOn = PR_Max;
	psDest->iWater = 0;
	psDest->uiAboard = CITY_NONE;
	psDest->uiLiftCar = LIFT_CAR_NONE;
	psDest->uiSmoke = SK_None;
	psDest->bHeld = false;
	psDest->bFires = false;
	psDest->sHeldFrom.Init(0, 0, 0);
	psDest->eCarried = TH_None;
	if (mpcPeople->IsGone(uiWho) || mpcPeople->GetHurt()->IsCovered(uiWho) || IsInTank(uiWho, &psSpot))
	{
		return false;
	}
	uiItem = mpcPeople->GetItems()->GetFirstCarried(uiWho);
	if ((uiItem != ITEM_NONE) && !mpcWalkers->GetDriving()->IsStowed(uiWho))
	{
		psDest->eCarried = GetThingOf(mpcPeople->GetItems()->GetKind(uiItem), mpcPeople->GetItems()->GetState(uiItem));
		psDest->eCarried = ((psDest->eCarried == TH_Crate) && mpcPeople->GetRounds()->IsCourier(uiWho)) ? TH_FoodBox : psDest->eCarried;		//There's no room for a crate on a scooter.
	}
	psDest->eCarried = (mpcPeople->GetShops()->GetTrolley(uiWho) != PR_Max) ? TH_None : psDest->eCarried;		//It's in there.
	uiToy = mpcPeople->GetChildren()->FindToy(uiWho);
	psDest->eCarried = (uiToy != VALUABLE_NONE) ? (EPersonThing)(TH_ToyBall + uiToy - VA_Ball) : psDest->eCarried;
	if (mpcPeople->GetTended(uiWho) != BEHAVIOUR_NONE)
	{
		psDest->eCarried = TH_BabyHeld;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	uiPose = (psStep != NULL) ? psStep->uiPose : (uint8)PERSON_POSE(CPO_Standing, PAR_Down);
	psWalker = mpcWalkers->Get(uiWho);
	if (ShowFighter(uiWho, psDest))
	{
		return true;
	}
	if (mpcPeople->GetGivenLifts()->GetCarrierOf(uiWho) != BEHAVIOUR_NONE)
	{
		return ShowOnStretcher(mpcPeople->GetGivenLifts()->GetCarrierOf(uiWho), psDest);
	}
	psSpot = mpcWalkers->GetRiding()->FindSeatOf(uiWho);
	if (psSpot != NULL)
	{
		psDest->iStorey = 0;
		ShowOnSpot(uiWho, psSpot, PERSON_POSE(CPO_Sitting, PAR_Down), psDest);
		return true;
	}
	if (mpcWalkers->IsSeen(uiWho))
	{
		psDest->eCarried = ((psDest->eCarried == TH_None) && ((mpcPeople->GetTaskOf(uiWho) == PTA_StandReady) || (mpcPeople->GetTaskOf(uiWho) == PTA_GiveAid)) && (mpcPeople->GetPerson(uiWho)->uiDress != PDR_Enforcer)) ? TH_MedicBag : psDest->eCarried;
		uiPose = mpcWalkers->GetDriving()->IsAtBack(uiWho) ? (uint8)PERSON_POSE(CPO_Standing, PAR_Reaching) : uiPose;
		ShowWalking(uiWho, uiPose, psDest);
		return true;
	}
	sPlace = mpcPeople->GetPlace(uiWho);
	if (((psWalker->uiLeg != WK_None) && (psWalker->uiLeg != WK_Waiting)) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return false;
	}

	if (psDest->bBaby && mpcPeople->IsHeld(uiWho))
	{
		return false;
	}
	if (psDest->eCarried == TH_BabyHeld)
	{
		uiPose = PERSON_POSE(uiPose & CREATURE_LEGS, PAR_Forward);
	}

	uiSpot = (psDest->bBaby && !mpcPeople->GetWork()->IsAtPost(uiWho)) ? mpcPeople->GetBed(uiWho) : mpcPeople->GetSpots()->FindOf(uiWho);
	psSpot = (uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiSpot) : NULL;
	if ((psStep != NULL) && (psStep->uiAct == TA_Go))
	{
		//Whoever's where they're to rest already is still in there.
		uiPose = ((mpcPeople->GetTaskOf(uiWho) == PTA_RestInBed) && mpcPeople->GetSteps()->Get(uiWho)->sPlace.Is(sPlace)) ? PERSON_POSE(CPO_Lying, PAR_Forward) : PERSON_POSE(CPO_Standing, PAR_Down);
	}
	uiPose = mpcPeople->GetSpots()->IsWaitingSeated(uiWho) ? (uint8)PERSON_POSE(CPO_Sitting, PAR_Down) : uiPose;
	uiLegs = (uint8)(psDest->bBaby ? CPO_Lying : (uiPose & CREATURE_LEGS));
	bOn = (psSpot != NULL) && (((uiLegs == CPO_Sitting) && (psSpot->uiUse == SU_Sit)) || ((uiLegs == CPO_Lying) && (psSpot->uiUse == SU_Lie)) || ((psStep != NULL) && (psStep->uiAct == TA_Do) && (psSpot->uiUse == SU_In) && ((psSpot->uiAt != CPA_Balcony) || (mpcPeople->GetTaskOf(uiWho) == PTA_Smoke))));
	psDest->iStorey = GetPlaceStorey(sPlace);
	if (bOn)
	{
		ShowOnSpot(uiWho, psSpot, uiPose, psDest);
		ShowWork(uiWho, psStep, psDest);
		ShowPlay(uiWho, psDest);
		return true;
	}
	ShowOnFloor(uiWho, psStep, psSpot, uiPose, psDest);
	ShowPlay(uiWho, psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In the place they had when FindCarried last looked, wherever what they ride in is now.  False if they've got out since.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowAboard(uint16 uiWho, SPersonShown* psDest)
{
	const SCarrierPlace*	psPlace;
	SCarrierPlace			sWalk;
	SCarrierPart			sPart;
	SCarried*				psCarried;
	uint32					uiWalked;

	psCarried = mcCarried.Get(uiWho);
	if ((psCarried->uiVehicle == CITY_NONE) || (GetVehicleOf(mpcPeople, uiWho) != psCarried->uiVehicle))
	{
		return false;
	}
	if (!GetCarrierPart(mpcPeople, psCarried->uiVehicle, psCarried->uiPart, &sPart))
	{
		return false;
	}
	psPlace = &sPart.psCarrier->asPlaces[psCarried->uiPlace];
	if (GetCarrierWalk(sPart.psCarrier, psCarried->uiPlace, (int32)mpcPeople->GetTicks() - psCarried->iSince, &sWalk, &uiWalked))
	{
		psPlace = &sWalk;
		psDest->uiWalked += uiWalked;
	}
	psDest->sPlace = GetCarrierPlace(psPlace, sPart.sPlace, sPart.uiHeading);
	psDest->uiFacing = GetCarrierFacing(psPlace, sPart.uiHeading);
	psDest->iTwist = GetCarrierTwist(sPart.uiHeading);
	psDest->ePose = (EPersonPose)psPlace->uiPose;
	psDest->eCarried = sPart.psCarrier->bOpen ? TH_None : psDest->eCarried;		//It's put away, as they hold on.
	if (psDest->eCarried != TH_None)
	{
		psDest->ePose = (psPlace->uiPose == PO_Sitting) ? PO_SittingForward : ((psPlace->uiPose == PO_Walking) ? PO_WalkingForward : PO_StandingForward);
	}
	psDest->iStorey = 0;
	psDest->bRaised = true;
	psDest->bOn = true;
	psDest->uiAboard = psCarried->uiVehicle;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Into a lift or out of it.  That's only how they're drawn: nobody's in their way there and they're in nobody's.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::ShowInLift(uint16 uiWho, SPersonShown* psDest)
{
	SLiftWalk	sWalk;
	ECitySide	eOut;

	if (!mpcWalkers->GetLifts()->FindIn(uiWho, 0, &sWalk))
	{
		return false;
	}
	ShowWalking(uiWho, PERSON_POSE(CPO_Walking, PAR_Down), psDest);
	eOut = mpcPeople->GetParts()->pcWays->GetCore(sWalk.uiCore)->eLiftSide;
	psDest->sPlace = sWalk.sPlace;
	psDest->iStorey = sWalk.iStorey;
	psDest->uiLiftCar = sWalk.uiCar;
	psDest->uiFacing = (uint8)(sWalk.bOut ? eOut : GetOppositeSide(eOut));
	psDest->iTwist = 0;
	psDest->ePose = GetPoseOf((uint8)PERSON_POSE(sWalk.bStands ? CPO_Standing : CPO_Walking, (psDest->eCarried == TH_None) ? PAR_Down : PAR_Forward));
	psDest->uiWalked += (uint32)(abs(sWalk.sPlace.x - mpcWalkers->Get(uiWho)->sPlace.x) + abs(sWalk.sPlace.y - mpcWalkers->Get(uiWho)->sPlace.y));
	psDest->bHeld = false;
	psDest->bFires = false;
	psDest->uiSmoke = SK_None;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As they're to be drawn now.  They step over to a seat or a bed from the floor before it, and off it again.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::GetShown(uint16 uiWho, SPersonShown* psDest)
{
	if (mpcPeople->GetGivenLifts()->GetCarrierOf(uiWho) != BEHAVIOUR_NONE)
	{
		return FindShown(uiWho, psDest);
	}
	if (!FindShown(uiWho, psDest))
	{
		return ShowAboard(uiWho, psDest) || ShowInLift(uiWho, psDest);
	}
	if (!psDest->bBaby && !psDest->bRaised && mcSeatSteps.Move(uiWho, (int32)mpcPeople->GetTicks(), psDest->iStorey, psDest->bOn, mpcWalkers->IsSeen(uiWho) || (mpcPeople->GetFightsSeen()->FindOf(uiWho) != NULL) || IsThrown(mpcPeople->GetHurt()->FindFall(uiWho)), &psDest->sPlace, &psDest->uiFacing, &psDest->uiWalked))
	{
		psDest->ePose = GetPoseOf((uint8)PERSON_POSE(CPO_Walking, (psDest->eCarried == TH_None) ? PAR_Down : PAR_Forward));
		psDest->iTwist = 0;
		psDest->uiSmoke = SK_None;
		psDest->bInside = false;
		psDest->bOn = false;
		psDest->iWater = 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're between the floor and what they use, as they were last drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CPeopleShown::IsSteppingOver(uint16 uiWho, SInt32Vec3* psPlace) { return mcSeatSteps.IsOver(uiWho, (int32)mpcPeople->GetTicks(), psPlace); }
